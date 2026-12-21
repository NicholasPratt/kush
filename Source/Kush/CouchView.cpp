#include "CouchView.h"

namespace Kush
{
    namespace
    {
        constexpr float kWidth = 1280, kHeight = 720, kMargin = 44;
        const juce::Colour kBack { 0xff0d0a14 }, kPanel { 0xff1a1526 }, kCell { 0xff272038 }, kText { 0xfff4effc },
                           kDim { 0xff9a90b5 }, kLeaf { 0xff8be78b }, kRecord { 0xffff5d62 };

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

        juce::String pitchName(const Couch& couch, int pitch)
        {
            return couch.isDrums() ? juce::String(kDrumNames[(size_t) juce::jlimit(0, kDrumRows - 1, pitch - kFirstDrumNote)])
                                   : juce::MidiMessage::getMidiNoteName(pitch, true, true, 4);
        }
    }

    CouchView::CouchView()
    {
        setOpaque(true);
        setWantsKeyboardFocus(true);
        setSize((int) kWidth, (int) kHeight);
        pads.onButton = [this](Button b, bool down) { couch.button(b, down); };
        pads.onConnection = [this](const juce::StringArray& names) { couch.say(names.isEmpty() ? "Controller disconnected" : names.joinIntoString(", ") + " connected"); };
        couch.onRumble = [this](float strength, int ms) { pads.rumble(strength, ms); };
        lastTick = juce::Time::getMillisecondCounterHiRes();
        startTimerHz(60);
    }

    CouchView::~CouchView() { stopTimer(); }

