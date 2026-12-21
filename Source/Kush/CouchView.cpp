#include <KushArtwork.h>
#include "TitleScreen.h"
#include "../Model/AppIdentity.h"
#include "CouchView.h"
#include "GrooveLibrary.h"
#include <juce_audio_utils/juce_audio_utils.h>

namespace Kush
{
    namespace
    {
        const juce::Rectangle<float> fullScreenButton { 1006, 24, 244, 50 };
        constexpr float kWidth = 1280, kHeight = 720, kMargin = 44;
        constexpr juce::uint32 palettes[][7] {
            { 0xff0d0a14, 0xff1a1526, 0xff302742, 0xfff4effc, 0xffb4aaca, 0xff8be78b, 0xffff5d62 },
            { 0xff041421, 0xff0a2639, 0xff18465b, 0xffedfaff, 0xffa1c6df, 0xff58f6ed, 0xffff6487 },
            { 0xff180f0d, 0xff2b1b18, 0xff513227, 0xfffff4de, 0xffddba9c, 0xffffa642, 0xffff6868 },
            { 0xff120822, 0xff28123d, 0xff462365, 0xfffff3ff, 0xffd5acec, 0xffff79d7, 0xffff6355 },
            { 0xff090b20, 0xff191c3e, 0xff38386a, 0xfffff8df, 0xffb7b9e5, 0xffffce73, 0xffff709d }
        };
        static_assert(std::size(palettes) == std::size(Couch::themes));

        juce::Font font(float size, bool bold = false)
        {
            return juce::Font(juce::FontOptions(size, bold ? juce::Font::bold : juce::Font::plain));
        }

        void text(juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, float size, juce::Colour c,
                  juce::Justification j = juce::Justification::centredLeft, bool bold = false)
        {
            g.setColour(c);
            g.setFont(font(size, bold));
            g.drawFittedText(s, r.toNearestInt(), j, 1, 0.7f);
        }

        void drawCursor(juce::Graphics& g, juce::Rectangle<float> r, float corner = 8)
        {
            g.setColour(juce::Colours::white);
            g.drawRoundedRectangle(r.expanded(2.5f), corner + 2, 3.5f);
        }

        const char* const kDrumNames[kDrumRows] { "Kick", "Snare", "Closed hat", "Open hat", "Rim", "Clap", "Low tom", "Mid tom",
                                                  "High tom", "Crash", "Ride", "Tight hat", "Cowbell", "Snare 2", "Kick 2", "Maracas" };

        juce::String displayName(const juce::String& sound)
        {
            return sound.startsWith("Break ") ? "Chopped break" : sound;
        }

        juce::String pitchName(const Couch& couch, int pitch)
        {
            if (couch.isBreak()) return "Slice " + juce::String(1 + pitch - kFirstDrumNote);
            return couch.isDrums() ? juce::String(kDrumNames[(size_t) juce::jlimit(0, kDrumRows - 1, pitch - kFirstDrumNote)])
                                   : juce::MidiMessage::getMidiNoteName(couch.playbackPitch(pitch), true, true, 4);
        }
    }

    CouchView::CouchView()
    {
        appIcon = juce::ImageFileFormat::loadFrom(KushArtwork::Kush_png, KushArtwork::Kush_pngSize)
                      .rescaled(96, 96, juce::Graphics::highResamplingQuality);
        title = std::make_unique<TitleScreen>();
        setOpaque(true);
        setWantsKeyboardFocus(true);
        setSize((int) kWidth, (int) kHeight);
        pads.onButton = [this](Button b, bool down) { routeButton(b, down); };
        pads.onConnection = [this](const juce::StringArray& names) { couch.say(names.isEmpty() ? "Controller disconnected" : names.joinIntoString(", ") + " connected"); };
        couch.onRumble = [this](float strength, int ms) { pads.rumble(strength, ms); };
        midiID = session.getSetting("KushMidi", {});
        couch.selectMidi = [this](int direction) { updateMidi(direction); };
        if (juce::BluetoothMidiDevicePairingDialogue::isAvailable())
            couch.pairMidi = [] { juce::BluetoothMidiDevicePairingDialogue::open(); };
        deviceChanges = juce::MidiDeviceListConnection::make([this] { updateMidi(0); });
        updateMidi(0);
        lastTick = juce::Time::getMillisecondCounterHiRes();
        startTimerHz(60);
    }

    CouchView::~CouchView()
    {
        stopTimer();
        deviceChanges = {};
        keyboard.reset();
        couch.releaseMidi();
    }

    void CouchView::updateMidi(int direction)
    {
        auto devices = juce::MidiInput::getAvailableDevices();
        int index = 0;
        for (int i = 0; i < devices.size(); ++i)
            if (devices[i].identifier == midiID) index = i + 1;
        if (direction != 0)
        {
            const int count = devices.size() + 1;
            index = (index + direction + count) % count;
            midiID = index == 0 ? juce::String() : devices[index - 1].identifier;
            session.setSetting("KushMidi", midiID);
        }
        if (keyboard && index && keyboard->getIdentifier() == midiID) return;
        keyboard.reset();
        {
            const juce::ScopedLock lock(midiLock);
            pendingMidi.clear();
        }
        couch.releaseMidi();
        couch.midiName = midiID.isEmpty() ? "Off" : "Disconnected";
        if (index == 0)
        {
            if (direction && devices.isEmpty()) couch.say("No MIDI inputs found");
            return;
        }
        keyboard = juce::MidiInput::openDevice(midiID, this);
        if (!keyboard) { couch.midiName = "Unavailable"; return; }
        couch.midiName = devices[index - 1].name;
        keyboard->start();
    }

