#include "Couch.h"

namespace Kush
{
    namespace
    {
        constexpr int kLowestPitch = 24, kHighestPitch = 96;
        int wrap(int v, int size) { return (v % size + size) % size; }
        bool isDirection(Button b) { return b >= Button::Up && b <= Button::Right; }
        // The pads of the kit under the eight Jam buttons, the ones you want most first.
        constexpr int kJamDrums[2][8] { { 12, 14, 1, 4, 2, 0, 3, 5 }, { 6, 7, 8, 9, 10, 11, 13, 15 } };
    }

    const char* Couch::nameOf(Page p)
    {
        static const char* names[kPages] { "Scenes", "Steps", "Jam", "Sound", "Mix" };
        return names[(size_t) p];
    }

    Couch::Couch(Session& s) : session(s)
    {
        for (int t = 0; t < kTracks; ++t)
            pitches[(size_t) t] = noteInKey(session.getGroove().key, roleOf(t) == Role::Bass ? 33 : 57, 0);
        jamHeld.fill(-1);
        rumbleOn = session.getSetting("KushRumble", "1") == "1";
    }

    const Pattern& Couch::pattern() const
    {
        return session.getGroove().scenes[(size_t) session.getScene()].patterns[(size_t) currentTrack];
    }

    void Couch::editPattern(const std::function<void(Pattern&)>& change)
    {
        session.edit([&](Groove& g) { change(g.scenes[(size_t) session.getScene()].patterns[(size_t) currentTrack]); }, stroke && strokeEdited);
        strokeEdited = stroke;
    }

    void Couch::say(const juce::String& text)
    {
        messageText = text;
        messageLeft = 2.5;
    }

    //==============================================================================
    void Couch::button(Button b, bool isDown)
    {
        if (down[(size_t) b] == isDown)
            return;
        down[(size_t) b] = isDown;
        if (isDown)
            press(b);
        else
            release(b);
    }

    void Couch::press(Button b)
    {
        const bool jamming = currentPage == Page::Jam && !menuOpen;
        if (b == Button::Start)
            return session.togglePlay();
        if (b == Button::Back)
        {
            letGo();
            menuOpen = !menuOpen;
            choosingSong = false;
            menuCursor = 0;
            return;
        }
        if (jamming)
            if (const auto pad = std::find(kJamButtons.begin(), kJamButtons.end(), b); pad != kJamButtons.end())
                return jam((int) (pad - kJamButtons.begin()), true);
        if (isDirection(b))
        {
            repeating = (int) b;
            repeatIn = kRepeatDelay;
            return move(b == Button::Right ? 1 : b == Button::Left ? -1 : 0, b == Button::Up ? 1 : b == Button::Down ? -1 : 0);
        }
        if (menuOpen)
        {
            const auto items = menuItems();
            if (b == Button::B)
            {
                if (choosingSong)
                    choosingSong = false;
                else
                    menuOpen = false;
                menuCursor = 0;
            }
            else if (b == Button::A && juce::isPositiveAndBelow(menuCursor, (int) items.size()))
            {
                if (items[(size_t) menuCursor].choose)
                    items[(size_t) menuCursor].choose();
                else if (items[(size_t) menuCursor].change)
                    items[(size_t) menuCursor].change(1);
            }
            return;
        }
        switch (b)
        {
            case Button::LT: return turnPage(-1);
            case Button::RT: return turnPage(1);
            case Button::LB: return changeTrack(-1);
            case Button::RB: return changeTrack(1);
            case Button::L3:
                letGo();
                return say(session.undo() ? "Undone" : "Nothing to undo");
            case Button::R3:
                if (!jamming)
                {
                    letGo();
                    return say(session.redo() ? "Redone" : "Nothing to redo");
                }
                recording = !recording;
                if (recording && !session.isPlaying())
                    session.play();
                return say(recording ? "Recording what you play" : "Recording off");
            default: break;
        }
        switch (currentPage)
        {
            case Page::Scenes: return pressScenes(b);
            case Page::Steps:  return pressSteps(b);
            case Page::Sound:  return pressSound(b);
            case Page::Mix:    return pressMix(b);
            case Page::Jam:    break;
        }
    }

