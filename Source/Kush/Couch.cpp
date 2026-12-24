#include "Couch.h"
#include "GrooveLibrary.h"
#include "../Model/AppIdentity.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace Kush
{
    namespace
    {
        constexpr int kLowestPitch = 12, kHighestPitch = 127;
        int wrap(int v, int size) { return (v % size + size) % size; }
        bool isDirection(Button b) { return b >= Button::Up && b <= Button::Right; }
        // The pads of the kit under the eight Jam buttons, the ones you want most first.
        constexpr int kJamDrums[2][8] { { 12, 14, 1, 4, 2, 0, 3, 5 }, { 6, 7, 8, 9, 10, 11, 13, 15 } };
    }

    const char* Couch::nameOf(Page p)
    {
        static const char* names[kPages] { "Scenes", "Steps", "Jam", "Sound", "Mix", "Auto" };
        return names[(size_t) p];
    }

    Couch::Couch(Session& s) : session(s)
    {
        for (int t = 0; t < kTracks; ++t)
            pitches[(size_t) t] = noteInKey(session.getGroove().sceneKey(session.getScene()), roleOf(t) == Role::Bass ? 33 : 57, 0);
        jamHeld.fill(-1);
        midiHeld.fill(-1);
        advanced = session.getSetting("KushWizard", "0") == "1";   // "0" = Goblin Mode (default couch fun), "1" = Wizard Mode (deep pro)
        themeIndex = wrap(session.getSetting("KushTheme", "0").getIntValue(), (int) std::size(themes));
        visualModeIndex = wrap(session.getSetting("KushVisuals", "1").getIntValue(), (int) std::size(visualModes));
        rumbleOn = session.getSetting("KushRumble", "1") == "1";
        if (!AppIdentity::testing() && session.getSetting("KushIntroDone", "0") != "1")
            quest.start();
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

    void Couch::toggleMode()
    {
        advanced = !advanced;
        session.setSetting("KushWizard", advanced ? "1" : "0");
        if (onFlourish)
            onFlourish(advanced ? "mode:wizard" : "mode:goblin");
    }

    void Couch::startQuest()
    {
        menuOpen = browsing = looperOpen = mixRack = false;
        quest.start();
        if (onFlourish) onFlourish("quest");
    }

    void Couch::skipQuest()
    {
        quest.skip();
        session.setSetting("KushIntroDone", "1");
    }

    void Couch::notifyQuest(bool completed)
    {
        if (!completed) return;
        if (quest.finishedBanner)
        {
            session.setSetting("KushIntroDone", "1");
            if (onFlourish) onFlourish("quest:done");
            if (rumbleOn && onRumble) onRumble(0.65f, 180);
        }
        else
        {
            if (onFlourish) onFlourish("quest");
            if (rumbleOn && onRumble) onRumble(0.35f, 80);
        }
    }

    void Couch::say(const juce::String& text)
    {
        messageText = text;
        messageLeft = 2.5;
    }

    void Couch::toggleRecording()
    {
        if (!recording && session.isSongMode())
            session.launch(session.position().scene);
        recording = !recording;
        if (recording && !session.isPlaying())
            session.play();
        say(recording ? "Recording what you play" : "Recording off");
    }

    void Couch::openDrumVoices()
    {
        if (!isDrums()) return;
        letGo();
        menuOpen = trackMenu = sceneMenu = noteMenu = trackHeader = looperOpen = mixRack = false;
        pickLevel = 0;
        currentPage = Page::Mix;
        voices = true;
    }

    void Couch::undoAction()
    {
        letGo();
        say(session.undo() ? "Undone" : "Nothing to undo");
    }

    void Couch::redoAction()
    {
        letGo();
        say(session.redo() ? "Redone" : "Nothing to redo");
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

    int TapTempo::tap(double milliseconds)
    {
        if (!times.empty() && milliseconds - times.back() > 1200.0) times.clear();
        if (!times.empty() && milliseconds - times.back() < 150.0) return 0;
        times.push_back(milliseconds);
        if (times.size() < 2) return 0;
        if (times.size() > 5) times.erase(times.begin());
        return juce::roundToInt(60000.0 * (double) (times.size() - 1) / (times.back() - times.front()));
    }

    void Couch::press(Button b)
    {
        if (b != Button::Y) tempoTaps.times.clear();
        if (session.capturing())
        {
            if (b == Button::Start || b == Button::B)
                say(session.finishLoopRecording(b == Button::B));
            return;
        }
        if (renaming != Rename::None && !isDirection(b)) return pressNameKey(b);
        if (library && (b == Button::Back || b == Button::B)) return libraryBack();
        if (library && b == Button::Start) return;
        if (b != Button::A) tappedHeader = -1;
        const bool jamming = currentPage == Page::Jam && !menuOpen && !isLooper();
        if (b == Button::Start)
        {
            session.togglePlay();
            if (session.isPlaying()) notifyQuest(quest.onPlay());
            return;
        }
        if (browsing && !isDirection(b))
        {
            if (b == Button::Back || b == Button::B) return finishGrooves(false);
            if (b == Button::A) return finishGrooves(true);
            if (b == Button::X)
            {
                grooveScope = grooveScope == GrooveScope::FullScene ? GrooveScope::FullSong
                            : grooveScope == GrooveScope::FullSong  ? GrooveScope::OneTrack
                                                                    : GrooveScope::FullScene;
                return selectGroove(preset);
            }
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
            noteMenu = trackMenu = sceneMenu = false;
            pickLevel = 0;
            if (!menuOpen) jamMenuScene = session.position().scene;
            menuOpen = !menuOpen;
            menuTab = MenuTab::Music;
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
            if (b == Button::Y && tempoSelected())
            {
                const int bpm = tempoTaps.tap(juce::Time::getMillisecondCounterHiRes());
                if (bpm > 0)
                {
                    session.setBpm(bpm);
                    say(juce::String(juce::roundToInt(session.getBpm())) + " BPM");
                }
                else if (tempoTaps.times.size() == 1) say("Tap Y again on the next beat");
                return;
            }
            if (showingTabs() && (b == Button::LT || b == Button::RT))
            {
                menuTab = static_cast<MenuTab>(wrap((int) menuTab + (b == Button::LT ? -1 : 1), (int) std::size(tabNames)));
                menuCursor = 0;
                return;
            }
            if (!showingTabs() && !typing && (b == Button::LT || b == Button::RT))
            {
                const int count = (int) menuItems().size();
                if (count > 12)
                    menuCursor = wrap(menuCursor + (b == Button::LT ? -8 : 8), count);
                return;
            }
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
            if (b == Button::B && pickLevel > 0)
                closePickerLevel();
            else if (b == Button::B)
            {
                if (typing || slicing || choosingSong)
                    typing = slicing = choosingSong = false;
                else
                {
                    noteMenu = trackMenu = sceneMenu = menuOpen = false;
                    pickLevel = 0;
                }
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
        if (currentPage == Page::Scenes && trackHeader)
        {
            if (b == Button::A)
            {
                letGo();
                trackMenu = menuOpen = true;
                menuCursor = 0;
                return;
            }
            if (b == Button::B) { trackHeader = false; return; }
            if (b == Button::Y) return;
        }
        if (isLooper() && currentPage == Page::Scenes && !header && !trackHeader && !looperOpen && b == Button::Y)
            return openLooper(sceneColumn);
        if (loopPage())
        {
            const auto items = looperItems();
            if (b == Button::A && juce::isPositiveAndBelow(loopCursor, (int) items.size()))
            {
                auto& item = items[(size_t) loopCursor];
                if (item.choose) item.choose();
                else if (item.change) item.change(1);
                return;
            }
            if (b == Button::Y)
            {
                for (auto& item : items)
                    if (item.name == "Record audio") item.choose();
                return;
            }
            if (b == Button::B)
            {
                looperOpen = false;
                return;
            }
            if (b == Button::A || b == Button::R3 || b == Button::X) return;
        }
        switch (b)
        {
            case Button::LT: return turnPage(-1);
            case Button::RT: return turnPage(1);
            case Button::LB: return changeTrack(-1);
            case Button::RB: return changeTrack(1);
            case Button::L3:
                return undoAction();
            case Button::R3:
                if (currentPage == Page::Mix && isDrums() && !mixRack)
                {
                    voices = !voices;
                    return;
                }
                if (currentPage == Page::Scenes)
                    return playSong(!session.isSongMode());
                if (currentPage == Page::Steps)
                    return toggleOverview();
                if (!jamming)
                    return redoAction();
                return toggleRecording();
            default: break;
        }
        switch (currentPage)
        {
            case Page::Scenes: return pressScenes(b);
            case Page::Steps:  return pressSteps(b);
            case Page::Sound:  return pressSound(b);
            case Page::Mix:    return pressMix(b);
            case Page::Auto:   return pressAuto(b);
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
            if (mixArmedRack && currentPage == Page::Mix && !menuOpen && !browsing && !loopPage() && !voices && !mixRack && !mixPanned)
            {
                openMixRack(0);
                notifyQuest(quest.onMixAction());
            }
            mixPanned = false;
            mixArmedRack = false;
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
        mixPanned = mixArmedRack = false;
        repeating = -1;
        stopPreview();
    }

    void Couch::turnPage(int by)
    {
        letGo();
        voices = false;
        mixRack = false;
        trackHeader = looperOpen = false;
        currentPage = (Page) wrap((int) currentPage + by, kPages);
        if (currentPage == Page::Steps)
            step = juce::jmin(step, pattern().steps - 1);
    }

    void Couch::changeTrack(int by)
    {
        letGo();
        trackHeader = looperOpen = false;
        loopCursor = 0;
        currentTrack = wrap(currentTrack + by, kTracks);
        if (!isDrums()) voices = false;
        header = false;
        macroRow = 0;
        step = juce::jmin(step, pattern().steps - 1);
    }

    void Couch::move(int dx, int dy)
    {
        if (renaming != Rename::None)
        {
            nameKey = wrap(nameKey / 10 - dy, 5) * 10 + wrap(nameKey % 10 + dx, 10);
            return;
        }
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
        if (loopPage())
        {
            const auto items = looperItems();
            if (items.empty()) return;
            if (dy != 0)
                loopCursor = wrap(loopCursor - dy, (int) items.size());
            else if (juce::isPositiveAndBelow(loopCursor, (int) items.size()) && items[(size_t) loopCursor].change)
                items[(size_t) loopCursor].change(dx);
            return;
        }
        switch (currentPage)
        {
            case Page::Scenes:
                if (trackHeader)
                {
                    if (dx > 0)
                    {
                        trackHeader = false;
                        sceneColumn = 0;
                    }
                    else currentTrack = std::clamp(currentTrack - dy, 0, kTracks - 1);
                    break;
                }
                if (!header && dx < 0 && sceneColumn == 0)
                {
                    trackHeader = true;
                    repeating = -1;
                    break;
                }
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
                const auto macros = session.getMacros(currentTrack, drumRow, advanced);
                macroRow = juce::jlimit(0, (int) macros.size(), macroRow - dy);
                if (dx == 0)
                    break;
                if (macroRow > 0)
                {
                    auto& macro = macros[(size_t) macroRow - 1];
                    macro.set(macro.get() + (float) dx * macro.step);
                    notifyQuest(quest.onSoundTweak());
                }
                else if (isDrums())
                {
                    // The sound itself is chosen in the track header. Here, left and right pick the pad to shape.
                    drumRow = wrap(drumRow + dx, kDrumRows);
                    pressSound(Button::A);
                }
                else if (hasLooperRigControls())
                {
                    session.stepLooperPreset(currentTrack, dx);
                    notifyQuest(quest.onSoundTweak());
                }
                break;
            }
            case Page::Mix:
                if (mixRack)
                {
                    constexpr int kRackRows = 2 + Session::kMixFxSlots;
                    mixRackRow = juce::jlimit(0, kRackRows - 1, mixRackRow - dy);
                    if (dx != 0)
                    {
                        if (mixRackRow == 0)
                            session.setSend(currentTrack, Session::kReverbSend,
                                            session.getSend(currentTrack, Session::kReverbSend) + (float) dx * 0.05f);
                        else if (mixRackRow == 1)
                            session.setSend(currentTrack, Session::kEchoSend,
                                            session.getSend(currentTrack, Session::kEchoSend) + (float) dx * 0.05f);
                        else
                        {
                            const int slot = mixRackRow - 2;
                            const auto info = session.getMixFxSlot(currentTrack, slot);
                            if (info.xmlType.isEmpty())
                                session.cycleMixFxSlot(currentTrack, slot, dx);
                            else
                                session.stepMixFxSlotPreset(currentTrack, slot, dx);
                        }
                    }
                    break;
                }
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
                {
                    mixPanned = true;
                    session.setPan(currentTrack, session.mixer(currentTrack).pan.load() + (float) dx * 0.1f);
                }
                else if (dx != 0)
                    currentTrack = juce::jlimit(0, kTracks - 1, currentTrack + dx);
                if (dy != 0)
                    session.setVolume(currentTrack, session.mixer(currentTrack).volumeDb.load() + (float) dy);
                break;
            case Page::Auto:
            {
                autoCursor = juce::jlimit(0, kAxes - 1, autoCursor - dy);
                if (dx == 0) break;
                if (!advanced)
                {
                    say("Wizard Mode lets you choose what each stick moves");
                    break;
                }
                // Wizard Mode: any control of the track, or of the selected pad.
                const auto controls = session.automatable(currentTrack, drumRow);
                if (controls.empty()) break;
                const auto now = axisControl(autoCursor);
                int at = 0;
                for (int i = 0; i < (int) controls.size(); ++i)
                    if (controls[(size_t) i].name == now) at = i;
                commitTake();
                chosenAxes[(size_t) currentTrack][(size_t) autoCursor] = controls[(size_t) wrap(at + dx, (int) controls.size())].name;
                break;
            }
            case Page::Jam:
                break;
        }
    }

    //==============================================================================
    const char* Couch::axisName(int axis)
    {
        static const char* names[kAxes] { "Left stick  /  across", "Left stick  /  up and down", "Right stick  /  across", "Right stick  /  up and down" };
        return names[(size_t) juce::jlimit(0, kAxes - 1, axis)];
    }

    juce::String Couch::axisControl(int axis)
    {
        const auto controls = session.automatable(currentTrack, drumRow);
        const auto has = [&](const juce::String& name)
        {
            return std::any_of(controls.begin(), controls.end(), [&](auto& m) { return m.name == name; });
        };
        if (const auto& chosen = chosenAxes[(size_t) currentTrack][(size_t) axis]; advanced && has(chosen))
            return chosen;
        // What gets automated most: the filter and its bite on the right stick, echo and reverb on the left.
        // Instruments without a filter of their own sweep the channel's cuts.
        const bool synth = has("Brightness");
        const char* defaults[kAxes] { "Reverb", "Echo", synth ? "Bite" : "Low cut", synth ? "Brightness" : "High cut" };
        return has(defaults[axis]) ? juce::String(defaults[axis]) : juce::String();
    }

    float Couch::stickPush(int axis) const
    {
        const float pushes[kAxes] { lastSticks.leftX, lastSticks.leftY, lastSticks.rightX, lastSticks.rightY };
        return pushes[(size_t) juce::jlimit(0, kAxes - 1, axis)];
    }

    void Couch::pressAuto(Button b)
    {
        if (b == Button::A) return pressSound(Button::A);   // hold to hear
        if (b == Button::Y)
        {
            armed = !armed;
            moves.joined = false;
            if (!armed)
            {
                commitTake();
                return say("Automation recording off");
            }
            return say(session.isPlaying() ? "Recording: move a stick as the scene plays" : "Armed: press Start, then move a stick");
        }
        if (b == Button::X)
        {
            commitTake();
            const auto name = axisControl(autoCursor);
            const int slot = autoScene();
            if (!session.getGroove().scenes[(size_t) slot].patterns[(size_t) currentTrack].automation.count(name))
                return say("Nothing recorded for " + name);
            session.edit([&](Groove& g) { g.scenes[(size_t) slot].patterns[(size_t) currentTrack].automation.erase(name); });
            say("Cleared " + name + " in scene " + juce::String(slot + 1));
        }
    }

    void Couch::commitTake()
    {
        if (moves.lanes.empty() || moves.scene < 0) return;
        session.edit([&](Groove& g)
        {
            auto& p = g.scenes[(size_t) moves.scene].patterns[(size_t) moves.track];
            for (auto& [name, lane] : moves.lanes)
            {
                auto& into = p.automation[name];
                into.resize((size_t) p.steps, -1.f);
                for (int i = 0; i < juce::jmin(p.steps, (int) lane.size()); ++i)
                    if (lane[(size_t) i] >= 0)   // in thousandths, as the song file keeps them
                        into[(size_t) i] = (float) juce::roundToInt(lane[(size_t) i] * 1000.f) / 1000.f;
            }
        }, moves.joined);
        moves.joined = true;
        moves.lanes.clear();
        moves.lastStep = -1;
    }

    void Couch::tickAutomation(double seconds, const Sticks& sticks)
    {
        lastSticks = sticks;
        const bool onPage = currentPage == Page::Auto && !menuOpen;
        const auto pos = session.position();
        const bool playing = session.isPlaying() && pos.step >= 0;
        const auto& groove = session.getGroove();
        juce::StringArray held;

        // The sticks move their controls: further and faster the more they're pushed, and they stay where they're left.
        for (int a = 0; a < kAxes; ++a)
        {
            const float push = onPage ? stickPush(a) : 0.f;
            touchedFor[(size_t) a] = std::abs(push) > 0 ? .2 : juce::jmax(0.0, touchedFor[(size_t) a] - seconds);
            if (touchedFor[(size_t) a] <= 0) continue;
            const auto name = axisControl(a);
            auto control = session.control(currentTrack, name);
            if (!control) continue;
            held.add(name);
            const float value = juce::jlimit(0.f, 1.f, control->get() + push * (float) seconds * .9f);
            if (std::abs(push) > 0) control->set(value);
            if (!armed || !playing) continue;

            // Recording: write the value into each step the playhead passes while the stick is held.
            const int steps = groove.scenes[(size_t) pos.scene].patterns[(size_t) currentTrack].steps;
            const int now = (int) std::fmod(pos.step, (double) steps);
            if (moves.scene != pos.scene || moves.track != currentTrack || (moves.lastStep >= 0 && now < moves.lastStep))
                commitTake();   // a new pass of the loop, or another scene: write what's held so far
            moves.scene = pos.scene;
            moves.track = currentTrack;
            auto& lane = moves.lanes[name];
            lane.resize((size_t) steps, -1.f);
            for (int i = moves.lastStep >= 0 && moves.lastStep < now ? moves.lastStep + 1 : now; i <= now; ++i)
                lane[(size_t) i] = value;
        }
        if (!moves.lanes.empty())
        {
            if (held.isEmpty() || !playing || !onPage || !armed) commitTake();
            else moves.lastStep = (int) std::fmod(pos.step, (double) groove.scenes[(size_t) moves.scene].patterns[(size_t) moves.track].steps);
        }

        // Playback: every track follows its recorded moves, except a control a stick is moving right now.
        if (!playing) return;
        for (int t = 0; t < kTracks; ++t)
        {
            const auto& p = groove.scenes[(size_t) pos.scene].patterns[(size_t) t];
            if (p.automation.empty()) continue;
            const double at = std::fmod(pos.step, (double) p.steps);
            for (auto& [name, lane] : p.automation)
                if (t != currentTrack || !held.contains(name))
                    if (const float v = p.automated(name, at); v >= 0)
                        session.automate(t, name, v);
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
            value = juce::jlimit(-kMaxPartOctave, kMaxPartOctave, value + by);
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
        savedBpm = session.getBpm();
        if (wasSong) session.setSongMode(false);
        menuOpen = browsing = true;
        grooveScope = currentPage == Page::Steps ? GrooveScope::OneTrack : GrooveScope::FullScene;
        const int saved = sceneMenu ? session.getGroove().scenes[(size_t) sceneColumn].patterns[0].preset : pattern().preset;
        selectGroove(juce::isPositiveAndBelow(saved, Library::size) ? saved : preset);
    }

    void Couch::selectGroove(int number)
    {
        preset = wrap(number, Library::size);
        // Preview immediately at the genre's authentic BPM!
        session.previewBpm(Library::style(preset).bpm);
        candidate = Library::arrange(session.getGroove(), session.getScene(), preset,
                                     grooveScope == GrooveScope::OneTrack ? currentTrack : -1);
        session.auditionScene(candidate);
    }

    void Couch::finishGrooves(bool apply)
    {
        repeating = -1;
        browsing = false;
        menuOpen = sceneMenu;
        session.auditionScene(std::nullopt);
        // Always restore savedBpm first so Cancel leaves tempo untouched AND Apply records savedBpm in Undo!
        session.previewBpm(savedBpm);
        if (apply)
        {
            const int scene = session.getScene();
            const auto& st = Library::style(preset);
            const auto& k = Library::kit(preset);
            if (grooveScope == GrooveScope::FullSong)
            {
                session.edit([&](Groove& g) { Library::arrangeFullSong(g, preset); }, false, (double) st.bpm);
                session.applySends(k.reverb, k.echo);
                session.setSongMode(true);
                step = juce::jmin(step, pattern().steps - 1);
                say("Full 8-scene song  /  " + juce::String(st.name) + "  /  " + Library::name(preset) + "  /  L3 undo");
                return;
            }
            std::optional<double> tempo;
            if (scene == 0) tempo = (double) st.bpm;
            if (grooveScope == GrooveScope::FullScene)
            {
                session.edit([&](Groove& g)
                {
                    Library::applyGenrePalette(g, preset, scene == 0);
                    g.scenes[(size_t) scene] = Library::arrange(g, scene, preset, -1);
                }, false, tempo);
                session.applySends(k.reverb, k.echo);
            }
            else
            {
                session.edit([&](Groove& g) { g.scenes[(size_t) scene] = candidate; }, false, tempo);
            }
            step = juce::jmin(step, pattern().steps - 1);
            say(juce::String(st.name) + "   /   " + Library::name(preset) + "   /   L3 undo");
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
                joinCount = 2;
                sceneMenu = menuOpen = true;
                return;
            }
            tappedHeader = header ? sceneColumn : -1;
            tapTime = 0.4;
            session.launch(sceneColumn);
            if (sceneColumn > 0) notifyQuest(quest.onSceneFlip());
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
                    notifyQuest(quest.onSceneFlip());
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
    void Couch::toggleOverview()
    {
        letGo();
        overview = !overview;
        if (overview && selectedNote() == nullptr && !pattern().notes.empty())
            moveInOverview(1, 0);
    }

    void Couch::selectBar(int bar)
    {
        const auto& p = pattern();
        step = juce::jlimit(0, p.steps / kStepsPerBar - 1, bar) * kStepsPerBar;
        for (const auto& n : p.notes)
            if (n.step >= step && n.step < step + kStepsPerBar)
                return selectNote(n);
    }

    void Couch::selectNote(const Note& n)
    {
        step = n.step;
        if (isDrums()) drumRow = juce::jlimit(0, kDrumRows - 1, n.pitch - kFirstDrumNote);
        else pitches[(size_t) currentTrack] = n.pitch;
    }

    void Couch::moveInOverview(int dx, int dy)
    {
        const auto& notes = pattern().notes;
        if (notes.empty()) return;
        const auto* selected = selectedNote();
        if (dy != 0 && selected != nullptr && !isDrums())
        {
            // Along the key, so a wrong note lands on a right one.
            const auto old = *selected;
            auto note = old;
            note.pitch = session.getGroove().sceneKey(session.getScene()).step(old.pitch, dy);
            if (note.pitch < kLowestPitch || note.pitch > kHighestPitch) return;
            editPattern([&](Pattern& p) { p.remove(old.step, old.pitch); p.add(note); });
            selectNote(note);
            preview(note.pitch, note.velocity);
            return;
        }
        if (dy != 0)   // drums: the nearest hit a bar away
        {
            const int to = wrap(step - dy * kStepsPerBar, pattern().steps);
            selectNote(*std::min_element(notes.begin(), notes.end(), [to](auto& a, auto& b) { return std::abs(a.step - to) < std::abs(b.step - to); }));
            return;
        }
        int index = 0;
        if (selected != nullptr)
            index = wrap((int) (selected - notes.data()) + dx, (int) notes.size());
        else
        {
            const int after = (int) (std::find_if(notes.begin(), notes.end(), [this](auto& n) { return n.step >= step; }) - notes.begin());
            index = wrap(dx > 0 ? after : after - 1, (int) notes.size());
        }
        const auto note = notes[(size_t) index];
        selectNote(note);
        preview(note.pitch, note.velocity);
    }

    void Couch::removeSelected()
    {
        const auto* selected = selectedNote();
        if (selected == nullptr) return;
        const auto note = *selected;
        editPattern([&](Pattern& p) { p.remove(note.step, note.pitch); });
        step = note.step;
        if (!pattern().notes.empty())
        {
            const auto& notes = pattern().notes;
            selectNote(*std::min_element(notes.begin(), notes.end(), [&](auto& a, auto& b) { return std::abs(a.step - note.step) < std::abs(b.step - note.step); }));
        }
        say("Removed   /   L3 undoes");
    }

    void Couch::pressOverview(Button b)
    {
        const auto& p = pattern();
        if (b == Button::A)
            toggleOverview();
        else if (b == Button::B)
            removeSelected();
        else if (b == Button::X)
        {
            // The note that started last: what you just heard. In a chord, the one that's out of key.
            const auto pos = session.position();
            if (!session.isPlaying() || pos.elapsed < 0 || pos.scene != session.getScene())
                return say("Press Start, then grab a note as you hear it");
            if (p.notes.empty()) return;
            const double now = std::fmod(pos.elapsed, (double) p.steps);
            const auto age = [&](const Note& n) { return now >= n.step ? now - n.step : now - n.step + p.steps; };
            selectNote(*std::min_element(p.notes.begin(), p.notes.end(), [&](const Note& a, const Note& b2)
            {
                if (a.step != b2.step) return age(a) < age(b2);
                if (isOutOfKey(a.pitch) != isOutOfKey(b2.pitch)) return isOutOfKey(a.pitch);
                return a.pitch > b2.pitch;
            }));
        }
        else if (b == Button::Y && !isDrums())
        {
            const auto* selected = selectedNote();
            const int count = (int) p.notes.size(), from = selected != nullptr ? (int) (selected - p.notes.data()) : -1;
            for (int i = 1; i <= count; ++i)
                if (const auto note = p.notes[(size_t) wrap(from + i, count)]; isOutOfKey(note.pitch))
                {
                    selectNote(note);
                    preview(note.pitch, note.velocity);
                    return;
                }
            say("Every note is in key");
        }
    }

    void Couch::pressSteps(Button b)
    {
        if (isOverview()) return pressOverview(b);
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
                if (advanced)
                {
                    step = n->step;
                    letGo();
                    noteMenu = menuOpen = true;
                    menuCursor = 0;
                    return;
                }
                auto note = *n;
                note.velocity = note.velocity > (kNormal + kAccent) / 2 ? kGhost : note.velocity > (kGhost + kNormal) / 2 ? kAccent : kNormal;
                editPattern([&](Pattern& p) { p.add(note); });
                say(note.velocity == kAccent ? "Accent" : note.velocity == kGhost ? "Quiet" : "Normal");
            }
        }
        else if (b == Button::Y)
        {
            rollPattern();
            notifyQuest(quest.onStepsEdit());
        }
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
        notifyQuest(quest.onStepsEdit());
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
        if (isOverview()) return moveInOverview(dx, dy);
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
        else if (advanced && dy != 0)
            pitches[(size_t) currentTrack] = std::clamp(cursorPitch() + dy, 0, 127);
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
        // The Sound page only shapes the sound: choosing it, or the track's module, happens in the track header.
        if (b == Button::A)
        {
            stopPreview();
            previewTrack = currentTrack;
            previewPitch = playbackPitch(cursorPitch());
            previewLeft = 4.0;   // or until A is let go
            session.noteOn(previewTrack, previewPitch, 100);
        }
        else if (b == Button::Y && hasLooperRigControls())
        {
            openLooper(session.getScene());
        }
        else if (b == Button::B && macroRow > 0)
        {
            const auto macros = session.getMacros(currentTrack, drumRow, advanced);
            if (macroRow <= (int) macros.size())
                macros[(size_t) macroRow - 1].set(0.0f);
        }
    }

    void Couch::pressMix(Button b)
    {
        if (mixRack)
        {
            if (b == Button::B) { mixRack = false; return; }
            if (mixRackRow < 2)
            {
                const int bus = mixRackRow == 0 ? Session::kReverbSend : Session::kEchoSend;
                if (b == Button::A) pressSound(Button::A); // hold to audition track through send!
                else if (b == Button::X)
                {
                    const float cur = session.getSend(currentTrack, bus);
                    session.setSend(currentTrack, bus, cur > 0.01f ? 0.0f : 0.35f);
                }
            }
            else
            {
                const int slot = mixRackRow - 2;
                const auto info = session.getMixFxSlot(currentTrack, slot);
                if (b == Button::A)
                {
                    session.cycleMixFxSlot(currentTrack, slot, 1);
                    const auto next = session.getMixFxSlot(currentTrack, slot);
                    if (next.xmlType.isNotEmpty())
                        say(next.name + "  /  " + next.hint);
                }
                else if (b == Button::X && info.xmlType.isNotEmpty())
                {
                    session.toggleMixFxSlot(currentTrack, slot);
                }
                else if (b == Button::Y && info.xmlType.isNotEmpty())
                {
                    session.clearMixFxSlot(currentTrack, slot);
                    say("FX slot cleared");
                }
            }
            return;
        }
        if (voices && isDrums())
        {
            if (b == Button::A) voiceControl = (voiceControl + 1) % voiceColumns;
            if (b == Button::B) voices = false;
            if (b == Button::X) preview(cursorPitch(), 110);
            return;
        }
        if (b == Button::A)
        {
            mixPanned = false;
            mixArmedRack = true;
        }
        else if (b == Button::B)
        {
            session.toggleHuge();
            if (onFlourish) onFlourish("huge");
            notifyQuest(quest.onMixAction());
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
            return kFirstDrumNote + (isBreak() ? pad + (jamOctave() != 0 ? 8 : 0) : kJamDrums[jamOctave() != 0 ? 1 : 0][(size_t) pad]);
        const int base = (roleOf(currentTrack) == Role::Bass ? 33 : 57) + jamOctave() * 12;
        return juce::jlimit(0, 127, noteInKey(session.getGroove().sceneKey(session.getScene()), base, pad));
    }

    void Couch::shiftJamOctave(int by)
    {
        auto& octave = jamOctaves[(size_t) currentTrack];
        if (isDrums())
        {
            octave = juce::jlimit(0, 1, octave + by);
            return;
        }
        // As far as all eight pads still have MIDI notes of their own.
        const int base = roleOf(currentTrack) == Role::Bass ? 33 : 57;
        const auto key = session.getGroove().sceneKey(session.getScene());
        const int span = noteInKey(key, 57, 7) - noteInKey(key, 57, 0);
        int lowest = 0, highest = 0;
        while (lowest > -3 && base + 12 * (lowest - 1) >= 0) --lowest;
        while (noteInKey(key, base, 0) + 12 * (highest + 1) + span <= 127) ++highest;
        octave = juce::jlimit(lowest, highest, octave + by);
    }

    std::array<Couch::PadGlow, 8> Couch::jamGlow() const
    {
        std::array<PadGlow, 8> glow;
        const auto pos = session.position();
        if (!session.isPlaying() || pos.elapsed < 0) return glow;
        const auto& p = session.getGroove().scenes[(size_t) pos.scene].patterns[(size_t) currentTrack];
        const double now = std::fmod(pos.elapsed, (double) p.steps);
        std::array<int, 8> padPitch;
        for (int i = 0; i < 8; ++i) padPitch[(size_t) i] = jamPitch(i);
        for (const auto& n : p.notes)
        {
            const double into = now - n.step;
            if (into < 0 || into >= n.length) continue;
            auto pad = std::find(padPitch.begin(), padPitch.end(), n.pitch);
            if (pad == padPitch.end() && !isDrums())
                pad = std::find_if(padPitch.begin(), padPitch.end(), [&](int pitch) { return (pitch - n.pitch) % 12 == 0; });
            if (pad == padPitch.end()) continue;
            auto& g = glow[(size_t) (pad - padPitch.begin())];
            const int away = (n.pitch - *pad) / 12;
            // The pad's own note wins over one from another octave.
            if (g.level > 0 && std::abs(g.octaves) < std::abs(away)) continue;
            const float level = 1.0f - 0.5f * (float) (into / n.length);
            g = { std::abs(away) < std::abs(g.octaves) ? level : juce::jmax(g.level, level), away };
        }
        return glow;
    }

    std::vector<Note> Couch::notesBeingRecorded(int scene) const
    {
        std::vector<Note> notes;
        const int steps = session.getGroove().scenes[(size_t) scene].patterns[(size_t) currentTrack].steps;
        for (const auto& take : takes)
            if (take.scene == scene && take.track == currentTrack && take.step < steps)
                notes.push_back({ take.step, juce::jlimit(1, steps - take.step, juce::roundToInt(take.held)), take.pitch, take.velocity });
        return notes;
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
        if (velocity <= 0 || menuOpen || isLooper()) return;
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
            notifyQuest(quest.onJamPad());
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
        auto& devices = session.getEngine().getDeviceManager();
        if (previewSource)
        {
            devices.removeAudioCallback(&previewPlayer);
            previewPlayer.setSource(nullptr);
            previewSource.reset();
        }
        auto* device = devices.getCurrentAudioDevice();
        if (!play || !cuts.audio.getNumSamples() || !device || device->getCurrentSampleRate() <= 0) return;
        juce::AudioBuffer<float> buffer;
        buffer.makeCopyOf(cuts.audio);
        cuts.colour(buffer);
        auto* source = new juce::MemoryAudioSource(buffer, true);
        previewSource = std::make_unique<juce::ResamplingAudioSource>(source, true, 2);
        const double speed = std::clamp(cuts.speed(session.getBpm()), .25, 4.);
        previewSource->setResamplingRatio(cuts.rate * speed / device->getCurrentSampleRate());
        previewPlayer.setSource(previewSource.get());
        devices.addAudioCallback(&previewPlayer);
    }

    void Couch::chop()
    {
        if (cuts.audio.getNumSamples() == 0) return say("Choose a readable audio file");
        previewBreak(false);
        const int slot = targetScene();
        const auto name = cuts.saveSlices(Session::exportsFolder());
        if (name.isEmpty()) return say("Could not write Music/Kush/Slices");
        session.edit([&](Groove& g)
        {
            g.switchModule(currentTrack, Module::Slicer);
            g.tracks[(size_t) currentTrack].sound = name;
            auto& p = g.scenes[(size_t) slot].patterns[(size_t) currentTrack];
            p = {};
            p.steps = cuts.bars * kStepsPerBar;
            for (int i = 0; i < kDrumRows; ++i)
                p.add({ i * cuts.bars, cuts.bars, kFirstDrumNote + i, 120 });
        });
        step = drumRow = macroRow = 0;
        jamOctaves[(size_t) currentTrack] = 0;
        if (slot != session.getScene()) session.launch(slot);
        trackHeader = trackMenu = slicing = menuOpen = false;
        currentPage = Page::Steps;
        say("16 slices ready   /   Y remixes   /   L3 undoes");
    }

    std::vector<Couch::MenuItem> Couch::looperItems()
    {
        // Recording, layers and playback for the selected track's looper.
        std::vector<MenuItem> items;
        const auto& groove = session.getGroove();
        const int slot = targetScene(), lane = loopLane();
        if (lane >= 0)
        {
            const auto rig = session.looperRig(lane);
            items.push_back({ "Rig", looperRigNames[(size_t) rig], [this, lane](int by)
            {
                session.setLooperRig(lane, (LooperRig) wrap((int) session.looperRig(lane) + by, kLooperRigs));
                loopCursor = juce::jlimit(0, juce::jmax(0, (int) looperItems().size() - 1), loopCursor);
            }, {} });
            if (rig != LooperRig::Clean)
            {
                const auto presets = Session::looperPresets(rig);
                const int idx = session.looperPresetIndex(lane);
                items.push_back({ "Preset", presets.isEmpty() ? juce::String() : presets[idx],
                    [this, lane](int by) { session.stepLooperPreset(lane, by); }, {} });
            }
        }
        const auto& audio = groove.scenes[(size_t) slot].loop(lane);
        const auto record = [this, slot, lane](bool overdub)
        {
            if (exportIn > 0 || !takes.empty()) return say("Wait for the current take or export");
            juce::String error;
            if (!session.startLoopRecording(slot, recordBars, error, lane, overdub)) return say(error);
            recording = menuOpen = false;
            messageLeft = 0;
            if (!looperOpen)
            {
                sceneColumn = slot;
                turnPage(-(int) currentPage);
            }
        };
        const int layers = audio.layers();
        const auto target = session.mixer(lane).name;
        if (layers && layers < 4)
            items.push_back({ "Overdub", target + "  /  " + juce::String(layers + 1) + " of 4", {}, [record] { record(true); } });
        items.push_back({ "Record length", juce::String(recordBars) + (recordBars == 1 ? " bar" : " bars"),
            [this](int by) { recordBars = juce::jlimit(1, kMaxSteps / kStepsPerBar, recordBars + by); }, {} });
        items.push_back({ "Record audio", target + (layers ? " / replace all" : ""), {}, [record] { record(false); } });
        if (loadAudio) items.push_back({ "Load audio", layers ? "Replace all layers" : target, {}, loadAudio });
        if (layers)
        {
            for (int i = 0; i < layers; ++i)
                items.push_back({ "Layer " + juce::String(i + 1), audio.muted[(size_t) i] ? "Muted" : "Playing",
                    [this, slot, lane, i](int) { session.edit([&](Groove& g)
                    {
                        auto& mute = g.scenes[(size_t) slot].loop(lane).muted[(size_t) i];
                        mute = !mute;
                    }); }, {} });
            items.push_back({ "Audio playback", audio.loopBars ? juce::String(audio.loopBars) + " bars" : "Single play",
                [this, slot, lane](int by) { session.edit([&](Groove& g)
                {
                    auto& n = g.scenes[(size_t) slot].loop(lane).loopBars;
                    n = juce::jlimit(0, kMaxSteps / kStepsPerBar, n + by);
                }); }, {} });
            items.push_back({ layers > 1 ? "Undo last layer" : "Remove audio", target, {}, [this, slot, lane, layers]
            {
                session.edit([&](Groove& g)
                {
                    auto& loop = g.scenes[(size_t) slot].loop(lane);
                    if (layers == 1) loop = {};
                    else
                    {
                        loop.overdubs[(size_t) layers - 2].clear();
                        loop.muted[(size_t) layers - 1] = false;
                    }
                });
                menuCursor = loopCursor = 0;
            } });
        }
        return items;
    }

    void Couch::openLooper(int scene)
    {
        letGo();
        menuOpen = trackMenu = sceneMenu = noteMenu = trackHeader = false;
        pickLevel = 0;
        looperOpen = true;
        looperScene = scene;
        const auto items = looperItems();
        loopCursor = 0;
        for (int i = 0; i < (int) items.size(); ++i)
            if (items[(size_t) i].name == "Record audio") loopCursor = i;
    }

    juce::String Couch::kindOfTrack() const
    {
        switch (session.getGroove().tracks[(size_t) currentTrack].module())
        {
            case Module::Looper: return "Looper";
            case Module::Slicer: return "Slicer";
            case Module::Drums: return "Drums";
            case Module::Instrument: break;
        }
        const auto* sound = findSound(session.getGroove().tracks[(size_t) currentTrack].sound);
        return sound != nullptr && engineOf(*sound) == "Sampler" ? "Sampler" : "Synth";
    }

    juce::StringArray Couch::enginesOfKind(const juce::String& kind)
    {
        if (kind == "Sampler") return { "Sampler" };
        if (kind == "Looper")  return { "Clean", "Guitar", "Bass guitar", "Vocal" };
        return enginesFor(kind == "Drums");
    }

    void Couch::openPicker(int level)
    {
        // Levels with one choice are passed through: Sampler has one engine, each drum engine one type.
        if (pickKind != "Looper")
        {
            if (level == 2 && enginesOfKind(pickKind).size() == 1) { pickEngine = enginesOfKind(pickKind)[0]; level = 3; }
            if (level == 3 && typesFor(pickKind == "Drums", pickEngine).size() == 1) { pickType = typesFor(pickKind == "Drums", pickEngine)[0]; level = 4; }
        }
        pickLevel = level;
        menuCursor = 0;
        const auto items = pickerItems();
        for (int i = 0; i < (int) items.size(); ++i)
            if (items[(size_t) i].value == "Playing") menuCursor = i;
    }

    void Couch::closePickerLevel()
    {
        int level = pickLevel - 1;
        if (pickKind != "Looper")
        {
            if (level == 3 && typesFor(pickKind == "Drums", pickEngine).size() == 1) level = 2;
            if (level == 2 && enginesOfKind(pickKind).size() == 1) level = 1;
        }
        if (level < pickBase)
        {
            // Back to the track menu, on the row the browser was opened from.
            pickLevel = 0;
            menuCursor = pickReturnRow;
            return;
        }
        pickLevel = level;
        menuCursor = 0;
        const auto items = pickerItems();
        const auto& name = level == 1 ? pickKind : level == 2 ? pickEngine : pickType;
        for (int i = 0; i < (int) items.size(); ++i)
            if (items[(size_t) i].name == name) menuCursor = i;
    }

    void Couch::audition(const Sound& sound)
    {
        session.setSound(currentTrack, sound);
        if (session.isPlaying()) return;
        stopPreview();
        previewTrack = currentTrack;
        previewPitch = playbackPitch(cursorPitch());
        previewLeft = .85;
        session.noteOn(previewTrack, previewPitch, 100);
    }

    void Couch::stepSound(int level, int by)
    {
        const auto* current = findSound(session.getGroove().tracks[(size_t) currentTrack].sound);
        if (current == nullptr || by == 0) return;
        const bool drums = current->drums;
        auto engine = engineOf(*current);
        auto type = current->category;
        const auto next = [by](int at, int size) { return at < 0 ? (by > 0 ? 0 : size - 1) : wrap(at + by, size); };
        if (level == 2)
        {
            const auto engines = enginesFor(drums);
            engine = engines[next(engines.indexOf(engine), engines.size())];
            // Keep the type when the new engine has it: Leads to Leads.
            const auto types = typesFor(drums, engine);
            if (!types.contains(type)) type = types[0];
        }
        else if (level == 3)
        {
            const auto types = typesFor(drums, engine);
            if (types.isEmpty()) return;
            type = types[next(types.indexOf(type), types.size())];
        }
        const auto list = soundsFor(drums, engine, type);
        if (list.empty()) return;
        const Sound* target = list.front();
        if (level == 4)
        {
            const auto at = std::find(list.begin(), list.end(), current);
            target = list[(size_t) next(at == list.end() ? -1 : (int) (at - list.begin()), (int) list.size())];
        }
        audition(*target);
    }

    std::vector<Couch::MenuItem> Couch::pickerItems()
    {
        // What plays in this slot: kind, then engine, then type, then the sound.
        std::vector<MenuItem> items;
        const auto* current = findSound(session.getGroove().tracks[(size_t) currentTrack].sound);
        const auto engine = current != nullptr ? engineOf(*current) : juce::String();
        const auto kind = kindOfTrack();
        const bool drums = pickKind == "Drums";
        const juce::String playing = "Playing";
        if (pickLevel == 1)
        {
            const auto count = [](int n, const char* one, const char* many) { return juce::String(n) + " " + (n == 1 ? one : many); };
            for (auto* k : { "Synth", "Drums", "Sampler", "Slicer", "Looper" })
            {
                const juce::String name = k;
                const auto about = name == "Slicer" ? juce::String("Chop a beat")
                                 : name == "Looper" ? juce::String("Clean, Guitar, Bass, Vocal")
                                 : name == "Sampler" ? count((int) soundsFor(false, "Sampler", "Sampled").size(), "sound", "sounds")
                                 : count(enginesOfKind(name).size(), "engine", "engines");
                items.push_back({ name, name == kind ? playing : about, {}, [this, name]
                {
                    if (name == "Slicer")
                    {
                        pickLevel = 0;
                        session.edit([&](Groove& g) { g.switchModule(currentTrack, Module::Slicer); });
                        cuts.browse(Session::exportsFolder(), session.getBpm());
                        slicing = true;
                        menuCursor = 0;
                    }
                    else
                    {
                        pickKind = name;
                        openPicker(2);
                    }
                } });
            }
        }
        else if (pickLevel == 2 && pickKind == "Looper")
        {
            const auto currentRig = isLooper() ? session.looperRig(currentTrack) : LooperRig::Clean;
            struct RigChoice { LooperRig rig; const char* name; const char* desc; };
            constexpr RigChoice rigChoices[] {
                { LooperRig::Clean,  "Clean",       "Direct 4-layer audio looper" },
                { LooperRig::Guitar, "Guitar",      "55 Hachi pedalboard rigs + looper" },
                { LooperRig::Bass,   "Bass guitar", "55 bass pedalboard rigs + looper" },
                { LooperRig::Vocal,  "Vocal",       "Auto-Correct & AIRA vocoder + looper" },
            };
            for (const auto& rc : rigChoices)
            {
                const bool here = isLooper() && currentRig == rc.rig;
                items.push_back({ rc.name, here ? playing : juce::String(rc.desc), {}, [this, rc]
                {
                    pickLevel = 0;
                    session.setLooperRig(currentTrack, rc.rig);
                    if (rc.rig == LooperRig::Clean)
                        openLooper(targetScene());
                    else
                    {
                        menuOpen = trackMenu = trackHeader = false;
                        currentPage = Page::Sound;
                        macroRow = 0;
                        say(juce::String(rc.name) + " rig ready   /   Y opens looper");
                    }
                } });
            }
        }
        else if (pickLevel == 3 && pickKind == "Looper")
        {
            const auto rig = session.looperRig(currentTrack);
            const auto presets = Session::looperPresets(rig);
            const int currentIdx = session.looperPresetIndex(currentTrack);
            for (int i = 0; i < presets.size(); ++i)
                items.push_back({ presets[i], i == currentIdx ? playing : juce::String(), {}, [this, i]
                {
                    session.setLooperPreset(currentTrack, i);
                } });
        }
        else if (pickLevel == 2)
            for (auto& e : enginesOfKind(pickKind))
            {
                const int types = typesFor(drums, e).size();
                items.push_back({ e, e == engine ? playing : juce::String(types) + (types == 1 ? " type" : " types"), {}, [this, e]
                {
                    pickEngine = e;
                    openPicker(3);
                } });
            }
        else if (pickLevel == 3)
            for (auto& type : typesFor(drums, pickEngine))
            {
                const int count = (int) soundsFor(drums, pickEngine, type).size();
                const bool here = current != nullptr && engine == pickEngine && current->category == type;
                items.push_back({ type, here ? playing : juce::String(count) + (count == 1 ? " sound" : " sounds"), {}, [this, type]
                {
                    pickType = type;
                    openPicker(4);
                } });
            }
        else
            for (auto* sound : soundsFor(drums, pickEngine, pickType))
                items.push_back({ sound->name, sound == current ? playing : juce::String(), {}, [this, sound] { audition(*sound); } });
        return items;
    }

    juce::String Couch::profileName(int id) const
    {
        return session.getSetting("KushPlayerName" + juce::String(id),
                                  id == 0 ? juce::String("Default") : "Player " + juce::String(id));
    }

    void Couch::beginRename(Rename target)
    {
        renaming = target;
        draftName = target == Rename::Profile ? profileName(session.profileId()) : selectedSong.getFileName();
        nameKey = 0;
        lowerCase = false;
        say({});
    }

    juce::String Couch::nameKeyLabel(int index) const
    {
        static const juce::String letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_.!()&+";
        static const char* actions[] = { "Case", "Space", "Erase", "Clear", "Cancel", "Save" };
        if (index >= 44) return actions[index - 44];
        auto key = letters.substring(index, index + 1);
        return lowerCase ? key.toLowerCase() : key;
    }

    void Couch::pressNameKey(Button b)
    {
        if (b == Button::B || b == Button::Back) { renaming = Rename::None; return; }
        if (b == Button::X) { draftName = draftName.dropLastCharacters(1); return; }
        if (b == Button::Y) { lowerCase = !lowerCase; return; }
        if (b == Button::Start) return saveName();
        if (b != Button::A) return;
        if (nameKey >= 44)
        {
            switch (nameKey)
            {
                case 44: return pressNameKey(Button::Y);
                case 45: if (draftName.length() < 32) draftName += " "; return;
                case 46: return pressNameKey(Button::X);
                case 47: draftName.clear(); return;
                case 48: return pressNameKey(Button::B);
                default: return saveName();
            }
        }
        if (draftName.length() < 32) draftName += nameKeyLabel(nameKey);
    }

    void Couch::saveName()
    {
        auto name = draftName.trim();
        if (name.isEmpty() || name.startsWithChar('.') || name.endsWithChar('.') || name.length() > 32
            || juce::File::createLegalFileName(name) != name)
            return say("Use 1 to 32 characters, without a leading or trailing dot");
        if (renaming == Rename::Profile)
        {
            for (int id = 0; id <= profileCount; ++id)
                if (id != session.profileId() && profileName(id).equalsIgnoreCase(name))
                    return say("That profile name is already taken");
            session.setSetting("KushPlayerName" + juce::String(session.profileId()), name);
        }
        else if (name != selectedSong.getFileName())
        {
            auto dest = selectedSong.getSiblingFile(name);
            if (dest.exists() && dest != selectedSong) return say("That song name is already taken");
            if (!selectedSong.moveFileTo(dest)) return say("Could not rename song");
            selectedSong = dest;
            songs = Session::listSongs(dest.getParentDirectory());
        }
        renaming = Rename::None;
        say("Renamed to " + name);
    }

    void Couch::showLibrary()
    {
        if (exportIn > 0 || !takes.empty()) return say("Finish recording or exporting first");
        if (session.needsSaving() && !saveNow()) return;
        letGo();
        session.stop();
        profileCount = session.getSetting("KushPlayers", "0").getIntValue();
        session.selectProfile(juce::jlimit(0, profileCount, session.getSetting("KushPlayer", "0").getIntValue()));
        currentPage = Page::Scenes;
        sceneColumn = step = currentTrack = 0;
        voices = trackHeader = looperOpen = mixRack = false;
        menuOpen = choosingSong = library = true;
        archived = profiles = false;
        refreshLibrary();
    }

    void Couch::refreshLibrary()
    {
        selectedSong = juce::File();
        menuCursor = 0;
        auto root = session.libraryRoot();
        songs = Session::listSongs(archived ? root.getChildFile(".archive") : root);
    }

    juce::String Couch::libraryTitle() const
    {
        if (profiles) return "Choose a profile";
        if (selectedSong != juce::File()) return selectedSong.getFileName();
        return profileName(session.profileId()) + (archived ? "  /  Archive" : "  /  Compositions") + "  (" + juce::String((int) songs.size()) + ")";
    }

    void Couch::libraryBack()
    {
        if (selectedSong != juce::File())
        {
            selectedSong = juce::File();
            menuCursor = libraryRow;
            return;
        }
        profiles = !profiles && !archived;
        archived = false;
        refreshLibrary();
    }

    std::vector<Couch::MenuItem> Couch::libraryItems()
    {
        std::vector<MenuItem> rows;
        auto back = [this] { libraryBack(); };
        if (profiles)
        {
            for (int id = 0; id <= profileCount + 1; ++id)
            {
                const bool create = id > profileCount;
                rows.push_back({ create ? juce::String("+ New profile") : profileName(id),
                    create ? profileName(id) : juce::String(id == session.profileId() ? "Active" : ""), {}, [this, id, create]
                {
                    if (create) session.setSetting("KushPlayers", juce::String(++profileCount));
                    session.setSetting("KushPlayer", juce::String(id));
                    session.selectProfile(id);
                    profiles = false;
                    refreshLibrary();
                } });
            }
            return rows;
        }
        if (selectedSong != juce::File())
        {
            if (!archived)
            {
                rows.push_back({ "Open", {}, {}, [this] { openSong(selectedSong); } });
                rows.push_back({ "Duplicate", {}, {}, [this]
                {
                    auto copy = session.libraryRoot().getNonexistentChildFile(selectedSong.getFileName() + " copy", "", true);
                    auto staging = session.libraryRoot().getChildFile("." + juce::Uuid().toString());
                    if (!selectedSong.copyDirectoryTo(staging) || !staging.moveFileTo(copy))
                        return say("Could not duplicate composition");
                    refreshLibrary();
                    say("Created " + copy.getFileName());
                } });
            }
            rows.push_back({ archived ? "Restore" : "Archive", {}, {}, [this]
            {
                auto root = session.libraryRoot();
                if (!archived) root = root.getChildFile(".archive");
                auto dest = root.getNonexistentChildFile(selectedSong.getFileName(), "", true);
                if (root.createDirectory().failed() || !selectedSong.moveFileTo(dest))
                    return say("Could not move composition");
                refreshLibrary();
                say(archived ? "Restored" : "Archived");
            } });
            rows.push_back({ "Rename song", {}, {}, [this] { beginRename(Rename::Song); } });
            rows.push_back({ "Back", {}, {}, back });
            return rows;
        }
        if (!archived)
        {
            rows.push_back({ "+ New composition", {}, {}, [this]
            {
                session.newSong();
                library = menuOpen = choosingSong = false;
                say(session.getName());
            } });
            rows.push_back({ "Switch or add profile", profileName(session.profileId()), {}, back });
        }
        rows.push_back({ archived ? "Back to compositions" : "View archive", {}, {}, [this]
        {
            archived = !archived;
            refreshLibrary();
        } });
        if (!archived)
            rows.push_back({ "Rename profile", profileName(session.profileId()), {}, [this] { beginRename(Rename::Profile); } });
        for (const auto& song : songs)
            rows.push_back({ song.getFileName(), song.getChildFile(Project::kProjectFileName).getLastModificationTime().formatted("%d %b %Y"), {}, [this, song]
            {
                libraryRow = menuCursor;
                selectedSong = song;
                menuCursor = 0;
            } });
        return rows;
    }

    std::vector<Couch::MenuItem> Couch::menuItems()
    {
        if (library) return libraryItems();
        std::vector<MenuItem> items;
        if (noteMenu)
        {
            const auto* selected = pattern().at(step, cursorPitch());
            if (!selected) return items;
            const Note note = *selected;
            items.push_back({ "Set as beat one", "Rotate pattern", {}, [this, note]
            {
                if (note.step != 0)
                    editPattern([&](Pattern& p)
                    {
                        for (auto n : std::exchange(p.notes, {}))
                        {
                            n.step = wrap(n.step - note.step, p.steps);
                            const int tail = n.step + n.length - p.steps;
                            p.add(n);
                            if (tail > 0) p.add({ 0, tail, n.pitch, n.velocity });
                        }
                    });
                step = 0;
                noteMenu = menuOpen = false;
            } });
            const auto apply = [this, note](Note next, bool copy = false)
            {
                const auto& p = pattern();
                if (next.step < 0 || next.step + next.length > p.steps) return say("Outside the pattern");
                for (const auto& other : p.notes)
                    if ((copy || other != note) && other.pitch == next.pitch
                        && other.step < next.step + next.length && next.step < other.step + other.length)
                        return say("That space is occupied");
                editPattern([&](Pattern& target)
                {
                    if (!copy) target.remove(note.step, note.pitch);
                    target.add(next);
                });
                step = next.step;
                if (isDrums()) drumRow = next.pitch - kFirstDrumNote;
                else pitches[(size_t) currentTrack] = next.pitch;
                preview(next.pitch, next.velocity);
            };
            items.push_back({ isDrums() ? "Pad" : "Pitch", isDrums() ? juce::String(note.pitch - kFirstDrumNote + 1)
                : juce::MidiMessage::getMidiNoteName(playbackPitch(note.pitch), true, true, 4),
                [this, note, apply](int by)
                {
                    auto next = note;
                    next.pitch = isDrums() ? std::clamp(note.pitch + by, kFirstDrumNote, kFirstDrumNote + kDrumRows - 1)
                                           : std::clamp(note.pitch + by, 0, 127);
                    apply(next);
                }, {} });
            items.push_back({ "Velocity", juce::String(note.velocity), [note, apply](int by)
                { auto next = note; next.velocity = std::clamp(note.velocity + by, 1, 127); apply(next); }, {} });
            items.push_back({ "Length", juce::String(note.length) + " steps", [note, apply](int by)
                { auto next = note; next.length = std::max(1, note.length + by); apply(next); }, {} });
            items.push_back({ "Move", "Step " + juce::String(note.step + 1), [note, apply](int by)
                { auto next = note; next.step += by; apply(next); }, {} });
            items.push_back({ "Duplicate", "After note", {}, [note, apply]
                { auto next = note; next.step += note.length; apply(next, true); } });
            return items;
        }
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
            if (sceneColumn < kScenes - 1)
            {
                items.push_back({ "Join slots", juce::String(sceneColumn + 1) + " through " + juce::String(sceneColumn + joinCount),
                    [this](int by) { joinCount = juce::jlimit(2, kScenes - sceneColumn, joinCount + by); },
                    [this]
                    {
                        if (!takes.empty() || session.getQueuedScene() >= 0) return say("Finish recording or switching scenes first");
                        auto result = juce::Result::ok();
                        session.edit([&](Groove& g) { result = g.joinScenes(sceneColumn, joinCount); });
                        if (result.failed()) return say(result.getErrorMessage());
                        sceneMenu = menuOpen = false;
                        step = 0;
                        say("Joined " + juce::String(joinCount) + " slots   /   L3 to undo");
                    } });
            }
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
            items.push_back({ "Cut into 16 pads", session.mixer(currentTrack).name, {}, [this] { chop(); } });
            if (cuts.selected && cuts.duration >= .16)
            {
                if (cuts.duration > 32.)
                    items.push_back({ "Move window", juce::String(cuts.start, 1) + " s", [this](int d)
                    {
                        previewBreak(false);
                        cuts.start += d * (down[(size_t) Button::RB] ? 10. : 1.);
                        cuts.read(session.getBpm(), false);
                    }, {} });
                for (bool start : { true, false })
                    items.push_back({ start ? "Start" : "Finish", juce::String(cuts.start + (start ? 0 : cuts.length), 3) + " s",
                        [this, start](int d)
                        {
                            previewBreak(false);
                            const double delta = d * (down[(size_t) Button::LB] ? .005 : down[(size_t) Button::RB] ? 1. : .05);
                            const double end = cuts.start + cuts.length;
                            if (start)
                            {
                                cuts.start = std::clamp(cuts.start + delta, std::max(0., end - 32.), std::max(0., end - .16));
                                cuts.length = end - cuts.start;
                            }
                            else cuts.length = std::clamp(cuts.length + delta, .16, std::max(.16, std::min(32., cuts.duration - cuts.start)));
                            cuts.read(session.getBpm(), false);
                        }, {} });
            }
            items.push_back({ "Bars", juce::String(cuts.bars) + "  /  " + juce::String(4 * cuts.bars) + " beats",
                [this](int d) { cuts.bars = std::clamp(cuts.bars + d, 1, 16); }, {} });
            items.push_back({ "Pitch", juce::String(cuts.pitch) + " semitones",
                [this](int d) { cuts.pitch = std::clamp(cuts.pitch + d, -12, 12); }, {} });
            if (advanced)
            {
                items.push_back({ "Cut points", cuts.transients ? "Transients" : "Even grid",
                    [this](int) { cuts.transients = !cuts.transients; cuts.analyse(); }, {} });
                items.push_back({ "Voices", cuts.mono ? "Mono" : "Poly", [this](int) { cuts.mono = !cuts.mono; }, {} });
                items.push_back({ "Resolution", cuts.gritty ? "12-bit" : "Clean", [this](int) { cuts.gritty = !cuts.gritty; }, {} });
            }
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
        const auto addMixer = [&]
        {
            items.push_back({ "Level", juce::String(session.mixer(currentTrack).volumeDb.load(), 1) + " dB",
                [this](int by) { session.setVolume(currentTrack, session.mixer(currentTrack).volumeDb.load() + by); }, {} });
            items.push_back({ "Mute", onOff(session.mixer(currentTrack).mute.load()), [this](int) { session.toggleMute(currentTrack); }, {} });
            items.push_back({ "Solo", onOff(session.mixer(currentTrack).solo.load()), [this](int) { session.toggleSolo(currentTrack); }, {} });
        };
        if (trackMenu && pickLevel > 0)
            return pickerItems();
        if (trackMenu)
        {
            // What kind of slot it is, then what plays in it.
            const int moduleRow = (int) items.size();
            items.push_back({ "Module", moduleNames[(size_t) groove.tracks[(size_t) currentTrack].module()], [this](int by)
            {
                letGo();
                session.edit([&](Groove& g)
                {
                    const int index = (int) g.tracks[(size_t) currentTrack].module();
                    g.switchModule(currentTrack, (Module) wrap(index + by, 4));
                });
                step = macroRow = drumRow = 0;
                jamOctaves[(size_t) currentTrack] = 0;
                voices = false;
                // The rows above Module change with it: stay on Module.
                const auto rows = menuItems();
                for (int i = 0; i < (int) rows.size(); ++i)
                    if (rows[(size_t) i].name == "Module") menuCursor = i;
            }, [this, moduleRow]
            {
                // A on Module opens the cascade from the top: what kind of instrument fills the slot.
                pickKind = kindOfTrack();
                pickBase = 1;
                pickReturnRow = moduleRow;
                openPicker(1);
            } });
            if (isLooper())
            {
                const auto rig = session.looperRig(currentTrack);
                const int rigRow = (int) items.size();
                items.push_back({ "Rig", looperRigNames[(size_t) rig], [this](int by)
                {
                    const auto next = (LooperRig) wrap((int) session.looperRig(currentTrack) + by, kLooperRigs);
                    session.setLooperRig(currentTrack, next);
                }, [this, rigRow]
                {
                    pickKind = "Looper";
                    pickBase = 2;
                    pickReturnRow = rigRow;
                    openPicker(2);
                } });
                if (rig != LooperRig::Clean)
                {
                    const auto presets = Session::looperPresets(rig);
                    const int idx = session.looperPresetIndex(currentTrack);
                    const int presetRow = (int) items.size();
                    items.push_back({ "Preset", presets.isEmpty() ? juce::String() : presets[idx],
                        [this](int by) { session.stepLooperPreset(currentTrack, by); }, [this, rig, presetRow]
                        {
                            pickKind = "Looper";
                            pickEngine = looperRigNames[(size_t) rig];
                            pickBase = 3;
                            pickReturnRow = presetRow;
                            openPicker(3);
                        } });
                }
                const int layers = groove.scenes[(size_t) targetScene()].loop(currentTrack).layers();
                items.push_back({ "Record loops", "Scene " + juce::String(targetScene() + 1) + (layers ? "  /  " + juce::String(layers) + (layers == 1 ? " layer" : " layers") : juce::String()),
                                  {}, [this] { openLooper(targetScene()); } });
            }
            else if (isBreak())
                items.push_back({ "Open slicer", "Choose a beat", {}, [this]
                {
                    cuts.browse(Session::exportsFolder(), session.getBpm());
                    slicing = true;
                    menuCursor = 0;
                } });
            else
            {
                // Engine, type and preset: left and right step through each, A lists them all.
                const auto* sound = findSound(groove.tracks[(size_t) currentTrack].sound);
                const auto engine = sound != nullptr ? engineOf(*sound) : juce::String();
                const auto type = sound != nullptr ? sound->category : juce::String();
                const auto row = [&](const char* name, const juce::String& value, int level)
                {
                    const int at = (int) items.size();
                    items.push_back({ name, value, [this, level](int by) { stepSound(level, by); }, [this, level, at, engine, type]
                    {
                        pickKind = isDrums() ? "Drums" : "Synth";
                        pickEngine = engine;
                        pickType = type;
                        pickBase = level;
                        pickReturnRow = at;
                        openPicker(level);
                    } });
                };
                row("Engine", engine, 2);
                row("Type", type, 3);
                row(isDrums() ? "Kit" : "Preset", sound != nullptr ? sound->name : juce::String(), 4);
            }
            if (!isLooper())
            {
                const int bars = groove.scenes[(size_t) sceneColumn].patterns[(size_t) currentTrack].steps / kStepsPerBar;
                items.push_back({ "Pattern length", juce::String(bars) + (bars == 1 ? " bar" : " bars"),
                                  [this](int by) { resizePattern(by); }, {} });
                if (!isDrums())
                    items.push_back({ "Octave", partOctaveLabel(), [this](int by) { transposePart(by); }, {} });
            }
            if (isDrums())
                items.push_back({ "Drum mixer", "16-pad levels & sends", {}, [this] { openDrumVoices(); } });
            addMixer();
            return items;
        }
        if (menuTab == MenuTab::Music)
        {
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
            return items;
        }
        if (menuTab == MenuTab::Audio)
        {
            items.push_back({ "Break slicer", session.mixer(currentTrack).name, {}, [this]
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
            return items;
        }
        if (menuTab == MenuTab::Devices)
        {
            if (audioSettings) items.push_back({ "Audio device", "Inputs, outputs, buffer", {}, audioSettings });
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
            return items;
        }
        if (menuTab == MenuTab::Options)
        {
            items.push_back({ "Feel the kick", onOff(rumbleOn), [this](int) { rumbleOn = !rumbleOn; session.setSetting("KushRumble", rumbleOn ? "1" : "0"); }, {} });
            items.push_back({ "Mode", advanced ? "Wizard Mode" : "Goblin Mode", [this](int)
            {
                toggleMode();
            }, {} });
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
            items.push_back({ "Intro quest", quest.active ? "Skip" : "Replay", {}, [this]
            {
                if (quest.active)
                {
                    skipQuest();
                    say("Intro quest skipped");
                }
                else startQuest();
            } });
            items.push_back({ "Online manual", "GitHub Pages", {}, [this]
            {
                if (!AppIdentity::testing())
                    juce::URL(kManualUrl).launchInDefaultBrowser();
                menuOpen = false;
                say("Opening manual: nicholaspratt.github.io/kush");
            } });
            items.push_back({ "Full screen", {}, {}, [this] { if (onToggleFullScreen) onToggleFullScreen(); } });
            return items;
        }
        items.push_back({ "Tempo", juce::String(juce::roundToInt(session.getBpm())) + " BPM", [this](int by) { session.setBpm(std::round(session.getBpm()) + by); }, {} });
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
            songs = Session::listSongs(session.libraryRoot());
            if (songs.empty())
                return say("No saved songs yet");
            choosingSong = true;
            menuCursor = 0;
        } });
        items.push_back({ "Export WAV", {}, {}, [this] { say("Exporting " + session.getName() + "..."); exportIn = 3; } });
        items.push_back({ "Undo", session.canUndo() ? "Available" : "Nothing", {}, [this] { undoAction(); } });
        items.push_back({ "Redo", session.canRedo() ? "Available" : "Nothing", {}, [this] { redoAction(); } });
        items.push_back({ "Profiles and compositions", {}, {}, [this] { showLibrary(); } });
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
        library = menuOpen = choosingSong = false;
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
        if (!tempoSelected()) tempoTaps.times.clear();
        tapTime -= seconds;
        session.tick();
        if (voices && !isDrums()) voices = false;
        if (currentPage == Page::Steps) step = juce::jmin(step, pattern().steps - 1);
        if (video.busy && !video.process.isRunning())
        {
            video.busy = false;
            if (video.process.getExitCode() != 0 || !video.result.existsAsFile())
                say("Import failed. Check video access and length");
            else if (menuOpen && !trackMenu && !sceneMenu && !browsing && !choosingSong && !slicing && menuTab == MenuTab::Audio)
            {
                cuts.browse(Session::exportsFolder(), session.getBpm(), video.result);
                slicing = true;
                menuCursor = 0;
            }
            else say("Saved in Music/Kush   /   Open Break slicer");
        }
        messageLeft -= seconds;
        quest.tick(seconds);
        if (previewTrack >= 0 && (previewLeft -= seconds) <= 0)
            stopPreview();

        const bool jamming = currentPage == Page::Jam && !menuOpen && !isLooper();
        if (jamming)
        {
            if (std::abs(sticks.leftY) < .35f) lengthMoved = false;
            else if (!lengthMoved && std::abs(sticks.leftY) > .7f && std::abs(sticks.leftX) < .35f)
            {
                lengthMoved = true;
                resizePattern(sticks.leftY > 0 ? 1 : -1);
            }
            // Left stick: up or down an octave, or the kit's other eight pads. A flick, then back to the middle.
            if (std::abs(sticks.leftX) < 0.35f)
                octaveMoved = false;
            else if (!octaveMoved && std::abs(sticks.leftX) > 0.6f)
            {
                octaveMoved = true;
                shiftJamOctave(sticks.leftX > 0 ? 1 : -1);
            }
        }

        // The left stick is a D-pad everywhere else.
        int direction = -1;
        const bool automating = currentPage == Page::Auto && !menuOpen;
        const bool zoomedOut = isOverview() && !menuOpen;
        if (zoomedOut)
        {
            // The D-pad goes from note to note, and flicks of the stick from bar to bar, or a line up or down.
            const bool across = std::abs(sticks.leftX) > std::abs(sticks.leftY);
            const float push = across ? sticks.leftX : sticks.leftY;
            if (std::abs(push) < 0.35f)
                barMoved = false;
            else if (!barMoved && std::abs(push) > 0.6f)
            {
                barMoved = true;
                const int bars = pattern().steps / kStepsPerBar, bar = step / kStepsPerBar;
                const int to = across ? wrap(bar + (push > 0 ? 1 : -1), bars) : bar + (push > 0 ? -1 : 1) * barsPerLine(bars);
                if (juce::isPositiveAndBelow(to, bars)) selectBar(to);
            }
        }
        if (!jamming && !automating && !zoomedOut)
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

        tickAutomation(seconds, sticks);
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
            return { { Button::A, "Choose" }, { Button::X, "Listen" }, { Button::Left, "Change" }, { Button::Right, "Change" }, { Button::LB, "Fine" }, { Button::RB, "Coarse" }, { Button::B, "Back" } };
        if (menuOpen)
        {
            if (tempoSelected())
                return { { Button::Y, "Tap tempo" }, { Button::Left, "Less" }, { Button::Right, "More" }, { Button::B, "Back" } };
            const auto entries = menuItems();
            if (juce::isPositiveAndBelow(menuCursor, (int) entries.size()) && entries[(size_t) menuCursor].choose)
            {
                if (entries[(size_t) menuCursor].change)
                    return { { Button::A, "Select" }, { Button::Left, "Change" }, { Button::Right, "Change" }, { Button::B, "Back" } };
                return { { Button::A, "Select" }, { Button::B, "Back" } };
            }
        }
        if (menuOpen)
            return { { Button::A, "Change" }, { Button::Left, "Less" }, { Button::Right, "More" }, { Button::B, "Back" } };
        if (currentPage == Page::Scenes && trackHeader)
            return { { Button::A, "Track options" }, { Button::X, "Mute track" }, { Button::Right, "Scenes" } };
        if (loopPage())
            return { { Button::A, "Choose" }, { Button::Y, "Record" }, { Button::Left, "Less" }, { Button::Right, "More" },
                     looperOpen ? Hint { Button::B, "Back" } : Hint { Button::L3, "Undo" } };
        if (currentPage == Page::Scenes && isLooper() && !header)
            return { { Button::A, "Play scene" }, { Button::Y, "Open looper" }, { Button::X, "Mute track" } };
        switch (currentPage)
        {
            case Page::Scenes:
                if (header)
                    return { { Button::Up, "Section" }, { Button::A, "Play / twice: edit" }, { Button::X, "Repeats" }, { Button::Y, "Copy scene" }, { Button::B, "Hold to clear" } };
                if (clipAction().isEmpty()) return { { Button::A, "Play scene" }, { Button::X, "Mute track" } };
                return { { Button::A, "Play scene" }, { Button::X, "Mute track" }, { Button::Y, clipAction() }, { Button::B, "Hold to clear" } };
            case Page::Steps:
                if (isOverview() && isDrums())
                    return { { Button::Left, "Note" }, { Button::X, "Grab playing" }, { Button::B, "Remove" }, { Button::A, "Close up" }, { Button::L3, "Undo" } };
                if (isOverview())
                    return { { Button::Left, "Note" }, { Button::Up, "Pitch" }, { Button::X, "Grab playing" }, { Button::Y, "Next off-key" }, { Button::B, "Remove" }, { Button::A, "Close up" } };
                if (isBreak())
                    return { { Button::A, "Slice" }, { Button::X, advanced ? "Edit note" : "Loudness" }, { Button::Y, "Remix" }, { Button::B, "Remove" }, { Button::L3, "Undo" } };
                if (isDrums())
                    return { { Button::A, "Hit (hold to paint)" }, { Button::X, advanced ? "Edit note" : "Loudness" }, { Button::Y, "Roll one" }, { Button::B, "Remove (hold: all)" }, { Button::L3, "Undo" } };
                return { { Button::A, "Note (hold to stretch)" }, { Button::X, advanced ? "Edit note" : "Loudness" }, { Button::Y, "Roll one" }, { Button::B, "Remove (hold: all)" }, { Button::L3, "Undo" } };
            case Page::Jam:
                return { { Button::R3, recording ? "Stop recording" : "Record" }, { Button::LB, "Track" }, { Button::RB, "Track" }, { Button::L3, "Undo" } };
            case Page::Sound:
                if (macroRow == 0 && hasLooperRigControls())
                    return { { Button::Left, "Prev rig" }, { Button::Right, "Next rig" }, { Button::Y, "Looper" }, { Button::Down, "Shape" } };
                if (macroRow == 0 && isDrums())
                    return { { Button::Left, "Pad" }, { Button::Right, "Pad" }, { Button::A, "Hold to hear" }, { Button::Down, "Shape" } };
                if (macroRow == 0)
                    return { { Button::A, "Hold to hear" }, { Button::Down, "Shape" } };
                if (hasLooperRigControls())
                    return { { Button::Left, "Less" }, { Button::Right, "More" }, { Button::Y, "Looper" }, { Button::B, "To zero" } };
                return { { Button::Left, "Less" }, { Button::Right, "More" }, { Button::A, "Listen" }, { Button::B, "To zero" } };
            case Page::Auto:
                if (advanced)
                    return { { Button::Up, "Stick" }, { Button::Left, "Control" }, { Button::Y, armed ? "Stop recording" : "Record" }, { Button::X, "Clear" }, { Button::A, "Hold to hear" } };
                return { { Button::Up, "Stick" }, { Button::Y, armed ? "Stop recording" : "Record" }, { Button::X, "Clear" }, { Button::A, "Hold to hear" } };
            case Page::Mix:
                if (mixRack)
                {
                    if (mixRackRow < 2)
                        return { { Button::Left, "Less" }, { Button::Right, "More" }, { Button::A, "Listen" }, { Button::X, "Mute send" }, { Button::B, "Mixer" } };
                    const auto info = session.getMixFxSlot(currentTrack, mixRackRow - 2);
                    if (info.xmlType.isEmpty())
                        return { { Button::A, "Add effect" }, { Button::Left, "Pick FX" }, { Button::Right, "Pick FX" }, { Button::B, "Mixer" } };
                    return { { Button::Left, "Preset" }, { Button::Right, "Preset" }, { Button::A, "Next FX" }, { Button::X, info.enabled ? "Bypass" : "Enable" }, { Button::Y, "Clear" }, { Button::B, "Mixer" } };
                }
                if (voices && isDrums()) return { { Button::Up, "Voice" }, { Button::Left, "Less" }, { Button::Right, "More" }, { Button::A, "Next control" }, { Button::X, "Listen" }, { Button::B, "Tracks" } };
                if (isDrums()) return { { Button::Up, "Level" }, { Button::A, "Sends & FX (hold: pan)" }, { Button::X, "Mute" }, { Button::Y, "Solo" }, { Button::R3, "Drum mixer" } };
                return { { Button::Up, "Louder" }, { Button::Down, "Quieter" }, { Button::A, "Sends & FX (hold: pan)" }, { Button::X, "Mute" }, { Button::Y, "Solo" }, { Button::B, "Huge" } };
        }
        return {};
    }
}
