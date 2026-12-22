#include "Couch.h"
#include "GrooveLibrary.h"
#include "../Audio/DrumSampler.h"
#include <juce_gui_basics/juce_gui_basics.h>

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
            pitches[(size_t) t] = noteInKey(session.getGroove().sceneKey(session.getScene()), roleOf(t) == Role::Bass ? 33 : 57, 0);
        jamHeld.fill(-1);
        midiHeld.fill(-1);
        themeIndex = wrap(session.getSetting("KushTheme", "0").getIntValue(), (int) std::size(themes));
        visualModeIndex = wrap(session.getSetting("KushVisuals", "1").getIntValue(), (int) std::size(visualModes));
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
        if (session.capturing())
        {
            if (b == Button::Start || b == Button::B)
                say(session.finishLoopRecording(b == Button::B));
            return;
        }
        if (b != Button::A) tappedHeader = -1;
        const bool jamming = currentPage == Page::Jam && !menuOpen;
        if (b == Button::Start)
            return session.togglePlay();
        if (browsing && !isDirection(b))
        {
            if (b == Button::Back || b == Button::B) return finishGrooves(false);
            if (b == Button::A) return finishGrooves(true);
            if (b == Button::X) { onePart = !onePart; return selectGroove(preset); }
            if (b == Button::Y)
            {
                if (onFlourish) onFlourish("surprise");
                return selectGroove(random.nextInt(Library::size));
            }
            if (b == Button::LB || b == Button::RB)
                return selectGroove(preset + (b == Button::LB ? -1 : 1) * Library::perFamily * Library::variations);
            if (b == Button::LT || b == Button::RT)
                return selectGroove(preset / Library::variations * Library::variations
                    + wrap(preset % Library::variations + (b == Button::LT ? -8 : 8), Library::variations));
            return;
        }
        if (b == Button::Back)
        {
            letGo();
            if (slicing) previewBreak(false);
            sceneMenu = false;
            if (!menuOpen) jamMenuScene = session.position().scene;
            menuOpen = !menuOpen;
            typing = slicing = choosingSong = false;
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
            if (slicing && b == Button::X) return previewBreak(true);
            if (slicing && b == Button::B) previewBreak(false);
            if (typing && b != Button::B)
            {
                if (b == Button::A && video.id.length() < 11)
                    video.id += juce::String::charToString(VideoImport::alphabet[video.cursor]);
                if (b == Button::X) video.id = video.id.dropLastCharacters(1);
                if (b == Button::Y)
                {
                    say(video.download(Session::exportsFolder()));
                    if (video.busy) typing = false;
                }
                return;
            }
            const auto items = menuItems();
            if (b == Button::B)
            {
                if (typing || slicing || choosingSong)
                    typing = slicing = choosingSong = false;
                else
                    sceneMenu = menuOpen = false;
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
        if (currentPage == Page::Sound && macroRow == 0 && down[(size_t) Button::A]
            && (b == Button::LB || b == Button::RB))
        {
            if (const auto* sound = findSound(session.getGroove().tracks[(size_t) currentTrack].sound))
            {
                stopPreview();
                session.setSound(currentTrack, neighbourOf(*sound, b == Button::LB ? -16 : 16));
                pressSound(Button::A);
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
                if (currentPage == Page::Mix && isDrums())
                {
                    voices = !voices;
                    return;
                }
                if (currentPage == Page::Scenes)
                    return playSong(!session.isSongMode());
                if (!jamming)
                {
                    letGo();
                    return say(session.redo() ? "Redone" : "Nothing to redo");
                }
                if (!recording && session.isSongMode())
                {
                    const int playing = session.position().scene;
                    session.launch(playing);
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
        releaseMidi();
        for (int i = 0; i < (int) jamHeld.size(); ++i)
            jam(i, false);
        stroke = strokeEdited = grabbed = clearing = false;
        repeating = -1;
        stopPreview();
    }

    void Couch::turnPage(int by)
    {
        letGo();
        voices = false;
        currentPage = (Page) wrap((int) currentPage + by, kPages);
        if (currentPage == Page::Steps)
            step = juce::jmin(step, pattern().steps - 1);
    }

    void Couch::changeTrack(int by)
    {
        letGo();
        currentTrack = wrap(currentTrack + by, kTracks);
        if (!isDrums()) voices = false;
        header = false;
        macroRow = 0;
        step = juce::jmin(step, pattern().steps - 1);
    }

    void Couch::move(int dx, int dy)
    {
        if (browsing)
        {
            const int style = preset / Library::variations;
            return selectGroove((style - dy) * Library::variations + wrap(preset % Library::variations + dx, Library::variations));
        }
        if (menuOpen)
        {
            if (typing)
            {
                video.cursor = wrap(video.cursor + dx - 8 * dy, 64);
                return;
            }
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
                if (dy > 0 && (header || currentTrack == 0)) repeating = -1;
                if (dy > 0 && header) changeSection(1);
                else if (dy > 0 && currentTrack == 0)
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
                if (isDrums() && down[(size_t) Button::A] && dy != 0)
                {
                    drumRow = wrap(drumRow + dy, kDrumRows);
                    pressSound(Button::A);
                    break;
                }
                const auto macros = session.getMacros(currentTrack, drumRow);
                macroRow = juce::jlimit(0, (int) macros.size(), macroRow - dy);
                if (dx == 0)
                    break;
                if (macroRow > 0)
                {
                    auto& macro = macros[(size_t) macroRow - 1];
                    const float increment = macro.name == "Wub speed" ? .125f : .04f;
                    macro.set(macro.get() + (float) dx * increment);
                }
                else if (const auto* sound = findSound(session.getGroove().tracks[(size_t) currentTrack].sound))
                {
                    const bool listen = down[(size_t) Button::A];
                    stopPreview();
                    session.setSound(currentTrack, neighbourOf(*sound, dx));
                    if (listen) pressSound(Button::A);
                }
                break;
            }
            case Page::Mix:
                if (voices && isDrums())
                {
                    drumRow = wrap(drumRow - dy, kDrumRows);
                    const auto controls = session.drumMix(currentTrack, drumRow);
                    if (dx && !controls.empty())
                    {
                        auto& m = controls[(size_t) voiceControl];
                        m.set(m.get() + dx * .025f);
                    }
                    break;
                }
                if (down[(size_t) Button::A] && dx != 0)
                    session.setPan(currentTrack, session.mixer(currentTrack).pan.load() + (float) dx * 0.1f);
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
    void Couch::changeSection(int by)
    {
        const auto next = wrap((int) session.getGroove().scenes[(size_t) sceneColumn].section + by, kSections);
        session.edit([&](Groove& g) { Library::setSection(g, sceneColumn, (Section) next); });
    }

    void Couch::playSong(bool song)
    {
        if (song == session.isSongMode())
            return;
        session.setSongMode(song);
        say(song ? juce::String("Playing the whole song") : "Looping scene " + juce::String(session.getScene() + 1));
    }

    int Couch::playbackPitch(int pitch) const
    {
        return session.getGroove().scenes[(size_t) session.getScene()].playbackPitch(currentTrack, pitch);
    }

    juce::String Couch::partOctaveLabel() const
    {
        const int value = session.getGroove().scenes[(size_t) targetScene()].octaves[(size_t) currentTrack];
        return (value > 0 ? "+" : "") + juce::String(value);
    }

    void Couch::transposePart(int by)
    {
        if (isDrums()) return;
        session.edit([&](Groove& g)
        {
            auto& value = g.scenes[(size_t) targetScene()].octaves[(size_t) currentTrack];
            value = juce::jlimit(-2, 2, value + by);
        });
    }

    void Couch::resizePattern(int by)
    {
        const int selected = targetScene();
        session.edit([&](Groove& g)
        {
            auto& p = g.scenes[(size_t) selected].patterns[(size_t) currentTrack];
            const int bars = juce::jlimit(1, kMaxSteps / kStepsPerBar, p.steps / kStepsPerBar + by);
            if (juce::isPositiveAndBelow(p.preset, Library::size))
                p = Library::pattern(p.preset, currentTrack, g.sceneKey(selected), g.scenes[(size_t) selected].section, bars, true);
            else
            {
                p.setSteps(bars * kStepsPerBar);
                p.fixedLength = true;
            }
        });
        step = juce::jmin(step, pattern().steps - 1);
    }

    void Couch::openGrooves()
    {
        letGo();
        if (session.getQueuedScene() >= 0 || exportIn > 0 || !takes.empty())
            return say("Wait for the scene or recording to finish");
        juce::String error;
        if (!session.checkpoint(error))
            say("Couldn't autosave: " + error);
        wasPlaying = session.isPlaying();
        wasSong = session.isSongMode();
        if (wasSong) session.setSongMode(false);
        menuOpen = browsing = true;
        onePart = currentPage == Page::Steps;
        const int saved = sceneMenu ? session.getGroove().scenes[(size_t) sceneColumn].patterns[0].preset : pattern().preset;
        selectGroove(juce::isPositiveAndBelow(saved, Library::size) ? saved : preset);
    }

    void Couch::selectGroove(int number)
    {
        preset = wrap(number, Library::size);
        candidate = Library::arrange(session.getGroove(), session.getScene(), preset, onePart ? currentTrack : -1);
        session.auditionScene(candidate);
    }

    void Couch::finishGrooves(bool apply)
    {
        repeating = -1;
        browsing = false;
        menuOpen = sceneMenu;
        session.auditionScene(std::nullopt);
        if (apply)
        {
            const int scene = session.getScene();
            std::optional<double> tempo;
            if (scene == 0) tempo = Library::style(preset).bpm;
            session.edit([&](Groove& g) { g.scenes[(size_t) scene] = candidate; }, false, tempo);
            step = juce::jmin(step, pattern().steps - 1);
            say(juce::String(Library::style(preset).name) + "   /   " + Library::name(preset) + "   /   L3 undo");
        }
        if (wasSong) session.setSongMode(true);
        if (!apply && wasPlaying != session.isPlaying()) session.togglePlay();
    }

    juce::String Couch::clipAction() const
    {
        const auto& p = session.getGroove().scenes[(size_t) sceneColumn].patterns[(size_t) currentTrack];
        if (!p.notes.empty()) return "Copy clip";
        return clipboard && copiedDrums == isDrums() ? "Paste clip" : "";
    }

    void Couch::pressScenes(Button b)
    {
        auto& groove = session.getGroove();
        if (b == Button::A)
        {
            if (header && tappedHeader == sceneColumn && tapTime > 0)
            {
                letGo();
                tappedHeader = -1;
                menuCursor = 0;
                sceneMenu = menuOpen = true;
                return;
            }
            tappedHeader = header ? sceneColumn : -1;
            tapTime = 0.4;
            session.launch(sceneColumn);
        }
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
            if (!header)
            {
                const auto& source = groove.scenes[(size_t) sceneColumn];
                const auto& p = source.patterns[(size_t) currentTrack];
                if (!p.notes.empty())
                {
                    clipboard = p;
                    copiedDrums = isDrums();
                    copiedOctave = source.octaves[(size_t) currentTrack];
                    return say("Clip copied. Press Y on an empty square");
                }
                if (!clipboard) return say("Copy a clip first");
                if (copiedDrums != isDrums()) return say("Choose a compatible track");
                session.edit([&](Groove& g)
                {
                    auto& dest = g.scenes[(size_t) sceneColumn];
                    dest.patterns[(size_t) currentTrack] = *clipboard;
                    dest.octaves[(size_t) currentTrack] = copiedOctave;
                });
                return say("Clip pasted");
            }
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
            session.edit([&](Groove& g) { auto& p = g.scenes[(size_t) s].patterns[(size_t) currentTrack]; p.notes.clear(); p.preset = -1; });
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
        if (isBreak())
        {
            editPattern([&](Pattern& p)
            {
                p.notes.clear();
                int slice = 0;
                for (int i = 0; i < p.steps; ++i)
                {
                    if (i % 4 == 0) slice = i % 16;
                    else if (random.nextFloat() < .55f) slice = random.nextInt(16);
                    else slice = (slice + 1) % 16;
                    p.add({ i, 1, kFirstDrumNote + slice, i % 4 == 0 ? 127 : 100 });
                }
            });
            say("Break remixed");
            if (onFlourish) onFlourish("roll");
            return;
        }
        const auto role = isDrums() ? (currentTrack == 0 ? Role::Drums : Role::Percussion) : roleOf(currentTrack) <= Role::Percussion ? Role::Lead : roleOf(currentTrack);
        const auto rolled = rollOne(role, session.getGroove().sceneKey(session.getScene()), pattern().steps, random);
        editPattern([&](Pattern& p) { p = rolled; });
        say("Rolled a new one");
        if (onFlourish) onFlourish("roll");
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
                if (const int to = session.getGroove().sceneKey(session.getScene()).step(note.pitch, dy); to >= kLowestPitch && to <= kHighestPitch)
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
            if (const int to = session.getGroove().sceneKey(session.getScene()).step(cursorPitch(), dy); to >= kLowestPitch && to <= kHighestPitch)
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
        previewPitch = playbackPitch(pitch);
        previewLeft = 0.25;
        session.noteOn(previewTrack, previewPitch, velocity);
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
        {
            stopPreview();
            macroRow = 0;
            session.setSound(currentTrack, nextCategory(*sound, b == Button::Y ? 1 : -1));
        }
        else if (b == Button::A)
        {
            stopPreview();
            previewTrack = currentTrack;
            previewPitch = playbackPitch(cursorPitch());
            previewLeft = 4.0;   // or until A is let go
            session.noteOn(previewTrack, previewPitch, 100);
        }
        else if (b == Button::B && macroRow == 0 && sound != nullptr)
        {
            std::vector<const Sound*> choices;
            for (auto& candidate : sounds())
                if (&candidate != sound && candidate.drums == sound->drums && candidate.category == sound->category)
                    choices.push_back(&candidate);
            if (!choices.empty())
            {
                stopPreview();
                session.setSound(currentTrack, *choices[(size_t) random.nextInt((int) choices.size())]);
                if (onFlourish) onFlourish("surprise");
                if (!session.isPlaying())
                {
                    pressSound(Button::A);
                    previewLeft = .85;
                }
            }
        }
        else if (b == Button::B && macroRow > 0)
        {
            const auto macros = session.getMacros(currentTrack, drumRow);
            if (macroRow <= (int) macros.size())
                macros[(size_t) macroRow - 1].set(0.0f);
        }
    }

    void Couch::pressMix(Button b)
    {
        if (voices && isDrums())
        {
            if (b == Button::A) voiceControl = (voiceControl + 1) % voiceColumns;
            if (b == Button::B) voices = false;
            if (b == Button::X) preview(cursorPitch(), 110);
            return;
        }
        if (b == Button::B)
        {
            session.toggleHuge();
            if (onFlourish) onFlourish("huge");
        }
        else if (b == Button::X)
            session.toggleMute(currentTrack);
        else if (b == Button::Y)
            session.toggleSolo(currentTrack);
    }

    //==============================================================================
    int Couch::jamPitch(int pad) const
    {
        if (isDrums())
            return kFirstDrumNote + (isBreak() ? pad + (octave != 0 ? 8 : 0) : kJamDrums[octave != 0 ? 1 : 0][(size_t) pad]);
        const int base = (roleOf(currentTrack) == Role::Bass ? 33 : 57) + octave * 12;
        return juce::jlimit(0, 127, noteInKey(session.getGroove().sceneKey(session.getScene()), base, pad));
    }

    void Couch::midiNote(int pitch, int velocity)
    {
        if (!juce::isPositiveAndBelow(pitch, 128)) return;
        auto& track = midiHeld[(size_t) pitch];
        if (track >= 0)
        {
            session.noteOff(track, midiOutput[(size_t) pitch]);
            for (auto& take : takes)
                if (take.pitch == pitch && take.track == track) take.released = true;
            track = -1;
        }
        if (velocity <= 0 || menuOpen) return;
        if (isDrums() && !juce::isPositiveAndBelow(pitch - kFirstDrumNote, kDrumRows)) return;
        track = currentTrack;
        midiOutput[(size_t) pitch] = playbackPitch(pitch);
        session.noteOn(track, midiOutput[(size_t) pitch], velocity);
        if (currentPage == Page::Jam) recordNote(pitch, velocity);
    }

    void Couch::releaseMidi()
    {
        for (int pitch = 0; pitch < 128; ++pitch)
            if (midiDown(pitch)) midiNote(pitch, 0);
    }

    void Couch::recordNote(int pitch, int velocity)
    {
        if (!recording || !session.isPlaying() || session.isSongMode() || session.getQueuedScene() >= 0) return;
        const auto& scene = session.getGroove().scenes[(size_t) session.getScene()];
        const int at = juce::jmax(0, juce::roundToInt(session.getStep())) % scene.steps();
        takes.push_back({ currentTrack, pitch, at % scene.patterns[(size_t) currentTrack].steps, session.getScene(), velocity });
    }

    void Couch::jam(int pad, bool isDown)
    {
        auto& held = jamHeld[(size_t) pad];
        if (isDown)
        {
            held = jamPitch(pad);
            jamTrack = currentTrack;
            jamOutput[(size_t) pad] = playbackPitch(held);
            session.noteOn(jamTrack, jamOutput[(size_t) pad], 105);
            recordNote(held, 105);
            if (onFlourish) onFlourish("jam:" + juce::String(pad));
        }
        else if (held >= 0)
        {
            session.noteOff(jamTrack, jamOutput[(size_t) pad]);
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
                g.scenes[(size_t) it->scene].patterns[(size_t) it->track].add({ it->step, juce::jmax(1, juce::roundToInt(it->held)), it->pitch, it->velocity });
            });
            it = takes.erase(it);
        }
    }

    //==============================================================================
    void Couch::previewBreak(bool play)
    {
        if (auto* drums = dynamic_cast<DrumSampler*>(session.getEngine().getInstrument(currentTrack)))
        {
            if (!play || !cuts.audio.getNumSamples()) return drums->listenToBreak(nullptr);
            juce::AudioBuffer<float> buffer;
            buffer.makeCopyOf(cuts.audio);
            drums->listenToBreak(Sample::fromBuffer(std::move(buffer), cuts.rate, "Break preview"));
        }
    }

    void Couch::chop()
    {
        if (cuts.audio.getNumSamples() == 0) return say("Choose a readable audio file");
        previewBreak(false);
        const auto name = cuts.saveSlices(Session::exportsFolder());
        if (name.isEmpty()) return say("Could not write Music/Kush/Slices");
        session.edit([&](Groove& g)
        {
            g.tracks[(size_t) currentTrack] = { name, true };
            auto& p = g.scenes[(size_t) session.getScene()].patterns[(size_t) currentTrack];
            p = {};
            for (int i = 0; i < kDrumRows; ++i)
                p.add({ i, 1, kFirstDrumNote + i, 120 });
        });
        step = drumRow = macroRow = octave = 0;
        slicing = menuOpen = false;
        currentPage = Page::Steps;
        say("16 slices ready   /   Y remixes   /   L3 undoes");
    }

    std::vector<Couch::MenuItem> Couch::menuItems()
    {
        std::vector<MenuItem> items;
        if (sceneMenu)
        {
            const auto& song = session.getGroove();
            const auto& scene = song.scenes[(size_t) sceneColumn];
            const auto key = song.sceneKey(sceneColumn);
            const int saved = scene.patterns[0].preset;
            const auto label = juce::isPositiveAndBelow(saved, Library::size)
                ? juce::String(Library::style(saved).name) + " / " + Library::name(saved)
                : juce::String(scene.isEmpty() ? "Choose" : "Custom");
            items.push_back({ "Groove", label, {}, [this]
            {
                if (session.getScene() != sceneColumn)
                    return say("Wait for the scene to start");
                openGrooves();
            } });
            items.push_back({ "Repeats", juce::String(scene.repeats), [this](int by)
            {
                session.edit([&](Groove& g)
                {
                    auto& count = g.scenes[(size_t) sceneColumn].repeats;
                    count = wrap(count - 1 + by, 16) + 1;
                });
            }, {} });
            items.push_back({ "Scene type", sectionNames[(size_t) scene.section], [this](int by) { changeSection(by); }, {} });
            const auto adjustKey = [this](Scales::Key next)
            {
                session.edit([&](Groove& g)
                {
                    if (next == g.key) g.setSceneKey(sceneColumn, std::nullopt);
                    else g.setSceneKey(sceneColumn, next);
                });
            };
            items.push_back({ "Key", Scales::rootNames[(size_t) key.root], [key, adjustKey](int by)
            {
                adjustKey({ wrap(key.root + by, 12), key.scale });
            }, {} });
            items.push_back({ "Scale", Scales::all[(size_t) key.scale].name, [key, adjustKey](int by)
            {
                adjustKey({ key.root, wrap(key.scale + by, (int) Scales::all.size()) });
            }, {} });
            return items;
        }
        if (slicing)
        {
            const auto source = cuts.selected ? cuts.files[cuts.selected].getFileName() : juce::String("Built-in break");
            items.push_back({ "Source", source, [this](int d)
            {
                cuts.selected = wrap(cuts.selected + d, cuts.files.size());
                cuts.start = 0;
                cuts.length = 240 / session.getBpm();
                previewBreak(false);
                cuts.read(session.getBpm());
            }, {} });
            if (cuts.selected)
            {
                items.push_back({ "Start", juce::String(cuts.start, 3) + " s", [this](int d)
                {
                    cuts.start += (double) d * (down[(size_t) Button::RB] ? 10. : down[(size_t) Button::LB] ? .005 : .1);
                    previewBreak(false);
                cuts.read(session.getBpm());
                }, {} });
                items.push_back({ "Length", juce::String(cuts.length, 3) + " s", [this](int d)
                {
                    cuts.length += (double) d * (down[(size_t) Button::LB] ? .005 : .05);
                    previewBreak(false);
                cuts.read(session.getBpm());
                }, {} });
            }
            items.push_back({ "Cut into 16 pads", session.mixer(currentTrack).name, {}, [this] { chop(); } });
            return items;
        }
        if (choosingSong)
        {
            for (auto& song : songs)
                items.push_back({ song.getFileName(), song.getChildFile(Project::kProjectFileName).getLastModificationTime().formatted("%d %b"), {}, [this, song] { openSong(song); } });
            return items;
        }
        auto& groove = session.getGroove();
        const auto onOff = [](bool on) { return juce::String(on ? "On" : "Off"); };
        if (currentPage == Page::Sound)
            items.push_back({ "Sound", groove.tracks[(size_t) currentTrack].sound, [this](int by)
            {
                if (const auto* sound = findSound(session.getGroove().tracks[(size_t) currentTrack].sound))
                    session.setSound(currentTrack, neighbourOf(*sound, by));
                macroRow = 0;
            }, {} });
        const int bars = groove.scenes[(size_t) targetScene()].patterns[(size_t) currentTrack].steps / kStepsPerBar;
        MenuItem length { currentPage == Page::Jam ? "Jam loop / " + session.mixer(currentTrack).name
                                                   : session.mixer(currentTrack).name + " pattern",
                          juce::String(bars) + (bars == 1 ? " bar" : " bars"),
                          [this](int by) { resizePattern(by); }, {} };
        if (currentPage == Page::Jam || currentPage == Page::Steps)
            items.push_back(length);
        if (bars > 1 && currentPage == Page::Steps)
            items.push_back({ "Edit bar", juce::String(step / kStepsPerBar + 1) + " / " + juce::String(bars), [this, bars](int by)
            {
                step = wrap(step + by * kStepsPerBar, bars * kStepsPerBar);
            }, {} });
        items.push_back({ "Tempo", juce::String(juce::roundToInt(session.getBpm())) + " BPM", [this](int by) { session.setBpm(std::round(session.getBpm()) + by); }, {} });
        if (currentPage == Page::Mix)
        {
            items.push_back({ "Level", juce::String(session.mixer(currentTrack).volumeDb.load(), 1) + " dB",
                [this](int by) { session.setVolume(currentTrack, session.mixer(currentTrack).volumeDb.load() + by); }, {} });
            items.push_back({ "Mute", onOff(session.mixer(currentTrack).mute.load()), [this](int) { session.toggleMute(currentTrack); }, {} });
            items.push_back({ "Solo", onOff(session.mixer(currentTrack).solo.load()), [this](int) { session.toggleSolo(currentTrack); }, {} });
        }
        items.push_back({ "Groove library", juce::String(Library::size) + " presets", {}, [this] { openGrooves(); } });
        if (!isDrums())
            items.push_back({ session.mixer(currentTrack).name + " octave", partOctaveLabel(),
                              [this](int by) { transposePart(by); }, {} });
        if (currentPage == Page::Scenes && !header) items.push_back(length);
        if (currentPage == Page::Scenes && !header && clipAction().isNotEmpty())
            items.push_back({ clipAction(), session.mixer(currentTrack).name, {}, [this] { menuOpen = false; pressScenes(Button::Y); } });
        if (currentPage == Page::Mix && isDrums())
            items.push_back({ voices ? "Track mixer" : "Drum mixer", session.mixer(currentTrack).name, {}, [this] { voices = !voices; menuOpen = false; } });
        const int slot = targetScene();
        const auto& audio = groove.scenes[(size_t) slot];
        items.push_back({ "Record length", juce::String(recordBars) + (recordBars == 1 ? " bar" : " bars"),
            [this](int by) { recordBars = juce::jlimit(1, kMaxSteps / kStepsPerBar, recordBars + by); }, {} });
        items.push_back({ "Record audio", "Scene " + juce::String(slot + 1) + (audio.audioFile.isEmpty() ? "" : " / replace"), {}, [this, slot]
        {
            if (exportIn > 0 || !takes.empty()) return say("Wait for the current take or export");
            juce::String error;
            if (!session.startLoopRecording(slot, recordBars, error)) return say(error);
            recording = menuOpen = false;
            messageLeft = 0;
            sceneColumn = slot;
            turnPage(-(int) currentPage);
        } });
        if (loadAudio) items.push_back({ "Load audio / scene " + juce::String(slot + 1), audio.audioFile, {}, loadAudio });
        if (audio.audioFile.isNotEmpty())
        {
            items.push_back({ "Audio playback", audio.loopBars ? juce::String(audio.loopBars) + " bars" : "Single play",
                [this, slot](int by) { session.edit([&](Groove& g)
                {
                    auto& n = g.scenes[(size_t) slot].loopBars;
                    n = juce::jlimit(0, kMaxSteps / kStepsPerBar, n + by);
                }); }, {} });
            items.push_back({ "Remove audio", audio.audioFile, {}, [this, slot]
            {
                session.edit([&](Groove& g) { auto& s = g.scenes[(size_t) slot]; s.audioFile.clear(); s.loopBars = 0; s.audioBars = 1; });
                menuOpen = false;
            } });
        }
        items.push_back({ "Swing", juce::String(groove.swing) + "%", [this](int by) { session.edit([by](Groove& g) { g.swing = juce::jlimit(0, 66, g.swing + by * 3); }); }, {} });
        items.push_back({ "Key", Scales::rootNames[(size_t) groove.key.root], [this](int by) { session.edit([by](Groove& g) { changeKey(g, { wrap(g.key.root + by, 12), g.key.scale }); }); }, {} });
        items.push_back({ "Tuning", "A4   " + juce::String(groove.concertA) + " Hz", [this](int by)
        {
            session.edit([by](Groove& g)
            {
                const auto& choices = Groove::tunings;
                const int at = (int) (std::find(choices.begin(), choices.end(), g.concertA) - choices.begin());
                g.concertA = choices[(size_t) wrap(at + by, (int) choices.size())];
            });
        }, {} });
        items.push_back({ "Scale", Scales::all[(size_t) groove.key.scale].name, [this](int by) { session.edit([by](Groove& g) { changeKey(g, { g.key.root, wrap(g.key.scale + by, (int) Scales::all.size()) }); }); }, {} });
        items.push_back({ "Play", session.isSongMode() ? "Whole song" : "One scene", [this](int) { playSong(!session.isSongMode()); }, {} });
        items.push_back({ "Feel the kick", onOff(rumbleOn), [this](int) { rumbleOn = !rumbleOn; session.setSetting("KushRumble", rumbleOn ? "1" : "0"); }, {} });
        items.push_back({ "Theme", themes[themeIndex], [this](int by)
        {
            themeIndex = wrap(themeIndex + by, (int) std::size(themes));
            session.setSetting("KushTheme", juce::String(themeIndex));
        }, {} });
        items.push_back({ "Eyecandy", visualModes[visualModeIndex], [this](int by)
        {
            visualModeIndex = wrap(visualModeIndex + by, (int) std::size(visualModes));
            session.setSetting("KushVisuals", juce::String(visualModeIndex));
        }, {} });
        if (audioSettings) items.push_back({ "Audio settings", "Devices / buffer", {}, audioSettings });
        auto& engine = session.getEngine();
        for (bool input : { true, false })
        {
            auto port = engine.getMackiePort(input);
            items.push_back({ input ? "Mackie input" : "Mackie output", port.isEmpty() ? "Off" : port,
                [&engine, input, port](int by)
                {
                    juce::StringArray names;
                    names.add({});
                    if (input)
                        for (auto d : engine.getMidiInputs()) names.add(d.name);
                    else
                        for (auto d : engine.getMidiOutputs()) names.add(d.name);
                    int i = wrap(std::max(0, names.indexOf(port)) + by, names.size());
                    if (i && input) engine.setMidiInputEnabled(i - 1, true);
                    if (i && !input) engine.setMidiOutputEnabled(i - 1, true);
                    engine.setMackiePort(input, names[i]);
                }, {} });
        }
        if (selectMidi)
            items.push_back({ "MIDI keyboard", midiName, selectMidi, {} });
        if (pairMidi)
            items.push_back({ "Pair Bluetooth MIDI", {}, {}, pairMidi });
        if (isDrums()) items.push_back({ "Break slicer", session.mixer(currentTrack).name, {}, [this]
        {
            cuts.browse(Session::exportsFolder(), session.getBpm());
            slicing = true;
            menuCursor = 0;
        } });
        items.push_back({ "Import YouTube audio", video.busy ? "Downloading" : "", {}, [this]
        {
            if (video.busy) return say("Still importing to Music/Kush");
            video.id = VideoImport::videoID(juce::SystemClipboard::getTextFromClipboard());
            typing = true;
            menuCursor = 0;
        } });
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
        checkpointIn = 5;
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
        if (session.capturing())
        {
            if (session.takeReady()) say(session.finishLoopRecording(false));
            return;
        }
        tapTime -= seconds;
        session.tick();
        if (voices && !isDrums()) voices = false;
        if (currentPage == Page::Steps) step = juce::jmin(step, pattern().steps - 1);
        if (video.busy && !video.process.isRunning())
        {
            video.busy = false;
            if (video.process.getExitCode() != 0 || !video.result.existsAsFile())
                say("Import failed. Check video access and length");
            else if (menuOpen && !sceneMenu && !browsing && !choosingSong && !slicing && isDrums())
            {
                cuts.browse(Session::exportsFolder(), session.getBpm(), video.result);
                slicing = true;
                menuCursor = 0;
            }
            else say("Saved in Music/Kush   /   Open Break slicer");
        }
        messageLeft -= seconds;
        if (previewTrack >= 0 && (previewLeft -= seconds) <= 0)
            stopPreview();

        const bool jamming = currentPage == Page::Jam && !menuOpen;
        if (jamming)
        {
            if (std::abs(sticks.leftY) < .35f) lengthMoved = false;
            else if (!lengthMoved && std::abs(sticks.leftY) > .7f && std::abs(sticks.leftX) < .35f)
            {
                lengthMoved = true;
                resizePattern(sticks.leftY > 0 ? 1 : -1);
            }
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

        if (!menuOpen) session.sweepFilter(currentTrack, sticks.rightY * (float) seconds * 0.8f, sticks.rightX * (float) seconds * 0.6f);
        tickRecording(seconds);
        tickRumble();
        if (!browsing) tickSaving(seconds);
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
        if (!session.needsSaving())
        {
            unsavedFor = 0;
            checkpointIn = 5;
            return;
        }
        unsavedFor += seconds;
        if (unsavedFor >= (session.isPlaying() ? 60.0 : 5.0))
            saveNow();
        else if ((checkpointIn -= seconds) <= 0)
        {
            checkpointIn = 5;
            juce::String error;
            if (!session.checkpoint(error))
                say("Couldn't autosave: " + error);
        }
    }

    //==============================================================================
    std::vector<Couch::Hint> Couch::hints()
    {
        if (browsing)
            return { { Button::A, "Apply" }, { Button::B, "Cancel" }, { Button::X, "Scope" }, { Button::Y, "Surprise" }, { Button::LB, "Family" }, { Button::RB, "Family" }, { Button::LT, "Skip 8" }, { Button::RT, "Skip 8" } };
        if (typing)
            return { { Button::A, "Type" }, { Button::X, "Erase" }, { Button::Y, "Import" }, { Button::B, "Back" } };
        if (slicing)
            return { { Button::A, "Choose" }, { Button::X, "Listen" }, { Button::Left, "Change" }, { Button::Right, "Change" }, { Button::LB, "Fine" }, { Button::RB, "Skip 10s" }, { Button::B, "Back" } };
        if (menuOpen)
        {
            const auto entries = menuItems();
            if (juce::isPositiveAndBelow(menuCursor, (int) entries.size()) && entries[(size_t) menuCursor].choose)
                return { { Button::A, "Select" }, { Button::B, "Back" } };
        }
        if (menuOpen)
            return { { Button::A, "Change" }, { Button::Left, "Less" }, { Button::Right, "More" }, { Button::B, "Back" } };
        switch (currentPage)
        {
            case Page::Scenes:
                if (header)
                    return { { Button::Up, "Section" }, { Button::A, "Play / twice: edit" }, { Button::X, "Repeats" }, { Button::Y, "Copy scene" }, { Button::B, "Hold to clear" } };
                if (clipAction().isEmpty()) return { { Button::A, "Play scene" }, { Button::X, "Mute track" } };
                return { { Button::A, "Play scene" }, { Button::X, "Mute track" }, { Button::Y, clipAction() }, { Button::B, "Hold to clear" } };
            case Page::Steps:
                if (isBreak())
                    return { { Button::A, "Slice" }, { Button::X, "Loudness" }, { Button::Y, "Remix" }, { Button::B, "Remove" }, { Button::L3, "Undo" } };
                if (isDrums())
                    return { { Button::A, "Hit (hold to paint)" }, { Button::X, "Loudness" }, { Button::Y, "Roll one" }, { Button::B, "Remove (hold: all)" }, { Button::L3, "Undo" } };
                return { { Button::A, "Note (hold to stretch)" }, { Button::X, "Loudness" }, { Button::Y, "Roll one" }, { Button::B, "Remove (hold: all)" }, { Button::L3, "Undo" } };
            case Page::Jam:
                return { { Button::R3, recording ? "Stop recording" : "Record" }, { Button::LB, "Track" }, { Button::RB, "Track" }, { Button::L3, "Undo" } };
            case Page::Sound:
                if (macroRow == 0 && down[(size_t) Button::A])
                    return { { Button::Left, "Sound" }, { Button::Right, "Sound" }, { Button::LB, "Skip 16" }, { Button::RB, "Skip 16" } };
                if (macroRow == 0)
                    return { { Button::Left, "Sound" }, { Button::Right, "Sound" }, { Button::A, "Hold to hear" }, { Button::X, "Bank" }, { Button::Y, "Bank" }, { Button::B, "Surprise me" } };
                return { { Button::Left, "Less" }, { Button::Right, "More" }, { Button::A, "Listen" }, { Button::X, "Category" }, { Button::Y, "Category" }, { Button::B, "To zero" } };
            case Page::Mix:
                if (voices && isDrums()) return { { Button::Up, "Voice" }, { Button::Left, "Less" }, { Button::Right, "More" }, { Button::A, "Next control" }, { Button::X, "Listen" }, { Button::B, "Tracks" } };
                if (isDrums()) return { { Button::Up, "Level" }, { Button::X, "Mute" }, { Button::Y, "Solo" }, { Button::A, "Hold: pan" }, { Button::R3, "Drum mixer" } };
                return { { Button::Up, "Louder" }, { Button::Down, "Quieter" }, { Button::X, "Mute" }, { Button::Y, "Solo" }, { Button::A, "Hold: pan" }, { Button::B, "Huge" } };
        }
        return {};
    }
}