    void Couch::release(Button b)
    {
        if ((int) b == repeating)
            repeating = -1;
        if (const auto pad = std::find(kJamButtons.begin(), kJamButtons.end(), b); pad != kJamButtons.end())
            jam((int) (pad - kJamButtons.begin()), false);
        if (b == Button::A)
        {
            if (stroke && grabbed && !grabbedNew && !grabbedMoved)   // tapped a note that was there
                editPattern([&](Pattern& p) { p.remove(grabStep, cursorPitch()); });
            stroke = strokeEdited = grabbed = false;
            stopPreview();
        }
        if (b == Button::B && clearing)
        {
            clearing = false;
            if (currentPage == Page::Steps && !menuOpen)   // a tap: just the note here
                if (const auto* n = pattern().covering(step % pattern().steps, cursorPitch()))
                    editPattern([at = n->step, pitch = n->pitch](Pattern& p) { p.remove(at, pitch); });
        }
    }

    /** Ends everything being held, before the page or song changes under it. */
    void Couch::letGo()
    {
        for (int i = 0; i < (int) jamHeld.size(); ++i)
            jam(i, false);
        stroke = strokeEdited = grabbed = clearing = false;
        repeating = -1;
        stopPreview();
    }

    void Couch::turnPage(int by)
    {
        letGo();
        currentPage = (Page) wrap((int) currentPage + by, kPages);
        if (currentPage == Page::Steps)
            step = juce::jmin(step, pattern().steps - 1);
    }

    void Couch::changeTrack(int by)
    {
        letGo();
        currentTrack = wrap(currentTrack + by, kTracks);
        header = false;
        macroRow = 0;
        step = juce::jmin(step, pattern().steps - 1);
    }

    void Couch::move(int dx, int dy)
    {
        if (menuOpen)
        {
            const auto items = menuItems();
            if (dy != 0)
                menuCursor = wrap(menuCursor - dy, juce::jmax(1, (int) items.size()));
            else if (juce::isPositiveAndBelow(menuCursor, (int) items.size()) && items[(size_t) menuCursor].change)
                items[(size_t) menuCursor].change(dx);
            return;
        }
        switch (currentPage)
        {
            case Page::Scenes:
                sceneColumn = juce::jlimit(0, kScenes - 1, sceneColumn + dx);
                if (dy > 0 && currentTrack == 0)
                    header = true;
                else if (dy < 0 && header)
                    header = false;
                else
                    currentTrack = juce::jlimit(0, kTracks - 1, currentTrack - dy);
                break;
            case Page::Steps:
                moveInSteps(dx, dy);
                break;
            case Page::Sound:
            {
                const auto macros = session.getMacros(currentTrack, drumRow);
                macroRow = juce::jlimit(0, (int) macros.size(), macroRow - dy);
                if (dx == 0)
                    break;
                if (macroRow > 0)
                    macros[(size_t) macroRow - 1].set(macros[(size_t) macroRow - 1].get() + (float) dx * 0.04f);
                else if (const auto* sound = findSound(session.getGroove().tracks[(size_t) currentTrack].sound))
                    session.setSound(currentTrack, neighbourOf(*sound, dx));
                break;
            }
            case Page::Mix:
                if (down[(size_t) Button::A] && dx != 0)
                    session.mixer(currentTrack).pan = juce::jlimit(-1.0f, 1.0f, session.mixer(currentTrack).pan.load() + (float) dx * 0.1f);
                else if (dx != 0)
                    currentTrack = juce::jlimit(0, kTracks - 1, currentTrack + dx);
                if (dy != 0)
                    session.setVolume(currentTrack, session.mixer(currentTrack).volumeDb.load() + (float) dy);
                break;
            case Page::Jam:
                break;
        }
    }

    //==============================================================================
    void Couch::pressScenes(Button b)
    {
        auto& groove = session.getGroove();
        if (b == Button::A)
            session.launch(sceneColumn);
        else if (b == Button::B)
        {
            clearing = true;
            clearHeld = 0;
        }
        else if (b == Button::X && header)
            session.edit([&](Groove& g) { auto& r = g.scenes[(size_t) sceneColumn].repeats; r = r >= 8 ? 1 : r * 2; });
        else if (b == Button::X)
            session.toggleMute(currentTrack);
        else if (b == Button::Y)
        {
            if (groove.scenes[(size_t) sceneColumn].isEmpty())
                return say("Nothing in this scene to copy");
            for (int s = 0; s < kScenes; ++s)
                if (groove.scenes[(size_t) s].isEmpty())
                {
                    session.edit([&](Groove& g) { g.scenes[(size_t) s] = g.scenes[(size_t) sceneColumn]; });
                    say("Copied to scene " + juce::String(s + 1));
                    sceneColumn = s;
                    return;
                }
            say("All eight scenes are in use");
        }
    }

