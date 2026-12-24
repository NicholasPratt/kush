#include <KushArtwork.h>
#include "TitleScreen.h"
#include "../Model/AppIdentity.h"
#include "CouchView.h"
#include "ModeGraphics.h"
#include "SynthVisuals.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include "GrooveLibrary.h"

namespace Kush
{
    namespace
    {
        const juce::Rectangle<float> fullScreenButton { 1006, 24, 244, 50 };
        constexpr float kWidth = 1280, kHeight = 720, kMargin = 44;
        static_assert(kThemeSpecs.size() == std::size(Couch::themes));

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

        void paintLogoScope(juce::Graphics& g, juce::Rectangle<float> box, const AudioReactor& audio,
                            float intensity)
        {
            const float mix = intensity > 0 ? audio.scopeMix * audio.scopeMix * (3.f - 2.f * audio.scopeMix) : 0.f;
            juce::Graphics::ScopedSaveState save(g);
            g.setOrigin(box.getPosition().roundToInt());
            const float w = box.getWidth(), h = box.getHeight();
            juce::Path screen;
            screen.addRoundedRectangle(0, 0, w, h, 8.f);
            g.reduceClipRegion(screen);
            g.fillAll(juce::Colours::black);
            if (mix > .001f)
            {
                const float horizon = h * .39f;
                const float travel = (float) std::fmod(audio.clock * 1.6, 1.);
                juce::ColourGradient rainbow(juce::Colours::red, 0, 0, juce::Colours::magenta, w, 0, false);
                for (int i = 0; i <= 6; ++i)
                    rainbow.addColour(i / 6., juce::Colour::fromHSV((float) i * .14f, .87f, 1.f, .74f * mix));
                g.setGradientFill(rainbow);
                for (int i = -8; i <= 8; ++i)
                    g.drawLine(w / 2 + (float) i * 3, horizon, w / 2 + (float) i * 17, h, .85f);
                g.drawLine(0, horizon, w, horizon, 1.f);
                for (int i = 0; i < 6; ++i)
                {
                    const float depth = ((float) i + travel) / 6.f;
                    const float y = horizon + depth * depth * (h - horizon);
                    g.drawLine(0, y, w, y, .4f + depth);
                }
            }

            // Four 14-unit block outlines, with the beam blanked under each stem.
            // Half-pixel alignment keeps the fine white strokes crisp at native size.
            struct Vertex { float x, y; bool lift = false; };
            static constexpr Vertex logo[] {
                { -1, 34 }, { 6, 34 }, { 6, 9 }, { 10, 9 }, { 10, 19 },
                { 16, 9 }, { 20, 9 }, { 13, 22 }, { 20, 34 },
                { 15, 34, true }, { 10, 25 }, { 10, 34 }, { 20, 34, true },

                { 27, 34 }, { 23, 30 }, { 23, 9 }, { 27, 9 }, { 27, 28 },
                { 29, 30 }, { 31, 30 }, { 33, 28 }, { 33, 9 }, { 37, 9 },
                { 37, 30 }, { 33, 34 }, { 41, 34 },

                { 40, 33 }, { 40, 30 }, { 49, 30 }, { 50, 29 }, { 50, 25 },
                { 49, 24 }, { 44, 24 }, { 40, 20 }, { 40, 13 }, { 44, 9 },
                { 54, 9 }, { 54, 13 }, { 45, 13 }, { 44, 14 }, { 44, 19 },
                { 45, 20 }, { 50, 20 }, { 54, 24 }, { 54, 30 }, { 50, 34 },

                { 57, 34 }, { 57, 9 }, { 61, 9 }, { 61, 20 }, { 67, 20 },
                { 67, 9 }, { 71, 9 }, { 71, 34 }, { 67, 34, true }, { 67, 24 },
                { 61, 24 }, { 61, 34 }, { 71, 34, true }, { 79, 34 }
            };
            juce::Path trace;
            float peak = .25f;
            for (auto sample : audio.wave) peak = std::max(peak, std::abs(sample));
            constexpr int subdivisions = 3;
            constexpr int total = ((int) std::size(logo) - 1) * subdivisions;
            for (int i = 0; i <= total; ++i)
            {
                const int segment = std::max(0, (i - 1) / subdivisions);
                const auto a = logo[segment], b = logo[segment + 1];
                const float t = (float) (i - segment * subdivisions) / subdivisions;
                const float u = (float) i / total;
                const float wave = audio.wave[(size_t) juce::roundToInt(u * (float) (audio.wave.size() - 1))];
                const float x = std::lerp(std::lerp(a.x, b.x, t) + .5f, 2 + (w - 4) * u, mix);
                const float y = std::lerp(std::lerp(a.y, b.y, t) + .5f, h / 2 - wave * 17 / peak, mix);
                if (i == 0 || (b.lift && mix < .98f && t > 0)) trace.startNewSubPath(x, y);
                else trace.lineTo(x, y);
            }
            g.setColour(juce::Colours::white.withAlpha(.06f + .11f * mix));
            g.strokePath(trace, juce::PathStrokeType(3.f + 2.f * mix));
            g.setColour(juce::Colours::white);
            g.strokePath(trace, juce::PathStrokeType(1.25f + .45f * mix, juce::PathStrokeType::mitered));
        }

        void drawCursor(juce::Graphics& g, juce::Rectangle<float> r, float corner, juce::Colour ink, juce::Colour glow, float intensity, float pulse)
        {
            if (intensity > 0.01f)
            {
                g.setColour(glow.withAlpha(juce::jmin(0.45f, (0.18f + 0.20f * pulse) * intensity)));
                g.drawRoundedRectangle(r.expanded(5.5f + pulse * 1.5f), corner + 5.0f, 5.0f);
            }
            g.setColour(ink);
            g.drawRoundedRectangle(r.expanded(2.5f), corner + 2, 3.5f);
        }

        const char* const kDrumNames[kDrumRows] { "Kick", "Snare", "Closed hat", "Open hat", "Rim", "Clap", "Low tom", "Mid tom",
                                                  "High tom", "Crash", "Ride", "Tight hat", "Cowbell", "Snare 2", "Kick 2", "Maracas" };

        juce::String displayName(const juce::String& sound)
        {
            return sound.startsWith("Break ") ? "Chopped break" : sound;
        }

        constexpr float kJamPad = 112, kJamReach = 116;   // the Jam pads' size, and how far they are from their thumb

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
        couch.onFlourish = [this](const juce::String& kind)
        {
            const auto& spec = kThemeSpecs[(size_t) couch.theme()];
            const auto leaf = juce::Colour(spec.inks[5]);
            const auto aura = juce::Colour(spec.aura);
            if (kind.startsWith("jam:"))
            {
                const int pad = juce::jlimit(0, 7, kind.fromFirstOccurrenceOf(":", false, false).getIntValue());
                const Area page { kMargin, 104, kWidth - 2 * kMargin, 530 };
                const Area jamArea = page.withTrimmedTop(60);
                const juce::Point<float> middles[2] { { jamArea.getX() + 290, jamArea.getCentreY() }, { jamArea.getRight() - 290, jamArea.getCentreY() } };
                const juce::Point<float> offsets[8] { { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 0 } };
                const auto c = middles[pad / 4] + offsets[pad] * kJamReach;
                fx.spawnRipple(c, colourOf(couch.track()), 130.0f, 0.65f);
                fx.spawnPuff(c, colourOf(couch.track()), leaf, 5, 58.0f);
            }
            else if (kind == "roll")
            {
                fx.spawnPuff({ kWidth * 0.54f, 360.0f }, colourOf(couch.track()), leaf, 10, 110.0f);
            }
            else if (kind == "surprise")
            {
                fx.spawnPuff({ kWidth * 0.5f, 175.0f }, leaf, aura, 12, 95.0f);
            }
            else if (kind == "huge" && session.hugeEnabled())
            {
                fx.spawnRipple({ kMargin + 80.0f, 594.0f }, leaf, 200.0f, 0.7f);
                fx.spawnPuff({ kMargin + 120.0f, 594.0f }, leaf, juce::Colour(spec.prism), 12, 90.0f);
            }
            else if (kind == "mode:wizard")
            {
                fx.spawnRipple({ kWidth * 0.5f, 360.0f }, juce::Colour(0xff9f78ff), 240.0f, 0.75f);
                fx.spawnPuff({ kWidth * 0.5f, 360.0f }, juce::Colour(0xff9f78ff), juce::Colour(0xff52f2ff), 18, 130.0f);
            }
            else if (kind == "mode:goblin")
            {
                fx.spawnRipple({ kWidth * 0.5f, 360.0f }, juce::Colour(0xff7cff3b), 220.0f, 0.7f);
                fx.spawnPuff({ kWidth * 0.5f, 360.0f }, juce::Colour(0xff7cff3b), juce::Colour(0xffffd847), 18, 125.0f);
            }
            else if (kind == "quest" || kind == "quest:done")
            {
                const int count = kind == "quest:done" ? 28 : 14;
                fx.spawnRipple({ kWidth * 0.5f, 598.0f }, juce::Colour(0xff7cff3b), kind == "quest:done" ? 280.0f : 160.0f, 0.7f);
                fx.spawnPuff({ kWidth * 0.5f, 598.0f }, juce::Colour(0xff7cff3b), juce::Colour(0xffffdf59), count, 140.0f);
            }
        };
        session.getEngine().onMackieTransport = [this](bool play)
        {
            if (session.capturing())
            {
                if (!play) couch.say(session.finishLoopRecording(false));
                return;
            }
            play ? session.play() : session.stop();
        };
        session.getEngine().onMackieRecord = [this]
        {
            if (couch.menuOpen || title || session.capturing()) return;
            couch.turnPage((int) Couch::Page::Jam - (int) couch.page());
            couch.button(Button::R3, true);
            couch.button(Button::R3, false);
        };
        couch.audioSettings = [this]
        {
            if (settingsWindow) return settingsWindow->toFront(true);
            juce::DialogWindow::LaunchOptions options;
            options.dialogTitle = "Audio settings";
            options.dialogBackgroundColour = juce::Colour(0xff20212b);
            options.componentToCentreAround = this;
            options.content.setOwned(new juce::AudioDeviceSelectorComponent(
                session.getEngine().getDeviceManager(), 0, 32, 0, 32, false, false, false, false));
            options.content->setSize(620, 520);
            settingsWindow = options.launchAsync();
        };
        couch.loadAudio = [this]
        {
            const int slot = couch.targetScene(), lane = couch.loopLane();
            couch.menuOpen = false;
            audioChooser = std::make_unique<juce::FileChooser>("Load scene audio", Session::exportsFolder(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
            audioChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                [this, slot, lane](const juce::FileChooser& chooser)
                {
                    const auto file = chooser.getResult();
                    if (!file.existsAsFile()) return;
                    juce::String error;
                    couch.say(session.importLoop(slot, file, error, lane) ? "Audio loaded into scene " + juce::String(slot + 1) : error);
                });
        };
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
        if (settingsWindow) delete settingsWindow.getComponent();
        session.getEngine().onMackieTransport = {};
        session.getEngine().onMackieRecord = {};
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
        if (!dispatchingPointer)
        {
            if (!down && stickPointerButton && *stickPointerButton == b)
            {
                stickPointerButton.reset();
                stickPointerIdle = 0.0;
                dispatchingPointer = true;
                releasePointer();
                dispatchingPointer = false;
                return;
            }
            if (down && stickPointerActive && (b == Button::A || b == Button::R3 || b == Button::X))
            {
                stickPointerButton = b;
                stickPointerIdle = 0.0;
                dispatchingPointer = true;
                pointerDownCanvas(stickPointer, b == Button::X);
                dispatchingPointer = false;
                return;
            }
            if (down && b >= Button::Up && b <= Button::Right)
                stickPointerActive = false;
        }
        if (title)
        {
            if (down && b == Button::Y && couch.onToggleFullScreen)
                couch.onToggleFullScreen();
            else if (down) { title.reset(); couch.showLibrary(); }
            return;
        }
        couch.button(b, down);
    }

    void CouchView::tickStickPointer(double seconds, Sticks& sticks)
    {
        // On the Auto page (outside menus), the right stick drives live parameter automation.
        if (!title && !couch.isMenuOpen() && !couch.browsing && !session.capturing() && couch.page() == Couch::Page::Auto)
        {
            if (stickPointerButton)
            {
                stickPointerButton.reset();
                dispatchingPointer = true;
                releasePointer();
                dispatchingPointer = false;
            }
            stickPointerActive = false;
            return;
        }

        const float rx = sticks.rightX, ry = sticks.rightY;
        sticks.rightX = sticks.rightY = 0.0f;
        const float mag = std::hypot(rx, ry);
        if (mag > 0.001f)
        {
            stickPointerActive = true;
            stickPointerIdle = 0.0;
            const float speed = (180.0f + 680.0f * mag * mag) * (float) seconds;
            stickPointer.x = juce::jlimit(0.0f, kWidth, stickPointer.x + rx * speed);
            stickPointer.y = juce::jlimit(0.0f, kHeight, stickPointer.y - ry * speed);
            if (drag)
            {
                dispatchingPointer = true;
                drag(stickPointer);
                dispatchingPointer = false;
            }
        }
        else if (stickPointerActive)
        {
            if (stickPointerButton)
                stickPointerIdle = 0.0;
            else if (std::hypot(sticks.leftX, sticks.leftY) > 0.35f)
                stickPointerActive = false;
            else if ((stickPointerIdle += seconds) > 6.0)
                stickPointerActive = false;
        }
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
        tickStickPointer(seconds, sticks);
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
        reactor.update(seconds, meters, masterPeak, beatGlow,
                       session.getEngine().getMasterAnalysis().getScope(),
                       session.isPlaying(), sticks.rightX, sticks.rightY, session.hugeEnabled());
        fx.tick(seconds);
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
    void CouchView::focusLost(FocusChangeType) { stickPointerButton.reset(); releasePointer(); pollKeyboard(); }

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
        pointerDownCanvas(position.transformedBy(layoutTransform().inverted()), right);
    }