    void CouchView::handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& m)
    {
        if (m.isNoteOnOrOff() || m.isAllNotesOff() || m.isAllSoundOff())
        {
            const juce::ScopedLock lock(midiLock);
            pendingMidi.push_back(m);
        }
    }

    void CouchView::routeButton(Button b, bool down)
    {
        if (title)
        {
            if (down && b == Button::Y && couch.onToggleFullScreen)
                couch.onToggleFullScreen();
            else if (down) title.reset();
            return;
        }
        couch.button(b, down);
    }

    void CouchView::timerCallback()
    {
        const double now = juce::Time::getMillisecondCounterHiRes();
        const double seconds = juce::jlimit(0.0, 0.1, (now - std::exchange(lastTick, now)) / 1000.0);
        auto sticks = pads.getSticks();
        const auto key = [this](int code) { return hasKeyboardFocus(true) && juce::KeyPress::isKeyCurrentlyDown(code) ? 1.0f : 0.0f; };
        sticks.rightY = juce::jlimit(-1.0f, 1.0f, sticks.rightY + key('i') - key('k'));
        sticks.rightX = juce::jlimit(-1.0f, 1.0f, sticks.rightX + key('l') - key('j'));
        pollKeyboard();
        {
            const juce::ScopedLock lock(midiLock);
            incoming.swap(pendingMidi);
        }
        if (title)
        {
            titleTime += seconds;
            incoming.clear();
            repaint();
            return;
        }
        for (const auto& m : incoming)
            if (m.isNoteOnOrOff()) couch.midiNote(m.getNoteNumber(), m.isNoteOn() ? m.getVelocity() : 0);
            else couch.releaseMidi();
        incoming.clear();
        couch.tick(seconds, sticks);

        for (int t = 0; t < kTracks; ++t)
        {
            auto& m = session.mixer(t);
            const float peak = juce::jmax(m.peakL.exchange(0), m.peakR.exchange(0));
            meters[(size_t) t] = juce::jmax(peak, meters[(size_t) t] * (float) std::exp(-seconds * 7.0));
        }
        auto& master = session.getEngine().getMaster();
        masterPeak = juce::jmax(master.peakL.exchange(0), master.peakR.exchange(0), masterPeak * (float) std::exp(-seconds * 6));
        const double step = session.getStep();
        beatGlow = step < 0 ? 0.0f : (float) std::exp(-std::fmod(step, 4.0) * 0.9);
        repaint();
    }

    //==============================================================================
    void CouchView::pollKeyboard()
    {
        static const std::array<std::pair<int, Button>, 19> map {{
            { juce::KeyPress::upKey, Button::Up }, { juce::KeyPress::downKey, Button::Down }, { juce::KeyPress::leftKey, Button::Left }, { juce::KeyPress::rightKey, Button::Right },
            { 'a', Button::A }, { juce::KeyPress::returnKey, Button::A }, { 'b', Button::B }, { 'x', Button::X }, { 'y', Button::Y },
            { 'q', Button::LB }, { 'w', Button::RB }, { '1', Button::LT }, { '2', Button::RT }, { juce::KeyPress::spaceKey, Button::Start },
            { juce::KeyPress::escapeKey, Button::Back }, { juce::KeyPress::tabKey, Button::Back }, { 'u', Button::L3 }, { 'r', Button::R3 }, { 'z', Button::L3 } }};
        std::array<bool, kButtons> now {};
        if (hasKeyboardFocus(true) && !juce::ModifierKeys::currentModifiers.isCommandDown())
            for (auto [code, button] : map)
                now[(size_t) button] |= juce::KeyPress::isKeyCurrentlyDown(code);
        for (int b = 0; b < kButtons; ++b)
            if (now[(size_t) b] != keys[(size_t) b])
            {
                keys[(size_t) b] = now[(size_t) b];
                routeButton((Button) b, now[(size_t) b]);
            }
    }

    bool CouchView::keyPressed(const juce::KeyPress& k)
    {
        if (k.getKeyCode() == juce::KeyPress::F11Key && couch.onToggleFullScreen)
        {
            couch.onToggleFullScreen();
            return true;
        }
        pollKeyboard();
        return !k.getModifiers().isCommandDown();   // ours, so the Mac doesn't beep
    }

    bool CouchView::keyStateChanged(bool) { pollKeyboard(); return false; }
    void CouchView::focusLost(FocusChangeType) { releasePointer(); pollKeyboard(); }

    juce::AffineTransform CouchView::layoutTransform() const
    {
        const float scale = juce::jmin((float) getWidth() / kWidth, (float) getHeight() / kHeight);
        return juce::AffineTransform::scale(scale).translated(((float) getWidth() - kWidth * scale) / 2,
                                                             ((float) getHeight() - kHeight * scale) / 2);
    }

    // Hit regions are registered alongside the controls that draw them. Last drawn wins.
    void CouchView::buttonTarget(Area bounds, Button b)
    {
        targets.push_back({ bounds, [this, b](Point, bool) { hold(b); } });
    }

    void CouchView::hold(Button b)
    {
        if (couch.down[(size_t) b]) return;
        mouseButton = b;
        routeButton(b, true);
    }

    void CouchView::releasePointer()
    {
        drag = {};
        if (const auto held = std::exchange(mouseButton, std::nullopt))
            routeButton(*held, false);
    }

    void CouchView::pointerDown(Point position, bool right)
    {
        releasePointer();
        if (title)
        {
            if (fullScreenButton.contains(position.transformedBy(layoutTransform().inverted())) && couch.onToggleFullScreen)
                couch.onToggleFullScreen();
            else title.reset();
            repaint();
            return;
        }
        const auto point = position.transformedBy(layoutTransform().inverted());
        for (auto it = targets.rbegin(); it != targets.rend(); ++it)
            if (it->bounds.contains(point))
            {
                auto press = it->press;
                press(point, right);
                return;
            }
    }

    void CouchView::mouseDown(const juce::MouseEvent& e)
    {
        grabKeyboardFocus();
        pointerDown(e.position, e.mods.isPopupMenu());
    }

    void CouchView::mouseUp(const juce::MouseEvent&) { releasePointer(); }

    void CouchView::mouseDrag(const juce::MouseEvent& e)
    {
        if (drag) drag(e.position.transformedBy(layoutTransform().inverted()));
    }

    void CouchView::mouseMove(const juce::MouseEvent& e)
    {
        const auto point = e.position.transformedBy(layoutTransform().inverted());
        const bool clickable = title || std::any_of(targets.begin(), targets.end(),
            [point](const Target& target) { return target.bounds.contains(point); });
        setMouseCursor(clickable ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    }

    void CouchView::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
    {
        if (title || mouseButton || drag || std::abs(wheel.deltaY) < .001f) return;
        const int by = wheel.deltaY > 0 ? 1 : -1;
        if (couch.browsing) return couch.move(0, by);
        if (couch.menuOpen)
        {
            const int count = (int) couch.menuItems().size();
            if (count > 0)
            {
                menuFirst = juce::jlimit(0, juce::jmax(0, count - 12), menuFirst - by);
                couch.menuCursor = juce::jlimit(0, count - 1, couch.menuCursor - by);
            }
        }
        else if (couch.page() == Couch::Page::Jam)
            couch.octave = juce::jlimit(-2, 2, couch.octave + by);
        else if (couch.page() == Couch::Page::Sound)
            couch.move(by, 0);
        else couch.move(0, by);
    }

    //==============================================================================
    void CouchView::paint(juce::Graphics& g)
    {
        const auto& palette = palettes[couch.theme()];
        int index = 0;
        for (auto* ink : { &kBack, &kPanel, &kCell, &kText, &kDim, &kLeaf, &kRecord })
            *ink = juce::Colour(palette[index++]);
        g.fillAll(kBack);
        const float scale = juce::jmin((float) getWidth() / kWidth, (float) getHeight() / kHeight);
        targets.clear();
        g.addTransform(layoutTransform());

        if (title)
        {
            const float width = (float) getWidth() / scale, height = (float) getHeight() / scale;
            const auto now = juce::Time::getCurrentTime();
            const double hour = now.getHours() + now.getMinutes() / 60. + now.getSeconds() / 3600.;
            title->paint(g, titleTime, snapshotHour.value_or(hour), { (kWidth - width) / 2, (kHeight - height) / 2, width, height });
            const bool full = juce::Desktop::getInstance().getKioskModeComponent() != nullptr;
            g.setColour(juce::Colour(0xed130625));
            g.fillRoundedRectangle(fullScreenButton, 24);
            g.setColour(juce::Colour(0xffffdf92));
            g.drawRoundedRectangle(fullScreenButton, 24, 2);
            paintButton(g, Button::Y, fullScreenButton.getX() + 12, fullScreenButton.getCentreY());
            text(g, full ? "Exit full screen" : "Full screen", fullScreenButton.withTrimmedLeft(54), 23, juce::Colours::white, juce::Justification::centredLeft, true);
            return;
        }

        g.setGradientFill(juce::ColourGradient(kBack.interpolatedWith(kLeaf, .12f), 0, 0, kBack, 720, 420, true));
        g.fillRect(0.f, 0.f, kWidth, kHeight);
        if (couch.theme() == 4)
        {
            juce::Random stars(432);
            for (int i = 0; i < 320; ++i)
            {
                const float x = stars.nextFloat() * kWidth, y = stars.nextFloat() * kHeight;
                const float radius = .6f + stars.nextFloat() * 1.9f;
                g.setColour((i % 3 == 0 ? kLeaf : kText).withAlpha(.21f + radius * .12f));
                g.fillEllipse(x, y, radius, radius);
            }
        }
        // A transport strip with four groups of four lamps.
        const int lamp = session.isPlaying() ? (int) std::fmod(session.getStep(), 16.) : -1;
        for (int i = 0; i < 16; ++i)
        {
            g.setColour(i == lamp ? kLeaf : i % 4 == 0 ? kDim : kCell);
            g.fillRoundedRectangle(kMargin + (float) i * 74.5f, 88, 70, 4, 2);
        }
        paintHeader(g);
        const Area page { kMargin, 104, kWidth - 2 * kMargin, 530 };
        if (couch.browsing)
        {
            targets.clear();
            paintLibrary(g, page);
            paintFooter(g);
            return;
        }
        switch (couch.page())
        {
            case Couch::Page::Scenes: paintScenes(g, page); break;
            case Couch::Page::Steps:  paintSteps(g, page); break;
            case Couch::Page::Jam:    paintJam(g, page); break;
            case Couch::Page::Sound:  paintSound(g, page); break;
            case Couch::Page::Mix:    paintMix(g, page); break;
        }
        if (couch.isMenuOpen())
        {
            targets.clear();
            paintMenu(g);
        }
        else menuFirst = 0;
        paintFooter(g);

        if (const auto message = couch.message(); message.isNotEmpty())
        {
            const float width = juce::GlyphArrangement::getStringWidth(font(24, true), message) + 56;
            const Area box { (kWidth - width) / 2, 570, width, 52 };
            g.setColour(kLeaf);
            g.fillRoundedRectangle(box, 26);
            text(g, message, box, 24, kBack, juce::Justification::centred, true);
        }
    }

    void CouchView::paintHeader(juce::Graphics& g)
    {
        g.setColour(kLeaf.withAlpha(0.18f + 0.4f * beatGlow));
        g.fillRoundedRectangle(kMargin - 12, 26, 132, 48, 14);
        g.setOpacity(1.0f);
        g.drawImage(appIcon, Area { kMargin - 12, 26, 48, 48 });
        text(g, "KUSH", { kMargin + 40, 26, 78, 48 }, 29, kLeaf, juce::Justification::centredLeft, true);
        text(g, session.getName(), { 178, 24, 210, 28 }, 22, kText, juce::Justification::centredLeft, true);
        const auto& key = session.getGroove().sceneKey(session.getScene());
        text(g, juce::String(juce::roundToInt(session.getBpm())) + " BPM   " + Scales::rootNames[(size_t) key.root] + " " + Scales::all[(size_t) key.scale].name,
             { 178, 50, 210, 24 }, 17, kDim);

        float x = 404;
        x += paintButton(g, Button::LT, x, 50) + 10;
        for (int p = 0; p < Couch::kPages; ++p)
        {
            const bool here = p == (int) couch.page();
            const Area tab { x, 28, 96, 44 };
            targets.push_back({ tab, [this, p](Point, bool) { couch.turnPage(p - (int) couch.page()); } });
            if (here)
            {
                g.setColour(kLeaf);
                g.fillRoundedRectangle(tab, 12);
            }
            text(g, Couch::nameOf((Couch::Page) p), tab, 21, here ? kBack : kDim, juce::Justification::centred, true);
            x += 100;
        }
        paintButton(g, Button::RT, x + 6, 50);

        const Area status { kWidth - kMargin - 190, 20, 190, 32 };
        buttonTarget(status, Button::Start);
        buttonTarget({ 178, 22, 210, 54 }, Button::Back);
        targets.push_back({ status.translated(0, 31), [this](Point, bool)
        {
            hold(Button::Back);
            const auto items = couch.menuItems();
            for (int i = 0; i < (int) items.size(); ++i)
                if (items[(size_t) i].name == "Tuning") couch.menuCursor = i;
        } });
        const int tuning = session.getGroove().concertA;
        text(g, "A4   " + juce::String(tuning) + " Hz", status.translated(0, 25), 18,
             tuning == 440 ? kDim : kLeaf, juce::Justification::centredRight, true);
        const bool recording = couch.isRecording() && couch.page() == Couch::Page::Jam;
        const auto what = session.isSongMode() ? juce::String("Song") : "Scene " + juce::String(session.getScene() + 1);
        const auto state = !session.isPlaying() ? what + " stopped" : recording ? juce::String("Recording") : what;
        text(g, state, status, 22, recording ? kRecord : session.isPlaying() ? kLeaf : kDim, juce::Justification::centredRight, true);
    }

    float CouchView::paintButton(juce::Graphics& g, Button b, float x, float centreY, float size)
    {
        if (b >= Button::Up && b <= Button::Right)
        {
            // A D-pad with the arm lit.
            const Area pad { x, centreY - size / 2, size, size };
            buttonTarget(pad.expanded(3), b);
            const float arm = size / 3;
            g.setColour(kDim.withAlpha(0.6f));
            g.fillRoundedRectangle(pad.withSizeKeepingCentre(size, arm), 3);
            g.fillRoundedRectangle(pad.withSizeKeepingCentre(arm, size), 3);
            g.setColour(kText);
            g.fillRoundedRectangle(b == Button::Up ? pad.withSizeKeepingCentre(arm, size).withHeight(arm) : b == Button::Down ? pad.withSizeKeepingCentre(arm, size).withTop(pad.getBottom() - arm)
                                   : b == Button::Left ? pad.withSizeKeepingCentre(size, arm).withWidth(arm) : pad.withSizeKeepingCentre(size, arm).withLeft(pad.getRight() - arm), 3);
            return size;
        }
        const auto label = pads.label(b);
        const auto colour = b == Button::A ? juce::Colour(0xff6fcf5b) : b == Button::B ? juce::Colour(0xffef5350) : b == Button::X ? juce::Colour(0xff4f9dff)
                            : b == Button::Y ? juce::Colour(0xfff2c14b) : kDim;
        const float width = label.length() == 1 ? size : juce::jmax(size * 1.3f, juce::GlyphArrangement::getStringWidth(font(size * 0.58f, true), label) + 14);
        const Area box { x, centreY - size / 2, width, size };
        buttonTarget(box.expanded(3), b);
        g.setColour(colour);
        g.fillRoundedRectangle(box, label.length() == 1 ? size / 2 : 8);
        text(g, label, box, size * 0.62f, kBack, juce::Justification::centred, true);
        return width;
    }

    void CouchView::paintFooter(juce::Graphics& g)
    {
        const float y = 676;
        float x = kMargin;
        const auto hints = couch.hints();
        for (size_t i = 0; i < hints.size(); ++i)
        {
            x += paintButton(g, hints[i].button, x, y) + 7;
            if (i + 1 < hints.size() && hints[i + 1].text == hints[i].text)
                continue;   // two buttons for one thing: say it once
            const float width = juce::GlyphArrangement::getStringWidth(font(19), hints[i].text) + 6;
            buttonTarget({ x - 6, y - 20, width + 8, 40 }, hints[i].button);
            text(g, hints[i].text, { x, y - 16, width, 32 }, 19, kText);
            x += width + 20;
        }
        float right = kWidth - kMargin;
        for (auto [b, what] : { std::pair { Button::Back, "Menu" }, { Button::Start, session.isPlaying() ? "Stop" : "Play" } })
        {
            const float words = juce::GlyphArrangement::getStringWidth(font(19), what) + 6;
            const float label = juce::jmax(28.0f * 1.3f, juce::GlyphArrangement::getStringWidth(font(28 * 0.58f, true), pads.label(b)) + 14);
            right -= words;
            buttonTarget({ right - 6, y - 20, words + 8, 40 }, b);
            text(g, what, { right, y - 16, words, 32 }, 19, kDim);
            right -= label + 7;
            paintButton(g, b, right, y);
            right -= 18;
        }
        if (couch.page() != Couch::Page::Scenes || couch.isMenuOpen())
            return;

        // What Start plays: one scene, or all of them in order.
        const Area both { right - 142, y - 18, 136, 36 };
        paintButton(g, Button::R3, both.getX() - 44, y);
        g.setColour(kPanel);
        g.fillRoundedRectangle(both, 10);
        for (const bool song : { false, true })
        {
            const auto half = both.withWidth(68).translated(song ? 68.0f : 0.0f, 0);
            const bool chosen = song == session.isSongMode();
            if (chosen)
            {
                g.setColour(kLeaf);
                g.fillRoundedRectangle(half, 10);
            }
            text(g, song ? "Song" : "Scene", half, 19, chosen ? kBack : kDim, juce::Justification::centred, true);
            targets.push_back({ half, [this, song](Point, bool) { couch.playSong(song); } });
        }
    }

    //==============================================================================
    void CouchView::grooveButton(juce::Graphics& g, Area box)
    {
        g.setColour(kLeaf.withAlpha(.17f));
        g.fillRoundedRectangle(box, 10);
        text(g, "Grooves", box, 22, kLeaf, juce::Justification::centred, true);
        targets.push_back({ box, [this](Point, bool) { couch.openGrooves(); } });
    }

    void CouchView::paintLibrary(juce::Graphics& g, Area area)
    {
        const int genre = couch.preset / Library::variations, family = genre / Library::perFamily;
        const int variant = couch.preset % Library::variations;
        const auto& style = Library::style(couch.preset);
        auto list = area.removeFromLeft(368);
        area.removeFromLeft(20);
        g.setColour(kPanel);
        g.fillRoundedRectangle(list, 15);
        g.fillRoundedRectangle(area, 15);
        auto head = list.removeFromTop(75).reduced(13, 0);
        paintButton(g, Button::LB, head.getX(), head.getCentreY());
        paintButton(g, Button::RB, head.getRight() - 39, head.getCentreY());
        text(g, Library::families[family], head.reduced(47, 0), 22, kLeaf, juce::Justification::centred, true);
        for (int i = 0; i < Library::perFamily; ++i)
        {
            const int index = family * Library::perFamily + i;
            const auto& rowStyle = Library::style(index * Library::variations);
            const auto row = list.removeFromTop(50).reduced(10, 2);
            const bool here = index == genre;
            g.setColour(here ? kLeaf : kCell.withAlpha(.45f));
            g.fillRoundedRectangle(row, 8);
            text(g, rowStyle.name, row.reduced(13, 0).withTrimmedRight(53), 21, here ? kBack : kText, juce::Justification::centredLeft, true);
            text(g, juce::String(rowStyle.bpm), row.reduced(13, 0), 18, here ? kBack : kDim, juce::Justification::centredRight);
            targets.push_back({ row, [this, index, variant](Point, bool) { couch.selectGroove(index * Library::variations + variant); } });
        }
        text(g, "Up / Down    /    " + juce::String(Library::size) + " grooves", list, 18, kDim, juce::Justification::centred);

        area = area.reduced(22, 15);
        auto top = area.removeFromTop(36);
        text(g, juce::String(style.name) + "    /    " + juce::String(style.bpm) + (session.getScene() == 0 ? " BPM on apply" : " BPM suggested"), top, 21, kLeaf, juce::Justification::centredLeft, true);
        text(g, "Scene " + juce::String(session.getScene() + 1) + "   /   " + sectionNames[(size_t) couch.candidate.section], top, 20, kDim, juce::Justification::centredRight);
        auto selector = area.removeFromTop(64).reduced(0, 5);
        for (int by : { -1, 1 })
        {
            const auto box = by < 0 ? selector.removeFromLeft(54) : selector.removeFromRight(54);
            g.setColour(kCell);
            g.fillRoundedRectangle(box, 10);
            text(g, by < 0 ? "<" : ">", box, 28, kText, juce::Justification::centred, true);
            buttonTarget(box, by < 0 ? Button::Left : Button::Right);
        }
        text(g, Library::name(couch.preset) + "    " + juce::String(variant + 1) + " / " + juce::String(Library::variations),
             selector, 32, kText, juce::Justification::centred, true);

        const double step = session.getStep();
        area.removeFromTop(8);
        for (int t = 0; t < kTracks; ++t)
        {
            const auto& p = couch.candidate.patterns[(size_t) t];
            auto row = area.removeFromTop(37).reduced(0, 2);
            const bool selected = !couch.onePart || couch.track() == t;
            const auto colour = selected ? colourOf(t) : kDim.withAlpha(.45f);
            text(g, session.mixer(t).name, row.removeFromLeft(85), 19, colour, juce::Justification::centredLeft, true);
            text(g, juce::String(p.steps / 16) + (p.steps == 16 ? " bar" : " bars"), row.removeFromRight(64), 16, colour, juce::Justification::centredRight);
            const float unit = row.getWidth() / 32;
            const int at = step < 0 ? -1 : (int) std::fmod(step, p.steps);
            const int start = at < 0 ? 0 : at / 32 * 32;
            for (int i = 0; i < 32; ++i)
            {
                g.setColour(i + start == at ? kDim : i % 4 ? kBack : kCell);
                g.fillRoundedRectangle(row.getX() + (float) i * unit, row.getY(), unit - 2, row.getHeight(), 3);
            }
            const int shown = juce::jmin(32, p.steps - start);
            for (int off = 0; off < 32; off += shown)
                for (auto& n : p.notes)
                {
                    if (n.step < start || n.step >= start + shown) continue;
                    const float y = (float) ((n.pitch - (t < 2 ? kFirstDrumNote : 0) + 24) % 12);
                    g.setColour(colour.withMultipliedAlpha((float) n.velocity / 127));
                    g.fillRoundedRectangle(row.getX() + (float) (n.step - start + off) * unit,
                                           row.getBottom() - 8 - y * 2, (float) juce::jmin(n.length, start + shown - n.step) * unit - 2, 6, 2);
                }
        }
        text(g, "Left / Right changes the variation. Start listens at your song tempo.", area.removeFromTop(38), 18, kDim, juce::Justification::centred);
        auto scope = area.removeFromLeft(350).reduced(0, 4);
        g.setColour(kCell);
        g.fillRoundedRectangle(scope, 10);
        text(g, couch.onePart ? "Only " + session.mixer(couch.track()).name : juce::String("All eight tracks"), scope, 21, kText, juce::Justification::centred, true);
        buttonTarget(scope, Button::X);
        area = area.withTrimmedLeft(14).reduced(0, 4);
        g.setColour(kLeaf);
        g.fillRoundedRectangle(area, 10);
        text(g, "Apply to scene " + juce::String(session.getScene() + 1), area, 21, kBack, juce::Justification::centred, true);
        buttonTarget(area, Button::A);
    }

    void CouchView::paintScenes(juce::Graphics& g, Area area)
    {
        const auto& groove = session.getGroove();
        grooveButton(g, area.withWidth(149).withHeight(50));
        const float left = 160, headerHeight = 58, gap = 6;
        const float cellW = (area.getWidth() - left) / kScenes, cellH = (area.getHeight() - headerHeight) / kTracks;
        const double step = session.getStep();

        for (int s = 0; s < kScenes; ++s)
        {
            const auto& scene = groove.scenes[(size_t) s];
            const bool current = s == session.getScene(), queued = s == session.getQueuedScene();
            const Area head = Area(area.getX() + left + (float) s * cellW, area.getY(), cellW, headerHeight).reduced(gap / 2);
            targets.push_back({ head, [this, s, head](Point point, bool right)
            {
                couch.header = true;
                couch.sceneColumn = s;
                if (point.y >= head.getCentreY()) return couch.changeSection(right ? -1 : 1);
                hold(right ? Button::X : Button::A);
            } });
            const bool blink = queued && ((int) (juce::Time::getMillisecondCounter() / 160) & 1) != 0;
            g.setColour(current && !blink ? kLeaf : blink ? kLeaf.withAlpha(0.5f) : kPanel);
            g.fillRoundedRectangle(head, 10);
            const auto ink = current || blink ? kBack : scene.isEmpty() ? kDim : kText;
            text(g, sectionNames[(size_t) scene.section], head.withTrimmedTop(25), 18, ink, juce::Justification::centred, true);
            text(g, juce::String(s + 1), head.reduced(12, 0).withHeight(28), 23, ink, juce::Justification::centredLeft, true);
            if (!scene.isEmpty())
                text(g, juce::String::charToString(0x00d7) + juce::String(scene.repeats), head.reduced(12, 0).withHeight(28), 18, ink, juce::Justification::centredRight);
            if (couch.onSceneHeader() && s == couch.sceneCursor())
                drawCursor(g, head, 10);

            for (int t = 0; t < kTracks; ++t)
            {
                const auto& p = scene.patterns[(size_t) t];
                const bool muted = session.mixer(t).mute.load();
                const Area cell = Area(area.getX() + left + (float) s * cellW, area.getY() + headerHeight + (float) t * cellH, cellW, cellH).reduced(gap / 2);
                targets.push_back({ cell, [this, s, t](Point, bool right)
                {
                    couch.changeTrack(t - couch.track());
                    couch.sceneColumn = s;
                    hold(right ? Button::X : Button::A);
                } });
                const auto colour = muted ? kDim : colourOf(t);
                g.setColour(p.notes.empty() ? kPanel : colour.withAlpha(current ? 0.34f : 0.18f));
                g.fillRoundedRectangle(cell, 8);
                if (!p.notes.empty())
                {
                    int low = 127, high = 0;
                    for (auto& n : p.notes)
                    {
                        low = juce::jmin(low, n.pitch);
                        high = juce::jmax(high, n.pitch);
                    }
                    const auto inside = cell.reduced(8, 9);
                    g.setColour(colour);
                    for (auto& n : p.notes)
                    {
                        const float w = inside.getWidth() / (float) p.steps;
                        const float y = high == low ? 0.5f : (float) (high - n.pitch) / (float) (high - low);
                        g.fillRect(inside.getX() + (float) n.step * w, inside.getY() + y * (inside.getHeight() - 4), juce::jmax(2.0f, (float) n.length * w - 1), 4.0f);
                    }
                    if (current && step >= 0 && !session.isSongMode())
                    {
                        g.setColour(kText.withAlpha(0.8f));
                        g.fillRect(inside.getX() + (float) std::fmod(step, (double) p.steps) / (float) p.steps * inside.getWidth(), cell.getY() + 4, 2.0f, cell.getHeight() - 8);
                    }
                }
                if (!couch.onSceneHeader() && t == couch.track() && s == couch.sceneCursor())
                {
                    drawCursor(g, cell);
                    if (const auto done = (float) couch.clearProgress(); done > 0)
                    {
                        g.setColour(kRecord);
                        g.fillRoundedRectangle(cell.withWidth(cell.getWidth() * done), 8);
                    }
                }
            }
        }
        for (int t = 0; t < kTracks; ++t)
        {
            const Area row { area.getX(), area.getY() + headerHeight + (float) t * cellH, left, cellH };
            targets.push_back({ row, [this, t](Point, bool right)
            {
                couch.changeTrack(t - couch.track());
                if (right) hold(Button::X);
            } });
            const bool muted = session.mixer(t).mute.load();
            g.setColour(muted ? kCell : colourOf(t));
            g.fillRoundedRectangle(row.withWidth(8).reduced(0, 5), 4);
            text(g, session.mixer(t).name, row.withTrimmedLeft(20).withTrimmedBottom(cellH * 0.36f), 23, muted ? kDim : kText, juce::Justification::centredLeft, true);
            text(g, muted ? juce::String("Muted") : displayName(groove.tracks[(size_t) t].sound), row.withTrimmedLeft(20).withTrimmedTop(cellH * 0.54f).withTrimmedRight(8), 15, kDim);
        }
    }

    void CouchView::paintSteps(juce::Graphics& g, Area area)
    {
        const auto& groove = session.getGroove();
        const auto& p = groove.scenes[(size_t) session.getScene()].patterns[(size_t) couch.track()];
        const auto colour = colourOf(couch.track());
        const int page = couch.cursorStep() / kStepsPerBar, pages = p.steps / kStepsPerBar;

        auto top = area.removeFromTop(44);
        paintButton(g, Button::LB, top.getX(), top.getCentreY());
        text(g, session.mixer(couch.track()).name, top.withTrimmedLeft(50).withWidth(130), 28, colour, juce::Justification::centredLeft, true);
        paintButton(g, Button::RB, top.getX() + 180, top.getCentreY());
        text(g, displayName(groove.tracks[(size_t) couch.track()].sound), top.withTrimmedLeft(236).withWidth(222), 20, kDim);
        grooveButton(g, top.withTrimmedLeft(475).withWidth(138).reduced(0, 3));
        if (!couch.isDrums())
        {
            const auto oct = top.withTrimmedLeft(625).withWidth(146).reduced(0, 3);
            g.setColour(kPanel);
            g.fillRoundedRectangle(oct, 9);
            text(g, "<  Oct " + couch.partOctaveLabel() + "  >", oct, 19, kLeaf, juce::Justification::centred, true);
            targets.push_back({ oct, [this, oct](Point pt, bool right)
            {
                couch.transposePart(right || pt.x < oct.getCentreX() ? -1 : 1);
            } });
        }
        const auto nav = [&](float x, const juce::String& name, bool length)
        {
            const auto box = top.withTrimmedLeft(x).withWidth(198).reduced(0, 3);
            g.setColour(kPanel);
            g.fillRoundedRectangle(box, 9);
            text(g, "<", box.withWidth(40), 23, kLeaf, juce::Justification::centred, true);
            text(g, ">", box.withLeft(box.getRight() - 40), 23, kLeaf, juce::Justification::centred, true);
            text(g, name, box.reduced(42, 0), 19, kText, juce::Justification::centred, true);
            targets.push_back({ box, [this, length, box, pages, page](Point pt, bool right)
            {
                const int by = right || pt.x < box.getCentreX() ? -1 : 1;
                if (length) couch.resizePattern(by);
                else couch.step = (page + pages + by) % pages * kStepsPerBar;
            } });
        };
        nav(783, "Length  " + juce::String(pages) + (pages == 1 ? " bar" : " bars"), true);
        nav(991, "Bar   " + juce::String(page + 1) + " / " + juce::String(pages), false);

        // The rows round the cursor: every pad of a kit, or the notes of the key.
        constexpr int rows = 12;
        std::array<int, rows> pitches {};
        if (couch.isDrums())
        {
            const int lowest = juce::jlimit(0, kDrumRows - rows, couch.cursorPitch() - kFirstDrumNote - rows + 2);
            for (int r = 0; r < rows; ++r)
                pitches[(size_t) r] = kFirstDrumNote + lowest + rows - 1 - r;
        }
        else
        {
            // Pages of notes rather than a moving middle, so the grid stays put as you move about.
            std::vector<int> scale;
            for (int n = 0; n < 128; ++n)
                if (groove.sceneKey(session.getScene()).contains(n) || n == couch.cursorPitch())
                    scale.push_back(n);
            const int index = (int) (std::find(scale.begin(), scale.end(), couch.cursorPitch()) - scale.begin());
            const int first = juce::jlimit(0, (int) scale.size() - rows, (index + 2) / 7 * 7 - 4);
            for (int r = 0; r < rows; ++r)
                pitches[(size_t) r] = scale[(size_t) (first + rows - 1 - r)];
        }

        const float left = 124, cellW = (area.getWidth() - left) / kStepsPerBar, cellH = (area.getHeight() - 8) / rows;
        const double step = session.getStep();
        const int playingStep = step < 0 ? -1 : (int) std::fmod(step, p.steps);
        const auto cellAt = [&](int s, int r, int length = 1)
        {
            return Area(area.getX() + left + (float) (s - page * kStepsPerBar) * cellW, area.getY() + 8 + (float) r * cellH, cellW * (float) length, cellH).reduced(2.5f, 2);
        };
        for (int r = 0; r < rows; ++r)
        {
            const int pitch = pitches[(size_t) r];
            const bool here = pitch == couch.cursorPitch();
            const auto row = area.withTrimmedTop(8 + (float) r * cellH).withHeight(cellH);
            targets.push_back({ row, [this, pitch, row, cellW, left, page](Point point, bool right)
            {
                const auto grid = row.withTrimmedLeft(left);
                if (couch.isDrums()) couch.drumRow = pitch - kFirstDrumNote;
                else couch.pitches[(size_t) couch.track()] = pitch;
                if (point.x < grid.getX()) return couch.preview(pitch, kNormal);
                const auto column = [grid, cellW, page](float x)
                {
                    return page * kStepsPerBar + juce::jlimit(0, kStepsPerBar - 1, (int) ((x - grid.getX()) / cellW));
                };
                couch.step = column(point.x);
                if (right) return hold(Button::X);
                hold(Button::A);
                drag = [this, column, previous = couch.step](Point pos) mutable
                {
                    if (!couch.stroke) return;
                    const int next = column(pos.x);
                    if (next == previous) return;
                    if (couch.isDrums())
                    {
                        const int direction = next > previous ? 1 : -1;
                        while (previous != next)
                        {
                            couch.moveInSteps(direction, 0);
                            previous += direction;
                        }
                    }
                    else
                    {
                        couch.moveInSteps(next - previous, 0);
                        previous = next;
                    }
                };
            } });
            text(g, pitchName(couch, pitch), { area.getX(), area.getY() + 8 + (float) r * cellH, left - 14, cellH }, 19,
                 here ? kText : !couch.isDrums() && groove.sceneKey(session.getScene()).isRoot(pitch) ? colour : kDim, juce::Justification::centredRight, here);
            for (int s = page * kStepsPerBar; s < (page + 1) * kStepsPerBar; ++s)
            {
                g.setColour(s == playingStep ? kText.withAlpha(0.3f) : s % 4 == 0 ? kCell.brighter(0.12f) : kPanel);
                g.fillRoundedRectangle(cellAt(s, r), 6);
            }
            for (auto& n : p.notes)
            {
                const int from = juce::jmax(n.step, page * kStepsPerBar), to = juce::jmin(n.step + n.length, (page + 1) * kStepsPerBar);
                if (n.pitch != pitch || from >= to)
                    continue;
                const bool sounding = playingStep >= n.step && playingStep < n.step + n.length;
                g.setColour(sounding ? colour.brighter(0.7f) : colour.withMultipliedAlpha(n.velocity > 110 ? 1.0f : n.velocity > 70 ? 0.72f : 0.4f));
                g.fillRoundedRectangle(cellAt(from, r, to - from), 6);
            }
            if (here)
            {
                const auto* n = p.covering(couch.cursorStep(), pitch);
                const int from = n != nullptr ? juce::jmax(n->step, page * kStepsPerBar) : couch.cursorStep();
                const int length = n != nullptr ? juce::jmin(n->step + n->length, (page + 1) * kStepsPerBar) - from : 1;
                drawCursor(g, cellAt(from, r, length), 6);
            }
        }
        if (const auto done = (float) couch.clearProgress(); done > 0.25f)
        {
            g.setColour(kRecord);
            g.fillRoundedRectangle(area.getX() + left, area.getY() - 2, (area.getWidth() - left) * done, 6, 3);
        }
    }

    void CouchView::paintJam(juce::Graphics& g, Area area)
    {
        const auto colour = colourOf(couch.track());
        auto top = area.removeFromTop(60);
        paintButton(g, Button::LB, top.getX(), top.getCentreY());
        text(g, session.mixer(couch.track()).name, top.withTrimmedLeft(50).withWidth(130), 28, colour, juce::Justification::centredLeft, true);
        paintButton(g, Button::RB, top.getX() + 180, top.getCentreY());
        text(g, displayName(session.getGroove().tracks[(size_t) couch.track()].sound), top.withTrimmedLeft(236).withWidth(330), 20, kDim);
        text(g, couch.isRecording() ? "Recording into scene " + juce::String(session.getScene() + 1) : juce::String("Left stick: ") + (couch.isDrums() ? "more pads" : "octave"),
             top, 20, couch.isRecording() ? kRecord : kDim, juce::Justification::centredRight, couch.isRecording());

        // Laid out as they are on the controller: a diamond for each thumb.
        const float size = 128, reach = 132;
        const juce::Point<float> middles[2] { { area.getX() + 290, area.getCentreY() }, { area.getRight() - 290, area.getCentreY() } };
        const juce::Point<float> offsets[8] { { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 0 } };
        for (int i = 0; i < 8; ++i)
        {
            const auto centre = middles[i / 4] + offsets[i] * reach;
            const auto pad = Area(size, size).withCentre(centre);
            buttonTarget(pad, Couch::kJamButtons[(size_t) i]);
            const bool down = couch.isJamPadDown(i) || couch.midiDown(couch.jamPitch(i));
            g.setColour(down ? colour.brighter(0.4f) : colour.withAlpha(0.22f));
            g.fillRoundedRectangle(pad, 30);
            g.setColour(colour);
            g.drawRoundedRectangle(pad, 30, 3);
            text(g, pitchName(couch, couch.jamPitch(i)), pad.reduced(8).withTrimmedBottom(34), 24, down ? kBack : kText, juce::Justification::centred, true);
            const auto b = Couch::kJamButtons[(size_t) i];
            const float w = i < 4 ? 28.0f : pads.label(b).length() == 1 ? 28.0f : 60.0f;
            paintButton(g, b, centre.x - w / 2, centre.y + 34);
        }
        const double step = session.getStep();
        for (int beat = 0; beat < 4; ++beat)
        {
            g.setColour(step >= 0 && (int) std::fmod(step, 16.0) / 4 == beat ? kLeaf : kCell);
            g.fillEllipse(Area(26, 26).withCentre({ area.getCentreX() - 60 + (float) beat * 40, area.getCentreY() }));
        }
    }

    void CouchView::paintSound(juce::Graphics& g, Area area)
    {
        const auto colour = colourOf(couch.track());
        const auto macros = session.getMacros(couch.track(), couch.isDrums() ? couch.cursorPitch() - kFirstDrumNote : 0);
        const auto& name = session.getGroove().tracks[(size_t) couch.track()].sound;
        const auto* sound = findSound(name);

        auto top = area.removeFromTop(104).reduced(0, 6);
        g.setColour(kPanel);
        g.fillRoundedRectangle(top, 16);
        paintButton(g, Button::LB, top.getX() + 18, top.getCentreY());
        text(g, session.mixer(couch.track()).name, top.withTrimmedLeft(66).withWidth(110), 28, colour, juce::Justification::centredLeft, true);
        paintButton(g, Button::RB, top.getX() + 184, top.getCentreY());
        text(g, displayName(name), top.withTrimmedLeft(260).withTrimmedBottom(30).withWidth(515), 36, kText, juce::Justification::centredLeft, true);
        targets.push_back({ top.withTrimmedLeft(240), [this](Point, bool right)
        {
            couch.macroRow = 0;
            hold(right ? Button::Left : Button::Right);
        } });
        if (couch.isDrums())
            targets.push_back({ top.withTrimmedLeft(260).withTrimmedTop(54).withWidth(525), [this](Point, bool right)
            {
                couch.drumRow = (couch.drumRow + (right ? -1 : 1) + kDrumRows) % kDrumRows;
                hold(Button::A);
            } });
        const auto bank = sound != nullptr ? sound->category : juce::String();
        text(g, bank + (couch.isDrums() ? "    /    " + pitchName(couch, couch.cursorPitch()) + "    A + Up/Down: pad" : juce::String()),
             top.withTrimmedLeft(260).withTrimmedTop(54).withWidth(525), 19, kDim);

        const auto& pattern = session.getGroove().scenes[(size_t) session.getScene()].patterns[(size_t) couch.track()];
        const int play = session.isPlaying() ? (int) std::fmod(session.getStep(), pattern.steps) : -1;
        const int first = (play < 0 ? couch.cursorStep() % pattern.steps : play) / 16 * 16;
        const auto display = top.withLeft(top.getRight() - 380).reduced(14, 10);
        g.setColour(kBack);
        g.fillRoundedRectangle(display, 9);
        for (int i = 0; i < 16; ++i)
        {
            const int at = first + i;
            const float x = display.getX() + 10 + (float) i * 21;
            g.setColour(kCell);
            g.fillRoundedRectangle(x, display.getY() + 8, 16, 44, 4);
            for (auto& note : pattern.notes)
            {
                if (at < note.step || at >= note.step + note.length) continue;
                if (couch.isDrums() && note.pitch != couch.cursorPitch()) continue;
                const float height = couch.isDrums() ? (float) note.velocity * .33f : 7.f;
                const float offset = couch.isDrums() ? 0.f : (float) (note.pitch % 24) * 1.5f;
                g.setColour(play == at ? kText : colour);
                g.fillRoundedRectangle(x, display.getY() + 52 - height - offset, 16, height, 3);
            }
            g.setColour(play == at ? kLeaf : i % 4 == 0 ? kDim : kCell);
            g.fillRoundedRectangle(x, display.getY() + 58, 16, 6, 3);
        }
        if (couch.soundRow() == 0)
            drawCursor(g, top, 16);

        // Two columns, reading down.
        area.removeFromTop(12);
        const int rows = juce::jmax(6, ((int) macros.size() + 1) / 2);
        const float rowH = area.getHeight() / (float) rows, colW = area.getWidth() / 2;
        for (int i = 0; i < (int) macros.size(); ++i)
        {
            const auto& m = macros[(size_t) i];
            const Area row = Area(area.getX() + (float) (i / rows) * colW, area.getY() + (float) (i % rows) * rowH, colW, rowH).reduced(5, 5);
            const bool here = couch.soundRow() == i + 1;
            g.setColour(kPanel);
            g.fillRoundedRectangle(row, 12);
            text(g, m.name, row.withTrimmedLeft(18).withWidth(130), 22, here ? kText : kDim, juce::Justification::centredLeft, true);
            const auto bar = row.withTrimmedLeft(156).withTrimmedRight(116).withSizeKeepingCentre(row.getWidth() - 272, 16);
            targets.push_back({ row, [this, bar, i](Point point, bool right)
            {
                couch.macroRow = i + 1;
                if (right) return hold(Button::B);
                if (point.x < bar.getX() || point.x > bar.getRight()) return;
                drag = [this, bar, i, track = couch.track()](Point pos)
                {
                    if (couch.page() != Couch::Page::Sound || couch.isMenuOpen() || track != couch.track()) return;
                    const auto controls = session.getMacros(track, couch.drumRow);
                    if (i < (int) controls.size())
                        controls[(size_t) i].set(juce::jlimit(0.f, 1.f, (pos.x - bar.getX()) / bar.getWidth()));
                };
                drag(point);
            } });
            const float amount = juce::jlimit(0.f, 1.f, m.get());
            for (int led = 0; led < 28; ++led)
            {
                const float width = bar.getWidth() / 28;
                const float position = (float) led / 28;
                g.setColour(position < amount ? colour.interpolatedWith(kLeaf, position) : kCell);
                g.fillRoundedRectangle(bar.getX() + width * (float) led, bar.getY(), width - 2, 16, 2);
            }
            text(g, m.text(), row.withTrimmedRight(16).withLeft(row.getRight() - 106), 19, here ? kText : kDim, juce::Justification::centredRight);
            if (here)
                drawCursor(g, row, 12);
        }
    }

    void CouchView::paintMix(juce::Graphics& g, Area area)
    {
        const bool huge = session.hugeEnabled();
        auto panel = area.removeFromBottom(80).reduced(6, 6);
        buttonTarget(panel, Button::B);
        g.setColour(huge ? kLeaf.withAlpha(.22f + .1f * beatGlow) : kPanel);
        g.fillRoundedRectangle(panel, 14);
        paintButton(g, Button::B, panel.getX() + 20, panel.getCentreY(), 34);
        text(g, huge ? "HUGE   ON" : "HUGE   OFF", panel.withTrimmedLeft(72).withWidth(174), 29,
             huge ? kLeaf : kText, juce::Justification::centredLeft, true);
        text(g, huge ? "Bass, sparkle and volume balanced" : "Boost and balance the whole mix",
             panel.withTrimmedLeft(252).withWidth(360), 20, kText);
        for (int i = 0; i < 40; ++i)
        {
            const float db = (float) i - 40;
            g.setColour(juce::Decibels::gainToDecibels(masterPeak) > db ? (i > 35 ? kText : kLeaf) : kCell);
            g.fillRoundedRectangle(panel.getRight() - 538 + (float) i * 13, panel.getCentreY() - 13, 10, 26, 3);
        }
        const float w = area.getWidth() / kTracks;
        for (int t = 0; t < kTracks; ++t)
        {
            auto& m = session.mixer(t);
            const Area strip = Area(area.getX() + (float) t * w, area.getY(), w, area.getHeight()).reduced(6, 4);
            const bool muted = m.mute.load(), solo = m.solo.load();
            const auto colour = muted ? kDim : colourOf(t);
            g.setColour(kPanel);
            g.fillRoundedRectangle(strip, 14);
            text(g, m.name, strip.withHeight(48), 24, colour, juce::Justification::centred, true);

            const auto lane = strip.withTrimmedTop(58).withTrimmedBottom(120).withSizeKeepingCentre(46, strip.getHeight() - 178);
            g.setColour(kCell);
            g.fillRoundedRectangle(lane, 10);
            targets.push_back({ strip, [this, t, lane, strip](Point point, bool right)
            {
                couch.changeTrack(t - couch.track());
                if (right) return hold(Button::Y);
                if (point.y < lane.getY() || point.y > strip.getBottom() - 50)
                    return hold(Button::X);
                if (point.y > strip.getBottom() - 78)
                    drag = [this, t, strip](Point pos) { session.setPan(t, (pos.x - strip.getCentreX()) * 2 / strip.getWidth()); };
                else if (lane.expanded(14, 8).contains(point))
                    drag = [this, t, lane](Point pos)
                    {
                        session.setVolume(t, pos.y >= lane.getBottom() ? -60.f : 6.f - 54.f * (pos.y - lane.getY()) / lane.getHeight());
                    };
                if (drag) drag(point);
            } });
            const auto heightOf = [&](float db) { return lane.getHeight() * juce::jlimit(0.0f, 1.0f, (db + 48.0f) / 54.0f); };
            const float level = heightOf(m.volumeDb.load());
            g.setColour(colour.withAlpha(0.4f));
            g.fillRoundedRectangle(lane.withTop(lane.getBottom() - level), 10);
            g.setColour(colour.brighter(0.3f));
            g.fillRoundedRectangle(lane.withTop(lane.getBottom() - heightOf(juce::Decibels::gainToDecibels(meters[(size_t) t], -60.0f))).reduced(14, 0), 5);
            g.setColour(kText);
            g.fillRoundedRectangle(lane.getX() - 8, lane.getBottom() - level - 4, lane.getWidth() + 16, 8, 4);

            auto bottom = strip.withTop(strip.getBottom() - 112);
            const float db = m.volumeDb.load(), pan = m.pan.load();
            text(g, db <= -60 ? juce::String("Off") : juce::String(db, 0) + " dB", bottom.removeFromTop(34), 21, kText, juce::Justification::centred);
            text(g, std::abs(pan) < 0.05f ? juce::String("Centre") : (pan < 0 ? "Left " : "Right ") + juce::String(juce::roundToInt(std::abs(pan) * 100)),
                 bottom.removeFromTop(28), 17, kDim, juce::Justification::centred);
            if (muted || solo)
            {
                const auto tag = bottom.reduced(16, 6);
                g.setColour(muted ? kRecord : kLeaf);
                g.fillRoundedRectangle(tag, 10);
                text(g, muted ? "Muted" : "Solo", tag, 19, kBack, juce::Justification::centred, true);
            }
            if (t == couch.track())
                drawCursor(g, strip, 14);
        }
    }

    void CouchView::paintMenu(juce::Graphics& g)
    {
        g.setColour(kBack.withAlpha(0.8f));
        g.fillRect(0.0f, 92.0f, kWidth, 560.0f);
        const Area box { kWidth / 2 - 330, couch.sceneMenu ? 230.f : 98.f, 660, couch.sceneMenu ? 272.f : 546.f };
        g.setColour(kPanel);
        g.fillRoundedRectangle(box, 22);
        targets.push_back({ { 0, 0, kWidth, 650 }, [this, box](Point point, bool)
        {
            if (!box.contains(point)) hold(Button::B);
        } });
        text(g, couch.menuTitle(), box.withHeight(56).reduced(30, 0), 27, kLeaf, juce::Justification::centredLeft, true);
        if (const auto* video = couch.videoEntry())
        {
            text(g, "Use audio you own or have permission to sample", box.reduced(30, 0).withTrimmedTop(48).withHeight(26), 18, kDim);
            text(g, video->id.paddedRight('_', 11), box.withTrimmedTop(74).withHeight(48), 32, kLeaf, juce::Justification::centred, true);
            for (int i = 0; i < 64; ++i)
            {
                const Area tile(box.getX() + 30 + (float) (i % 8) * 75, box.getY() + 130 + (float) (i / 8) * 46, 69, 40);
                targets.push_back({ tile, [this, i](Point, bool) { couch.video.cursor = i; hold(Button::A); } });
                const bool here = i == video->cursor;
                g.setColour(here ? kLeaf : kCell);
                g.fillRoundedRectangle(tile, 8);
                text(g, juce::String::charToString(VideoImport::alphabet[i]), tile, 24, here ? kBack : kText, juce::Justification::centred, true);
            }
            text(g, "Copy a link before opening, or type the 11 characters after v=", box.withTrimmedTop(500), 18, kDim, juce::Justification::centred);
            return;
        }
        if (const auto* cuts = couch.slicer())
        {
            const Area scope = box.reduced(26, 0).withTrimmedTop(cuts->selected ? 248.f : 174.f).withHeight(cuts->selected ? 160.f : 234.f);
            g.setColour(kBack);
            buttonTarget(scope, Button::X);
            g.fillRoundedRectangle(scope, 12);
            for (int i = 0; i < 320; ++i)
            {
                const float x = scope.getX() + (float) i * scope.getWidth() / 320;
                const float h = juce::jlimit(1.f, scope.getHeight() * .45f, scope.getHeight() * .61f * cuts->peaks[(size_t) i]);
                g.setColour(i / 20 % 2 ? kLeaf : colourOf(couch.track()));
                g.drawVerticalLine(juce::roundToInt(x), scope.getCentreY() - h, scope.getCentreY() + h);
                if (i % 20 == 0)
                {
                    g.setColour(kText.withAlpha(.45f));
                    g.drawVerticalLine(juce::roundToInt(x), scope.getY(), scope.getBottom());
                }
            }
            const auto description = cuts->audio.getNumSamples() == 0 ? "Cannot read audio" : "16 slices   /   " + juce::String(cuts->length, 2) + " seconds";
            text(g, description, box.withTrimmedTop(414).withHeight(36), 21, kLeaf, juce::Justification::centred, true);
            text(g, "Sources from Music, Music/Kush and Downloads", box.withTrimmedTop(454).withHeight(30), 18, kDim, juce::Justification::centred);
            text(g, "Replaces this track's kit and current pattern. L3 undoes.", box.withTrimmedTop(490).withHeight(32), 19, kText, juce::Justification::centred);
        }
        const auto items = couch.menuItems();
        constexpr int visible = 12;
        const int last = juce::jmax(0, (int) items.size() - visible);
        menuFirst = juce::jlimit(0, last, juce::jlimit(couch.menuRow() - visible + 1, couch.menuRow(), menuFirst));
        const int first = menuFirst;
        if (last > 0)
        {
            for (int by : { -1, 1 })
            {
                const Area arrow(box.getRight() - (by < 0 ? 116.f : 64.f), box.getY() + 9, 44, 38);
                g.setColour(kCell);
                g.fillRoundedRectangle(arrow, 9);
                text(g, juce::String::charToString(by < 0 ? 0x25b2 : 0x25bc), arrow, 18, kText, juce::Justification::centred);
                targets.push_back({ arrow, [this, by, last](Point, bool)
                {
                    menuFirst = juce::jlimit(0, last, menuFirst + by);
                    couch.menuCursor = juce::jlimit(menuFirst, menuFirst + 11, couch.menuCursor);
                } });
            }
        }
        for (int i = first; i < juce::jmin(first + visible, (int) items.size()); ++i)
        {
            const Area row = Area(box.getX() + 16, box.getY() + 56 + (float) (i - first) * 40, box.getWidth() - 32, 40).reduced(2);
            const bool adjustable = (bool) items[(size_t) i].change;
            targets.push_back({ row, [this, i, adjustable, row](Point point, bool right)
            {
                couch.menuCursor = i;
                if (!adjustable) return hold(Button::A);
                hold(right || point.x < row.getX() + 44 ? Button::Left : Button::Right);
            } });
            const bool here = i == couch.menuRow();
            if (here)
            {
                g.setColour(kText);
                g.fillRoundedRectangle(row, 10);
            }
            const auto ink = here ? kBack : kText;
            if (adjustable)
            {
                text(g, "<", row.withWidth(44), 24, ink, juce::Justification::centred, true);
                text(g, ">", row.withLeft(row.getRight() - 44), 24, ink, juce::Justification::centred, true);
            }
            const auto content = row.reduced(44, 0);
            text(g, items[(size_t) i].name, content.withWidth(230), 22, ink, juce::Justification::centredLeft, here);
            text(g, items[(size_t) i].value, content.withTrimmedLeft(230), 22, here ? kBack : kDim, juce::Justification::centredRight, here);
        }
    }

    /** Dev aid: --snapshots <folder> draws each page to a PNG, using none of your songs or settings. */
    void writeSnapshots(const juce::File& folder)
    {
        AppIdentity::testRoot() = juce::File::createTempFile("kush-snapshots");
        folder.createDirectory();
        {
            CouchView view;
            auto& couch = view.getCouch();
            const auto tap = [&](Button b) { couch.button(b, true); couch.button(b, false); };
            const auto write = [&](const juce::String& name)
            {
                couch.tick(5.0, {});   // lets messages fade
                const auto file = folder.getChildFile(name + ".png");
                file.deleteFile();
                juce::FileOutputStream stream(file);
                juce::PNGImageFormat().writeImageToStream(view.createComponentSnapshot(view.getLocalBounds()), stream);
            };
            view.snapshotHour = 12;
            write("0-title");
            view.snapshotHour = 22;
            write("0-night");
            view.routeButton(Button::Start, true);
            view.routeButton(Button::Start, false);
            juce::Random random(7);
            view.getSession().edit([&](Groove& g)
            {
                for (const int s : { 0, 1, 2, 3, 4 })
                    for (int t = 0; t < kTracks; ++t)
                        if ((s != 0 || t > 2) && random.nextInt(5) < 1 + s)
                            g.scenes[(size_t) s].patterns[(size_t) t] = rollOne(roleOf(t), g.key, s == 3 ? 32 : 16, random);
                g.scenes[1].repeats = 4;
                g.scenes[3].repeats = 2;
            });
            tap(Button::Right);
            write("1-scenes");
            tap(Button::Back); tap(Button::Down); tap(Button::A);
            for (int i = 0; i < 4; ++i) { tap(Button::RB); tap(Button::Down); }
            tap(Button::RT); tap(Button::Right); tap(Button::Right);
            write("1-grooves");
            tap(Button::B);
            tap(Button::RT);
            write("2-steps-drums");
            tap(Button::RB); tap(Button::RB);
            write("2-steps-notes");
            tap(Button::RT);
            write("3-jam");
            tap(Button::RT);
            for (int i = 0; i < 2; ++i) tap(Button::Down);
            write("4-sound");
            tap(Button::RT);
            write("5-mix");
            tap(Button::Back);
            write("6-menu");
            tap(Button::Back);
            const auto theme = [&]
            {
                for (auto& item : couch.menuItems())
                    if (item.name == "Theme") item.change(1);
            };
            theme();
            tap(Button::B);
            write("7-huge");
            theme();
            tap(Button::LT);
            tap(Button::LB); tap(Button::LB);
            tap(Button::Y);
            write("8-pulse");
            theme();
            tap(Button::RB); tap(Button::RB);
            view.getSession().setSound(2, *findSound("Velvet Snap Wub"));
            write("9-wub");
            tap(Button::LB); tap(Button::LB);
            tap(Button::Back);
            for (int i = 0; i < (int) couch.menuItems().size() && couch.menuItems()[(size_t) couch.menuRow()].name != "Break slicer"; ++i)
                tap(Button::Down);
            tap(Button::A);
            write("10-slicer");
            tap(Button::Back);
            theme();
            view.getSession().edit([](Groove& g) { g.concertA = 432; });
            tap(Button::RT); tap(Button::RT);
            write("11-astral");
        }
        AppIdentity::testRoot().deleteRecursively();
    }

}