    void Couch::clearHeldThing()
    {
        clearing = false;
        if (currentPage == Page::Scenes && header)
        {
            session.edit([&](Groove& g) { g.scenes[(size_t) sceneColumn] = {}; });
            say("Cleared scene " + juce::String(sceneColumn + 1));
        }
        else
        {
            const int s = currentPage == Page::Scenes ? sceneColumn : session.getScene();
            session.edit([&](Groove& g) { g.scenes[(size_t) s].patterns[(size_t) currentTrack].notes.clear(); });
            say("Cleared " + session.mixer(currentTrack).name);
        }
    }

    //==============================================================================
    void Couch::pressSteps(Button b)
    {
        if (b == Button::A)
            placeOrGrab();
        else if (b == Button::B)
        {
            clearing = true;
            clearHeld = 0;
        }
        else if (b == Button::X)
        {
            if (const auto* n = pattern().covering(step, cursorPitch()))
            {
                auto note = *n;
                note.velocity = note.velocity > (kNormal + kAccent) / 2 ? kGhost : note.velocity > (kGhost + kNormal) / 2 ? kAccent : kNormal;
                editPattern([&](Pattern& p) { p.add(note); });
                say(note.velocity == kAccent ? "Accent" : note.velocity == kGhost ? "Quiet" : "Normal");
            }
        }
        else if (b == Button::Y)
            rollPattern();
    }

    void Couch::rollPattern()
    {
        const auto role = isDrums() ? (currentTrack == 0 ? Role::Drums : Role::Percussion) : roleOf(currentTrack) <= Role::Percussion ? Role::Lead : roleOf(currentTrack);
        const auto rolled = rollOne(role, session.getGroove().key, pattern().steps, random);
        editPattern([&](Pattern& p) { p = rolled; });
        say("Rolled a new one");
    }

    void Couch::placeOrGrab()
    {
        stroke = true;
        strokeEdited = false;
        const auto* existing = pattern().covering(step, cursorPitch());
        if (isDrums())
        {
            erasing = existing != nullptr;
            return paint();
        }
        grabbed = true;
        grabbedMoved = false;
        grabbedNew = existing == nullptr;
        grabStep = existing != nullptr ? existing->step : step;
        if (grabbedNew)
            editPattern([&](Pattern& p) { p.add({ step, 1, cursorPitch(), kNormal }); });
        preview(cursorPitch(), kNormal);
    }

    void Couch::paint()
    {
        const int pitch = cursorPitch();
        if (!erasing && !pattern().at(step, pitch))
            preview(pitch, kNormal);
        editPattern([&](Pattern& p)
        {
            if (erasing)
                p.remove(step, pitch);
            else if (p.at(step, pitch) == nullptr)
                p.add({ step, 1, pitch, kNormal });
        });
    }

    void Couch::moveInSteps(int dx, int dy)
    {
        if (stroke && grabbed)
        {
            const auto* n = pattern().at(grabStep, cursorPitch());
            if (n == nullptr)
                return;
            auto note = *n;
            grabbedMoved = true;
            const int from = note.pitch;
            note.length = juce::jmax(1, note.length + dx);
            if (dy != 0)
                if (const int to = session.getGroove().key.step(note.pitch, dy); to >= kLowestPitch && to <= kHighestPitch)
                    note.pitch = to;
            editPattern([&](Pattern& p) { p.remove(grabStep, from); p.add(note); });
            pitches[(size_t) currentTrack] = note.pitch;
            if (note.pitch != from)
                preview(note.pitch, note.velocity);
            return;
        }
        step = wrap(step + dx, pattern().steps);
        if (isDrums())
            drumRow = juce::jlimit(0, kDrumRows - 1, drumRow + dy);
        else if (dy != 0)
            if (const int to = session.getGroove().key.step(cursorPitch(), dy); to >= kLowestPitch && to <= kHighestPitch)
                pitches[(size_t) currentTrack] = to;
        if (stroke)
            paint();
    }