    void CouchView::pointerDownCanvas(Point point, bool right)
    {
        releasePointer();
        if (title)
        {
            if (fullScreenButton.contains(point) && couch.onToggleFullScreen)
                couch.onToggleFullScreen();
            else { title.reset(); couch.showLibrary(); }
            repaint();
            return;
        }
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
        const auto canvas = e.position.transformedBy(layoutTransform().inverted());
        stickPointer = { juce::jlimit(0.0f, kWidth, canvas.x), juce::jlimit(0.0f, kHeight, canvas.y) };
        stickPointerActive = false;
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
        stickPointer = { juce::jlimit(0.0f, kWidth, point.x), juce::jlimit(0.0f, kHeight, point.y) };
        stickPointerActive = false;
        const bool clickable = title || std::any_of(targets.begin(), targets.end(),
            [point](const Target& target) { return target.bounds.contains(point); });
        setMouseCursor(clickable ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    }

    void CouchView::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
    {
        if (couch.renaming != Couch::Rename::None || title || mouseButton || drag || std::abs(wheel.deltaY) < .001f) return;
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
            couch.shiftJamOctave(by);
        else if (couch.isOverview())
            couch.move(-by, 0);
        else if (couch.page() == Couch::Page::Sound)
            couch.move(by, 0);
        else couch.move(0, by);
    }

    //==============================================================================
    void CouchView::paint(juce::Graphics& g)
    {
        const auto& spec = kThemeSpecs[(size_t) juce::jlimit(0, (int) kThemeSpecs.size() - 1, couch.theme())];
        const float intensity = couch.visualIntensity();
        int index = 0;
        for (auto* ink : { &kBack, &kPanel, &kCell, &kText, &kDim, &kLeaf, &kRecord })
            *ink = juce::Colour(spec.inks[(size_t) index++]);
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
            const float prompt = TitleScreen::promptAlpha(titleTime);
            if (prompt <= 0) return;
            const bool full = juce::Desktop::getInstance().getKioskModeComponent() != nullptr;
            g.beginTransparencyLayer(prompt);
            g.setColour(juce::Colour(0xed130625));
            g.fillRoundedRectangle(fullScreenButton, 24);
            g.setColour(juce::Colour(0xffffdf92));
            g.drawRoundedRectangle(fullScreenButton, 24, 2);
            paintButton(g, Button::Y, fullScreenButton.getX() + 12, fullScreenButton.getCentreY());
            text(g, full ? "Exit full screen" : "Full screen", fullScreenButton.withTrimmedLeft(54), 23, juce::Colours::white, juce::Justification::centredLeft, true);
            g.endTransparencyLayer();
            paintStickPointer(g);
            return;
        }

        paintThemeBackdrop(g, couch.theme(), spec, kBack, kText, kLeaf, reactor, intensity, kWidth, kHeight);

        if (couch.library)
        {
            text(g, "KUSH    /    LIBRARY", { 0, 16, kWidth, 66 }, 34, kText, juce::Justification::centred, true);
            const bool naming = couch.renaming != Couch::Rename::None;
            if (naming)
            {
                const Area panel { 132, 98, 1016, 528 };
                g.setColour(kPanel);
                g.fillRoundedRectangle(panel, 22);
                text(g, couch.renaming == Couch::Rename::Profile ? "Rename profile" : "Rename song",
                     panel.withHeight(64), 26, kLeaf, juce::Justification::centred, true);
                const auto field = panel.reduced(28, 0).withTrimmedTop(64).withHeight(66);
                g.setColour(kBack);
                g.fillRoundedRectangle(field, 12);
                text(g, couch.draftName + "|", field.reduced(20, 0), 30, kText, juce::Justification::centredLeft, true);
                for (int i = 0; i < 50; ++i)
                {
                    const Area key { field.getX() + 96 * (float) (i % 10) + 3, 248 + 72 * (float) (i / 10), 90, 64 };
                    const bool active = i == couch.nameKey;
                    g.setColour(active ? kLeaf : kCell);
                    g.fillRoundedRectangle(key, 10);
                    text(g, couch.nameKeyLabel(i), key, i >= 44 ? 19 : 26, active ? kBack : i == 49 ? kLeaf : kText,
                         juce::Justification::centred, true);
                    targets.push_back({ key, [this, i](Point, bool) { couch.nameKey = i; hold(Button::A); } });
                }
            }
            else paintMenu(g);
            const auto status = couch.message();
            text(g, status.isEmpty() ? naming ? "A   Type       X   Erase       Y   Case       Start   Save       B   Cancel" : "Up / Down   Scroll       A   Select       B   Back       LT / RT   Jump" : status,
                 { 0, 650, kWidth, 56 }, 22, kLeaf, juce::Justification::centred, true);
            paintStickPointer(g);
            return;
        }

        // A transport strip with four groups of four lamps + subtle live waveform horizon.
        const int lamp = session.isPlaying() ? (int) std::fmod(session.getStep(), 16.) : -1;
        if (intensity > 0.01f && reactor.energy > 0.015f)
        {
            juce::Path ribbon;
            const float stripW = kWidth - 2.0f * kMargin;
            for (size_t i = 0; i < reactor.wave.size(); ++i)
            {
                const float x = kMargin + (float) i / (float) (reactor.wave.size() - 1) * stripW;
                const float y = 90.0f + reactor.wave[i] * (6.5f + 5.0f * reactor.bass) * juce::jmin(1.25f, intensity);
                if (i == 0) ribbon.startNewSubPath(x, y);
                else ribbon.lineTo(x, y);
            }
            g.setColour(kLeaf.withAlpha(juce::jmin(0.42f, (0.14f + 0.24f * reactor.energy) * intensity)));
            g.strokePath(ribbon, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        for (int i = 0; i < 16; ++i)
        {
            const float lx = kMargin + (float) i * 74.5f;
            const int trail = lamp >= 0 ? (lamp - i + 16) % 16 : -1;
            if (i == lamp)
            {
                if (intensity > 0.01f)
                {
                    g.setColour(kLeaf.withAlpha(juce::jmin(0.42f, (0.22f + 0.18f * reactor.kickPulse) * intensity)));
                    g.fillRoundedRectangle(lx - 2.0f, 85.5f, 74.0f, 9.0f, 4.5f);
                }
                g.setColour(kLeaf);
                g.fillRoundedRectangle(lx, 87.5f, 70.0f, 5.0f, 2.5f);
            }
            else if (trail > 0 && trail <= 2 && intensity > 0.01f)
            {
                const float fade = trail == 1 ? 0.48f : 0.22f;
                g.setColour((i % 4 == 0 ? kDim : kCell).interpolatedWith(kLeaf, fade));
                g.fillRoundedRectangle(lx, 88.0f, 70.0f, 4.0f, 2.0f);
            }
            else
            {
                g.setColour(i % 4 == 0 ? kDim : kCell);
                g.fillRoundedRectangle(lx, 88.0f, 70.0f, 4.0f, 2.0f);
            }
        }
        paintHeader(g);
        const Area page { kMargin, 104, kWidth - 2 * kMargin, 530 };
        if (couch.browsing)
        {
            targets.clear();
            paintLibrary(g, page);
            fx.paintMotes(g, intensity);
            paintFooter(g);
            paintStickPointer(g);
            return;
        }
        if (couch.loopPage())
        {
            // The looper screen: this scene's four layers, then everything to record and play them.
            const int slot = couch.targetScene();
            const auto& loop = session.getGroove().scenes[(size_t) slot].loop(couch.track());
            const auto colour = colourOf(couch.track());
            text(g, session.mixer(couch.track()).name + "   /   Looper   /   Scene " + juce::String(slot + 1), page.withHeight(56), 30, colour, juce::Justification::centred, true);
            const auto items = couch.looperItems();
            auto layers = page.reduced(58, 0).withTrimmedTop(62).withHeight(132);
            for (int i = 0; i < 4; ++i)
            {
                const bool loaded = i < loop.layers();
                const auto pad = layers.removeFromLeft((page.getWidth() - 116) / 4).reduced(8);
                g.setColour(loaded && !loop.muted[(size_t) i] ? colour.withAlpha(.25f) : kPanel);
                g.fillRoundedRectangle(pad, 18);
                text(g, juce::String(i + 1), pad.withTrimmedBottom(44), 46, loaded ? colour : kDim, juce::Justification::centred, true);
                text(g, !loaded ? "Empty" : loop.muted[(size_t) i] ? "Muted" : "Playing",
                     pad.withTrimmedTop(70), 20, kText, juce::Justification::centred);
                if (loaded)
                    targets.push_back({ pad, [this, i]
                    (Point, bool)
                    {
                        const auto rows = couch.looperItems();
                        for (int r = 0; r < (int) rows.size(); ++r)
                            if (rows[(size_t) r].name == "Layer " + juce::String(i + 1))
                            {
                                couch.loopCursor = r;
                                rows[(size_t) r].change(1);
                            }
                    } });
            }
            const float rowH = juce::jmin(40.f, 320.f / (float) juce::jmax(1, (int) items.size()));
            for (int i = 0; i < (int) items.size(); ++i)
            {
                const auto& item = items[(size_t) i];
                const Area row = Area(page.getCentreX() - 330, page.getY() + 206 + (float) i * rowH, 660, rowH).reduced(2);
                const bool here = i == couch.loopRow();
                const bool adjustable = (bool) item.change && !item.choose;
                g.setColour(here ? kText : kPanel);
                g.fillRoundedRectangle(row, 10);
                const auto ink = here ? kBack : kText;
                if (adjustable)
                {
                    Icons::chevron(g, row.withWidth(44), false, ink, 2.5f);
                    Icons::chevron(g, row.withLeft(row.getRight() - 44), true, ink, 2.5f);
                }
                const auto content = row.reduced(44, 0);
                const bool recordRow = item.name == "Record audio" || item.name == "Overdub";
                text(g, item.name, content.withWidth(240), 22, recordRow && !here ? kRecord : ink, juce::Justification::centredLeft, true);
                text(g, item.value, content.withTrimmedLeft(240), 20, here ? kBack : kDim, juce::Justification::centredRight, here);
                targets.push_back({ row, [this, i, adjustable, row](Point point, bool right)
                {
                    couch.loopCursor = i;
                    if (!adjustable) return hold(Button::A);
                    hold(right || point.x < row.getX() + 44 ? Button::Left : Button::Right);
                } });
            }
        }
        else switch (couch.page())
        {
            case Couch::Page::Scenes: paintScenes(g, page); break;
            case Couch::Page::Steps:  paintSteps(g, page); break;
            case Couch::Page::Jam:    paintJam(g, page); break;
            case Couch::Page::Sound:  paintSound(g, page); break;
            case Couch::Page::Mix:    paintMix(g, page); break;
            case Couch::Page::Auto:   paintAuto(g, page); break;
        }
        if (couch.isMenuOpen())
        {
            targets.clear();
            paintMenu(g);
        }
        else menuFirst = 0;

        // Subtle right-stick filter sweep halo (only appears while moving the right stick)
        if (intensity > 0.01f && reactor.filterGlow > 0.04f && !couch.isMenuOpen())
        {
            const Area pill { kWidth - kMargin - 134.0f, 588.0f, 134.0f, 38.0f };
            g.setColour(kPanel.withAlpha(0.88f * reactor.filterGlow));
            g.fillRoundedRectangle(pill, 19.0f);
            g.setColour(kLeaf.withAlpha(0.65f * reactor.filterGlow));
            g.drawRoundedRectangle(pill, 19.0f, 1.5f);
            const juce::Point<float> dot { pill.getX() + 24.0f + reactor.filterX * 8.0f, pill.getCentreY() - reactor.filterY * 8.0f };
            g.setColour(kDim.withAlpha(0.45f * reactor.filterGlow));
            g.drawEllipse(pill.getX() + 14.0f, pill.getCentreY() - 10.0f, 20.0f, 20.0f, 1.2f);
            g.setColour(kLeaf.withAlpha(reactor.filterGlow));
            g.fillEllipse(dot.x - 3.5f, dot.y - 3.5f, 7.0f, 7.0f);
            text(g, "Filter", pill.withTrimmedLeft(40.0f), 17, kText.withAlpha(reactor.filterGlow), juce::Justification::centredLeft, true);
        }

        fx.paintMotes(g, intensity);
        if (session.capturing())
        {
            targets.clear();
            const float progress = session.takeProgress();
            const int bars = session.takeBars();
            const Area rail { kMargin, 654, 700, 44 };
            g.setColour(kPanel);
            g.fillRoundedRectangle(rail, 10);
            g.setColour(kRecord.withAlpha(.65f));
            g.fillRoundedRectangle(rail.withWidth(progress * rail.getWidth()), 10);
            text(g, progress == 0 ? "Count in   /   Scene " + juce::String(session.getScene() + 1)
                                  : "Recording   /   Bar " + juce::String(std::min(bars, 1 + (int) (progress * bars))) + " of " + juce::String(bars),
                 rail, 22, kText, juce::Justification::centred, true);
            const float level = session.inputPeak();
            const Area meter { kMargin, 642, rail.getWidth(), 6 };
            g.setColour(kCell);
            g.fillRoundedRectangle(meter, 3);
            g.setColour(level >= .99f ? kRecord : kLeaf);
            g.fillRoundedRectangle(meter.withWidth(meter.getWidth() * juce::jlimit(0.f, 1.f,
                1.f + juce::Decibels::gainToDecibels(level, -60.f) / 60.f)), 3);
            for (auto button : { Button::Start, Button::B })
            {
                const bool stop = button == Button::Start;
                const Area box { stop ? 777.f : 1015.f, 654, 215, 44 };
                g.setColour(stop ? kRecord : kCell);
                g.fillRoundedRectangle(box, 10);
                buttonTarget(box, button);
                text(g, pads.label(button) + (stop ? "   Finish" : "   Cancel"), box, 21, kText, juce::Justification::centred, true);
            }
            paintStickPointer(g);
            return;
        }
        paintFooter(g);

        // Sleek animated glinting frame hugging the outer window border
        ModeGraphics::paintGlintingBorder(g, { 6.0f, 6.0f, kWidth - 12.0f, kHeight - 12.0f }, 14.0f,
                                          couch.isWizard(), kLeaf, juce::Colour(spec.prism),
                                          reactor.clock, intensity, reactor.kickPulse, 1.8f, 0.0f);

        // Gamified Goblin Quest onboarding banner (skippable anytime, never covers footer or Mix Huge bar)
        if (couch.isQuestVisible() && !couch.isMenuOpen() && !session.capturing() && !couch.browsing)
        {
            const auto& q = couch.onboarding();
            const float bannerY = couch.page() == Couch::Page::Mix && !couch.isMixRackOpen() ? 104.0f : 566.0f;
            const Area qBar { 116.0f, bannerY, kWidth - 232.0f, 64.0f };
            Area skipBox;
            ModeGraphics::paintGoblinQuestBanner(g, qBar, q.currentStep(), GoblinQuest::kSteps, q.finishedBanner,
                                                 q.info().title, q.info().prompt, (float) q.stepFlash,
                                                 reactor, session.isPlaying(), kBack, kPanel, kText, kLeaf, intensity, skipBox);
            targets.push_back({ skipBox, [this](Point, bool) { couch.skipQuest(); } });
        }

        if (const auto message = couch.message(); message.isNotEmpty())
        {
            const float width = juce::jmin(kWidth - 2.0f * kMargin, juce::GlyphArrangement::getStringWidth(font(24, true), message) + 56.0f);
            const Area box { (kWidth - width) / 2, 570, width, 52 };
            if (intensity > 0.01f)
            {
                g.setColour(kLeaf.withAlpha(0.24f * juce::jmin(1.2f, intensity)));
                g.fillRoundedRectangle(box.expanded(5.0f, 4.0f), 30.0f);
            }
            g.setColour(kLeaf);
            g.fillRoundedRectangle(box, 26);
            text(g, message, box.reduced(22.0f, 0.0f), 24, kBack, juce::Justification::centred, true);
        }
        paintStickPointer(g);
    }

    void CouchView::paintStickPointer(juce::Graphics& g)
    {
        if (!stickPointerActive)
            return;
        const float intensity = couch.visualIntensity();
        const auto& spec = kThemeSpecs[(size_t) juce::jlimit(0, (int) kThemeSpecs.size() - 1, couch.theme())];
        const Target* hovered = nullptr;
        if (!title)
        {
            for (auto it = targets.rbegin(); it != targets.rend(); ++it)
                if (it->bounds.contains(stickPointer))
                {
                    if (it->bounds.getWidth() < 1000.0f || it->bounds.getHeight() < 500.0f)
                        hovered = &*it;
                    break;
                }
        }
        else if (fullScreenButton.contains(stickPointer))
        {
            g.setColour(kLeaf.withAlpha(0.7f));
            g.drawRoundedRectangle(fullScreenButton.expanded(2.0f), 26.0f, 2.5f);
        }
        const juce::Colour hoverCol = couch.isWizard() ? juce::Colour(0xff9f78ff) : juce::Colour(0xff7cff3b);
        if (hovered != nullptr)
        {
            g.setColour(hoverCol.withAlpha(0.55f));
            g.drawRoundedRectangle(hovered->bounds.expanded(2.0f), 10.0f, 2.2f);
        }
        ModeGraphics::paintModePointer(g, stickPointer, couch.isWizard(), hovered != nullptr || (title && fullScreenButton.contains(stickPointer)),
                                       stickPointerButton.has_value(), reactor, kLeaf, juce::Colour(spec.prism), kBack, intensity);
    }

    void CouchView::paintHeader(juce::Graphics& g)
    {
        const auto& spec = kThemeSpecs[(size_t) juce::jlimit(0, (int) kThemeSpecs.size() - 1, couch.theme())];
        const float intensity = couch.visualIntensity();
        const Area badge { kMargin - 12, 26, 132, 48 };
        if (intensity > 0.01f && reactor.kickPulse > 0.08f)
        {
            const float swell = 2.0f + reactor.kickPulse * 5.0f * juce::jmin(1.25f, intensity);
            g.setColour(kLeaf.withAlpha(juce::jmin(0.28f, reactor.kickPulse * 0.24f * intensity)));
            g.fillRoundedRectangle(badge.expanded(swell, swell * 0.65f), 16.0f + swell * 0.5f);
        }
        g.setColour(kLeaf.withAlpha(0.18f + 0.35f * beatGlow + 0.16f * reactor.kickPulse * intensity));
        g.fillRoundedRectangle(badge, 14);
        targets.push_back({ badge, [this](Point, bool)
        {
            const auto& s = kThemeSpecs[(size_t) couch.theme()];
            fx.spawnPuff({ kMargin + 12.0f, 50.0f }, kLeaf, juce::Colour(s.aura), 11, 78.0f);
            fx.spawnRipple({ kMargin + 12.0f, 50.0f }, kLeaf, 56.0f, 0.55f);
            couch.say(VisualEffects::nextVibeCheck(fx.vibeIndex,
                                                   session.getGroove().concertA,
                                                   juce::roundToInt(session.getBpm()),
                                                   session.hugeEnabled()));
        } });
        {
            juce::Graphics::ScopedSaveState save(g);
            const float iconCx = kMargin + 12.0f, iconCy = 50.0f;
            if (intensity > 0.01f)
            {
                const float kick = reactor.kickPulse * juce::jmin(1.2f, intensity);
                const float tilt = (session.isPlaying() ? 0.055f : 0.02f) * std::sin(reactor.phase * 1.4f) * (0.4f + kick);
                const float sc = 1.0f + 0.065f * kick;
                g.addTransform(juce::AffineTransform::rotation(tilt).scaled(sc, sc).translated(iconCx, iconCy));
                g.setOpacity(1.0f);
                g.drawImage(appIcon, Area { -24.0f, -24.0f, 48.0f, 48.0f });
            }
            else
            {
                g.setOpacity(1.0f);
                g.drawImage(appIcon, Area { kMargin - 12, 26, 48, 48 });
            }
        }
        paintLogoScope(g, { kMargin + 39, 28, 78, 44 }, reactor, intensity);
        text(g, session.getName(), { 178, 24, 210, 28 }, 22, kText, juce::Justification::centredLeft, true);
        const auto& key = session.getGroove().sceneKey(session.getScene());
        const int bpmInt = juce::roundToInt(session.getBpm());
        const juce::String bpmTag = bpmInt == 69 ? "  nice" : bpmInt == 140 ? "  deep" : bpmInt == 174 ? "  jungle" : juce::String();
        text(g, juce::String(bpmInt) + " BPM   " + Scales::rootNames[(size_t) key.root] + " " + Scales::all[(size_t) key.scale].name + bpmTag,
             { 178, 50, 210, 24 }, 17, bpmTag.isNotEmpty() && intensity > 0.01f ? kDim.interpolatedWith(kLeaf, 0.35f) : kDim);

        float x = 404;
        x += paintButton(g, Button::LT, x, 50) + 10;
        for (int p = 0; p < Couch::kPages; ++p)
        {
            const bool here = p == (int) couch.page();
            const Area tab { x, 28, 80, 44 };
            targets.push_back({ tab, [this, p](Point, bool) { couch.turnPage(p - (int) couch.page()); } });
            if (here)
            {
                if (intensity > 0.01f)
                {
                    g.setColour(kLeaf.withAlpha(juce::jmin(0.32f, (0.14f + 0.16f * reactor.bass) * intensity)));
                    g.fillRoundedRectangle(tab.expanded(3.0f, 3.0f), 14.0f);
                }
                g.setColour(kLeaf);
                g.fillRoundedRectangle(tab, 12);
                ModeGraphics::paintButtonSlime(g, tab, couch.isWizard(), kLeaf, reactor.clock, intensity, reactor.kickPulse, 12.0f, 3);
            }
            text(g, Couch::nameOf((Couch::Page) p), tab, 20, here ? kBack : kDim, juce::Justification::centred, true);
            x += 84;
        }
        paintButton(g, Button::RT, x + 6, 50);

        // Compact animated pixel Goblin / Bong Wizard mode badge in header (click to swap mode)
        const Area modePill { 998.0f, 28.0f, 44.0f, 44.0f };
        ModeGraphics::paintModeBadgePill(g, modePill, couch.isWizard(), reactor, session.isPlaying(),
                                         kPanel, kText, kLeaf, intensity, false);
        targets.push_back({ modePill, [this](Point, bool)
        {
            couch.toggleMode();
            couch.say(couch.isWizard() ? "Wizard Mode" : "Goblin Mode");
        } });

        const Area status { kWidth - kMargin - 190, 20, 190, 32 };
        buttonTarget(status, Button::Start);
        buttonTarget({ 178, 22, 210, 54 }, Button::Back);
        targets.push_back({ status.translated(0, 31), [this](Point, bool)
        {
            hold(Button::Back);
            couch.menuTab = Couch::MenuTab::Music;
            const auto items = couch.menuItems();
            for (int i = 0; i < (int) items.size(); ++i)
                if (items[(size_t) i].name == "Tuning") couch.menuCursor = i;
        } });
        const int tuning = session.getGroove().concertA;
        const auto tuningBox = status.translated(0, 25);
        if (tuning == 432 && intensity > 0.01f)
            paintCosmicTuningGlyph(g, tuningBox.getRight() - 122.0f, tuningBox.getCentreY(), kLeaf, reactor.phase, reactor.energy);
        text(g, "A4   " + juce::String(tuning) + " Hz", tuningBox, 18,
             tuning == 440 ? kDim : kLeaf, juce::Justification::centredRight, true);
        const bool recording = session.capturing() || (couch.isRecording() && couch.page() == Couch::Page::Jam);
        const auto pos = session.position();
        const auto what = session.isSongMode() ? (pos.remaining > 0 ? "Song " + juce::String(pos.scene + 1) + "   /   " + juce::String(pos.remaining) + " left" : juce::String("Song")) : "Scene " + juce::String(session.getScene() + 1);
        const auto state = !session.isPlaying() ? what + " stopped" : recording ? juce::String("Recording") : what;
        const auto stateInk = recording ? kRecord : session.isPlaying() ? kLeaf : kDim;
        const float stateW = juce::GlyphArrangement::getStringWidth(font(22, true), state);
        Icons::transportState(g, { juce::jmax(1046.0f, status.getRight() - stateW - 22.0f), status.getCentreY() - 8.0f, 16.0f, 16.0f },
                              session.isPlaying(), recording, stateInk);
        text(g, state, status, 22, stateInk, juce::Justification::centredRight, true);
        juce::ignoreUnused(spec);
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
        const bool face = b == Button::A || b == Button::B || b == Button::X || b == Button::Y;
        const auto colour = b == Button::A ? juce::Colour(0xff6fcf5b) : b == Button::B ? juce::Colour(0xffef5350) : b == Button::X ? juce::Colour(0xff4f9dff)
                            : b == Button::Y ? juce::Colour(0xfff2c14b) : kDim;
        const float width = label.length() == 1 ? size : juce::jmax(size * 1.3f, juce::GlyphArrangement::getStringWidth(font(size * 0.58f, true), label) + 14);
        const Area box { x, centreY - size / 2, width, size };
        buttonTarget(box.expanded(3), b);
        g.setColour(colour);
        g.fillRoundedRectangle(box, label.length() == 1 ? size / 2 : 8);
        if (!title && couch.visualIntensity() > 0.01f)
            ModeGraphics::paintButtonSlime(g, box, couch.isWizard(), face ? colour : kLeaf,
                                           reactor.clock, couch.visualIntensity(), reactor.kickPulse,
                                           face ? 6.8f : 5.5f, 2);
        const auto ink = face ? juce::Colour(0xff120c1d) : kBack;
        text(g, label, box, size * 0.62f, ink, juce::Justification::centred, true);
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
        if (couch.isMenuOpen())
            return;

        // Compact clickable Undo / Redo pills (workaround for L3 / R3 when using the right-stick pointer).
        // Registered BEFORE the Scene/Song switch so Scene/Song remain the last two targets on Scenes.
        const float switchSpace = couch.page() == Couch::Page::Scenes ? 196.0f : 0.0f;
        const float historyRight = right - switchSpace;
        if (!couch.browsing && historyRight - x >= 118.0f)
        {
            const Area redoPill { historyRight - 56.0f, y - 16.0f, 52.0f, 32.0f };
            const Area undoPill { redoPill.getX() - 58.0f, y - 16.0f, 52.0f, 32.0f };
            for (const bool isRedo : { false, true })
            {
                const auto& pill = isRedo ? redoPill : undoPill;
                const bool available = isRedo ? session.canRedo() : session.canUndo();
                g.setColour(available ? kCell : kPanel.withAlpha(0.75f));
                g.fillRoundedRectangle(pill, 9.0f);
                text(g, isRedo ? "Redo" : "Undo", pill, 15.0f, available ? kText : kDim.withAlpha(0.55f), juce::Justification::centred, available);
                targets.push_back({ pill, [this, isRedo](Point, bool)
                {
                    if (isRedo) couch.redoAction();
                    else couch.undoAction();
                } });
            }
        }

        if (couch.page() != Couch::Page::Scenes)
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
                ModeGraphics::paintButtonSlime(g, half, couch.isWizard(), kLeaf, reactor.clock, couch.visualIntensity(), reactor.kickPulse, 9.0f, 2);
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
        ModeGraphics::paintButtonSlime(g, box, couch.isWizard(), kLeaf, reactor.clock, couch.visualIntensity(), reactor.kickPulse, 11.0f, 3);
        Icons::waveformBadge(g, { box.getX() + 12.0f, box.getCentreY() - 9.0f, 22.0f, 18.0f }, kLeaf);
        text(g, "Grooves", box.withTrimmedLeft(28.0f), 22, kLeaf, juce::Justification::centred, true);
        targets.push_back({ box, [this](Point, bool) { couch.openGrooves(); } });
    }

    void CouchView::paintLibrary(juce::Graphics& g, Area area)
    {
        const int genre = couch.preset / Library::variations, family = genre / Library::perFamily;
        const int variant = couch.preset % Library::variations;
        const auto& style = Library::style(couch.preset);
        const auto& kit = Library::kit(couch.preset);
        const auto& famInfo = Library::familyTree[family];
        const auto& libSpec = kThemeSpecs[(size_t) juce::jlimit(0, (int) kThemeSpecs.size() - 1, couch.theme())];
        const auto prism = juce::Colour(libSpec.prism);

        // Top Lineage Family Tree Ribbon: click any root/branch node to jump lineages directly!
        auto treeBar = area.removeFromTop(34);
        area.removeFromTop(8);
        g.setColour(kPanel);
        g.fillRoundedRectangle(treeBar, 10);
        const float nodeW = treeBar.getWidth() / (float) Library::familyCount;
        // Draw connecting genealogy backbone line behind nodes
        g.setColour(kLeaf.withAlpha(0.28f));
        g.drawHorizontalLine(juce::roundToInt(treeBar.getCentreY()), treeBar.getX() + 14.f, treeBar.getRight() - 14.f);
        for (int f = 0; f < Library::familyCount; ++f)
        {
            const Area node(treeBar.getX() + (float) f * nodeW, treeBar.getY(), nodeW, treeBar.getHeight());
            const bool active = f == family;
            const bool isParent = famInfo.parent == f;
            const bool isChild = Library::familyTree[f].parent == family;
            const auto pill = node.reduced(2.f, 4.f);
            g.setColour(active ? kLeaf : isParent ? prism.withAlpha(0.32f) : isChild ? kLeaf.withAlpha(0.20f) : kCell.withAlpha(0.75f));
            g.fillRoundedRectangle(pill, 6.f);
            const auto shortLabel = juce::String(Library::families[f]).upToFirstOccurrenceOf(" ", false, false);
            text(g, shortLabel, pill, 12.5f, active ? kBack : (isParent || isChild ? kText : kDim), juce::Justification::centred, active);
            targets.push_back({ pill, [this, f, variant](Point, bool)
            {
                couch.selectGroove(f * Library::perFamily * Library::variations + variant);
            } });
        }

        auto list = area.removeFromLeft(396);
        area.removeFromLeft(18);
        g.setColour(kPanel);
        g.fillRoundedRectangle(list, 15);
        g.fillRoundedRectangle(area, 15);
        ModeGraphics::paintGlintingBorder(g, list, 15.0f, couch.isWizard(), kLeaf, prism,
                                          reactor.clock, couch.visualIntensity(), reactor.kickPulse, 1.6f, 0.19f);
        ModeGraphics::paintGlintingBorder(g, area, 15.0f, couch.isWizard(), kLeaf, prism,
                                          reactor.clock, couch.visualIntensity(), reactor.kickPulse, 1.6f, 0.67f);

        // Left Panel: Visual Lineage Family Tree (Parent Root -> Trunk -> 8 Branched Genres)
        auto head = list.removeFromTop(52).reduced(12, 4);
        paintButton(g, Button::LB, head.getX(), head.getCentreY());
        paintButton(g, Button::RB, head.getRight() - 39, head.getCentreY());
        text(g, famInfo.name, head.reduced(44, 0), 20, kLeaf, juce::Justification::centred, true);

        // Parent lineage clickable ancestor bar
        auto lineageRow = list.removeFromTop(26).reduced(14, 0);
        if (famInfo.parent >= 0)
        {
            g.setColour(prism.withAlpha(0.18f));
            g.fillRoundedRectangle(lineageRow, 6.f);
            text(g, "^ Evolved from: " + juce::String(Library::families[famInfo.parent]), lineageRow.reduced(8, 0), 13.5f, prism, juce::Justification::centredLeft, true);
            targets.push_back({ lineageRow, [this, p = famInfo.parent, variant](Point, bool)
            {
                couch.selectGroove(p * Library::perFamily * Library::variations + variant);
            } });
        }
        else
        {
            text(g, famInfo.ancestry, lineageRow.reduced(4, 0), 12.5f, kDim, juce::Justification::centredLeft);
        }

        // Draw vertical glowing trunk & curved/angled branch connectors into each of the 8 genres
        const float trunkX = list.getX() + 20.f;
        const float trunkTop = list.getY() + 8.f;
        const float rowH = 44.f;
        const float trunkBot = trunkTop + rowH * (float) (Library::perFamily - 1) + rowH * 0.5f;
        g.setColour(kLeaf.withAlpha(0.35f));
        g.drawLine(trunkX, trunkTop - 6.f, trunkX, trunkBot, 2.2f);
        g.setColour(kLeaf);
        g.fillEllipse(trunkX - 4.f, trunkTop - 10.f, 8.f, 8.f);

        for (int i = 0; i < Library::perFamily; ++i)
        {
            const int index = family * Library::perFamily + i;
            const auto& rowStyle = Library::style(index * Library::variations);
            const auto fullRow = list.removeFromTop(rowH);
            const auto row = fullRow.withTrimmedLeft(32.f).reduced(8, 3);
            const bool here = index == genre;
            const float cy = row.getCentreY();
            // Branch connector from vertical trunk into this genre node
            g.setColour(here ? kLeaf : kLeaf.withAlpha(0.35f));
            g.drawLine(trunkX, cy, row.getX() - 2.f, cy, here ? 2.6f : 1.5f);
            g.fillEllipse(trunkX - (here ? 4.5f : 3.f), cy - (here ? 4.5f : 3.f), here ? 9.f : 6.f, here ? 9.f : 6.f);

            g.setColour(here ? kLeaf : kCell.withAlpha(.48f));
            g.fillRoundedRectangle(row, 8);
            // Iconic engine/character badge pill (AMEN, SIREN, 303, VOX, LOG, 808, REESE...)
            const auto bpmBox = row.withLeft(row.getRight() - 44.f).reduced(4, 0);
            const auto badgeBox = row.withLeft(row.getRight() - 98.f).withWidth(52.f).reduced(1, 8);
            g.setColour(here ? kBack.withAlpha(0.22f) : prism.withAlpha(0.20f));
            g.fillRoundedRectangle(badgeBox, 5.f);
            text(g, rowStyle.badge, badgeBox, 11.5f, here ? kBack : prism, juce::Justification::centred, true);
            text(g, rowStyle.name, row.reduced(10, 0).withTrimmedRight(102), 18.5f, here ? kBack : kText, juce::Justification::centredLeft, true);
            text(g, juce::String(rowStyle.bpm), bpmBox, 16, here ? kBack : kDim, juce::Justification::centredRight);
            targets.push_back({ row, [this, index, variant](Point, bool) { couch.selectGroove(index * Library::variations + variant); } });
        }
        text(g, "Lineage " + juce::String(family + 1) + "/" + juce::String(Library::familyCount)
                + "   /   " + juce::String(Library::styleCount) + " genres   /   " + juce::String(Library::size) + " grooves",
             list, 14.5f, kDim, juce::Justification::centred);

        // Right Panel: Accurate BPM Preview, Scale, Signature Sound Palette, Step Preview & Full-Song Loader
        area = area.reduced(20, 12);
        auto top = area.removeFromTop(32);
        const auto scaleName = juce::String(Scales::rootNames[(size_t) style.root]) + " " + Scales::all[(size_t) style.scale].name;
        text(g, juce::String(style.name) + "   /   " + juce::String(style.bpm) + " BPM   /   " + scaleName,
             top.withTrimmedRight(170), 20, kLeaf, juce::Justification::centredLeft, true);
        text(g, couch.grooveScope == Couch::GrooveScope::FullSong ? juce::String("8-Scene Song")
                : "Scene " + juce::String(session.getScene() + 1) + " / " + sectionNames[(size_t) couch.candidate.section],
             top, 17, prism, juce::Justification::centredRight, true);

        auto selector = area.removeFromTop(54).reduced(0, 4);
        for (int by : { -1, 1 })
        {
            const auto box = by < 0 ? selector.removeFromLeft(50) : selector.removeFromRight(50);
            g.setColour(kCell);
            g.fillRoundedRectangle(box, 10);
            Icons::chevron(g, box, by > 0, kText, 3.0f);
            buttonTarget(box, by < 0 ? Button::Left : Button::Right);
        }
        text(g, Library::name(couch.preset) + "    " + juce::String(variant + 1) + " / " + juce::String(Library::variations),
             selector, 28, kText, juce::Justification::centred, true);

        // Signature Genre Sound Palette Strip (shows real breaks, dub sirens, 303s, vocal chops, log drums!)
        auto kitStrip = area.removeFromTop(26);
        g.setColour(kBack.withAlpha(0.55f));
        g.fillRoundedRectangle(kitStrip, 7.f);
        const juce::String kitSummary = juce::String(kit.sounds[0]) + "  |  " + kit.sounds[2] + "  |  " + kit.sounds[4] + "  |  " + kit.sounds[5];
        text(g, kitSummary, kitStrip.reduced(10, 0), 13.5f, kText.withAlpha(0.88f), juce::Justification::centred);

        const double step = session.getStep();
        area.removeFromTop(6);
        for (int t = 0; t < kTracks; ++t)
        {
            const auto& p = couch.candidate.patterns[(size_t) t];
            auto row = area.removeFromTop(33).reduced(0, 2);
            const bool selected = couch.grooveScope != Couch::GrooveScope::OneTrack || couch.track() == t;
            const auto colour = selected ? colourOf(t) : kDim.withAlpha(.45f);
            text(g, session.mixer(t).name, row.removeFromLeft(82), 17.5f, colour, juce::Justification::centredLeft, true);
            text(g, juce::String(p.steps / 16) + (p.steps == 16 ? " bar" : " bars"), row.removeFromRight(58), 15, colour, juce::Justification::centredRight);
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
                                           row.getBottom() - 7 - y * 1.8f, (float) juce::jmin(n.length, start + shown - n.step) * unit - 2, 5.5f, 2);
                }
        }
        text(g, "Start listens at " + juce::String(style.bpm) + " BPM   /   X toggles Track, Scene or Full 8-Scene Song",
             area.removeFromTop(30), 15.5f, kDim, juce::Justification::centred);
        auto scope = area.removeFromLeft(340).reduced(0, 4);
        const bool isFullSong = couch.grooveScope == Couch::GrooveScope::FullSong;
        g.setColour(isFullSong ? prism.withAlpha(0.28f) : kCell);
        g.fillRoundedRectangle(scope, 10);
        if (isFullSong)
        {
            g.setColour(prism);
            g.drawRoundedRectangle(scope, 10, 1.5f);
        }
        const juce::String scopeLabel = couch.grooveScope == Couch::GrooveScope::OneTrack ? "Only " + session.mixer(couch.track()).name
                                      : isFullSong ? juce::String("Full 8-scene song + FX")
                                      : juce::String("All 8 tracks + genre sounds");
        text(g, scopeLabel, scope, 19, isFullSong ? prism : kText, juce::Justification::centred, true);
        buttonTarget(scope, Button::X);
        area = area.withTrimmedLeft(12).reduced(0, 4);
        g.setColour(isFullSong ? prism : kLeaf);
        g.fillRoundedRectangle(area, 10);
        ModeGraphics::paintButtonSlime(g, area, couch.isWizard(), isFullSong ? prism : kLeaf, reactor.clock, couch.visualIntensity(), reactor.kickPulse, 12.0f, 4);
        text(g, isFullSong ? juce::String("Load 8-scene song!") : "Apply to scene " + juce::String(session.getScene() + 1),
             area, 20, kBack, juce::Justification::centred, true);
        buttonTarget(area, Button::A);
    }