    void CouchView::timerCallback()
    {
        const double now = juce::Time::getMillisecondCounterHiRes();
        const double seconds = juce::jlimit(0.0, 0.1, (now - std::exchange(lastTick, now)) / 1000.0);
        auto sticks = pads.getSticks();
        const auto key = [this](int code) { return hasKeyboardFocus(true) && juce::KeyPress::isKeyCurrentlyDown(code) ? 1.0f : 0.0f; };
        sticks.rightY = juce::jlimit(-1.0f, 1.0f, sticks.rightY + key('i') - key('k'));
        sticks.rightX = juce::jlimit(-1.0f, 1.0f, sticks.rightX + key('l') - key('j'));
        pollKeyboard();
        couch.tick(seconds, sticks);

        for (int t = 0; t < kTracks; ++t)
        {
            auto& m = session.mixer(t);
            const float peak = juce::jmax(m.peakL.exchange(0), m.peakR.exchange(0));
            meters[(size_t) t] = juce::jmax(peak, meters[(size_t) t] * (float) std::exp(-seconds * 7.0));
        }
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
                couch.button((Button) b, now[(size_t) b]);
            }
    }

    bool CouchView::keyPressed(const juce::KeyPress& k)
    {
        pollKeyboard();
        return !k.getModifiers().isCommandDown();   // ours, so the Mac doesn't beep
    }

    bool CouchView::keyStateChanged(bool) { pollKeyboard(); return false; }
    void CouchView::focusLost(FocusChangeType) { pollKeyboard(); }

    //==============================================================================
    void CouchView::paint(juce::Graphics& g)
    {
        g.fillAll(kBack);
        const float scale = juce::jmin((float) getWidth() / kWidth, (float) getHeight() / kHeight);
        g.addTransform(juce::AffineTransform::scale(scale).translated(((float) getWidth() - kWidth * scale) / 2, ((float) getHeight() - kHeight * scale) / 2));

        paintHeader(g);
        const Area page { kMargin, 104, kWidth - 2 * kMargin, 530 };
        switch (couch.page())
        {
            case Couch::Page::Scenes: paintScenes(g, page); break;
            case Couch::Page::Steps:  paintSteps(g, page); break;
            case Couch::Page::Jam:    paintJam(g, page); break;
            case Couch::Page::Sound:  paintSound(g, page); break;
            case Couch::Page::Mix:    paintMix(g, page); break;
        }
        if (couch.isMenuOpen())
            paintMenu(g);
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
        g.fillRoundedRectangle(kMargin - 12, 26, 122, 48, 14);
        text(g, "KUSH", { kMargin, 26, 110, 48 }, 38, kLeaf, juce::Justification::centredLeft, true);
        text(g, session.getName(), { 178, 24, 210, 28 }, 22, kText, juce::Justification::centredLeft, true);
        const auto& key = session.getGroove().key;
        text(g, juce::String(juce::roundToInt(session.getBpm())) + " BPM   " + Scales::rootNames[(size_t) key.root] + " " + Scales::all[(size_t) key.scale].name,
             { 178, 50, 210, 24 }, 17, kDim);

        float x = 404;
        x += paintButton(g, Button::LT, x, 50) + 10;
        for (int p = 0; p < Couch::kPages; ++p)
        {
            const bool here = p == (int) couch.page();
            const Area tab { x, 28, 96, 44 };
            if (here)
            {
                g.setColour(kText);
                g.fillRoundedRectangle(tab, 12);
            }
            text(g, Couch::nameOf((Couch::Page) p), tab, 21, here ? kBack : kDim, juce::Justification::centred, true);
            x += 100;
        }
        paintButton(g, Button::RT, x + 6, 50);

        const Area status { kWidth - kMargin - 190, 28, 190, 44 };
        const bool recording = couch.isRecording() && couch.page() == Couch::Page::Jam;
        const auto state = !session.isPlaying() ? juce::String("Stopped") : recording ? juce::String("Recording")
                           : session.isSongMode() ? juce::String("Song") : "Scene " + juce::String(session.getScene() + 1);
        text(g, state, status, 22, recording ? kRecord : session.isPlaying() ? kLeaf : kDim, juce::Justification::centredRight, true);
    }

    float CouchView::paintButton(juce::Graphics& g, Button b, float x, float centreY, float size)
    {
        if (b >= Button::Up && b <= Button::Right)
        {
            // A D-pad with the arm lit.
            const Area pad { x, centreY - size / 2, size, size };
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
            text(g, hints[i].text, { x, y - 16, width, 32 }, 19, kText);
            x += width + 20;
        }
        float right = kWidth - kMargin;
        for (auto [b, what] : { std::pair { Button::Back, "Menu" }, { Button::Start, session.isPlaying() ? "Stop" : "Play" } })
        {
            const float words = juce::GlyphArrangement::getStringWidth(font(19), what) + 6;
            const float label = juce::jmax(28.0f * 1.3f, juce::GlyphArrangement::getStringWidth(font(28 * 0.58f, true), pads.label(b)) + 14);
            right -= words;
            text(g, what, { right, y - 16, words, 32 }, 19, kDim);
            right -= label + 7;
            paintButton(g, b, right, y);
            right -= 18;
        }
    }

    //==============================================================================
    void CouchView::paintScenes(juce::Graphics& g, Area area)
    {
        const auto& groove = session.getGroove();
        const float left = 160, headerHeight = 58, gap = 6;
        const float cellW = (area.getWidth() - left) / kScenes, cellH = (area.getHeight() - headerHeight) / kTracks;
        const double step = session.getStep();

        for (int s = 0; s < kScenes; ++s)
        {
            const auto& scene = groove.scenes[(size_t) s];
            const bool current = s == session.getScene(), queued = s == session.getQueuedScene();
            const Area head = Area(area.getX() + left + (float) s * cellW, area.getY(), cellW, headerHeight).reduced(gap / 2);
            const bool blink = queued && ((int) (juce::Time::getMillisecondCounter() / 160) & 1) != 0;
            g.setColour(current && !blink ? kLeaf : blink ? kLeaf.withAlpha(0.5f) : kPanel);
            g.fillRoundedRectangle(head, 10);
            const auto ink = current || blink ? kBack : scene.isEmpty() ? kDim : kText;
            text(g, juce::String(s + 1), head.reduced(12, 0), 28, ink, juce::Justification::centredLeft, true);
            if (!scene.isEmpty())
                text(g, juce::String::charToString(0x00d7) + juce::String(scene.repeats), head.reduced(12, 0), 20, ink, juce::Justification::centredRight);
            if (couch.onSceneHeader() && s == couch.sceneCursor())
                drawCursor(g, head, 10);

            for (int t = 0; t < kTracks; ++t)
            {
                const auto& p = scene.patterns[(size_t) t];
                const bool muted = session.mixer(t).mute.load();
                const Area cell = Area(area.getX() + left + (float) s * cellW, area.getY() + headerHeight + (float) t * cellH, cellW, cellH).reduced(gap / 2);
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
            const bool muted = session.mixer(t).mute.load();
            g.setColour(muted ? kCell : colourOf(t));
            g.fillRoundedRectangle(row.withWidth(8).reduced(0, 5), 4);
            text(g, session.mixer(t).name, row.withTrimmedLeft(20).withTrimmedBottom(cellH * 0.36f), 23, muted ? kDim : kText, juce::Justification::centredLeft, true);
            text(g, muted ? juce::String("Muted") : groove.tracks[(size_t) t].sound, row.withTrimmedLeft(20).withTrimmedTop(cellH * 0.54f).withTrimmedRight(8), 15, kDim);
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
        text(g, groove.tracks[(size_t) couch.track()].sound, top.withTrimmedLeft(236).withWidth(330), 20, kDim);
        for (int i = 0; i < pages && pages > 1; ++i)
        {
            const Area dot { top.getRight() - (float) (pages - i) * 30, top.getCentreY() - 9, 24, 18 };
            const bool playing = session.isPlaying() && (int) std::fmod(session.getStep(), p.steps) / kStepsPerBar == i;
            g.setColour(i == page ? kText : playing ? kLeaf : kCell);
            g.fillRoundedRectangle(dot, 5);
        }
        text(g, "Scene " + juce::String(session.getScene() + 1) + (pages > 1 ? "   bar " + juce::String(page + 1) + " of " + juce::String(pages) : juce::String()),
             top.withTrimmedRight(pages > 1 ? (float) pages * 30 + 12 : 0), 20, kText, juce::Justification::centredRight);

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
                if (groove.key.contains(n) || n == couch.cursorPitch())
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
            text(g, pitchName(couch, pitch), { area.getX(), area.getY() + 8 + (float) r * cellH, left - 14, cellH }, 19,
                 here ? kText : !couch.isDrums() && groove.key.isRoot(pitch) ? colour : kDim, juce::Justification::centredRight, here);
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
        text(g, session.getGroove().tracks[(size_t) couch.track()].sound, top.withTrimmedLeft(236).withWidth(330), 20, kDim);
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
            const bool down = couch.isJamPadDown(i);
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
        text(g, name, top.withTrimmedLeft(260).withTrimmedBottom(30), 36, kText, juce::Justification::centredLeft, true);
        text(g, (sound != nullptr ? sound->category : juce::String()) + (couch.isDrums() ? "   shaping: " + pitchName(couch, couch.cursorPitch()) : juce::String()),
             top.withTrimmedLeft(260).withTrimmedTop(54), 19, kDim);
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
            g.setColour(kCell.brighter(0.1f));
            g.fillRoundedRectangle(bar, 8);
            g.setColour(colour);
            g.fillRoundedRectangle(bar.withWidth(juce::jmax(16.0f, bar.getWidth() * juce::jlimit(0.0f, 1.0f, m.get()))), 8);
            text(g, m.text(), row.withTrimmedRight(16).withLeft(row.getRight() - 106), 19, here ? kText : kDim, juce::Justification::centredRight);
            if (here)
                drawCursor(g, row, 12);
        }
    }

    void CouchView::paintMix(juce::Graphics& g, Area area)
    {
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
        const Area box { kWidth / 2 - 330, 98, 660, 546 };
        g.setColour(kPanel);
        g.fillRoundedRectangle(box, 22);
        text(g, couch.menuTitle(), box.withHeight(56).reduced(30, 0), 27, kLeaf, juce::Justification::centredLeft, true);
        const auto items = couch.menuItems();
        constexpr int visible = 12;
        const int first = juce::jlimit(0, juce::jmax(0, (int) items.size() - visible), couch.menuRow() - visible / 2);
        for (int i = first; i < juce::jmin(first + visible, (int) items.size()); ++i)
        {
            const Area row = Area(box.getX() + 16, box.getY() + 56 + (float) (i - first) * 40, box.getWidth() - 32, 40).reduced(2);
            const bool here = i == couch.menuRow();
            if (here)
            {
                g.setColour(kText);
                g.fillRoundedRectangle(row, 10);
            }
            text(g, items[(size_t) i].name, row.reduced(14, 0), 22, here ? kBack : kText, juce::Justification::centredLeft, here);
            text(g, items[(size_t) i].value, row.reduced(14, 0), 22, here ? kBack : kDim, juce::Justification::centredRight, here);
        }
    }
}