    /** Lets you hear a note as you place it. While playing, you'll hear it come round anyway. */
    void Couch::preview(int pitch, int velocity)
    {
        stopPreview();
        if (session.isPlaying())
            return;
        previewTrack = currentTrack;
        previewPitch = pitch;
        previewLeft = 0.25;
        session.noteOn(previewTrack, pitch, velocity);
    }

    void Couch::stopPreview()
    {
        if (previewTrack >= 0)
            session.noteOff(previewTrack, previewPitch);
        previewTrack = -1;
    }

    //==============================================================================
    void Couch::pressSound(Button b)
    {
        const auto* sound = findSound(session.getGroove().tracks[(size_t) currentTrack].sound);
        if ((b == Button::X || b == Button::Y) && sound != nullptr)
            session.setSound(currentTrack, nextCategory(*sound, b == Button::Y ? 1 : -1));
        else if (b == Button::A)
        {
            stopPreview();
            previewTrack = currentTrack;
            previewPitch = cursorPitch();
            previewLeft = 4.0;   // or until A is let go
            session.noteOn(previewTrack, previewPitch, 100);
        }
        else if (b == Button::B && macroRow > 0)
        {
            const auto macros = session.getMacros(currentTrack, drumRow);
            macros[(size_t) macroRow - 1].set(0.0f);
        }
    }

    void Couch::pressMix(Button b)
    {
        if (b == Button::X)
            session.toggleMute(currentTrack);
        else if (b == Button::Y)
            session.toggleSolo(currentTrack);
    }

    //==============================================================================
    int Couch::jamPitch(int pad) const
    {
        if (isDrums())
            return kFirstDrumNote + kJamDrums[octave != 0 ? 1 : 0][(size_t) pad];
        const int base = (roleOf(currentTrack) == Role::Bass ? 33 : 57) + octave * 12;
        return juce::jlimit(0, 127, noteInKey(session.getGroove().key, base, pad));
    }

    void Couch::jam(int pad, bool isDown)
    {
        auto& held = jamHeld[(size_t) pad];
        if (isDown)
        {
            held = jamPitch(pad);
            jamTrack = currentTrack;
            session.noteOn(jamTrack, held, 105);
            if (recording && session.isPlaying() && !session.isSongMode() && session.getQueuedScene() < 0)
            {
                const auto& scene = session.getGroove().scenes[(size_t) session.getScene()];
                const int at = juce::roundToInt(session.getStep()) % scene.steps();
                takes.push_back({ jamTrack, held, at % scene.patterns[(size_t) jamTrack].steps, session.getScene() });
            }
        }
        else if (held >= 0)
        {
            session.noteOff(jamTrack, held);
            for (auto& take : takes)
                if (take.pitch == held && take.track == jamTrack)
                    take.released = true;
            held = -1;
        }
    }

    void Couch::tickRecording(double seconds)
    {
        const double steps = seconds * session.getBpm() / 60.0 * kStepsPerBeat;
        for (auto it = takes.begin(); it != takes.end();)
        {
            if (!it->released)
                it->held += steps;
            // Wait until its step has gone by: written sooner, it would sound twice.
            const bool ready = it->released && (it->held += it->held < 1.0 ? steps : 0.0) >= 1.0;
            if (!ready)
            {
                ++it;
                continue;
            }
            session.edit([&](Groove& g)
            {
                g.scenes[(size_t) it->scene].patterns[(size_t) it->track].add({ it->step, juce::jmax(1, juce::roundToInt(it->held)), it->pitch, 105 });
            });
            it = takes.erase(it);
        }
    }