    void CouchView::paintScenes(juce::Graphics& g, Area area)
    {
        const float intensity = couch.visualIntensity();
        const auto& groove = session.getGroove();
        const float headerWidth = 170, headerHeight = 58, gap = 6;
        auto labels = area.removeFromLeft(headerWidth);
        const Area modeCorner = labels.withHeight(headerHeight).reduced(0.0f, 3.0f).withTrimmedRight(6.0f);
        ModeGraphics::paintModeBadgePill(g, modeCorner, couch.isWizard(), reactor, session.isPlaying(),
                                         kPanel, kText, kLeaf, intensity, true);
        targets.push_back({ modeCorner, [this](Point, bool)
        {
            couch.toggleMode();
            couch.say(couch.isWizard() ? "Wizard Mode" : "Goblin Mode");
        } });
        const float cellW = area.getWidth() / kScenes, cellH = (area.getHeight() - headerHeight) / kTracks;
        const auto pos = session.position();
        const double step = pos.elapsed;

        for (int s = 0; s < kScenes; ++s)
        {
            const auto& scene = groove.scenes[(size_t) s];
            const bool current = s == pos.scene, queued = s == session.getQueuedScene();
            const Area head = Area(area.getX() + (float) s * cellW, area.getY(), cellW, headerHeight).reduced(gap / 2);
            targets.push_back({ head, [this, s, head](Point point, bool right)
            {
                couch.trackHeader = false;
                couch.header = true;
                couch.sceneColumn = s;
                if (point.y >= head.getCentreY()) return couch.changeSection(right ? -1 : 1);
                hold(right ? Button::X : Button::A);
            } });
            const bool blink = queued && ((int) (juce::Time::getMillisecondCounter() / 160) & 1) != 0;
            if (current && !blink && intensity > 0.01f && reactor.kickPulse > 0.08f)
            {
                g.setColour(kLeaf.withAlpha(juce::jmin(0.28f, reactor.kickPulse * 0.22f * intensity)));
                g.fillRoundedRectangle(head.expanded(3.0f), 12.5f);
            }
            g.setColour(current && !blink ? kLeaf : blink ? kLeaf.withAlpha(0.5f) : kPanel);
            g.fillRoundedRectangle(head, 10);
            if (current && !blink)
                ModeGraphics::paintButtonSlime(g, head, couch.isWizard(), kLeaf, reactor.clock, intensity, reactor.kickPulse, 11.0f, 3);
            const auto ink = current || blink ? kBack : scene.isEmpty() ? kDim : kText;
            text(g, sectionNames[(size_t) scene.section], head.withTrimmedTop(25), 18, ink, juce::Justification::centred, true);
            text(g, juce::String(s + 1), head.reduced(12, 0).withHeight(28), 23, ink, juce::Justification::centredLeft, true);
            if (!scene.isEmpty())
                text(g, juce::String::charToString(0x00d7) + juce::String(scene.repeats), head.reduced(12, 0).withHeight(28), 18, ink, juce::Justification::centredRight);
            if (couch.onSceneHeader() && s == couch.sceneCursor())
                drawCursor(g, head, 10, kText, kLeaf, intensity, reactor.kickPulse);

            for (int t = 0; t < kTracks; ++t)
            {
                const auto& p = scene.patterns[(size_t) t];
                const bool muted = session.mixer(t).mute.load();
                const Area cell = Area(area.getX() + (float) s * cellW, area.getY() + headerHeight + (float) t * cellH, cellW, cellH).reduced(gap / 2);
                targets.push_back({ cell, [this, s, t](Point, bool right)
                {
                    couch.changeTrack(t - couch.track());
                    couch.sceneColumn = s;
                    hold(right ? Button::X : couch.isLooper() ? Button::Y : Button::A);
                } });
                const auto colour = muted ? kDim : colourOf(t);
                const float liveMeter = current && !muted ? juce::jlimit(0.0f, 1.0f, meters[(size_t) t]) : 0.0f;
                const float cellAlpha = current ? juce::jmin(0.52f, 0.34f + liveMeter * 0.16f * intensity) : 0.18f;
                g.setColour(p.notes.empty() ? kPanel : colour.withAlpha(cellAlpha));
                g.fillRoundedRectangle(cell, 8);
                if (groove.tracks[(size_t) t].module() == Module::Looper)
                {
                    const int layers = scene.loop(t).layers();
                    text(g, layers ? juce::String(layers) + " / 4 layers" : "+ Loop", cell, 17, colour, juce::Justification::centred, true);
                }
                else if (!p.notes.empty())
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
                    if (current && step >= 0)
                    {
                        const float px = inside.getX() + (float) std::fmod(step, (double) p.steps) / (float) p.steps * inside.getWidth();
                        if (intensity > 0.01f)
                        {
                            const float trailW = juce::jmin(14.0f, px - cell.getX());
                            if (trailW > 1.0f)
                            {
                                g.setGradientFill(juce::ColourGradient(colour.withAlpha(0.0f), px - trailW, cell.getY(),
                                                                       colour.withAlpha(0.32f * juce::jmin(1.2f, intensity)), px, cell.getY(), false));
                                g.fillRect(px - trailW, cell.getY() + 4, trailW, cell.getHeight() - 8);
                            }
                        }
                        g.setColour(kText.withAlpha(0.85f));
                        g.fillRect(px, cell.getY() + 4, 2.0f, cell.getHeight() - 8);
                    }
                }
                if (!couch.trackHeader && !couch.onSceneHeader() && t == couch.track() && s == couch.sceneCursor())
                {
                    drawCursor(g, cell, 8, kText, kLeaf, intensity, reactor.kickPulse);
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
            const Area row { labels.getX(), labels.getY() + headerHeight + (float) t * cellH, headerWidth - 6, cellH };
            const auto tile = row.reduced(0, 2);
            g.setColour(kPanel);
            g.fillRoundedRectangle(tile, 8);
            if (couch.trackHeader && t == couch.track())
                drawCursor(g, tile, 8, kText, kLeaf, intensity, reactor.kickPulse);
            Icons::chevron(g, row.withTrimmedLeft(row.getWidth() - 28).withHeight(30), true, kDim, 1.8f);
            targets.push_back({ row, [this, t](Point, bool right)
            {
                couch.changeTrack(t - couch.track());
                couch.trackHeader = true;
                hold(right ? Button::X : Button::A);
            } });
            const bool muted = session.mixer(t).mute.load();
            const float lvl = muted ? 0.0f : juce::jlimit(0.0f, 1.0f, meters[(size_t) t]);
            const auto pill = row.withWidth(8).reduced(0, 5);
            if (!muted && intensity > 0.01f && lvl > 0.05f)
            {
                g.setColour(colourOf(t).withAlpha(juce::jmin(0.38f, lvl * 0.34f * intensity)));
                g.fillRoundedRectangle(pill.expanded(4.0f + lvl * 3.0f, 2.0f), 7.0f);
            }
            g.setColour(muted ? kCell : colourOf(t).brighter(lvl * 0.25f * intensity));
            g.fillRoundedRectangle(pill, 4);
            Icons::trackRole(g, { row.getX() + 15.0f, row.getY() + 7.0f, 18.0f, 18.0f }, t, muted ? kDim : colourOf(t), session.looperRig(t));
            text(g, session.mixer(t).name, row.withTrimmedLeft(38).withTrimmedBottom(cellH * 0.36f), 22, muted ? kDim : kText, juce::Justification::centredLeft, true);
            if (muted)
                Icons::muteSpeaker(g, { row.getX() + 18.0f, row.getY() + cellH * 0.56f, 18.0f, 16.0f }, kRecord.withAlpha(0.85f));
            else
                text(g, displayName(groove.tracks[(size_t) t].sound), row.withTrimmedLeft(18).withTrimmedTop(cellH * 0.54f).withTrimmedRight(8), 15, kDim);
        }
    }

    void CouchView::paintSteps(juce::Graphics& g, Area area)
    {
        const float intensity = couch.visualIntensity();
        const auto& groove = session.getGroove();
        const auto& p = groove.scenes[(size_t) session.getScene()].patterns[(size_t) couch.track()];
        const auto colour = colourOf(couch.track());
        const auto trackColour = colour;
        const int page = couch.cursorStep() / kStepsPerBar, pages = p.steps / kStepsPerBar;

        auto top = area.removeFromTop(44);
        paintButton(g, Button::LB, top.getX(), top.getCentreY());
        Icons::trackRole(g, { top.getX() + 46.0f, top.getCentreY() - 10.0f, 20.0f, 20.0f }, couch.track(), colour, session.looperRig(couch.track()));
        text(g, session.mixer(couch.track()).name, top.withTrimmedLeft(72).withWidth(106), 27, colour, juce::Justification::centredLeft, true);
        paintButton(g, Button::RB, top.getX() + 180, top.getCentreY());
        text(g, displayName(groove.tracks[(size_t) couch.track()].sound), top.withTrimmedLeft(236).withWidth(222), 20, kDim);
        grooveButton(g, top.withTrimmedLeft(475).withWidth(138).reduced(0, 3));
        if (!couch.isDrums())
        {
            const auto oct = top.withTrimmedLeft(625).withWidth(146).reduced(0, 3);
            g.setColour(kPanel);
            g.fillRoundedRectangle(oct, 9);
            Icons::chevron(g, oct.withWidth(32), false, kLeaf, 2.2f);
            Icons::chevron(g, oct.withLeft(oct.getRight() - 32), true, kLeaf, 2.2f);
            text(g, "Oct " + couch.partOctaveLabel(), oct.reduced(30, 0), 19, kLeaf, juce::Justification::centred, true);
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
            Icons::chevron(g, box.withWidth(40), false, kLeaf, 2.4f);
            Icons::chevron(g, box.withLeft(box.getRight() - 40), true, kLeaf, 2.4f);
            text(g, name, box.reduced(40, 0), 19, kText, juce::Justification::centred, true);
            targets.push_back({ box, [this, length, box, pages, page](Point pt, bool right)
            {
                const int by = right || pt.x < box.getCentreX() ? -1 : 1;
                if (length) couch.resizePattern(by);
                else if (couch.isOverview()) couch.selectBar((page + pages + by) % pages);
                else couch.step = (page + pages + by) % pages * kStepsPerBar;
            } });
        };
        nav(783, "Length  " + juce::String(pages) + (pages == 1 ? " bar" : " bars"), true);
        nav(991, "Bar   " + juce::String(page + 1) + " / " + juce::String(pages), false);
        if (couch.isOverview())
            return paintOverview(g, area.withTrimmedTop(8), p, colour);

        const int columns = std::min(pages, 16);
        const int lines = (pages + columns - 1) / columns;
        const float lineHeight = lines == 1 ? 46.f : 28.f;
        const float mapWidth = std::min(576.f, (float) columns * 82.f);
        const auto strip = area.removeFromBottom(14 + lineHeight * (float) lines).withTrimmedTop(10);
        const auto overview = strip.withLeft(strip.getRight() - mapWidth);
        // The rows round the cursor: every pad of a kit, or the notes of the key.
        constexpr int rows = 12;
        std::array<int, rows> pitches {};
        if (couch.isDrums())
        {
            const int lowest = juce::jlimit(0, kDrumRows - rows, couch.cursorPitch() - kFirstDrumNote - rows / 2);
            for (int r = 0; r < rows; ++r)
                pitches[(size_t) r] = kFirstDrumNote + lowest + rows - 1 - r;
        }
        else
        {
            std::vector<int> scale;
            for (int n = 0; n < 128; ++n)
                if (couch.advanced || groove.sceneKey(session.getScene()).contains(n) || n == couch.cursorPitch())
                    scale.push_back(n);
            const int index = (int) (std::find(scale.begin(), scale.end(), couch.cursorPitch()) - scale.begin());
            const int first = juce::jlimit(0, (int) scale.size() - rows, index - rows / 2);
            for (int r = 0; r < rows; ++r)
                pitches[(size_t) r] = scale[(size_t) (first + rows - 1 - r)];
        }

        const float left = 124, cellW = (area.getWidth() - left) / kStepsPerBar, cellH = (area.getHeight() - 8) / rows;
        const auto pos = session.position();
        const double step = pos.scene == session.getScene() ? pos.elapsed : -1;
        const int playingStep = step < 0 ? -1 : (int) std::fmod(step, p.steps);
        const int liveBar = playingStep < 0 ? -1 : playingStep / kStepsPerBar;
        const float tileWidth = mapWidth / (float) columns;
        const auto tile = [&](int bar)
        {
            return Area(overview.getX() + (float) (bar % columns) * tileWidth,
                        overview.getY() + (float) (bar / columns) * lineHeight, tileWidth, lineHeight).reduced(2);
        };
        auto legend = strip.withRight(overview.getX() - 12);
        if (legend.getWidth() > 260.0f)
        {
            const Area stepMascot { strip.getX(), strip.getY() - 4.0f, 184.0f, juce::jmax(48.0f, strip.getHeight() + 4.0f) };
            ModeGraphics::paintModeBadgePill(g, stepMascot, couch.isWizard(), reactor, session.isPlaying(),
                                             kPanel, kText, kLeaf, intensity, true);
            targets.push_back({ stepMascot, [this](Point, bool)
            {
                couch.toggleMode();
                couch.say(couch.isWizard() ? "Wizard Mode" : "Goblin Mode");
            } });
            const Area all { stepMascot.getRight() + 12, strip.getCentreY() - 19, 142, 38 };
            g.setColour(kPanel);
            g.fillRoundedRectangle(all, 9);
            paintButton(g, Button::R3, all.getX() + 6, all.getCentreY());
            text(g, "All bars", all.withTrimmedLeft(50), 18, kLeaf, juce::Justification::centredLeft, true);
            targets.push_back({ all, [this](Point, bool) { couch.toggleOverview(); } });
        }
        text(g, "Selected  " + juce::String(page + 1), legend.removeFromRight(116), 16, kText, juce::Justification::centredRight, true);
        if (liveBar >= 0)
            text(g, "Playing  " + juce::String(liveBar + 1), legend, 16, kLeaf, juce::Justification::centredRight, true);
        for (int bar = 0; bar < pages; ++bar)
        {
            const auto box = tile(bar);
            g.setColour(bar == liveBar ? kPanel.interpolatedWith(kLeaf, .25f) : kPanel);
            g.fillRoundedRectangle(box, 4);
            if (bar == page)
            {
                g.setColour(kText);
                g.drawRoundedRectangle(box, 4, 2);
            }
            targets.push_back({ box, [this, bar](Point, bool)
            {
                couch.step = bar * kStepsPerBar + couch.step % kStepsPerBar;
            } });
        }
        int low = 127, high = 0;
        for (const auto& n : p.notes) { low = std::min(low, n.pitch); high = std::max(high, n.pitch); }
        for (const auto& n : p.notes)
        {
            g.setColour(couch.isOutOfKey(n.pitch) ? kRecord : colour);
            for (int at = n.step; at < n.step + n.length;)
            {
                const int bar = at / kStepsPerBar;
                const int end = std::min(n.step + n.length, (bar + 1) * kStepsPerBar);
                const auto box = tile(bar).reduced(3);
                const float unit = box.getWidth() / kStepsPerBar;
                const float y = high == low ? .5f : (float) (high - n.pitch) / (float) (high - low);
                g.fillRect(box.getX() + unit * (float) (at % kStepsPerBar), box.getY() + y * (box.getHeight() - 2),
                           std::max(1.f, unit * (float) (end - at) - .6f), 2.f);
                at = end;
            }
        }
        if (liveBar >= 0)
        {
            const auto box = tile(liveBar).reduced(3);
            g.setColour(kLeaf);
            g.fillRect(box.getX() + box.getWidth() * (float) std::fmod(step, kStepsPerBar) / kStepsPerBar,
                       box.getY(), 1.8f, box.getHeight());
        }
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
                const auto noteRect = cellAt(from, r, to - from);
                const auto colour = couch.isOutOfKey(n.pitch) ? kRecord : trackColour;
                if (sounding && intensity > 0.01f)
                {
                    g.setColour(colour.withAlpha(juce::jmin(0.45f, 0.30f * intensity)));
                    g.fillRoundedRectangle(noteRect.expanded(3.0f, 2.5f), 8.5f);
                }
                g.setColour(sounding ? colour.brighter(0.7f) : colour.withMultipliedAlpha(n.velocity > 110 ? 1.0f : n.velocity > 70 ? 0.72f : 0.4f));
                g.fillRoundedRectangle(noteRect, 6);
            }
            if (here)
            {
                const auto* n = p.covering(couch.cursorStep(), pitch);
                const int from = n != nullptr ? juce::jmax(n->step, page * kStepsPerBar) : couch.cursorStep();
                const int length = n != nullptr ? juce::jmin(n->step + n->length, (page + 1) * kStepsPerBar) - from : 1;
                drawCursor(g, cellAt(from, r, length), 6, kText, kLeaf, intensity, reactor.kickPulse);
            }
        }
        if (const auto done = (float) couch.clearProgress(); done > 0.25f)
        {
            g.setColour(kRecord);
            g.fillRoundedRectangle(area.getX() + left, area.getY() - 2, (area.getWidth() - left) * done, 6, 3);
        }
    }