    //==============================================================================
    std::vector<Couch::MenuItem> Couch::menuItems()
    {
        std::vector<MenuItem> items;
        if (choosingSong)
        {
            for (auto& song : songs)
                items.push_back({ song.getFileName(), song.getChildFile(Project::kProjectFileName).getLastModificationTime().formatted("%d %b"), {}, [this, song] { openSong(song); } });
            return items;
        }
        auto& groove = session.getGroove();
        const auto onOff = [](bool on) { return juce::String(on ? "On" : "Off"); };
        items.push_back({ "Tempo", juce::String(juce::roundToInt(session.getBpm())) + " BPM", [this](int by) { session.setBpm(std::round(session.getBpm()) + by); }, {} });
        items.push_back({ "Swing", juce::String(groove.swing) + "%", [this](int by) { session.edit([by](Groove& g) { g.swing = juce::jlimit(0, 66, g.swing + by * 3); }); }, {} });
        items.push_back({ "Key", Scales::rootNames[(size_t) groove.key.root], [this](int by) { session.edit([by](Groove& g) { changeKey(g, { wrap(g.key.root + by, 12), g.key.scale }); }); }, {} });
        items.push_back({ "Scale", Scales::all[(size_t) groove.key.scale].name, [this](int by) { session.edit([by](Groove& g) { changeKey(g, { g.key.root, wrap(g.key.scale + by, (int) Scales::all.size()) }); }); }, {} });
        const int bars = pattern().steps / kStepsPerBar;
        items.push_back({ session.mixer(currentTrack).name + " pattern", juce::String(bars) + (bars == 1 ? " bar" : " bars"), [this](int by)
        {
            session.edit([&](Groove& g)
            {
                auto& p = g.scenes[(size_t) session.getScene()].patterns[(size_t) currentTrack];
                p.setSteps(juce::jlimit(kStepsPerBar, kMaxSteps, by > 0 ? p.steps * 2 : p.steps / 2));
            });
            step = juce::jmin(step, pattern().steps - 1);
        }, {} });
        items.push_back({ "Play", session.isSongMode() ? "Whole song" : "One scene", [this](int) { session.setSongMode(!session.isSongMode()); }, {} });
        items.push_back({ "Feel the kick", onOff(rumbleOn), [this](int) { rumbleOn = !rumbleOn; session.setSetting("KushRumble", rumbleOn ? "1" : "0"); }, {} });
        items.push_back({ "Full screen", {}, {}, [this] { if (onToggleFullScreen) onToggleFullScreen(); } });
        items.push_back({ "New song", {}, {}, [this]
        {
            if (session.needsSaving() && !saveNow())
                return;
            session.newSong();
            takes.clear();
            menuOpen = false;
            say(session.getName());
        } });
        items.push_back({ "Open a song", {}, {}, [this]
        {
            songs = Session::listSongs();
            if (songs.empty())
                return say("No saved songs yet");
            choosingSong = true;
            menuCursor = 0;
        } });
        items.push_back({ "Export WAV", {}, {}, [this] { say("Exporting " + session.getName() + "..."); exportIn = 3; } });
        items.push_back({ "Quit", {}, {}, [this] { if (onQuit) onQuit(); } });
        return items;
    }

    bool Couch::saveNow()
    {
        juce::String error;
        unsavedFor = 0;
        if (session.save(error))
            return true;
        say("Couldn't save: " + error);
        return false;
    }

    void Couch::openSong(const juce::File& folder)
    {
        if (session.needsSaving() && !saveNow())
            return;
        juce::String error;
        takes.clear();
        if (!session.open(folder, error))
            return say(error);
        menuOpen = choosingSong = false;
        sceneColumn = step = 0;
        say(session.getName());
    }

    void Couch::exportSong()
    {
        juce::String error;
        const auto file = Session::exportsFolder().getNonexistentChildFile(session.getName(), ".wav", true);
        say(session.exportSong(file, error) ? "Saved " + file.getFileName() + " in Music/Kush" : error);
    }