    /** Every bar of the pattern at once, with the playhead running through. Notes outside the key are red and named. */
    void CouchView::paintOverview(juce::Graphics& g, Area area, const Pattern& p, juce::Colour colour)
    {
        const auto pos = session.position();
        const double now = pos.elapsed >= 0 && pos.scene == session.getScene() ? std::fmod(pos.elapsed, (double) p.steps) : -1.0;
        const auto* selected = couch.selectedNote();
        const auto sounding = [now](const Note& n) { return now >= n.step && now < n.step + n.length; };

        auto foot = area.removeFromBottom(46).withTrimmedTop(8);
        const Area close { foot.getX(), foot.getY(), 142, 38 };
        g.setColour(kPanel);
        g.fillRoundedRectangle(close, 9);
        paintButton(g, Button::R3, close.getX() + 6, close.getCentreY());
        text(g, "Close up", close.withTrimmedLeft(50), 18, kLeaf, juce::Justification::centredLeft, true);
        targets.push_back({ close, [this](Point, bool) { couch.toggleOverview(); } });
        Icons::thumbstick(g, { foot.getX() + 154, foot.getY() + 5, 28, 28 }, false, kDim, kLeaf);
        text(g, "Bar", foot.withTrimmedLeft(188).withWidth(40), 18, kText);
        const auto name = [&](const Note& n) { return pitchName(couch, n.pitch) + (couch.isOutOfKey(n.pitch) ? "  off-key" : ""); };
        if (selected != nullptr)
            text(g, name(*selected) + "   bar " + juce::String(selected->step / kStepsPerBar + 1) + ", step " + juce::String(selected->step % kStepsPerBar + 1),
                 foot.withTrimmedLeft(248).withWidth(330), 18, couch.isOutOfKey(selected->pitch) ? kRecord : kText, juce::Justification::centredLeft, true);
        juce::StringArray heard;
        int wrong = 0;
        for (const auto& n : p.notes)
        {
            if (sounding(n) && heard.size() < 4) heard.add(pitchName(couch, n.pitch));
            if (couch.isOutOfKey(n.pitch)) ++wrong;
        }
        if (now >= 0)
            text(g, "Playing   " + heard.joinIntoString("  "), foot.withTrimmedLeft(590).withWidth(370), 18, kLeaf, juce::Justification::centredLeft, true);
        if (!couch.isDrums())
            text(g, wrong == 0 ? juce::String("All in key") : juce::String(wrong) + " off-key", foot, 18, wrong == 0 ? kDim : kRecord, juce::Justification::centredRight, true);

        const int bars = p.steps / kStepsPerBar;
        const int perLine = Couch::barsPerLine(bars);
        const int lines = (bars + perLine - 1) / perLine, lineSteps = perLine * kStepsPerBar;
        const float lineH = area.getHeight() / (float) lines, unit = area.getWidth() / (float) lineSteps;

        // The pitches used and one either side, and at least an octave.
        int low = 127, high = 0;
        for (const auto& n : p.notes) { low = juce::jmin(low, n.pitch); high = juce::jmax(high, n.pitch); }
        if (couch.isDrums()) { low = kFirstDrumNote; high = kFirstDrumNote + kDrumRows - 1; }
        else if (p.notes.empty()) { low = juce::jmin(115, couch.cursorPitch()); high = low + 12; }
        else
        {
            low = juce::jmax(0, low - 1);
            high = juce::jmin(127, high + 1);
            if (high - low < 12) { low = juce::jlimit(0, 115, (low + high) / 2 - 6); high = low + 12; }
        }
        const int range = high - low + 1;

        for (int line = 0; line < lines; ++line)
        {
            const auto box = Area(area.getX(), area.getY() + (float) line * lineH, area.getWidth(), lineH).reduced(0, 3);
            const float rowH = box.getHeight() / (float) range;
            const int first = line * lineSteps, last = juce::jmin(first + lineSteps, p.steps);
            const auto rowY = [&](int pitch) { return box.getY() + (float) (high - pitch) * rowH; };
            for (int bar = first / kStepsPerBar; bar < last / kStepsPerBar; ++bar)
            {
                const auto cell = Area(box.getX() + (float) (bar * kStepsPerBar - first) * unit, box.getY(), unit * kStepsPerBar, box.getHeight()).reduced(1.5f, 0);
                const bool live = now >= 0 && (int) now / kStepsPerBar == bar;
                g.setColour(live ? kPanel.interpolatedWith(kLeaf, 0.14f) : kPanel);
                g.fillRoundedRectangle(cell, 5);
                g.setColour(kCell.withAlpha(0.8f));
                for (int beat = 1; beat < 4; ++beat)
                    g.fillRect(cell.getX() + (float) (beat * kStepsPerBeat) * unit, cell.getY(), 1.0f, cell.getHeight());
                if (bar == couch.cursorStep() / kStepsPerBar)
                {
                    g.setColour(kText.withAlpha(0.75f));
                    g.drawRoundedRectangle(cell.reduced(1), 5, 2);
                }
            }
            // The key's root, to read heights against.
            const auto width = (float) (last - first) * unit;
            if (!couch.isDrums())
                for (int pitch = low; pitch <= high; ++pitch)
                    if (session.getGroove().sceneKey(session.getScene()).isRoot(pitch))
                    {
                        g.setColour(colour.withAlpha(0.13f));
                        g.fillRect(box.getX(), rowY(pitch), width, rowH);
                    }
            for (int bar = first / kStepsPerBar; bar < last / kStepsPerBar; ++bar)
                text(g, juce::String(bar + 1), Area(box.getX() + (float) (bar * kStepsPerBar - first) * unit + 7, box.getY() + 3, 30, 15), 13, now >= 0 && (int) now / kStepsPerBar == bar ? kLeaf : kDim, juce::Justification::centredLeft, true);

            targets.push_back({ box.withWidth(width), [this, box, unit, rowH, first, high](Point pt, bool right)
            {
                const double at = first + (pt.x - box.getX()) / unit;
                const int pitch = high - (int) ((pt.y - box.getY()) / rowH);
                // The nearest note within a finger's width.
                const Note* best = nullptr;
                double nearest = 18.0;
                for (const auto& n : couch.pattern().notes)
                {
                    const double across = juce::jmax(0.0, n.step - at, at - (n.step + n.length)) * unit;
                    const double away = across + std::abs(n.pitch - pitch) * rowH;
                    if (away < nearest) { nearest = away; best = &n; }
                }
                if (best == nullptr) return couch.selectBar((int) at / kStepsPerBar);
                const auto note = *best;
                couch.selectNote(note);
                if (right) couch.removeSelected();
                else couch.preview(note.pitch, note.velocity);
            } });

            for (const auto& n : p.notes)
            {
                const int from = juce::jmax(n.step, first), to = juce::jmin(n.step + n.length, last);
                if (from >= to) continue;
                const float tall = juce::jmax(4.0f, rowH - 1.0f);
                const auto note = Area(box.getX() + (float) (from - first) * unit, rowY(n.pitch) + (rowH - tall) / 2, (float) (to - from) * unit, tall).reduced(1, 0);
                const bool off = couch.isOutOfKey(n.pitch), playing = sounding(n);
                const auto shade = off ? kRecord : colour;
                if (playing)
                {
                    g.setColour((off ? kRecord : kLeaf).withAlpha(0.4f));
                    g.fillRoundedRectangle(note.expanded(5), 7);
                }
                g.setColour(playing ? (off ? kRecord.brighter(0.5f) : kLeaf) : shade.withMultipliedAlpha(n.velocity > 70 ? 1.0f : 0.6f));
                g.fillRoundedRectangle(note, juce::jmin(4.0f, tall / 2));
                const bool chosen = selected != nullptr && selected->step == n.step && selected->pitch == n.pitch;
                if (chosen)
                {
                    g.setColour(kText);
                    g.drawRoundedRectangle(note.expanded(3), 5, 2);
                }
                if (off || playing || chosen)   // named above the note, or below at the top edge
                {
                    const float y = note.getY() - 19 < box.getY() ? note.getBottom() + 3 : note.getY() - 19;
                    const float x = juce::jlimit(box.getX(), box.getRight() - 64, note.getCentreX() - 32);
                    text(g, pitchName(couch, n.pitch), { x, y, 64, 16 }, 14, off ? kRecord.brighter(0.4f) : playing ? kLeaf : kText, juce::Justification::centred, true);
                }
            }
            if (now >= first && now < last)
            {
                const float x = box.getX() + (float) (now - first) * unit;
                g.setColour(kText.withAlpha(0.18f));
                g.fillRect(x - 4, box.getY(), 8.0f, box.getHeight());
                g.setColour(kText);
                g.fillRect(x - 1.25f, box.getY() - 2, 2.5f, box.getHeight() + 4);
            }
        }
        if (p.notes.empty())
            text(g, "No notes yet", area, 22, kDim, juce::Justification::centred);
    }

    void CouchView::paintJam(juce::Graphics& g, Area area)
    {
        const float intensity = couch.visualIntensity();
        const auto colour = colourOf(couch.track());
        auto top = area.removeFromTop(60);
        paintButton(g, Button::LB, top.getX(), top.getCentreY());
        Icons::trackRole(g, { top.getX() + 46.0f, top.getCentreY() - 10.0f, 20.0f, 20.0f }, couch.track(), colour, session.looperRig(couch.track()));
        text(g, session.mixer(couch.track()).name, top.withTrimmedLeft(72).withWidth(106), 27, colour, juce::Justification::centredLeft, true);
        paintButton(g, Button::RB, top.getX() + 180, top.getCentreY());
        text(g, displayName(session.getGroove().tracks[(size_t) couch.track()].sound), top.withTrimmedLeft(236).withWidth(330), 20, kDim);
        // Prominent clickable Record pill (workaround for R3 on Jam when using the right-stick pointer)
        const Area recBtn { top.getRight() - 164.0f, top.getCentreY() - 19.0f, 164.0f, 38.0f };
        const bool recOn = couch.isRecording();
        g.setColour(recOn ? kRecord.withAlpha(0.85f + 0.15f * reactor.kickPulse) : kPanel);
        g.fillRoundedRectangle(recBtn, 11.0f);
        g.setColour(recOn ? kRecord.brighter(0.25f) : kRecord.withAlpha(0.55f));
        g.drawRoundedRectangle(recBtn, 11.0f, 1.5f);
        Icons::transportState(g, { recBtn.getX() + 12.0f, recBtn.getCentreY() - 7.5f, 15.0f, 15.0f }, true, true, recOn ? kText : kRecord);
        text(g, recOn ? "Stop Rec" : "Record", recBtn.withTrimmedLeft(32.0f), 19.0f, recOn ? kText : kText.withAlpha(0.9f), juce::Justification::centredLeft, true);
        targets.push_back({ recBtn, [this](Point, bool) { couch.toggleRecording(); } });

        const Area tipArea = top.withTrimmedRight(176.0f);
        const auto octave = (couch.jamOctave() > 0 ? "+" : "") + juce::String(couch.jamOctave());
        if (recOn)
        {
            const auto recLabel = (couch.isDrums() ? juce::String() : "Octave " + octave + "   /   ") + "Scene " + juce::String(session.getScene() + 1) + " live capture";
            text(g, recLabel, tipArea, 19, kRecord, juce::Justification::centredRight, true);
        }
        else
        {
            const juce::String tip = couch.isDrums() ? juce::String("More pads") : "Octave " + octave;
            const float tw = juce::GlyphArrangement::getStringWidth(font(20), tip);
            Icons::thumbstick(g, { tipArea.getRight() - tw - 44.0f, tipArea.getCentreY() - 14.0f, 28.0f, 28.0f }, false, kDim, kLeaf);
            text(g, tip, tipArea, 20, kDim, juce::Justification::centredRight);
        }

        // Subtle psychedelic stereo Lissajous & harmonic lotus behind the Jam centre rail
        paintJamMandala(g, area.getCentre(), colour, kLeaf, reactor,
                        session.getEngine().getMasterAnalysis().getScope(), intensity);

        // Live animated pixel Goblin Drummer or Bong Wizard jamming right above the center bar rail!
        const Area jamMascot { area.getCentreX() - 72.0f, area.getY() - 6.0f, 144.0f, 96.0f };
        ModeGraphics::paintMascotScene(g, jamMascot, couch.isWizard(), reactor,
                                       session.isPlaying() || reactor.energy > 0.04f,
                                       kLeaf, juce::jmax(0.75f, intensity), 3.0f);
        targets.push_back({ jamMascot, [this](Point, bool)
        {
            couch.toggleMode();
            couch.say(couch.isWizard() ? "Wizard Mode" : "Goblin Mode");
        } });

        // Laid out as they are on the controller: a diamond for each thumb.
        const float size = kJamPad, reach = kJamReach;
        const auto glow = couch.jamGlow();
        const juce::Point<float> middles[2] { { area.getX() + 290, area.getCentreY() }, { area.getRight() - 290, area.getCentreY() } };
        const juce::Point<float> offsets[8] { { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 0 } };
        fx.paintRipples(g, intensity);
        for (int i = 0; i < 8; ++i)
        {
            const auto centre = middles[i / 4] + offsets[i] * reach;
            const auto pad = Area(size, size).withCentre(centre);
            buttonTarget(pad, Couch::kJamButtons[(size_t) i]);
            const bool down = couch.isJamPadDown(i) || couch.midiDown(couch.jamPitch(i));
            if (down && intensity > 0.01f)
            {
                g.setColour(colour.withAlpha(juce::jmin(0.45f, 0.34f * intensity)));
                g.fillRoundedRectangle(pad.expanded(8.0f), 36.0f);
            }
            // The loop plays this pad's note: filled like a held pad, less so for another octave's.
            const auto& playing = glow[(size_t) i];
            const bool lit = !down && playing.level > 0;
            const float strength = playing.level * (playing.octaves == 0 ? 1.0f : 0.5f);
            if (lit)
            {
                g.setColour(kLeaf.withAlpha(0.30f * strength));
                g.fillRoundedRectangle(pad.expanded(7.0f), 34.0f);
            }
            g.setColour(down ? colour.brighter(0.4f) : lit ? colour.withAlpha(0.25f + 0.65f * strength)
                             : colour.withAlpha(0.22f + 0.06f * reactor.energy * intensity));
            g.fillRoundedRectangle(pad, 30);
            g.setColour(lit ? kLeaf : colour);
            g.drawRoundedRectangle(pad, 30, lit ? 4.0f : 3.0f);
            if (lit && playing.octaves != 0)
                text(g, (playing.octaves > 0 ? "+" : "") + juce::String(playing.octaves) + " oct",
                     pad.withHeight(24).translated(0, 8), 15, kText, juce::Justification::centred, true);
            if (intensity > 0.01f)
                ModeGraphics::paintButtonSlime(g, pad.reduced(16.0f, 0.0f), couch.isWizard(), colour,
                                               reactor.clock, intensity, down ? 0.9f : reactor.kickPulse, down ? 13.0f : 9.0f, 2);
            text(g, pitchName(couch, couch.jamPitch(i)), pad.reduced(8).withTrimmedBottom(26), 24, down || (lit && strength > 0.6f) ? kBack : kText, juce::Justification::centred, true);
            const auto b = Couch::kJamButtons[(size_t) i];
            const float w = i < 4 ? 28.0f : pads.label(b).length() == 1 ? 28.0f : 60.0f;
            paintButton(g, b, centre.x - w / 2, centre.y + 30);
        }
        paintJamNotes(g, area.withTop(area.getBottom() - 56.0f), colour);
        const auto pos = session.position();
        const double step = pos.elapsed;
        const int length = session.getGroove().scenes[(size_t) pos.scene].patterns[(size_t) couch.track()].steps;
        const float fraction = step < 0 ? 0.f : (float) (std::fmod(step, length) / length);
        const int bars = length / kStepsPerBar;
        const auto centre = area.getCentre();
        const Area rail(centre.x - 98, centre.y - 76, 196, 24);
        text(g, "Bar " + juce::String(1 + (int) (fraction * bars)) + " / " + juce::String(bars),
             rail.translated(0, -44).withHeight(34), 25, colour, juce::Justification::centred, true);
        g.setColour(kCell);
        g.fillRoundedRectangle(rail, 5);
        g.setColour(colour);
        g.fillRect(rail.withWidth(rail.getWidth() * fraction));
        for (int bar = 1; bar < bars; ++bar)
        {
            g.setColour(kBack);
            g.fillRect(rail.getX() + rail.getWidth() * bar / bars, rail.getY(), 1.f, rail.getHeight());
        }
        g.setColour(kText);
        g.fillRect(rail.getX() + rail.getWidth() * fraction, rail.getY() - 4, 3.f, 32.f);
        for (int by : { -1, 1 })
        {
            const auto box = rail.withSizeKeepingCentre(88, 44).translated(53.f * by, 132);
            g.setColour(kPanel);
            g.fillRoundedRectangle(box, 9);
            text(g, by < 0 ? "- bar" : "+ bar", box, 21, kText, juce::Justification::centred);
            targets.push_back({ box, [this, by](Point, bool) { couch.resizePattern(by); } });
        }
        Icons::thumbstick(g, { centre.x - 14.0f, rail.getY() + 178.0f, 28.0f, 28.0f }, true, kDim, colour);
        for (int beat = 0; beat < 4; ++beat)
        {
            const bool lit = step >= 0 && (int) std::fmod(step, 16.0) / 4 == beat;
            const auto dot = Area(26, 26).withCentre({ area.getCentreX() - 60 + (float) beat * 40, area.getCentreY() });
            if (lit && intensity > 0.01f)
            {
                const float expand = 4.0f + reactor.kickPulse * 6.0f * intensity;
                g.setColour(kLeaf.withAlpha(juce::jmin(0.42f, (0.24f + 0.16f * reactor.kickPulse) * intensity)));
                g.fillEllipse(dot.expanded(expand));
            }
            g.setColour(lit ? kLeaf : kCell);
            g.fillEllipse(dot);
        }
    }