    //==============================================================================
    void Couch::tick(double seconds, const Sticks& sticks)
    {
        session.tick();
        messageLeft -= seconds;
        if (previewTrack >= 0 && (previewLeft -= seconds) <= 0)
            stopPreview();

        const bool jamming = currentPage == Page::Jam && !menuOpen;
        if (jamming)
        {
            // Left stick: up an octave, or the kit's other eight pads. A flick, then back to the middle.
            if (std::abs(sticks.leftX) < 0.35f)
                octaveMoved = false;
            else if (!octaveMoved && std::abs(sticks.leftX) > 0.6f)
            {
                octaveMoved = true;
                octave = juce::jlimit(-2, 2, octave + (sticks.leftX > 0 ? 1 : -1));
            }
        }

        // The left stick is a D-pad everywhere else.
        int direction = -1;
        if (!jamming)
        {
            const bool across = std::abs(sticks.leftX) > std::abs(sticks.leftY);
            const float push = across ? sticks.leftX : sticks.leftY;
            const auto towards = across ? (push > 0 ? Button::Right : Button::Left) : (push > 0 ? Button::Up : Button::Down);
            if (std::abs(push) > ((int) towards == stickDirection ? 0.35f : 0.55f))
                direction = (int) towards;
        }
        if (direction != stickDirection)
        {
            if (stickDirection >= 0 && repeating == stickDirection && !down[(size_t) stickDirection])
                repeating = -1;
            stickDirection = direction;
            if (direction >= 0)
                press((Button) direction);
        }

        if (repeating >= 0 && (repeatIn -= seconds) <= 0)
        {
            repeatIn += kRepeatRate;
            const auto b = (Button) repeating;
            move(b == Button::Right ? 1 : b == Button::Left ? -1 : 0, b == Button::Up ? 1 : b == Button::Down ? -1 : 0);
        }
        if (clearing && (clearHeld += seconds) >= kClearSeconds)
            clearHeldThing();

        session.sweepFilter(currentTrack, sticks.rightY * (float) seconds * 0.8f, sticks.rightX * (float) seconds * 0.6f);
        tickRecording(seconds);
        tickRumble();
        tickSaving(seconds);
        if (exportIn > 0 && --exportIn == 0)   // a few frames on, so the message is on screen first
            exportSong();
    }

    void Couch::tickRumble()
    {
        const int now = session.isPlaying() ? (int) session.getStep() : -1;
        if (now == std::exchange(lastRumbleStep, now) || now < 0 || !rumbleOn || !onRumble || session.isSongMode())
            return;
        const auto& p = session.getGroove().scenes[(size_t) session.getScene()].patterns[0];
        if (const auto* kick = p.at(now % p.steps, kFirstDrumNote); kick != nullptr && !session.mixer(0).mute.load())
            onRumble((float) kick->velocity / 127.0f * 0.5f, 70);
    }

    void Couch::tickSaving(double seconds)
    {
        // Sooner while stopped: saving takes a moment that's better not spent mid-groove.
        unsavedFor = session.needsSaving() ? unsavedFor + seconds : 0;
        if (unsavedFor > (session.isPlaying() ? 60.0 : 5.0))
            saveNow();
    }

    //==============================================================================
    std::vector<Couch::Hint> Couch::hints() const
    {
        if (menuOpen)
            return { { Button::A, "Choose" }, { Button::Left, "Less" }, { Button::Right, "More" }, { Button::B, "Back" } };
        switch (currentPage)
        {
            case Page::Scenes:
                if (header)
                    return { { Button::A, "Play scene" }, { Button::X, "Repeats in song" }, { Button::Y, "Copy scene" }, { Button::B, "Hold to clear scene" } };
                return { { Button::A, "Play scene" }, { Button::X, "Mute track" }, { Button::Y, "Copy scene" }, { Button::B, "Hold to clear" } };
            case Page::Steps:
                if (isDrums())
                    return { { Button::A, "Hit (hold to paint)" }, { Button::X, "Loudness" }, { Button::Y, "Roll one" }, { Button::B, "Remove (hold: all)" }, { Button::L3, "Undo" } };
                return { { Button::A, "Note (hold to stretch)" }, { Button::X, "Loudness" }, { Button::Y, "Roll one" }, { Button::B, "Remove (hold: all)" }, { Button::L3, "Undo" } };
            case Page::Jam:
                return { { Button::R3, recording ? "Stop recording" : "Record" }, { Button::LB, "Track" }, { Button::RB, "Track" }, { Button::L3, "Undo" } };
            case Page::Sound:
                return { { Button::Left, "Less" }, { Button::Right, "More" }, { Button::A, "Listen" }, { Button::X, "Category" }, { Button::Y, "Category" }, { Button::B, "To zero" } };
            case Page::Mix:
                return { { Button::Up, "Louder" }, { Button::Down, "Quieter" }, { Button::X, "Mute" }, { Button::Y, "Solo" }, { Button::A, "Hold: pan" } };
        }
        return {};
    }
}