    /** The loop's notes under the pads, with those being recorded growing in red as they're played. */
    void CouchView::paintJamNotes(juce::Graphics& g, Area strip, juce::Colour colour)
    {
        const auto pos = session.position();
        const auto& p = session.getGroove().scenes[(size_t) pos.scene].patterns[(size_t) couch.track()];
        const auto fresh = couch.notesBeingRecorded(pos.scene);
        // Up to four bars at once. A longer loop turns the page with the playhead.
        const double now = pos.elapsed < 0 ? -1.0 : std::fmod(pos.elapsed, (double) p.steps);
        constexpr int pageSteps = 4 * kStepsPerBar;
        const int first = now < 0 ? 0 : (int) now / pageSteps * pageSteps;
        const int shown = juce::jmin(pageSteps, p.steps - first);
        const float unit = strip.getWidth() / (float) shown;
        for (int at = 0; at < shown; at += kStepsPerBeat)
        {
            const bool bar = at % kStepsPerBar == 0;
            const Area beat(strip.getX() + (float) at * unit, strip.getY(), unit * (float) juce::jmin(kStepsPerBeat, shown - at), strip.getHeight());
            g.setColour(bar ? kCell : kPanel);
            g.fillRoundedRectangle(beat.reduced(1.0f, 0.0f), 4.0f);
            if (bar)
                text(g, juce::String((first + at) / kStepsPerBar + 1), beat.reduced(5, 2).withHeight(14), 12, kDim);
        }

        // Pitches fill the height, but never fewer than an octave of them, so the first notes don't jump about.
        int low = 127, high = 0;
        const auto measure = [&](const std::vector<Note>& notes)
        {
            for (const auto& n : notes) { low = juce::jmin(low, n.pitch); high = juce::jmax(high, n.pitch); }
        };
        measure(p.notes);
        measure(fresh);
        if (couch.isDrums()) { low = kFirstDrumNote; high = kFirstDrumNote + kDrumRows - 1; }
        else if (high - low < 12) { low = juce::jmax(0, (low + high) / 2 - 6); high = low + 12; }
        const auto inside = strip.reduced(0, 4);
        const float tall = juce::jmax(4.0f, inside.getHeight() / (float) (high - low + 1));
        const auto place = [&](const Note& n)
        {
            const int from = juce::jmax(n.step, first), to = juce::jmin(n.step + n.length, first + shown);
            const float y = inside.getY() + (inside.getHeight() - tall) * (float) (high - n.pitch) / (float) (high - low);
            return Area(strip.getX() + (float) (from - first) * unit, y, juce::jmax(0.0f, (float) (to - from) * unit), tall).reduced(1.0f, 0.0f);
        };
        for (const auto& n : p.notes)
            if (const auto box = place(n); box.getWidth() > 0)
            {
                const bool sounding = now >= n.step && now < n.step + n.length;
                g.setColour(sounding ? kLeaf : colour.withAlpha(n.velocity > 70 ? 0.95f : 0.55f));
                g.fillRoundedRectangle(sounding ? box.expanded(1.0f) : box, 2.0f);
            }
        for (const auto& n : fresh)
            if (const auto box = place(n); box.getWidth() > 0)
            {
                g.setColour(kRecord.withAlpha(0.35f));
                g.fillRoundedRectangle(box.expanded(4.0f), 5.0f);
                g.setColour(kRecord.brighter(0.3f));
                g.fillRoundedRectangle(box.expanded(1.0f), 2.0f);
            }
        if (p.notes.empty() && fresh.empty())
            text(g, couch.isRecording() ? "Play a pad to add notes" : "Record, then play pads to fill this loop", strip, 16, kDim, juce::Justification::centred);
        if (now >= 0)
        {
            g.setColour(couch.isRecording() ? kRecord : kText);
            g.fillRect(strip.getX() + (float) (now - first) * unit - 1.0f, strip.getY() - 3, 2.5f, strip.getHeight() + 6);
        }
    }

    void CouchView::paintAuto(juce::Graphics& g, Area area)
    {
        const float intensity = couch.visualIntensity();
        const int track = couch.track();
        const auto colour = colourOf(track);
        const auto& groove = session.getGroove();
        const int slot = couch.autoScene();
        const auto& pattern = groove.scenes[(size_t) slot].patterns[(size_t) track];
        const auto pos = session.position();
        const double playhead = session.isPlaying() && pos.scene == slot ? std::fmod(pos.step, (double) pattern.steps) : -1.0;

        // The track, the scene, and whether moves are being recorded.
        auto top = area.removeFromTop(92).reduced(0, 6);
        g.setColour(kPanel);
        g.fillRoundedRectangle(top, 16);
        const auto& spec = kThemeSpecs[(size_t) juce::jlimit(0, (int) kThemeSpecs.size() - 1, couch.theme())];
        ModeGraphics::paintGlintingBorder(g, top, 16.0f, couch.isWizard(), colour, juce::Colour(spec.prism),
                                          reactor.clock, intensity, reactor.kickPulse, 1.7f, 0.42f);
        paintButton(g, Button::LB, top.getX() + 18, top.getCentreY());
        Icons::trackRole(g, { top.getX() + 60.0f, top.getCentreY() - 10.0f, 19.0f, 19.0f }, track, colour, session.looperRig(track));
        text(g, session.mixer(track).name, top.withTrimmedLeft(84).withWidth(150), 26, colour, juce::Justification::centredLeft, true);
        paintButton(g, Button::RB, top.getX() + 240, top.getCentreY());
        text(g, displayName(groove.tracks[(size_t) track].sound), top.withTrimmedLeft(280).withTrimmedBottom(34).withWidth(420), 28, kText, juce::Justification::centredLeft, true);
        text(g, "Scene " + juce::String(slot + 1) + "   /   " + juce::String(pattern.steps / kStepsPerBar) + (pattern.steps > kStepsPerBar ? " bars" : " bar")
                + (couch.isAdvanced() ? "   /   Left and right choose the control" : "   /   Wizard Mode unlocks custom stick routing"),
             top.withTrimmedLeft(280).withTrimmedTop(46).withWidth(560), 18, kDim);
        const bool rolling = couch.isAutoArmed() && session.isPlaying();
        const auto state = couch.isAutoArmed() ? (rolling ? juce::String("Recording") : juce::String("Armed  /  Start to play")) : juce::String("Y to record");
        const auto badge = top.withLeft(top.getRight() - 250).reduced(16, 18);
        g.setColour(couch.isAutoArmed() ? kRecord.withAlpha(rolling ? .85f + .15f * reactor.kickPulse : .45f) : kCell);
        g.fillRoundedRectangle(badge, 12);
        text(g, state, badge, 20, couch.isAutoArmed() ? kText : kDim, juce::Justification::centred, true);
        buttonTarget(badge, Button::Y);

        // One row per stick direction: the stick, its control, the value, and the scene's recorded lane.
        area.removeFromTop(6);
        const float rowH = area.getHeight() / (float) Couch::kAxes;
        for (int a = 0; a < Couch::kAxes; ++a)
        {
            const auto row = Area(area.getX(), area.getY() + rowH * (float) a, area.getWidth(), rowH).reduced(0, 5);
            const bool here = couch.autoRow() == a;
            const bool touched = couch.isAxisTouched(a);
            const auto name = couch.axisControl(a);
            const auto control = name.isEmpty() ? std::nullopt : session.control(track, name);
            g.setColour(here ? kPanel.brighter(.12f) : kPanel);
            g.fillRoundedRectangle(row, 14);
            if (here)
            {
                g.setColour(colour.withAlpha(.8f));
                g.drawRoundedRectangle(row.reduced(1), 14, 2);
            }
            targets.push_back({ row, [this, a](Point, bool right)
            {
                couch.autoCursor = a;
                if (right) hold(Button::X);
            } });

            // The stick: a ring with a dot showing how far it's pushed, across or up and down.
            const bool across = a % 2 == 0;
            const auto ring = Area(row.getX() + 14, row.getCentreY() - 30, 60, 60);
            g.setColour(kBack);
            g.fillEllipse(ring);
            g.setColour(touched ? colour : kDim.withAlpha(.5f));
            g.drawEllipse(ring.reduced(2), 2);
            g.setColour(kDim.withAlpha(.35f));
            if (across) g.drawLine(ring.getX() + 10, ring.getCentreY(), ring.getRight() - 10, ring.getCentreY(), 2);
            else        g.drawLine(ring.getCentreX(), ring.getY() + 10, ring.getCentreX(), ring.getBottom() - 10, 2);
            const float push = couch.stickPush(a) * 18.f;
            const juce::Point<float> dot { ring.getCentreX() + (across ? push : 0.f), ring.getCentreY() - (across ? 0.f : push) };
            g.setColour(touched ? colour : kDim);
            g.fillEllipse(dot.x - 8, dot.y - 8, 16, 16);
            text(g, a < 2 ? "L" : "R", ring.withSizeKeepingCentre(20, 20).translated(across ? 0.f : 18.f, across ? -20.f : 0.f), 13, kDim, juce::Justification::centred, true);

            const auto words = Area(row.getX() + 90, row.getY(), 260, row.getHeight());
            text(g, Couch::axisName(a), words.withTrimmedBottom(row.getHeight() / 2).withTrimmedTop(8), 16, kDim, juce::Justification::bottomLeft);
            text(g, name.isEmpty() ? juce::String("Nothing to move") : name, words.withTrimmedTop(row.getHeight() / 2).withTrimmedBottom(6), 24,
                 here || touched ? kText : kDim.brighter(.2f), juce::Justification::topLeft, true);

            // The value now, as a bar.
            const auto meter = Area(row.getX() + 360, row.getCentreY() - 9, 170, 18);
            g.setColour(kCell);
            g.fillRoundedRectangle(meter, 6);
            if (control)
            {
                g.setColour(colour.withAlpha(touched ? 1.f : .75f));
                g.fillRoundedRectangle(meter.withWidth(juce::jmax(6.f, meter.getWidth() * juce::jlimit(0.f, 1.f, control->get()))), 6);
                text(g, control->text(), Area(meter.getRight() + 8, row.getY(), 100, row.getHeight()), 17, kDim, juce::Justification::centredLeft);
            }

            // The recorded lane across the pattern's steps, with the playhead.
            const auto lane = Area(row.getX() + 646, row.getY() + 12, row.getRight() - 14 - (row.getX() + 646), row.getHeight() - 24);
            g.setColour(kBack);
            g.fillRoundedRectangle(lane, 9);
            const auto found = pattern.automation.find(name);
            const int steps = pattern.steps;
            const float stepW = lane.getWidth() / (float) steps;
            for (int i = 0; i < steps; i += kStepsPerBar)
            {
                g.setColour(kCell);
                g.fillRect(lane.getX() + stepW * (float) i, lane.getY() + 4, 1.f, lane.getHeight() - 8);
            }
            if (found != pattern.automation.end())
            {
                juce::Path curve;
                bool drawing = false;
                for (int i = 0; i < steps; ++i)
                {
                    const float v = pattern.automated(name, i + .5);
                    const float x = lane.getX() + stepW * ((float) i + .5f), y = lane.getBottom() - 6 - v * (lane.getHeight() - 12);
                    if (v < 0) { drawing = false; continue; }
                    if (drawing) curve.lineTo(x, y);
                    else curve.startNewSubPath(x, y);
                    drawing = true;
                }
                g.setColour(colour);
                g.strokePath(curve, juce::PathStrokeType(2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            else text(g, "Nothing recorded", lane, 15, kDim.withAlpha(.6f), juce::Justification::centred);
            if (playhead >= 0)
            {
                g.setColour((couch.isAutoArmed() && touched ? kRecord : kText).withAlpha(.85f));
                g.fillRect(lane.getX() + stepW * (float) playhead, lane.getY() + 2, 2.f, lane.getHeight() - 4);
            }
        }
    }

    void CouchView::paintSound(juce::Graphics& g, Area area)
    {
        const float intensity = couch.visualIntensity();
        const auto colour = colourOf(couch.track());
        const auto macros = session.getMacros(couch.track(), couch.isDrums() ? couch.cursorPitch() - kFirstDrumNote : 0, couch.isAdvanced());
        const auto& name = session.getGroove().tracks[(size_t) couch.track()].sound;
        const auto* sound = findSound(name);
        const auto& soundSpec = kThemeSpecs[(size_t) juce::jlimit(0, (int) kThemeSpecs.size() - 1, couch.theme())];
        const juce::Colour auraCol(soundSpec.aura);
        const juce::Colour prismCol(soundSpec.prism);
        const juce::String engineStr = sound != nullptr ? engineOf(*sound) : session.instrumentName(couch.track());
        const auto snap = SynthVisuals::readSnapshot(macros, engineStr, couch.isDrums());

        //----------------------------------------------------------------------
        // 1. HERO SYNTH STAGE: Track/Name + Plain-English Guide + Live OLED Scope + Synth Goblin/Wizard!
        //----------------------------------------------------------------------
        auto top = area.removeFromTop(112).reduced(0, 4);
        g.setColour(kPanel);
        g.fillRoundedRectangle(top, 16);
        ModeGraphics::paintGlintingBorder(g, top, 16.0f, couch.isWizard(), colour, prismCol,
                                          reactor.clock, intensity, reactor.kickPulse, 1.8f, 0.42f);

        // Far-right: Live Animated Synth Goblin Tinkerer or Arcane Synth Wizard Diorama!
        const Area mascotStage = top.withLeft(top.getRight() - 150.0f).reduced(8.0f, 7.0f);
        ModeGraphics::paintSynthMascotScene(g, mascotStage, couch.isWizard(), reactor,
                                            session.isPlaying() || reactor.energy > 0.04f,
                                            colour,
                                            snap.brightness,
                                            juce::jmax(snap.bite, snap.dirt),
                                            juce::jmax(snap.depth, snap.pump, snap.duck),
                                            juce::jmax(snap.echo, snap.reverb),
                                            juce::jmax(0.75f, intensity));
        targets.push_back({ mascotStage, [this](Point, bool)
        {
            couch.toggleMode();
            couch.say(couch.isWizard() ? "Wizard Mode   /   Deep pro studio unlocked"
                                       : "Goblin Mode   /   Couch fun & easy");
        } });

        // Center-right: Live Sculpted OLED Synth Visualizer (Filter curve + Engine wave + ADSR + 16-step strip)
        const auto& pattern = session.getGroove().scenes[(size_t) session.getScene()].patterns[(size_t) couch.track()];
        const auto pos = session.position();
        const int play = pos.scene == session.getScene() && pos.elapsed >= 0 ? (int) std::fmod(pos.elapsed, pattern.steps) : -1;
        const int first = (play < 0 ? couch.cursorStep() % pattern.steps : play) / 16 * 16;
        const Area scopeBox { mascotStage.getX() - 364.0f, top.getY() + 7.0f, 354.0f, top.getHeight() - 14.0f };
        SynthVisuals::paintSynthScope(g, scopeBox, snap, pattern, play, first, couch.isDrums(), couch.cursorPitch(),
                                      reactor, kBack, kCell, kText, kDim, kLeaf, colour, intensity);

        // Left: Track switcher, Sound Title, Engine Pill, and Plain-English Digest Caption!
        const float leftEnd = scopeBox.getX() - 12.0f;
        paintButton(g, Button::LB, top.getX() + 14.0f, top.getY() + 28.0f, 26.0f);
        Icons::trackRole(g, { top.getX() + 50.0f, top.getY() + 19.0f, 18.0f, 18.0f }, couch.track(), colour, session.looperRig(couch.track()));
        text(g, session.mixer(couch.track()).name, { top.getX() + 72.0f, top.getY() + 12.0f, 88.0f, 32.0f }, 22, colour, juce::Justification::centredLeft, true);
        paintButton(g, Button::RB, top.getX() + 162.0f, top.getY() + 28.0f, 26.0f);

        const auto& trackSettings = session.getGroove().tracks[(size_t) couch.track()];
        const bool isRig = couch.hasLooperRigControls();
        const juce::String shownTitle = isRig && trackSettings.looperPreset().isNotEmpty()
            ? trackSettings.looperPreset()
            : displayName(name);
        const Area titleArea { top.getX() + 214.0f, top.getY() + 8.0f, juce::jmax(140.0f, leftEnd - (top.getX() + 318.0f)), 40.0f };
        text(g, shownTitle, titleArea, isRig ? 25 : 30, kText, juce::Justification::centredLeft, true);

        // Crisp colored Engine / Rig tag pill
        const Area engPill { leftEnd - 98.0f, top.getY() + 15.0f, 94.0f, 26.0f };
        g.setColour(colour.withAlpha(0.20f));
        g.fillRoundedRectangle(engPill, 8.0f);
        g.setColour(colour.withAlpha(0.65f));
        g.drawRoundedRectangle(engPill, 8.0f, 1.2f);
        text(g, engineStr, engPill.reduced(5.0f, 0.0f), 14, colour.interpolatedWith(kText, 0.35f), juce::Justification::centred, true);

        // Plain-English Non-Synthesist Guidance Strip right under the title!
        const Area guidePill { top.getX() + 14.0f, top.getY() + 56.0f, leftEnd - (top.getX() + 18.0f), 36.0f };
        g.setColour(kBack.withAlpha(0.72f));
        g.fillRoundedRectangle(guidePill, 10.0f);
        if (couch.soundRow() > 0 && couch.soundRow() <= (int) macros.size())
        {
            const auto& sel = macros[(size_t) couch.soundRow() - 1];
            const auto meta = SynthVisuals::describeControl(sel.name, sel.step);
            const auto gCol = SynthVisuals::groupColour(meta.group, colour, kLeaf, auraCol, prismCol);
            const Area badge = guidePill.withWidth(74.0f).reduced(5.0f, 6.0f);
            g.setColour(gCol.withAlpha(0.26f));
            g.fillRoundedRectangle(badge, 6.0f);
            text(g, meta.shortGroup, badge, 13, gCol.interpolatedWith(kText, 0.3f), juce::Justification::centred, true);
            text(g, sel.name + ":  " + juce::String(meta.hint),
                 guidePill.withTrimmedLeft(82.0f).withTrimmedRight(10.0f), 17, kText.withAlpha(0.92f), juce::Justification::centredLeft, false);
        }
        else if (isRig)
        {
            const auto key = session.getGroove().sceneKey(session.getScene());
            const juce::String keyBadge = juce::String(Scales::rootNames[(size_t) key.root]) + " " + Scales::all[(size_t) key.scale].name;
            const juce::String rigHint = session.looperRig(couch.track()) == LooperRig::Vocal
                ? "Key-locked to " + keyBadge + "   /   Left & Right: vocal rig   /   Y: Looper"
                : "Hachi 6-pedal board   /   Left & Right: 55 rigs   /   Y: Looper";
            text(g, rigHint, guidePill.reduced(12.0f, 0.0f), 16.5f, kDim.brighter(0.2f), juce::Justification::centredLeft);
        }
        else
        {
            const auto bank = sound != nullptr ? sound->category : juce::String("Synth");
            const juce::String line = couch.isDrums()
                ? bank + "   /   " + pitchName(couch, couch.cursorPitch()) + "   (Left / Right picks drum pad)"
                : bank + "   /   D-pad Down to shape sound   /   Hold A to listen";
            text(g, line, guidePill.reduced(12.0f, 0.0f), 17, kDim.brighter(0.15f), juce::Justification::centredLeft);
        }

        // Click title/header to audition (or step pads on drums / step presets on Guitar/Bass/Vocal rig)
        targets.push_back({ { top.getX() + 206.0f, top.getY(), scopeBox.getRight() - (top.getX() + 206.0f), top.getHeight() }, [this, isRig](Point, bool right)
        {
            couch.macroRow = 0;
            if (isRig) { session.stepLooperPreset(couch.track(), right ? -1 : 1); return; }
            hold(!couch.isDrums() ? Button::A : right ? Button::Left : Button::Right);
        } });
        if (couch.isDrums())
            targets.push_back({ guidePill, [this](Point, bool right)
            {
                couch.drumRow = (couch.drumRow + (right ? -1 : 1) + kDrumRows) % kDrumRows;
                hold(Button::A);
            } });

        if (couch.soundRow() == 0)
            drawCursor(g, top, 16, kText, kLeaf, intensity, reactor.kickPulse);

        //----------------------------------------------------------------------
        // 2. GRAPHICAL SYNTH CONTROL CARDS (Purpose-built visual widget per control!)
        //----------------------------------------------------------------------
        area.removeFromTop(6);
        const int columns = macros.size() > 16 ? 3 : 2;
        const int rows = juce::jmax(6, ((int) macros.size() + columns - 1) / columns);
        const float rowH = area.getHeight() / (float) rows, colW = area.getWidth() / (float) columns;
        const bool compact = (columns == 3);

        for (int i = 0; i < (int) macros.size(); ++i)
        {
            const auto& m = macros[(size_t) i];
            const Area row = Area(area.getX() + (float) (i / rows) * colW,
                                  area.getY() + (float) (i % rows) * rowH, colW, rowH).reduced(5.0f, compact ? 3.0f : 4.5f);
            const bool here = couch.soundRow() == i + 1;
            const auto meta = SynthVisuals::describeControl(m.name, m.step);
            const auto gCol = SynthVisuals::groupColour(meta.group, colour, kLeaf, auraCol, prismCol);
            const float amount = juce::jlimit(0.0f, 1.0f, m.get());

            // Card background with subtle category tint when focused
            g.setColour(here ? kPanel.interpolatedWith(gCol, 0.16f) : kPanel);
            g.fillRoundedRectangle(row, compact ? 9.0f : 12.0f);

            // Category left accent bar
            g.setColour(gCol.withAlpha(here ? 0.95f : 0.45f));
            g.fillRoundedRectangle(row.getX() + 3.0f, row.getY() + 6.0f, 3.5f, row.getHeight() - 12.0f, 2.0f);

            // Bespoke graphical mini-visualizer (filter slope, resonance peak, highlighted ADSR, wave, echo, reverb...)
            const float visW = compact ? 42.0f : 62.0f;
            const Area visBox { row.getX() + 11.0f, row.getY() + (compact ? 4.0f : 6.0f), visW, row.getHeight() - (compact ? 8.0f : 12.0f) };
            SynthVisuals::paintControlVisual(g, visBox, meta.kind, amount, reactor, gCol, kBack, kCell, kText, here, snap);

            // Interactive graphical slider track + label + value
            const float valueW = compact ? 74.0f : 92.0f;
            const Area mid = row.withTrimmedLeft(visW + 19.0f).withTrimmedRight(valueW + 10.0f);
            Area bar;
            if (compact)
            {
                const float labelW = juce::jmin(104.0f, mid.getWidth() * 0.46f);
                text(g, m.name, mid.withWidth(labelW), 15.0f, here ? kText : kDim.brighter(0.15f), juce::Justification::centredLeft, true);
                bar = mid.withTrimmedLeft(labelW + 6.0f).withSizeKeepingCentre(mid.getWidth() - labelW - 6.0f, 12.0f);
            }
            else
            {
                const Area topLine = mid.withHeight(row.getHeight() * 0.48f).withTrimmedTop(2.0f);
                text(g, m.name, topLine.withTrimmedRight(56.0f), 19.0f, here ? kText : kText.withAlpha(0.84f), juce::Justification::centredLeft, true);
                text(g, meta.shortGroup, topLine.withLeft(topLine.getRight() - 54.0f), 11.5f, gCol.withAlpha(here ? 0.95f : 0.65f), juce::Justification::centredRight, true);
                bar = Area(mid.getX(), row.getY() + row.getHeight() * 0.56f, mid.getWidth(), juce::jmin(16.0f, row.getHeight() * 0.30f));
            }

            // Smooth tactile graphical slider with glow fill, subtle ticks & bright thumb cap
            g.setColour(kBack.withAlpha(0.85f));
            g.fillRoundedRectangle(bar, bar.getHeight() * 0.5f);
            const float fillW = juce::jmax(amount > 0.005f ? bar.getHeight() * 0.6f : 0.0f, bar.getWidth() * amount);
            if (fillW > 0.5f)
            {
                g.setGradientFill(juce::ColourGradient(gCol.darker(0.15f), bar.getX(), bar.getY(),
                                                       gCol.interpolatedWith(kLeaf, 0.35f).brighter(here ? 0.18f : 0.0f),
                                                       bar.getX() + fillW, bar.getY(), false));
                g.fillRoundedRectangle(bar.withWidth(fillW), bar.getHeight() * 0.5f);
                if (here && intensity > 0.01f)
                {
                    g.setColour(gCol.withAlpha(0.28f));
                    g.fillRoundedRectangle(bar.withWidth(fillW).expanded(0.0f, 2.5f), bar.getHeight() * 0.5f + 2.0f);
                }
            }
            // Subtle quarter-mark ticks for quick visual reading
            g.setColour(kText.withAlpha(0.14f));
            for (int tk = 1; tk <= 3; ++tk)
                g.fillRect(bar.getX() + bar.getWidth() * (float) tk * 0.25f, bar.getY() + 2.5f, 1.0f, bar.getHeight() - 5.0f);
            // Bright tactile thumb pill
            const float thumbX = bar.getX() + juce::jlimit(0.0f, bar.getWidth(), bar.getWidth() * amount);
            const float thumbR = bar.getHeight() * 0.42f;
            g.setColour(here ? kText : gCol.interpolatedWith(kText, 0.55f));
            g.fillEllipse(thumbX - thumbR, bar.getCentreY() - thumbR, thumbR * 2.0f, thumbR * 2.0f);

            // Crisp value readout (with tiny < > D-pad cues when focused!)
            const Area valArea = row.withTrimmedRight(10.0f).withLeft(row.getRight() - valueW);
            text(g, m.text(), valArea, compact ? 14.5f : 18.0f, here ? kText : kDim.brighter(0.1f), juce::Justification::centredRight, here);

            // Mouse / pointer interaction: click/drag smoothly anywhere on the bar (and left/right of visBox selects)
            targets.push_back({ row, [this, bar, i](Point point, bool right)
            {
                couch.macroRow = i + 1;
                if (right) return hold(Button::B);
                if (point.x < bar.getX() - 12.0f || point.x > bar.getRight() + 12.0f) return;
                drag = [this, bar, i, track = couch.track()](Point pos)
                {
                    if (couch.page() != Couch::Page::Sound || couch.isMenuOpen() || track != couch.track()) return;
                    const auto controls = session.getMacros(track, couch.drumRow, couch.isAdvanced());
                    if (i < (int) controls.size())
                    {
                        controls[(size_t) i].set(juce::jlimit(0.f, 1.f, (pos.x - bar.getX()) / bar.getWidth()));
                        couch.onSoundControlTweak();
                    }
                };
                drag(point);
            } });

            if (here)
            {
                drawCursor(g, row, compact ? 9.0f : 12.0f, kText, gCol, intensity, reactor.kickPulse);
                if (intensity > 0.01f && !compact)
                    ModeGraphics::paintButtonSlime(g, row.withTrimmedLeft(18.0f).withTrimmedRight(18.0f),
                                                   couch.isWizard(), gCol, reactor.clock, intensity, reactor.kickPulse, 9.0f, 2);
            }
        }
    }

    void CouchView::paintMix(juce::Graphics& g, Area area)
    {
        const float intensity = couch.visualIntensity();
        const auto& spec = kThemeSpecs[(size_t) juce::jlimit(0, (int) kThemeSpecs.size() - 1, couch.theme())];
        const juce::Colour auraCol(spec.aura);
        const juce::Colour prismCol(spec.prism);

        //----------------------------------------------------------------------
        // 1. TRACK SENDS & INSERT FX RACK OVERLAY (Opened by tapping A on any mixer track, closed by B)
        //----------------------------------------------------------------------
        if (couch.isMixRackOpen())
        {
            const int t = couch.track();
            const auto colour = colourOf(t);
            const int rackRow = couch.mixRackCursor();
            const auto& m = session.mixer(t);
            const auto& soundName = session.getGroove().tracks[(size_t) t].sound;

            // Header bar: LB [Track] RB   /   Sends & FX Rack   +   Back pill & Mascot
            auto top = area.removeFromTop(78).reduced(0, 4);
            g.setColour(kPanel);
            g.fillRoundedRectangle(top, 15.0f);
            ModeGraphics::paintGlintingBorder(g, top, 15.0f, couch.isWizard(), colour, prismCol,
                                              reactor.clock, intensity, reactor.kickPulse, 1.8f, 0.31f);

            paintButton(g, Button::LB, top.getX() + 16.0f, top.getCentreY(), 28.0f);
            Icons::trackRole(g, { top.getX() + 56.0f, top.getCentreY() - 10.0f, 20.0f, 20.0f }, t, colour, session.looperRig(t));
            text(g, m.name, { top.getX() + 82.0f, top.getY(), 110.0f, top.getHeight() }, 27, colour, juce::Justification::centredLeft, true);
            paintButton(g, Button::RB, top.getX() + 194.0f, top.getCentreY(), 28.0f);

            text(g, "Sends & Effects Rack", { top.getX() + 252.0f, top.getY() + 6.0f, 360.0f, 34.0f }, 28, kText, juce::Justification::centredLeft, true);
            text(g, displayName(soundName) + "   /   Up & Down selects   /   Left & Right picks preset   /   A cycles FX",
                 { top.getX() + 252.0f, top.getY() + 40.0f, couch.isDrums() ? 576.0f : 620.0f, 24.0f }, 16.5f, kDim);

            // Compact Back-to-Mixer button (plus Drum Voices shortcut on drum tracks) + mini mascot badge
            if (couch.isDrums())
            {
                const Area voicesBtn { top.getRight() - 322.0f, top.getCentreY() - 20.0f, 124.0f, 40.0f };
                g.setColour(colour.withAlpha(0.24f));
                g.fillRoundedRectangle(voicesBtn, 10.0f);
                g.setColour(colour.withAlpha(0.65f));
                g.drawRoundedRectangle(voicesBtn, 10.0f, 1.2f);
                text(g, "Voices", voicesBtn, 18.5f, kText, juce::Justification::centred, true);
                targets.push_back({ voicesBtn, [this](Point, bool) { couch.openDrumVoices(); } });
            }
            const Area backBtn { top.getRight() - 188.0f, top.getCentreY() - 20.0f, 124.0f, 40.0f };
            g.setColour(kCell);
            g.fillRoundedRectangle(backBtn, 10.0f);
            paintButton(g, Button::B, backBtn.getX() + 10.0f, backBtn.getCentreY(), 22.0f);
            text(g, "Mixer", backBtn.withTrimmedLeft(36.0f), 19, kText, juce::Justification::centredLeft, true);
            buttonTarget(backBtn, Button::B);

            const Area modeMini { top.getRight() - 54.0f, top.getCentreY() - 22.0f, 44.0f, 44.0f };
            ModeGraphics::paintModeBadgePill(g, modeMini, couch.isWizard(), reactor, session.isPlaying(),
                                             kPanel, kText, kLeaf, intensity, false);
            targets.push_back({ modeMini, [this](Point, bool) { couch.toggleMode(); } });

            area.removeFromTop(10.0f);

            // Split into Left (Bus Sends) and Right (3 Insert FX Slots in signal chain)
            auto leftPanel = area.removeFromLeft(420.0f);
            area.removeFromLeft(16.0f);
            auto rightPanel = area;

            // --- LEFT PANEL: BUS SENDS (Reverb & Echo) ---
            g.setColour(kPanel.withAlpha(0.75f));
            g.fillRoundedRectangle(leftPanel, 16.0f);
            auto sendsIn = leftPanel.reduced(14.0f, 12.0f);
            text(g, "EFFECTS SENDS", sendsIn.removeFromTop(26.0f), 15.0f, kLeaf, juce::Justification::centredLeft, true);
            text(g, "Route this channel into Kush's shared room & delay buses", sendsIn.removeFromTop(22.0f), 14.5f, kDim);
            sendsIn.removeFromTop(8.0f);

            const float sendCardH = (sendsIn.getHeight() - 12.0f) * 0.5f;
            const SynthVisuals::SynthSnapshot dummySnap;
            for (int bus = 0; bus < 2; ++bus)
            {
                const Area card = sendsIn.removeFromTop(sendCardH);
                if (bus == 0) sendsIn.removeFromTop(12.0f);
                const bool here = (rackRow == bus);
                const bool isRev = (bus == Session::kReverbSend);
                const float val = session.getSend(t, bus);
                const juce::Colour sCol = isRev ? juce::Colour(0xffa47aff) : juce::Colour(0xff4df0ff);

                g.setColour(here ? kPanel.interpolatedWith(sCol, 0.22f) : kBack.withAlpha(0.75f));
                g.fillRoundedRectangle(card, 14.0f);

                const Area vis { card.getX() + 14.0f, card.getY() + 14.0f, 96.0f, card.getHeight() - 28.0f };
                SynthVisuals::paintControlVisual(g, vis,
                                                 isRev ? SynthVisuals::ControlKind::ReverbHalos : SynthVisuals::ControlKind::EchoTrails,
                                                 val, reactor, sCol, kBack, kCell, kText, here, dummySnap);

                const Area info = card.withTrimmedLeft(122.0f).reduced(10.0f, 12.0f);
                text(g, isRev ? "Reverb Send" : "Echo Send", info.withHeight(28.0f), 23.0f, here ? kText : kText.withAlpha(0.9f), juce::Justification::centredLeft, true);
                text(g, juce::String(juce::roundToInt(val * 100.0f)) + "%", info.withHeight(28.0f), 22.0f, sCol, juce::Justification::centredRight, true);
                text(g, isRev ? "Spacious room & cathedral tail" : "1/8D bouncing stereo ping-pong",
                     info.withTrimmedTop(30.0f).withHeight(22.0f), 14.5f, kDim);

                // Draggable glowing send bar
                const Area bar { info.getX(), info.getBottom() - 26.0f, info.getWidth(), 20.0f };
                g.setColour(kBack);
                g.fillRoundedRectangle(bar, 10.0f);
                const float fw = juce::jmax(val > 0.005f ? 14.0f : 0.0f, bar.getWidth() * val);
                if (fw > 0.5f)
                {
                    g.setGradientFill(juce::ColourGradient(sCol.darker(0.2f), bar.getX(), bar.getY(),
                                                           sCol.brighter(0.2f), bar.getX() + fw, bar.getY(), false));
                    g.fillRoundedRectangle(bar.withWidth(fw), 10.0f);
                }
                const float tx = bar.getX() + bar.getWidth() * val;
                g.setColour(kText);
                g.fillEllipse(tx - 7.0f, bar.getCentreY() - 7.0f, 14.0f, 14.0f);

                targets.push_back({ card, [this, t, bus, bar](Point pt, bool right)
                {
                    couch.mixRackRow = bus;
                    if (right) { session.setSend(t, bus, 0.0f); return; }
                    drag = [this, t, bus, bar](Point p)
                    {
                        session.setSend(t, bus, juce::jlimit(0.0f, 1.0f, (p.x - bar.getX()) / bar.getWidth()));
                    };
                    drag(pt);
                } });

                if (here)
                {
                    drawCursor(g, card, 14.0f, kText, sCol, intensity, reactor.kickPulse);
                    if (intensity > 0.01f)
                        ModeGraphics::paintButtonSlime(g, card.reduced(20.0f, 0.0f), couch.isWizard(), sCol,
                                                       reactor.clock, intensity, reactor.kickPulse, 10.0f, 3);
                }
            }

            // --- RIGHT PANEL: 3 INSERT EFFECTS SLOTS (Graphical Stompboxes) ---
            g.setColour(kPanel.withAlpha(0.75f));
            g.fillRoundedRectangle(rightPanel, 16.0f);
            auto fxIn = rightPanel.reduced(16.0f, 12.0f);
            text(g, "INSERT EFFECTS SLOTS   (SIGNAL CHAIN:  1  ->  2  ->  3)", fxIn.removeFromTop(26.0f), 15.0f, colour, juce::Justification::centredLeft, true);
            text(g, "Stack up to 3 effects directly on this channel   /   Tap A to change, X to bypass, Y to clear",
                 fxIn.removeFromTop(22.0f), 14.5f, kDim);
            fxIn.removeFromTop(8.0f);

            // Quick-pick Hachi FX palette strip (2 sleek rows of 7) at bottom of Right Panel
            const auto paletteStrip = fxIn.removeFromBottom(52.0f);
            fxIn.removeFromBottom(6.0f);

            const float slotH = (fxIn.getHeight() - 20.0f) / (float) Session::kMixFxSlots;
            for (int s = 0; s < Session::kMixFxSlots; ++s)
            {
                const Area card = fxIn.removeFromTop(slotH);
                if (s + 1 < Session::kMixFxSlots) fxIn.removeFromTop(10.0f);
                const bool here = (rackRow == 2 + s);
                const auto info = session.getMixFxSlot(t, s);
                const bool loaded = info.xmlType.isNotEmpty();
                const juce::Colour fxCol = loaded ? SynthVisuals::fxSlotColour(info.name, colour, kLeaf, auraCol, prismCol) : kDim;

                g.setColour(here ? kPanel.interpolatedWith(fxCol, loaded ? 0.22f : 0.10f)
                                 : loaded ? kBack.interpolatedWith(fxCol, info.enabled ? 0.10f : 0.03f)
                                          : kBack.withAlpha(0.55f));
                g.fillRoundedRectangle(card, 14.0f);
                if (!loaded)
                {
                    g.setColour(kCell.withAlpha(0.8f));
                    g.drawRoundedRectangle(card, 14.0f, 1.4f);
                }

                // Left: Slot number & Power LED + Mini Effect Visual
                const Area slotTag { card.getX() + 12.0f, card.getY() + 10.0f, 52.0f, 22.0f };
                g.setColour(loaded && info.enabled ? fxCol.withAlpha(0.28f) : kCell.withAlpha(0.6f));
                g.fillRoundedRectangle(slotTag, 6.0f);
                g.setColour(loaded && info.enabled ? fxCol : kDim.withAlpha(0.45f));
                g.fillEllipse(slotTag.getX() + 7.0f, slotTag.getCentreY() - 4.0f, 8.0f, 8.0f);
                text(g, "FX " + juce::String(s + 1), slotTag.withTrimmedLeft(18.0f), 13.0f, loaded && info.enabled ? kText : kDim, juce::Justification::centredLeft, true);

                const Area vis { card.getX() + 12.0f, card.getY() + 38.0f, 76.0f, card.getHeight() - 48.0f };
                if (loaded)
                {
                    const auto kind = info.name == "Drive" ? SynthVisuals::ControlKind::Overdrive
                                    : info.name == "Duck" ? SynthVisuals::ControlKind::RhythmPump
                                    : info.name == "Chorus" || info.name == "Flanger" ? SynthVisuals::ControlKind::WaveMulti
                                    : info.name == "Filter" || info.name == "Wah" || info.name == "Phaser" ? SynthVisuals::ControlKind::FilterCutoff
                                    : info.name == "Echo" ? SynthVisuals::ControlKind::EchoTrails
                                    : info.name == "Reverb" || info.name == "Spring" ? SynthVisuals::ControlKind::ReverbHalos
                                    : info.name == "AutoPan" ? SynthVisuals::ControlKind::PanArc
                                    : info.name == "Pitch" ? SynthVisuals::ControlKind::PitchArc
                                                           : SynthVisuals::ControlKind::LevelMeter;
                    SynthVisuals::paintControlVisual(g, vis, kind, info.enabled ? info.amount : 0.0f,
                                                     reactor, info.enabled ? fxCol : kDim, kBack, kCell, kText, here, dummySnap);
                }
                else
                {
                    g.setColour(kBack.withAlpha(0.6f));
                    g.fillRoundedRectangle(vis, 7.0f);
                    Icons::plusIcon(g, vis.reduced(18.0f, 10.0f), here ? kLeaf : kDim.withAlpha(0.6f));
                }

                // Middle: Effect title, plain-English hint, and preset stepper (no fiddly knobs!)
                const Area mid = card.withTrimmedLeft(102.0f).withTrimmedRight(164.0f).reduced(4.0f, 8.0f);
                if (loaded)
                {
                    text(g, info.name + (info.enabled ? juce::String() : juce::String("   (Bypassed)")),
                         mid.withHeight(25.0f), 22.0f, info.enabled ? kText : kDim, juce::Justification::centredLeft, true);
                    const juce::String presetCounter = info.presetCount > 0
                        ? juce::String(info.presetIndex + 1) + " / " + juce::String(info.presetCount)
                        : info.valueText;
                    text(g, info.enabled ? presetCounter : juce::String("Bypass"), mid.withHeight(25.0f), 17.5f,
                         info.enabled ? fxCol : kDim, juce::Justification::centredRight, true);
                    text(g, info.hint, mid.withTrimmedTop(24.0f).withHeight(18.0f), 14.0f, kDim);

                    // Big couch-readable Hachi Preset selector: <  Preset Name  >
                    const Area presetBar { mid.getX(), mid.getBottom() - 28.0f, mid.getWidth(), 28.0f };
                    g.setColour(kBack.withAlpha(0.92f));
                    g.fillRoundedRectangle(presetBar, 8.5f);
                    g.setColour((info.enabled ? fxCol : kDim).withAlpha(here ? 0.72f : 0.35f));
                    g.drawRoundedRectangle(presetBar, 8.5f, 1.2f);
                    const Area prevBtn = presetBar.withWidth(34.0f);
                    const Area nextPresetBtn = presetBar.withLeft(presetBar.getRight() - 34.0f);
                    Icons::chevron(g, prevBtn, false, info.enabled ? fxCol : kDim, 2.2f);
                    Icons::chevron(g, nextPresetBtn, true, info.enabled ? fxCol : kDim, 2.2f);
                    text(g, info.presetName.isNotEmpty() ? info.presetName : info.name,
                         presetBar.reduced(34.0f, 0.0f), 16.5f, info.enabled ? kText : kDim, juce::Justification::centred, true);

                    // Action pills on right (Next FX, Bypass, Clear)
                    const Area actions = card.withLeft(card.getRight() - 154.0f).reduced(8.0f, 12.0f);
                    const Area nextBtn = actions.withHeight(28.0f);
                    g.setColour(fxCol.withAlpha(0.22f));
                    g.fillRoundedRectangle(nextBtn, 8.0f);
                    text(g, "Next FX", nextBtn, 15.0f, kText, juce::Justification::centred, true);

                    const Area botRow = actions.withTop(actions.getBottom() - 28.0f);
                    const Area bypBtn = botRow.withWidth(botRow.getWidth() * 0.5f - 3.0f);
                    const Area clrBtn = botRow.withTrimmedLeft(botRow.getWidth() * 0.5f + 3.0f);
                    g.setColour(info.enabled ? kCell : kRecord.withAlpha(0.35f));
                    g.fillRoundedRectangle(bypBtn, 8.0f);
                    text(g, info.enabled ? "On" : "Off", bypBtn, 14.5f, kText, juce::Justification::centred, true);
                    g.setColour(kCell.withAlpha(0.8f));
                    g.fillRoundedRectangle(clrBtn, 8.0f);
                    text(g, "Clear", clrBtn, 14.5f, kRecord.brighter(0.15f), juce::Justification::centred, true);

                    targets.push_back({ card, [this, t, s, prevBtn](Point pt, bool right)
                    {
                        couch.mixRackRow = 2 + s;
                        if (right) { session.stepMixFxSlotPreset(t, s, -1); return; }
                        session.stepMixFxSlotPreset(t, s, pt.x < prevBtn.getRight() + 8.0f ? -1 : 1);
                    } });
                    targets.push_back({ nextBtn, [this, t, s](Point, bool right)
                    {
                        couch.mixRackRow = 2 + s;
                        session.cycleMixFxSlot(t, s, right ? -1 : 1);
                    } });
                    targets.push_back({ bypBtn, [this, t, s](Point, bool)
                    {
                        couch.mixRackRow = 2 + s;
                        session.toggleMixFxSlot(t, s);
                    } });
                    targets.push_back({ clrBtn, [this, t, s](Point, bool)
                    {
                        couch.mixRackRow = 2 + s;
                        session.clearMixFxSlot(t, s);
                    } });
                }
                else
                {
                    text(g, "Empty Effect Slot", mid.withHeight(30.0f), 21.0f, here ? kText : kDim, juce::Justification::centredLeft, true);
                    text(g, "Press A or Left / Right to drop in Drive, Chorus, Spring, Wah, Filter...",
                         mid.withTrimmedTop(30.0f).withHeight(24.0f), 15.0f, kDim.withAlpha(0.85f));
                    const Area addBtn = card.withLeft(card.getRight() - 154.0f).reduced(10.0f, 26.0f);
                    g.setColour(here ? kLeaf : kCell);
                    g.fillRoundedRectangle(addBtn, 10.0f);
                    text(g, "+ Add FX", addBtn, 17.0f, here ? kBack : kText, juce::Justification::centred, true);

                    targets.push_back({ card, [this, t, s](Point, bool right)
                    {
                        couch.mixRackRow = 2 + s;
                        session.cycleMixFxSlot(t, s, right ? -1 : 1);
                    } });
                }

                if (here)
                    drawCursor(g, card, 14.0f, kText, loaded ? fxCol : kLeaf, intensity, reactor.kickPulse);
            }

            // Quick-click Hachi Effect Palette (2 rows x 7 chips, super couch-readable!)
            const auto& choices = Session::mixFxChoices();
            const int perRow = ((int) choices.size() + 1) / 2;
            const float chipW = paletteStrip.getWidth() / (float) perRow;
            const float chipH = paletteStrip.getHeight() * 0.5f;
            const int targetSlot = juce::jlimit(0, Session::kMixFxSlots - 1, rackRow >= 2 ? rackRow - 2 : 0);
            const auto activeSlotInfo = session.getMixFxSlot(t, targetSlot);
            for (int c = 0; c < (int) choices.size(); ++c)
            {
                const auto& ch = choices[(size_t) c];
                const int r = c / perRow, colIdx = c % perRow;
                const Area chip = Area(paletteStrip.getX() + (float) colIdx * chipW,
                                       paletteStrip.getY() + (float) r * chipH, chipW, chipH).reduced(2.0f, 2.0f);
                const bool isSelected = activeSlotInfo.xmlType == ch.xmlType;
                const auto cCol = SynthVisuals::fxSlotColour(ch.name, colour, kLeaf, auraCol, prismCol);
                g.setColour(isSelected ? cCol : kBack.withAlpha(0.8f));
                g.fillRoundedRectangle(chip, 6.5f);
                if (!isSelected)
                {
                    g.setColour(cCol.withAlpha(0.35f));
                    g.drawRoundedRectangle(chip, 6.5f, 1.0f);
                }
                text(g, ch.name, chip.reduced(3.0f, 0.0f), 13.0f, isSelected ? kBack : kText.withAlpha(0.90f), juce::Justification::centred, true);
                targets.push_back({ chip, [this, t, targetSlot, xml = juce::String(ch.xmlType)](Point, bool)
                {
                    couch.mixRackRow = 2 + targetSlot;
                    session.setMixFxSlotType(t, targetSlot, xml);
                } });
            }
            return;
        }

        if (couch.voices && couch.isDrums())
        {
            auto head = area.removeFromTop(42);
            text(g, session.mixer(couch.track()).name + " / Voices", head.withWidth(218), 22, kLeaf);
            const float w = (area.getWidth() - 218) / Couch::voiceColumns;
            for (int row = 0; row < kDrumRows; ++row)
            {
                auto line = area.removeFromTop(30);
                auto label = line.removeFromLeft(218);
                const bool active = row == couch.drumRow;
                text(g, juce::String(row + 1) + "   " + pitchName(couch, kFirstDrumNote + row), label, 18, active ? kLeaf : kText);
                targets.push_back({ label, [this, row](Point, bool) { couch.drumRow = row; couch.preview(couch.cursorPitch(), 110); } });
                const auto controls = session.drumMix(couch.track(), row);
                int col = 0;
                for (auto& m : controls)
                {
                    auto box = line.removeFromLeft(w).reduced(4, 2);
                    if (!row) text(g, m.name, head.withX(box.getX() + 10).withWidth(box.getWidth() - 10), 20, kDim);
                    g.setColour(kPanel);
                    g.fillRoundedRectangle(box, 5);
                    g.setColour(colourOf(couch.track()).withAlpha(.42f));
                    g.fillRoundedRectangle(box.withWidth(box.getWidth() * m.get()), 5);
                    text(g, m.text(), box.reduced(10, 0), 17, kText);
                    if (active && couch.voiceControl == col) drawCursor(g, box, 5, kText, kLeaf, intensity, reactor.kickPulse);
                    targets.push_back({ box, [this, row, col, box](Point pt, bool)
                    {
                        couch.drumRow = row;
                        couch.voiceControl = col;
                        drag = [this, row, col, box](Point p)
                        {
                            auto mix = session.drumMix(couch.track(), row);
                            if (col < (int) mix.size()) mix[(size_t) col].set((p.x - box.getX()) / box.getWidth());
                        };
                        drag(pt);
                    } });
                    ++col;
                }
            }
            return;
        }

        //----------------------------------------------------------------------
        // 2. MAIN 8-TRACK MIXER WITH INSERT FX SLOTS & GRAPHICAL BUS SENDS
        //----------------------------------------------------------------------
        const bool huge = session.hugeEnabled();
        auto panel = area.removeFromBottom(80).reduced(6, 6);
        buttonTarget(panel, Button::B);
        if (huge && intensity > 0.01f)
        {
            g.setColour(kLeaf.withAlpha(juce::jmin(0.28f, (0.10f + 0.14f * reactor.bass) * intensity)));
            g.fillRoundedRectangle(panel.expanded(3.0f), 16.5f);
        }
        g.setColour(huge ? kLeaf.withAlpha(.20f + .10f * beatGlow + .08f * reactor.bass * intensity) : kPanel);
        g.fillRoundedRectangle(panel, 14);
        if (huge && intensity > 0.01f)
        {
            const float shift = std::sin(reactor.phase * 0.9f) * 160.0f;
            juce::ColourGradient sheen(kLeaf.withAlpha(0.75f), panel.getX() + shift, panel.getY(),
                                       prismCol.withAlpha(0.75f), panel.getRight() + shift, panel.getBottom(), false);
            sheen.addColour(0.5, auraCol.withAlpha(0.75f));
            g.setGradientFill(sheen);
            g.drawRoundedRectangle(panel, 14.0f, 2.0f + reactor.kickPulse * 1.0f);
            ModeGraphics::paintGlintingBorder(g, panel, 14.0f, couch.isWizard(), kLeaf, prismCol,
                                              reactor.clock, intensity, reactor.kickPulse, 2.0f, 0.77f);
            ModeGraphics::paintButtonSlime(g, panel, couch.isWizard(), kLeaf, reactor.clock, intensity, reactor.kickPulse, 12.0f, 4);
        }
        paintButton(g, Button::B, panel.getX() + 20, panel.getCentreY(), 34);
        Icons::hugeEmblem(g, { panel.getX() + 62.0f, panel.getCentreY() - 13.0f, 24.0f, 26.0f }, huge, huge ? kLeaf : kDim, reactor.kickPulse);
        text(g, huge ? "HUGE   ON" : "HUGE   OFF", panel.withTrimmedLeft(92).withWidth(164), 28,
             huge ? kLeaf : kText, juce::Justification::centredLeft, true);
        text(g, huge ? "Bass, sparkle & couch-certified thump" : "Boost and balance the whole mix",
             panel.withTrimmedLeft(262).withWidth(352), 19, kText);
        const float masterDb = juce::Decibels::gainToDecibels(masterPeak, -60.0f);
        const float holdDb = juce::Decibels::gainToDecibels(reactor.masterHold, -60.0f);
        const int holdLed = juce::roundToInt(holdDb + 40.0f);
        for (int i = 0; i < 40; ++i)
        {
            const float db = (float) i - 40.0f;
            const float lx = panel.getRight() - 538 + (float) i * 13;
            const bool lit = masterDb > db;
            const bool isHold = intensity > 0.01f && reactor.masterHold > 0.01f && i == juce::jlimit(0, 39, holdLed);
            if (lit)
                g.setColour(i > 35 ? kRecord : i > 30 ? prismCol : kLeaf.interpolatedWith(auraCol, (float) i / 55.0f));
            else if (isHold)
                g.setColour(kText.withAlpha(0.85f));
            else
                g.setColour(kCell);
            g.fillRoundedRectangle(lx, panel.getCentreY() - 13, 10, 26, 3);
        }
        fx.paintRipples(g, intensity);

        const float w = area.getWidth() / kTracks;
        for (int t = 0; t < kTracks; ++t)
        {
            auto& m = session.mixer(t);
            const Area strip = Area(area.getX() + (float) t * w, area.getY(), w, area.getHeight()).reduced(5, 4);
            const bool muted = m.mute.load(), solo = m.solo.load();
            const bool selected = (t == couch.track());
            const auto colour = muted ? kDim : colourOf(t);
            const float lvl = muted ? 0.0f : juce::jlimit(0.0f, 1.0f, meters[(size_t) t]);

            g.setColour(kPanel);
            g.fillRoundedRectangle(strip, 14);
            if (!muted && intensity > 0.01f && lvl > 0.05f)
            {
                g.setGradientFill(juce::ColourGradient(colour.withAlpha(juce::jmin(0.24f, lvl * 0.22f * intensity)),
                                                       strip.getCentreX(), strip.getY(),
                                                       colour.withAlpha(0.0f), strip.getCentreX(), strip.getY() + 62.0f, false));
                g.fillRoundedRectangle(strip.withHeight(62.0f), 14.0f);
            }

            // 1. Track Icon + Name
            Icons::trackRole(g, { strip.getCentreX() - 8.5f, strip.getY() + 6.0f, 17.0f, 15.0f }, t, colour, session.looperRig(t));
            text(g, m.name, strip.withTrimmedTop(20.0f).withHeight(24.0f), 19, colour, juce::Justification::centred, true);

            // 2. 3 Compact Graphical Insert FX Slot Badges right below Track Name!
            const float fxStartY = strip.getY() + 47.0f;
            for (int s = 0; s < Session::kMixFxSlots; ++s)
            {
                const Area slotBox { strip.getX() + 7.0f, fxStartY + (float) s * 22.0f, strip.getWidth() - 14.0f, 19.0f };
                const auto fxInfo = session.getMixFxSlot(t, s);
                const bool loaded = fxInfo.xmlType.isNotEmpty();
                const auto fxCol = loaded ? SynthVisuals::fxSlotColour(fxInfo.name, colour, kLeaf, auraCol, prismCol) : kCell;

                g.setColour(loaded ? kBack.interpolatedWith(fxCol, fxInfo.enabled ? 0.14f : 0.04f) : kBack.withAlpha(0.45f));
                g.fillRoundedRectangle(slotBox, 5.5f);
                if (loaded)
                {
                    // Live proportional intensity fill bar along bottom of FX badge
                    if (fxInfo.enabled && fxInfo.amount > 0.01f)
                    {
                        g.setColour(fxCol.withAlpha(0.32f));
                        g.fillRoundedRectangle(slotBox.withWidth(juce::jmax(8.0f, slotBox.getWidth() * fxInfo.amount)), 5.5f);
                    }
                    g.setColour(fxInfo.enabled ? fxCol : kDim.withAlpha(0.45f));
                    g.fillEllipse(slotBox.getX() + 5.0f, slotBox.getCentreY() - 3.0f, 6.0f, 6.0f);
                    text(g, fxInfo.name, slotBox.withTrimmedLeft(14.0f).withTrimmedRight(26.0f), 12.5f,
                         fxInfo.enabled ? kText : kDim, juce::Justification::centredLeft, true);
                    text(g, fxInfo.enabled ? juce::String(fxInfo.presetIndex + 1) : juce::String("--"),
                         slotBox.withTrimmedRight(5.0f), 11.5f, fxInfo.enabled ? fxCol.interpolatedWith(kText, 0.35f) : kDim, juce::Justification::centredRight, true);
                }
                else
                {
                    g.setColour(kCell.withAlpha(0.55f));
                    g.drawRoundedRectangle(slotBox, 5.5f, 0.9f);
                    text(g, "+ FX " + juce::String(s + 1), slotBox, 11.5f, kDim.withAlpha(0.58f), juce::Justification::centred);
                }

                targets.push_back({ slotBox, [this, t, s](Point, bool right)
                {
                    couch.changeTrack(t - couch.track());
                    if (right) { session.toggleMixFxSlot(t, s); return; }
                    couch.openMixRack(2 + s);
                } });
            }

            // 3. Volume Fader + Live Peak Meter (y = 224..390 -> lush tall fader, click(268, 300) cleanly sets volume < -16 dB!)
            const Area lane { strip.getCentreX() - 21.0f, strip.getY() + 116.0f, 42.0f, 166.0f };
            g.setColour(kCell);
            g.fillRoundedRectangle(lane, 9.0f);

            const auto heightOf = [&](float db) { return lane.getHeight() * juce::jlimit(0.0f, 1.0f, (db + 48.0f) / 54.0f); };
            const float level = heightOf(m.volumeDb.load());
            g.setColour(colour.withAlpha(0.42f));
            g.fillRoundedRectangle(lane.withTop(lane.getBottom() - level), 9.0f);
            const float meterH = heightOf(juce::Decibels::gainToDecibels(meters[(size_t) t], -60.0f));
            g.setColour(colour.brighter(0.3f));
            g.fillRoundedRectangle(lane.withTop(lane.getBottom() - meterH).reduced(13, 0), 4.0f);
            if (intensity > 0.01f && reactor.trackHolds[(size_t) t] > 0.015f)
            {
                const float holdH = heightOf(juce::Decibels::gainToDecibels(reactor.trackHolds[(size_t) t], -60.0f));
                g.setColour(kText.withAlpha(0.85f));
                g.fillRoundedRectangle(lane.getX() + 13.0f, lane.getBottom() - holdH - 2.0f, lane.getWidth() - 26.0f, 3.0f, 1.5f);
            }
            g.setColour(kText);
            g.fillRoundedRectangle(lane.getX() - 7.0f, lane.getBottom() - level - 3.5f, lane.getWidth() + 14.0f, 7.0f, 3.5f);

            // 4. dB Readout + Compact Pan Rail
            const float db = m.volumeDb.load(), pan = m.pan.load();
            const Area dbBox { strip.getX() + 4.0f, lane.getBottom() + 4.0f, strip.getWidth() - 8.0f, 24.0f };
            text(g, db <= -60 ? juce::String("Off") : juce::String(db, 0) + " dB", dbBox, 18.0f, kText, juce::Justification::centred, true);

            const Area panRow { strip.getX() + 8.0f, dbBox.getBottom() + 2.0f, strip.getWidth() - 16.0f, 16.0f };
            const float railW = 68.0f;
            const Area panRail { panRow.getCentreX() - railW * 0.5f, panRow.getCentreY() - 2.0f, railW, 4.0f };
            g.setColour(kCell);
            g.fillRoundedRectangle(panRail, 2.0f);
            g.setColour(kDim.withAlpha(0.55f));
            g.fillRect(panRail.getCentreX() - 0.5f, panRail.getY() - 2.0f, 1.0f, 8.0f);
            const float dotX = panRail.getCentreX() + juce::jlimit(-1.0f, 1.0f, pan) * (railW * 0.5f - 4.0f);
            g.setColour(std::abs(pan) < 0.05f ? kDim : colour);
            g.fillEllipse(dotX - 4.0f, panRail.getCentreY() - 4.0f, 8.0f, 8.0f);

            // 5. Graphical Bus Sends (Reverb & Echo Mini-Dials side-by-side!)
            const Area sendsRow { strip.getX() + 6.0f, panRow.getBottom() + 5.0f, strip.getWidth() - 12.0f, 28.0f };
            const float halfSendW = (sendsRow.getWidth() - 4.0f) * 0.5f;
            const Area revBox = sendsRow.withWidth(halfSendW);
            const Area echBox = sendsRow.withTrimmedLeft(halfSendW + 4.0f);
            SynthVisuals::paintSendMiniDial(g, revBox, "REV", session.getSend(t, Session::kReverbSend),
                                            juce::Colour(0xffa47aff), kBack, kCell, kText, kDim, false);
            SynthVisuals::paintSendMiniDial(g, echBox, "ECH", session.getSend(t, Session::kEchoSend),
                                            juce::Colour(0xff4df0ff), kBack, kCell, kText, kDim, false);

            // 6. Bottom Status: Mute / Solo pill OR sleek FX / Voices pills on track strip!
            const bool drumTrack = session.getGroove().tracks[(size_t) t].drums;
            const Area botArea { strip.getX() + 8.0f, strip.getBottom() - 36.0f, strip.getWidth() - 16.0f, 28.0f };
            const Area voicesPill = botArea.withLeft(botArea.getCentreX() + 2.0f);
            if (muted || solo)
            {
                g.setColour(muted ? kRecord : kLeaf);
                g.fillRoundedRectangle(botArea, 9.0f);
                const Area iconBox { botArea.getX() + 10.0f, botArea.getCentreY() - 7.5f, 15.0f, 15.0f };
                if (muted) Icons::muteSpeaker(g, iconBox, kBack);
                else Icons::soloHeadphones(g, iconBox, kBack);
                text(g, muted ? "Mute" : "Solo", botArea.withTrimmedLeft(20.0f), 16.0f, kBack, juce::Justification::centred, true);
            }
            else if (drumTrack)
            {
                const Area fxHalf = botArea.withRight(botArea.getCentreX() - 2.0f);
                g.setColour(colour.withAlpha(selected ? 0.24f : 0.12f));
                g.fillRoundedRectangle(fxHalf, 8.0f);
                g.fillRoundedRectangle(voicesPill, 8.0f);
                if (selected)
                {
                    g.setColour(colour.withAlpha(0.55f));
                    g.drawRoundedRectangle(fxHalf, 8.0f, 1.0f);
                    g.drawRoundedRectangle(voicesPill, 8.0f, 1.0f);
                }
                text(g, "FX", fxHalf, 13.5f, selected ? kText : kDim, juce::Justification::centred, true);
                text(g, "Voices", voicesPill, 13.0f, selected ? kText : kDim, juce::Justification::centred, true);
            }
            else if (selected)
            {
                g.setColour(colour.withAlpha(0.22f));
                g.fillRoundedRectangle(botArea, 9.0f);
                g.setColour(colour.withAlpha(0.55f));
                g.drawRoundedRectangle(botArea, 9.0f, 1.0f);
                g.setColour(juce::Colour(0xff6fcf5b));
                g.fillEllipse(botArea.getX() + 6.0f, botArea.getCentreY() - 8.5f, 17.0f, 17.0f);
                text(g, "A", { botArea.getX() + 6.0f, botArea.getCentreY() - 8.5f, 17.0f, 17.0f }, 12.0f, juce::Colour(0xff120c1d), juce::Justification::centred, true);
                text(g, "Sends & FX", botArea.withTrimmedLeft(24.0f), 13.5f, kText, juce::Justification::centred, true);
            }

            // Strip hit targets (register base fader/pan/mute BEFORE specific FX slots & send dials so specific targets win!)
            // Since last-drawn wins in pointerDown, push strip base target first, then specific overrides on top:
            targets.push_back({ strip, [this, t, lane, strip, panRow, botArea, voicesPill, drumTrack, muted, solo](Point point, bool right)
            {
                couch.changeTrack(t - couch.track());
                if (right) return hold(Button::Y);
                if (botArea.contains(point))
                {
                    if (muted || solo) return hold(Button::X);
                    if (drumTrack && voicesPill.contains(point)) { couch.openDrumVoices(); return; }
                    couch.openMixRack(0);
                    return;
                }
                if (panRow.expanded(4.0f, 4.0f).contains(point))
                    drag = [this, t, strip](Point pos) { session.setPan(t, (pos.x - strip.getCentreX()) * 2 / strip.getWidth()); };
                else if (point.y < strip.getY() + 45.0f)
                    return hold(Button::X);
                else if (lane.expanded(18.0f, 10.0f).contains(point))
                    drag = [this, t, lane](Point pos)
                    {
                        session.setVolume(t, pos.y >= lane.getBottom() ? -60.f : 6.f - 54.f * (pos.y - lane.getY()) / lane.getHeight());
                    };
                if (drag) drag(point);
            } });
            // Re-push specific FX slot & Send dial targets AFTER base strip target so they take precedence!
            for (int s = 0; s < Session::kMixFxSlots; ++s)
            {
                const Area slotBox { strip.getX() + 7.0f, fxStartY + (float) s * 22.0f, strip.getWidth() - 14.0f, 19.0f };
                targets.push_back({ slotBox, [this, t, s](Point, bool right)
                {
                    couch.changeTrack(t - couch.track());
                    if (right) { session.toggleMixFxSlot(t, s); return; }
                    couch.openMixRack(2 + s);
                } });
            }
            targets.push_back({ revBox, [this, t, revBox](Point pt, bool right)
            {
                couch.changeTrack(t - couch.track());
                if (right) { session.setSend(t, Session::kReverbSend, 0.0f); return; }
                drag = [this, t, startY = pt.y, startVal = session.getSend(t, Session::kReverbSend)](Point p)
                {
                    session.setSend(t, Session::kReverbSend, juce::jlimit(0.0f, 1.0f, startVal + (startY - p.y) / 90.0f));
                };
                if (revBox.contains(pt)) couch.openMixRack(0);
            } });
            targets.push_back({ echBox, [this, t, echBox](Point pt, bool right)
            {
                couch.changeTrack(t - couch.track());
                if (right) { session.setSend(t, Session::kEchoSend, 0.0f); return; }
                drag = [this, t, startY = pt.y, startVal = session.getSend(t, Session::kEchoSend)](Point p)
                {
                    session.setSend(t, Session::kEchoSend, juce::jlimit(0.0f, 1.0f, startVal + (startY - p.y) / 90.0f));
                };
                if (echBox.contains(pt)) couch.openMixRack(1);
            } });

            if (selected)
                drawCursor(g, strip, 14, kText, kLeaf, intensity, reactor.kickPulse);
        }
    }

    void CouchView::paintMenu(juce::Graphics& g)
    {
        const float intensity = couch.visualIntensity();
        const auto& spec = kThemeSpecs[(size_t) juce::jlimit(0, (int) kThemeSpecs.size() - 1, couch.theme())];
        g.setColour(kBack.withAlpha(0.8f));
        g.fillRect(0.0f, 92.0f, kWidth, 560.0f);
        const bool tabs = couch.showingTabs();
        // Keep every option/context menu the exact same size and position so switching
        // tabs, modules, or sub-pickers never jumps or resizes the panel.
        const Area box { kWidth / 2 - 330, 98.f, 660.f, 546.f };
        if (intensity > 0.01f)
        {
            g.setColour(kLeaf.withAlpha(juce::jmin(0.22f, (0.10f + 0.08f * reactor.bass) * intensity)));
            g.drawRoundedRectangle(box.expanded(3.0f), 24.5f, 4.0f);
        }
        g.setColour(kPanel);
        g.fillRoundedRectangle(box, 22);
        g.setColour(kCell);
        g.drawRoundedRectangle(box, 22, 1.5f);
        ModeGraphics::paintGlintingBorder(g, box, 22.0f, couch.isWizard(), kLeaf, juce::Colour(spec.prism),
                                          reactor.clock, intensity, reactor.kickPulse, 2.2f, 0.13f);
        targets.push_back({ { 0, 0, kWidth, 650 }, [this, box](Point point, bool)
        {
            if (!box.contains(point)) hold(Button::B);
        } });
        const auto items = couch.menuItems();
        constexpr int visible = 12;
        const int last = juce::jmax(0, (int) items.size() - visible);
        const float rowStep = couch.slicing && items.size() > 7 ? 32.f : 40.f;
        text(g, couch.menuTitle(), box.withHeight(56).reduced(30, 0).withTrimmedRight(last > 0 ? 112.f : 0.f), 27, kLeaf, juce::Justification::centredLeft, true);
        if (tabs)
        {
            auto strip = box.reduced(16, 0).withTrimmedTop(56).withHeight(36);
            const int count = (int) std::size(Couch::tabNames);
            const float width = (strip.getWidth() - 88) / (float) count;
            for (int i = -1; i <= count; ++i)
            {
                const bool trigger = i < 0 || i == count;
                const bool active = i == (int) couch.menuTab;
                const auto tab = strip.removeFromLeft(trigger ? 44.f : width).reduced(2, 1);
                g.setColour(active ? kLeaf : kCell);
                g.fillRoundedRectangle(tab, 8);
                if (active)
                    ModeGraphics::paintButtonSlime(g, tab, couch.isWizard(), kLeaf, reactor.clock, intensity, reactor.kickPulse, 9.0f, 2);
                text(g, trigger ? (i < 0 ? "LT" : "RT") : Couch::tabNames[i], tab, 17,
                     active ? kBack : kText, juce::Justification::centred, true);
                targets.push_back({ tab, [this, i, trigger](Point, bool)
                {
                    if (trigger) return hold(i < 0 ? Button::LT : Button::RT);
                    couch.menuTab = static_cast<Couch::MenuTab>(i);
                    couch.menuCursor = 0;
                } });
            }
        }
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
            const Area scope = box.reduced(26, 0).withTrimmedBottom(88).withTrimmedTop(64.f + rowStep * (float) items.size());
            g.setColour(kBack);
            buttonTarget(scope, Button::X);
            g.fillRoundedRectangle(scope, 12);
            int pad = 0;
            for (int i = 0; i < 320; ++i)
            {
                const float x = scope.getX() + (float) i * scope.getWidth() / 320;
                const float h = juce::jlimit(1.f, scope.getHeight() * .45f, scope.getHeight() * .61f * cuts->peaks[(size_t) i]);
                const int before = pad;
                while (pad < 15 && cuts->boundaries[(size_t) pad + 1] <= i * (double) cuts->audio.getNumSamples() / 320) ++pad;
                g.setColour(pad % 2 ? kLeaf : colourOf(couch.track()));
                g.drawVerticalLine(juce::roundToInt(x), scope.getCentreY() - h, scope.getCentreY() + h);
                if (before != pad)
                {
                    g.setColour(kText.withAlpha(.45f));
                    g.drawVerticalLine(juce::roundToInt(x), scope.getY(), scope.getBottom());
                }
            }
            const auto description = cuts->audio.getNumSamples() == 0 ? "Cannot read audio" : "16 slices   /   " + juce::String(cuts->length, 2) + " seconds";
            text(g, description, box.withTrimmedTop(458).withHeight(36), 21, kLeaf, juce::Justification::centred, true);
            text(g, couch.advanced ? "LB fine trim   /   RB coarse trim   /   L3 undo after cutting" : "X to listen   /   Cut to play   /   L3 to undo",
                 box.withTrimmedTop(498).withHeight(32), 18, kText, juce::Justification::centred);
        }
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
                targets.push_back({ arrow, [this, by, last](Point, bool right)
                {
                    menuFirst = juce::jlimit(0, last, menuFirst + by * (right ? 1 : 6));
                    couch.menuCursor = juce::jlimit(menuFirst, menuFirst + 11, couch.menuCursor);
                } });
            }
        }
        for (int i = first; i < juce::jmin(first + visible, (int) items.size()); ++i)
        {
            const Area row = Area(box.getX() + 16, box.getY() + (tabs ? 100.f : 56.f) + (float) (i - first) * rowStep, box.getWidth() - 32, rowStep).reduced(2);
            const bool adjustable = (bool) items[(size_t) i].change;
            const bool choosable = (bool) items[(size_t) i].choose;
            targets.push_back({ row, [this, i, adjustable, choosable, row](Point point, bool right)
            {
                couch.menuCursor = i;
                if (!adjustable) return hold(Button::A);
                if (choosable)
                {
                    if (right || point.x < row.getX() + 44) return hold(Button::Left);
                    if (point.x >= row.getRight() - 44) return hold(Button::Right);
                    return hold(Button::A);
                }
                hold(right || point.x < row.getX() + 44 ? Button::Left : Button::Right);
            } });
            const bool here = i == couch.menuRow();
            if (here)
            {
                g.setColour(kText);
                g.fillRoundedRectangle(row, 10);
            }
            const auto ink = here ? kBack : kText;
            const bool plain = couch.trackMenu || couch.library;
            if (adjustable)
            {
                Icons::chevron(g, row.withWidth(44), false, ink, 2.5f);
                Icons::chevron(g, row.withLeft(row.getRight() - 44), true, ink, 2.5f);
            }
            const auto content = row.reduced(plain && !adjustable ? 22.f : 44.f, 0);
            if (!plain && items[(size_t) i].name == "Mode")
                ModeGraphics::paintMascotMini(g, { content.getX() - 2.0f, content.getCentreY() - 10.0f, 20.0f, 20.0f },
                                              couch.isWizard(), reactor, session.isPlaying());
            else if (!plain)
                Icons::menuGlyph(g, { content.getX(), content.getCentreY() - 9.0f, 18.0f, 18.0f }, items[(size_t) i].name, here ? kBack : kLeaf);
            const float nameW = plain && !adjustable ? 360.f : 220.f;
            text(g, items[(size_t) i].name, content.withTrimmedLeft(plain ? 0.f : 26.f).withWidth(nameW), 22, ink, juce::Justification::centredLeft, here);
            if (items[(size_t) i].name == "Theme")
            {
                const float valW = juce::GlyphArrangement::getStringWidth(font(22, here), items[(size_t) i].value);
                const float dotsEnd = content.getRight() - valW - 14.0f;
                const float dotsStart = dotsEnd - 3.0f * 14.0f - 10.0f;
                if (here)
                    text(g, spec.tagline, { content.getX() + 108.0f, content.getY(), juce::jmax(0.0f, dotsStart - (content.getX() + 118.0f)), content.getHeight() },
                         16, kBack.withAlpha(0.68f), juce::Justification::centredLeft);
                const std::array<juce::Colour, 4> swatches { kBack, kLeaf, juce::Colour(spec.aura), juce::Colour(spec.prism) };
                for (int d = 0; d < 4; ++d)
                {
                    const float dx = dotsEnd - (float) (3 - d) * 14.0f - 10.0f;
                    g.setColour(here ? kBack.withAlpha(0.45f) : kText.withAlpha(0.35f));
                    g.drawEllipse(dx - 0.5f, content.getCentreY() - 5.5f, 11.0f, 11.0f, 1.0f);
                    g.setColour(swatches[(size_t) d]);
                    g.fillEllipse(dx, content.getCentreY() - 5.0f, 10.0f, 10.0f);
                }
            }
            text(g, items[(size_t) i].value, content.withTrimmedLeft(couch.library ? 360.f : 248.f), 22, here ? kBack : kDim, juce::Justification::centredRight, here);
        }

        // Visual side-by-side Goblin / Wizard mode picker inside the Options menu
        if (tabs && couch.menuTab == Couch::MenuTab::Options)
        {
            const Area showcase { box.getX() + 18.0f, box.getBottom() - 134.0f, box.getWidth() - 36.0f, 120.0f };
            ModeGraphics::paintModeShowcaseCard(g, showcase, couch.isWizard(), reactor, session.isPlaying(),
                                                kBack, kPanel, kText, kDim, kLeaf, juce::Colour(spec.aura), intensity);
            targets.push_back({ showcase, [this, showcase](Point pt, bool)
            {
                const bool wantWizard = pt.x >= showcase.getCentreX();
                if (wantWizard != couch.isWizard())
                    couch.toggleMode();
            } });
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
                couch.tick(2.6, {});   // lets messages fade without triggering autosave
                view.fx.tick(2.6);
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
            write("0-library");
            tap(Button::A);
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
            couch.startQuest();
            write("0b-goblin-quest");
            couch.skipQuest();
            tap(Button::Left); tap(Button::Up); tap(Button::A); tap(Button::A); tap(Button::A);
            for (int i = 0; i < 4; ++i) { tap(Button::RB); tap(Button::Down); }
            tap(Button::RT); tap(Button::Right); tap(Button::Right);
            write("1-grooves");
            tap(Button::B); tap(Button::B); tap(Button::Down);
            tap(Button::RT);
            write("2-steps-drums");
            tap(Button::RB); tap(Button::RB);
            write("2-steps-notes");
            view.getSession().edit([](Groove& g) { g.scenes[0].patterns[2].setSteps(128); });
            write("2-overview");
            view.getSession().edit([](Groove& g) { g.scenes[0].patterns[2].add({ 38, 3, 37, 100 }); });
            couch.toggleOverview();
            tap(Button::Y);
            write("2-all-bars");
            couch.toggleOverview();
            view.getSession().undo();
            view.getSession().undo();
            tap(Button::RT);
            for (int i = 0; i < 3; ++i)
            {
                couch.tick(.016, { 0, 1 });
                couch.tick(.016, {});
            }
            write("3-jam");
            tap(Button::L3);
            tap(Button::RT);
            for (int i = 0; i < 2; ++i) tap(Button::Down);
            write("4-sound");
            // Preview Guitar Pedalboard & AIRA Vocal Strip looper sub-modules on track 7
            view.getSession().setLooperRig(7, LooperRig::Guitar);
            view.getSession().stepLooperPreset(7, 4); // Rock / Desert Fuzz
            while (couch.track() != 7) tap(Button::RB);
            tap(Button::Down); tap(Button::Down); tap(Button::Down);
            write("4b-guitar-pedalboard");
            view.getSession().setLooperRig(7, LooperRig::Vocal);
            view.getSession().setLooperPreset(7, 2); // Robot Vocoder
            write("4c-vocal-aira");
            view.getSession().undo();
            view.getSession().undo();
            view.getSession().undo();
            view.getSession().undo();
            while (couch.track() != 2) tap(Button::LB);
            tap(Button::RT);
            write("5-mix");
            view.getSession().setMixFxSlotType(2, 1, "hachiChorus");
            view.getSession().setMixFxSlotAmount(2, 1, 0.65f);
            couch.openMixRack(2);
            write("5b-mix-rack");
            couch.closeMixRack();
            tap(Button::LB); tap(Button::LB);
            tap(Button::R3);
            write("5-voices");
            tap(Button::B);
            tap(Button::RB); tap(Button::RB);
            tap(Button::Back);
            write("6-menu");
            tap(Button::Back);
            const auto theme = [&]
            {
                tap(Button::Back); tap(Button::LT); tap(Button::LT);
                for (auto& item : couch.menuItems())
                    if (item.name == "Theme") item.change(1);
                tap(Button::Back);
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
            tap(Button::RT);
            for (int i = 0; i < (int) couch.menuItems().size() && couch.menuItems()[(size_t) couch.menuRow()].name != "Break slicer"; ++i)
                tap(Button::Down);
            tap(Button::A);
            write("10-slicer");
            tap(Button::Back);
            theme();
            view.getSession().edit([](Groove& g) { g.concertA = 432; });
            tap(Button::RT); tap(Button::RT);
            write("11-astral");

            // Preview the extreme themes + live audio-reactive states
            const auto seedEnergy = [&](float e)
            {
                view.beatGlow = e;
                view.masterPeak = e * 0.88f;
                view.meters = { e * 0.9f, e * 0.55f, e * 0.82f, e * 0.72f, e * 0.48f, e * 0.65f, e * 0.5f, e * 0.4f };
                view.reactor.bass = e * 0.85f;
                view.reactor.mid = e * 0.65f;
                view.reactor.high = e * 0.55f;
                view.reactor.scopeMix = 1.f;
                view.reactor.energy = e * 0.8f;
                view.reactor.kickPulse = e * 0.9f;
                view.reactor.masterHold = e * 0.92f;
                view.reactor.phase = 4.2f;
                for (size_t i = 0; i < view.reactor.wave.size(); ++i)
                    view.reactor.wave[i] = std::sin((float) i * 0.35f) * 0.55f * e + std::cos((float) i * 0.85f) * 0.25f * e;
                for (size_t i = 0; i < view.reactor.bands.size(); ++i)
                    view.reactor.bands[i] = juce::jlimit(0.0f, 1.0f, (0.35f + 0.55f * std::abs(std::sin((float) i * 0.7f + 0.8f))) * e);
            };
            seedEnergy(0.85f);
            theme(); write("12-acid-warp");
            tap(Button::Back);
            tap(Button::LT); tap(Button::LT);
            for (int i = 0; i < (int) couch.menuItems().size() && couch.menuItems()[(size_t) couch.menuRow()].name != "Theme"; ++i)
                tap(Button::Down);
            write("12b-menu-theme");
            tap(Button::Back);
            theme(); tap(Button::RT); tap(Button::RT); write("13-blacklight-jam");
            theme(); tap(Button::LT); tap(Button::LT); write("14-mycelium");
            theme(); tap(Button::RT); tap(Button::RT); tap(Button::RT); write("15-vaporwave-sound");
            theme(); tap(Button::RT); write("16-420-haze-mix");
            theme(); tap(Button::LT); tap(Button::LT); tap(Button::LT); write("17-phosphor-steps");
            theme(); tap(Button::LT); write("18-daytripper-scenes");

            // Dedicated Goblin Mode & Wizard Mode showcase snapshots on classic dark Kush theme
            theme();
            view.reactor.clock = 1.42;
            seedEnergy(0.75f);
            tap(Button::Back);
            tap(Button::LT); tap(Button::LT);
            for (int i = 0; i < (int) couch.menuItems().size() && couch.menuItems()[(size_t) couch.menuRow()].name != "Mode"; ++i)
                tap(Button::Down);
            write("19-wizard-options");
            couch.toggleMode();
            view.reactor.clock = 1.95; // Frame 2: Cosmic exhale smoke cloud!
            write("20-goblin-options");
            tap(Button::Back);
            tap(Button::RT); tap(Button::RT);
            write("21-goblin-jam");
            couch.toggleMode();
            view.reactor.clock = 1.05;
            write("22-goblin-jam");
        }
        {
            // The track menu (Scenes, left onto the track names, A) and its browser.
            CouchView view;
            auto& couch = view.getCouch();
            const auto tap = [&](Button b) { couch.button(b, true); couch.button(b, false); };
            const auto write = [&](const juce::String& name)
            {
                couch.tick(2.6, {});
                view.fx.tick(2.6);
                const auto file = folder.getChildFile(name + ".png");
                file.deleteFile();
                juce::FileOutputStream stream(file);
                juce::PNGImageFormat().writeImageToStream(view.createComponentSnapshot(view.getLocalBounds()), stream);
            };
            view.routeButton(Button::Start, true);
            view.routeButton(Button::Start, false);
            tap(Button::A);
            view.getSession().setSound(5, *findSound("Anthem Lead"));
            tap(Button::Left);
            for (int i = 0; i < 5; ++i) tap(Button::Down);
            write("23-track-header");
            tap(Button::A);
            write("24-track-menu");
            tap(Button::Down);
            tap(Button::A);
            write("25-type-list");
            tap(Button::A);
            write("26-preset-list");
            tap(Button::B);
            tap(Button::B);
            tap(Button::B);
            const bool wasAdvanced = couch.isAdvanced();
            if (!wasAdvanced) couch.toggleMode();
            tap(Button::RT); tap(Button::RT); tap(Button::RT);
            write("27-goblin-sound");
            for (int i = 0; i < 3; ++i) tap(Button::LB);   // track 2: Acid Drip (deep 3-column Goblin analog synth)
            tap(Button::Down);
            write("27b-goblin-analog");
            for (int i = 0; i < 2; ++i) tap(Button::LB);   // the drum kit's pad mix
            write("28-goblin-drums");
            if (!wasAdvanced) couch.toggleMode();
            // The Auto page, with a filter sweep recorded on the bass.
            view.getSession().edit([](Groove& g)
            {
                auto& p = g.scenes[0].patterns[2];
                auto& lane = p.automation["Brightness"];
                lane.assign((size_t) p.steps, -1.f);
                for (int i = 0; i < p.steps; ++i) lane[(size_t) i] = .25f + .6f * (float) i / (float) p.steps;
            });
            while (couch.track() != 2) tap(Button::RB);
            while (couch.page() != Couch::Page::Auto) tap(Button::RT);
            write("29-auto");
            view.getSession().undo();
        }
        AppIdentity::testRoot().deleteRecursively();
    }

}
