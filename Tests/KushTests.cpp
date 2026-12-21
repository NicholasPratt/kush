#include "../Source/Kush/Session.h"
#include "../Source/Kush/Couch.h"
#include "../Source/Audio/DrumSampler.h"
#include "../Source/Audio/AnalogSynth.h"
#include "../Source/Model/AppIdentity.h"
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <iostream>

using namespace Kush;

namespace
{
    void pump(int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil(ms); }

    /** Plays the app's message loop until this is true, or gives up. */
    bool waitFor(const std::function<bool()>& done, int timeoutMs = 5000, const std::function<void()>& each = {})
    {
        const auto end = juce::Time::getMillisecondCounter() + (juce::uint32) timeoutMs;
        while (!done())
        {
            if (juce::Time::getMillisecondCounter() > end)
                return false;
            pump(5);
            if (each)
                each();
        }
        return true;
    }

    int notesIn(Session& session, int track, int scene)
    {
        for (auto* c : session.getEngine().getAudioTrack(track)->getClips())
            if ((int) c->state.getProperty("kushScene", -1) == scene)
                return dynamic_cast<te::MidiClip*>(c)->getSequence().getNumNotes();
        return -1;
    }

    float peakOf(const juce::File& wav, double fromSeconds, double seconds)
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(wav));
        if (reader == nullptr)
            return -1;
        juce::AudioBuffer<float> audio((int) reader->numChannels, (int) (seconds * reader->sampleRate));
        reader->read(&audio, 0, audio.getNumSamples(), (juce::int64) (fromSeconds * reader->sampleRate), true, true);
        return audio.getMagnitude(0, audio.getNumSamples());
    }
}

struct GrooveTests : juce::UnitTest
{
    GrooveTests() : UnitTest("Groove", "Groove") {}
    void runTest() override
    {
        beginTest("Notes of one pitch never overlap");
        Pattern p;
        p.add({ 0, 8, 60 });
        p.add({ 4, 2, 60 });
        expectEquals((int) p.notes.size(), 2);
        expectEquals(p.at(0, 60)->length, 4);
        p.add({ 2, 100, 60 });
        expectEquals(p.at(2, 60)->length, 14, "kept inside the pattern");
        expect(p.at(4, 60) == nullptr);
        expect(p.covering(10, 60) == p.at(2, 60));

        beginTest("Growing a pattern repeats it, shrinking trims it");
        Pattern q;
        q.add({ 0, 16, 60 });
        q.add({ 12, 1, 62 });
        q.setSteps(64);
        expectEquals((int) q.notes.size(), 8);
        expect(q.at(60, 62) != nullptr);
        q.setSteps(16);
        expectEquals((int) q.notes.size(), 2);

        beginTest("A groove survives saving, and damage");
        auto g = starterGroove();
        g.swing = 30;
        g.scenes[3].repeats = 4;
        g.scenes[3].patterns[5].setSteps(128);
        g.scenes[3].patterns[5].add({ 100, 9, 72, 33 });
        expect(Groove::fromTree(g.toTree()) == g);
        auto broken = g.toTree();
        broken.setProperty("keyRoot", 99, nullptr);
        broken.getChildWithName("KUSHSCENE").getChild(0).setProperty("notes", "0:1:60:90 junk 9999:1:60:90 -4:1:60:90 1:1:900:90", nullptr);
        const auto fixed = Groove::fromTree(broken);
        expectEquals(fixed.key.root, 11);
        expectEquals((int) fixed.scenes[0].patterns[0].notes.size(), 1);

        beginTest("Roll one is always in key, in range and never empty");
        juce::Random random(4);
        for (int i = 0; i < 400; ++i)
        {
            const Scales::Key key { random.nextInt(12), random.nextInt((int) Scales::all.size()) };
            for (auto role : { Role::Drums, Role::Percussion, Role::Bass, Role::Stab, Role::Lead, Role::Pad })
            {
                const auto rolled = rollOne(role, key, 32, random);
                expect(!rolled.notes.empty());
                for (auto& n : rolled.notes)
                {
                    expect(n.step >= 0 && n.step + n.length <= 32);
                    if (role == Role::Drums || role == Role::Percussion)
                        expect(n.pitch >= kFirstDrumNote && n.pitch < kFirstDrumNote + kDrumRows);
                    else if (role != Role::Bass && role != Role::Lead)
                        expect(key.contains(n.pitch));
                    else
                        expect(key.contains(n.pitch), "octaves up stay in key too");
                }
            }
        }
    }
};
static GrooveTests grooveTests;

struct SessionTests : juce::UnitTest
{
    SessionTests() : UnitTest("Session", "Session") {}
    void runTest() override
    {
        beginTest("Every sound sets controls its instrument has");
        {
            Session s;
            juce::StringArray names;
            for (auto& sound : sounds())
            {
                expect(!names.contains(sound.name), sound.name + " is in the list twice");
                names.add(sound.name);
                expect(findSound(sound.name) == &sound);
            }
            for (auto* instrument : { "Warehouse Kit", "Acid Drip", "Upright Piano" })
            {
                s.setSound(4, *findSound(instrument));
                auto* plugin = s.getEngine().getInstrument(4);
                expect(plugin != nullptr);
                for (auto& sound : sounds())
                    if (sound.instrument == findSound(instrument)->instrument)
                        for (auto& [id, value] : sound.controls)
                        {
                            auto p = plugin->getAutomatableParameterByID(id);
                            expect(p != nullptr && p->valueRange.getRange().contains(value) | (p != nullptr && juce::approximatelyEqual(value, p->valueRange.end)), sound.name + ": " + id);
                        }
            }
            auto* sound = findSound("Acid Drip");
            for (int i = 0; i < 300; ++i)
                sound = &nextCategory(*sound, i < 150 ? 1 : -1);
            expect(!sound->drums);
        }

        beginTest("A new song is ready to play, and edits reach the clips");
        Session s;
        expectEquals(notesIn(s, 0, 0), 10);
        expectEquals(notesIn(s, 0, 5), 0, "empty scenes have clips waiting");
        expect(!s.needsSaving());
        s.edit([](Groove& g) { g.scenes[0].patterns[0].add({ 1, 1, 50, 90 }); });
        expectEquals(notesIn(s, 0, 0), 11);
        expect(s.needsSaving());
        s.edit([](Groove& g) { g.scenes[0].patterns[2].setSteps(64); });
        expectEquals(notesIn(s, 0, 0), 44, "a short pattern loops inside a longer scene");
        expect(s.undo() && s.undo());
        expectEquals(notesIn(s, 0, 0), 10);
        expect(!s.undo());
        expect(s.redo());
        expectEquals(notesIn(s, 0, 0), 11);

        beginTest("Undo brings a track's sound back");
        s.setSound(2, *findSound("Upright Piano"));
        expectEquals(s.getEngine().getInstrument(2)->getName(), juce::String("Sampler"));
        s.undo();
        auto* synth = dynamic_cast<AnalogSynth*>(s.getEngine().getInstrument(2));
        expect(synth != nullptr);
        expectWithinAbsoluteError(synth->resonance->getCurrentValue(), 0.78f, 0.001f);

        beginTest("Every macro moves and reads back");
        for (int t = 0; t < kTracks; ++t)
            for (auto& m : s.getMacros(t, 0))
            {
                m.set(0.5f);
                expectWithinAbsoluteError(m.get(), 0.5f, 0.06f, m.name + " on track " + juce::String(t + 1));
                expect(m.text().isNotEmpty());
                m.set(0.0f);
                expectWithinAbsoluteError(m.get(), 0.0f, 0.02f, m.name);
            }

        beginTest("Songs save and open again");
        s.edit([](Groove& g) { g.scenes[2].patterns[4].add({ 3, 2, 60, 80 }); g.scenes[2].repeats = 2; });
        s.setBpm(141);
        s.setVolume(3, -20);
        s.getMacros(2, 0)[0].set(0.9f);
        const auto before = s.getGroove();
        juce::String error;
        expect(s.save(error), error);
        const auto name = s.getName();
        expect(!s.needsSaving());
        s.newSong();
        expect(s.getName() != name);
        const auto songs = Session::listSongs();
        expectEquals((int) songs.size(), 1);
        expect(s.open(songs[0], error), error);
        expect(s.getGroove() == before);
        expectEquals(s.getName(), name);
        expectWithinAbsoluteError(s.getBpm(), 141.0, 0.001);
        expectWithinAbsoluteError(s.mixer(3).volumeDb.load(), -20.0f, 0.1f);
        expectWithinAbsoluteError(s.getMacros(2, 0)[0].get(), 0.9f, 0.01f, "tweaks to a sound are kept");
        expectEquals(notesIn(s, 4, 2), 1);
        expect(!s.open(juce::File::getSpecialLocation(juce::File::tempDirectory), error), "not a song");
    }
};
static SessionTests sessionTests;

struct ExportTests : juce::UnitTest
{
    ExportTests() : UnitTest("Export", "Export") {}
    void runTest() override
    {
        beginTest("The song exports its scenes in order with repeats, and every part makes sound");
        Session s;
        s.setBpm(120);   // a bar is two seconds
        s.edit([](Groove& g)
        {
            for (auto& p : g.scenes[0].patterns) p.notes.clear();
            g.scenes[0].patterns[0].add({ 0, 1, kFirstDrumNote, 127 });   // bars 1 and 2
            g.scenes[0].repeats = 2;
            g.scenes[4].patterns[2].add({ 8, 4, 45, 127 });               // bar 3, on beat 3
        });
        juce::String error;
        const auto file = Session::exportsFolder().getChildFile("song.wav");
        expect(s.exportSong(file, error), error);
        expect(peakOf(file, 0.0, 0.3) > 0.1f, "kick in bar 1");
        expect(peakOf(file, 2.0, 0.3) > 0.1f, "and bar 2");
        expect(peakOf(file, 3.0, 0.9) < 0.02f, "nothing between");
        expect(peakOf(file, 4.0, 0.9) < 0.02f, "scene 5 starts with rests");
        expect(peakOf(file, 5.0, 0.4) > 0.01f, "then its bass note");
        expect(peakOf(file, 0.0, 6.5) <= 1.0f, "not clipping");
        expect(!s.isSongMode(), "and goes back to jamming");

        s.edit([](Groove& g) { for (auto& scene : g.scenes) scene = {}; });
        expect(!s.exportSong(file, error));
        expect(error.isNotEmpty());
    }
};
static ExportTests exportTests;

struct LoudnessTests : juce::UnitTest
{
    LoudnessTests() : UnitTest("Track sounds", "Loudness") {}
    void runTest() override
    {
        beginTest("Each track of a new song is heard, at a sensible level");
        Session s;
        s.setBpm(200);
        for (int t = 0; t < kTracks; ++t)
        {
            s.edit([t](Groove& g)
            {
                for (auto& p : g.scenes[0].patterns) p.notes.clear();
                for (int step = 0; step < 16; step += 8)
                    g.scenes[0].patterns[(size_t) t].add({ step, 6, t < 2 ? kFirstDrumNote : t < 4 ? 33 : 57, 110 });
            });
            juce::String error;
            const auto file = Session::exportsFolder().getChildFile("track" + juce::String(t) + ".wav");
            expect(s.exportSong(file, error), error);
            const float peak = peakOf(file, 0, 1.2);
            logMessage("  " + s.mixer(t).name + ": peak " + juce::String(juce::Decibels::gainToDecibels(peak), 1) + " dB");
            expect(peak > 0.03f && peak <= 1.0f, s.mixer(t).name);
        }
    }
};
static LoudnessTests loudnessTests;

struct PlaybackTests : juce::UnitTest
{
    PlaybackTests() : UnitTest("Playback", "Playback") {}
    void runTest() override
    {
        beginTest("Loops a scene, and brings in another at the bar line");
        Session s;
        if (s.getEngine().getDeviceManager().getCurrentAudioDevice() == nullptr)
        {
            logMessage("  skipped: no audio device here");
            return;
        }
        s.getEngine().getMaster().volumeDb = -60.0f;   // quietly
        s.setBpm(200);                                 // a bar is 1.2 s
        s.play();
        expect(waitFor([&] { return s.getStep() > 8; }, 5000, [&] { s.tick(); }), "it rolls, even if the start-up device scan interrupts it");
        expect(waitFor([&] { return s.getStep() < 4; }), "and loops");
        expect(waitFor([&] { return s.getStep() > 4; }));

        for (const int target : { 3, 1, 1 })
        {
            const bool same = target == s.getScene();
            double before = 0;
            s.launch(target);
            expectEquals(s.getQueuedScene(), same ? -1 : target);
            expect(waitFor([&] { return s.getScene() == target && s.getQueuedScene() < 0; }, 3000, [&]
            {
                if (s.getQueuedScene() >= 0)
                    before = juce::jmax(before, s.getStep());   // 0 once it has jumped
                s.tick();
            }), "scene " + juce::String(target + 1) + " arrives");
            if (!same)
            {
                expect(before > 14.0, "at the end of the bar, not before: " + juce::String(before));
                expect(s.getStep() < 2.5, "from its start: " + juce::String(s.getStep()));
            }
            expect(waitFor([&] { return s.getStep() > 10; }, 3000, [&] { s.tick(); }));
            expect(waitFor([&] { return s.getStep() < 4; }, 3000, [&] { s.tick(); }), "and loops there");
            expectEquals(s.getScene(), target);
            expect(waitFor([&] { return s.getStep() > 4; }, 3000));
        }

        beginTest("Carries on when a device change stops the engine");
        s.getEngine().getEdit()->getTransport().stop(false, false);
        expect(!s.isPlaying());
        expect(waitFor([&] { return s.isPlaying(); }, 3000, [&] { s.tick(); }));

        beginTest("Editing, tempo and song mode while it plays");
        s.edit([](Groove& g) { g.scenes[1].patterns[0].add({ 0, 1, kFirstDrumNote, 127 }); });
        expect(s.isPlaying());
        s.setBpm(180);
        expect(waitFor([&] { return s.getStep() > 12; }, 3000));
        expect(waitFor([&] { return s.getStep() < 4; }, 3000), "still loops after a tempo change");
        s.setSongMode(true);
        expect(s.isPlaying() && s.isSongMode());
        s.launch(1);
        expect(!s.isSongMode() && s.isPlaying());
        s.stop();
        for (int i = 0; i < 200; ++i) { pump(5); s.tick(); }
        expect(!s.isPlaying(), "stopped on purpose stays stopped");
        expectEquals(s.getStep(), -1.0);
    }
};
static PlaybackTests playbackTests;

struct CouchTests : juce::UnitTest
{
    CouchTests() : UnitTest("Couch", "Couch") {}

    void tap(Couch& c, Button b) { c.button(b, true); c.button(b, false); }

    void runTest() override
    {
        Session s;
        s.getEngine().getMaster().volumeDb = -60.0f;   // it previews notes out loud
        Couch c(s);
        const auto pattern = [&](int track) -> const Pattern& { return s.getGroove().scenes[(size_t) s.getScene()].patterns[(size_t) track]; };

        beginTest("Drum steps: place, accent, paint, remove, undo");
        tap(c, Button::RT);
        expect(c.page() == Couch::Page::Steps);
        expectEquals(c.track(), 0);
        tap(c, Button::Right);
        const int pitch = c.cursorPitch();
        tap(c, Button::A);
        expect(pattern(0).at(1, pitch) != nullptr);
        tap(c, Button::X);
        expectEquals(pattern(0).at(1, pitch)->velocity, kAccent);
        tap(c, Button::A);
        expect(pattern(0).at(1, pitch) == nullptr);
        tap(c, Button::L3);
        expect(pattern(0).at(1, pitch) != nullptr, "undo");
        tap(c, Button::Up);
        c.button(Button::A, true);
        tap(c, Button::Right);
        tap(c, Button::Right);
        c.button(Button::A, false);
        for (int step = 1; step <= 3; ++step)
            expect(pattern(0).at(step, c.cursorPitch()) != nullptr, "painted step " + juce::String(step));
        tap(c, Button::L3);
        expect(pattern(0).at(1, c.cursorPitch()) == nullptr && pattern(0).at(3, c.cursorPitch()) == nullptr, "one undo for the whole stroke");

        beginTest("Notes: placed in key, stretched by holding, removed by a tap");
        for (int i = 0; i < 4; ++i)
            tap(c, Button::RB);
        expectEquals(c.track(), 4);
        for (int i = 0; i < 9; ++i)
        {
            tap(c, Button::Up);
            expect(s.getGroove().key.contains(c.cursorPitch()));
        }
        const int at = c.cursorStep(), note = c.cursorPitch();
        c.button(Button::A, true);
        tap(c, Button::Right);
        tap(c, Button::Right);
        c.button(Button::A, false);
        expectEquals(pattern(4).at(at, note)->length, 3);
        expectEquals(c.cursorStep(), at, "stretching leaves the cursor on the note");
        tap(c, Button::A);
        expect(pattern(4).notes.empty());

        beginTest("Roll one, and B clears it");
        tap(c, Button::Y);
        expect(!pattern(4).notes.empty());
        c.button(Button::B, true);
        for (int i = 0; i < 60; ++i) c.tick(1.0 / 60, {});
        c.button(Button::B, false);
        expect(pattern(4).notes.empty(), "holding B clears the pattern");
        tap(c, Button::L3);
        expect(!pattern(4).notes.empty());

        beginTest("Held directions repeat, and the stick moves like the D-pad");
        const int from = c.cursorStep();
        c.button(Button::Right, true);
        for (int i = 0; i < 60; ++i) c.tick(1.0 / 60, {});
        c.button(Button::Right, false);
        const int moved = c.cursorStep() - from;
        expect(moved > 5 && moved < 14, juce::String(moved));
        const int stickFrom = c.cursorStep();
        c.tick(1.0 / 60, { -1.0f, 0, 0, 0 });
        c.tick(1.0 / 60, {});
        expectEquals(c.cursorStep(), stickFrom - 1);

        beginTest("The right stick opens the filter and it stays there");
        const float cutoff = s.getMacros(4, 0)[0].get();
        for (int i = 0; i < 20; ++i) c.tick(1.0 / 60, { 0, 0, 0, 1.0f });
        const float opened = s.getMacros(4, 0)[0].get();
        expect(opened > cutoff + 0.1f, juce::String(cutoff) + " to " + juce::String(opened));
        c.tick(1.0 / 60, {});
        expectEquals(s.getMacros(4, 0)[0].get(), opened);

        beginTest("Every page, menu row and button is safe, in any order");
        juce::Random random(11);
        for (int i = 0; i < 6000; ++i)
        {
            const auto b = (Button) random.nextInt(kButtons);
            if (b == Button::Start || (c.isMenuOpen() && b == Button::A))   // transport and file commands have their own tests
                continue;
            c.button(b, random.nextBool());
            c.tick(1.0 / 60, { random.nextFloat() * 2 - 1, random.nextFloat() * 2 - 1, random.nextFloat() * 2 - 1, random.nextFloat() * 2 - 1 });
            expect(!c.hints().empty());
            expect(juce::isPositiveAndBelow(c.track(), kTracks) && juce::isPositiveAndBelow(c.cursorPitch(), 128));
        }
        expect(Groove::fromTree(s.getGroove().toTree()) == s.getGroove(), "and leaves a song that saves");
    }
};
static CouchTests couchTests;

struct JamTests : juce::UnitTest
{
    JamTests() : UnitTest("Jam", "Jam") {}
    void runTest() override
    {
        beginTest("Playing the pads records in time, in key and at the length they were held");
        Session s;
        if (s.getEngine().getDeviceManager().getCurrentAudioDevice() == nullptr)
        {
            logMessage("  skipped: no audio device here");
            return;
        }
        s.getEngine().getMaster().volumeDb = -60.0f;
        s.setBpm(120);   // a step is 125 ms
        s.edit([](Groove& g) { g.scenes[0].patterns[2].notes.clear(); });
        Couch c(s);
        double last = juce::Time::getMillisecondCounterHiRes();
        const auto tick = [&]
        {
            const double now = juce::Time::getMillisecondCounterHiRes();
            c.tick((now - std::exchange(last, now)) / 1000.0, {});
        };
        const auto tap = [&](Button b) { c.button(b, true); c.button(b, false); };
        const auto notes = [&]() -> const std::vector<Note>& { return s.getGroove().scenes[0].patterns[2].notes; };
        tap(Button::RT); tap(Button::RT); tap(Button::RB); tap(Button::RB);
        expect(c.page() == Couch::Page::Jam);
        expectEquals(c.track(), 2);

        tap(Button::A);
        for (int i = 0; i < 40; ++i) { pump(5); tick(); }
        expect(notes().empty(), "nothing is recorded until asked");

        tap(Button::R3);
        expect(c.isRecording());
        expect(waitFor([&] { return s.getStep() >= 3.9 && s.getStep() < 4.4; }, 6000, tick));
        c.button(Button::A, true);
        expect(c.isJamPadDown(5));
        expect(waitFor([&] { return s.getStep() >= 7.0; }, 3000, tick));
        c.button(Button::A, false);
        expect(waitFor([&] { return !notes().empty(); }, 1000, tick));
        expectEquals((int) notes().size(), 1);
        if (!notes().empty())
        {
            expectEquals(notes()[0].step, 4);
            expectEquals(notes()[0].length, 3);
            expectEquals(notes()[0].pitch, c.jamPitch(5));
            expect(s.getGroove().key.contains(notes()[0].pitch));
        }

        // Played just ahead of the first beat: it belongs at the start of the loop, not past the end.
        expect(waitFor([&] { return s.getStep() >= 15.55; }, 4000, tick));
        tap(Button::X);
        expect(notes().size() == 1, "written once its step has gone by");
        expect(waitFor([&] { return notes().size() == 2; }, 1000, tick));
        expectEquals(notes()[0].step, 0);
        tap(Button::L3);
        expectEquals((int) notes().size(), 1, "undo takes back one note");
        s.stop();
    }
};
static JamTests jamTests;

struct GamepadTests : juce::UnitTest
{
    GamepadTests() : UnitTest("Gamepad", "Gamepad") {}
    void runTest() override
    {
        beginTest("Dead zone");
        expectEquals(Gamepads::shape(0.1f), 0.0f);
        expectEquals(Gamepads::shape(-1.0f), -1.0f);
        expect(Gamepads::shape(0.2f) > 0.0f && Gamepads::shape(0.2f) < 0.05f);

        beginTest("A virtual Xbox pad: plugged in, pressed, squeezed, moved and pulled out");
        Gamepads pads;
        std::vector<std::pair<Button, bool>> events;
        int connections = 0;
        pads.onButton = [&](Button b, bool down) { events.emplace_back(b, down); };
        pads.onConnection = [&](const juce::StringArray&) { ++connections; };
        const int real = pads.getNames().size();

        SDL_VirtualJoystickDesc desc;
        SDL_INIT_INTERFACE(&desc);
        desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
        desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
        desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
        desc.name = "Kush Test Pad";
        const auto id = SDL_AttachVirtualJoystick(&desc);
        expect(id != 0, SDL_GetError());
        pads.poll();
        expect(pads.getNames().contains("Kush Test Pad"));
        expect(connections >= 1);
        events.clear();   // resting triggers settle
        auto* joystick = SDL_OpenJoystick(id);
        SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, SDL_JOYSTICK_AXIS_MIN);
        SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, SDL_JOYSTICK_AXIS_MIN);
        pads.poll();
        events.clear();

        const auto expectEvent = [&](Button b, bool down, const char* what)
        {
            pads.poll();
            expect(events.size() == 1 && events[0] == std::pair { b, down }, what);
            events.clear();
        };
        SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_SOUTH, true);
        expectEvent(Button::A, true, "A down");
        pads.poll();
        expect(events.empty(), "once");
        SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_SOUTH, false);
        expectEvent(Button::A, false, "A up");
        SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, SDL_JOYSTICK_AXIS_MAX);
        expectEvent(Button::RT, true, "right trigger");
        SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_RIGHTY, SDL_JOYSTICK_AXIS_MIN);
        pads.poll();
        expectWithinAbsoluteError(pads.getSticks().rightY, 1.0f, 0.01f, "up is positive");
        expect(pads.label(Button::Start).isNotEmpty());

        SDL_CloseJoystick(joystick);
        SDL_DetachVirtualJoystick(id);
        pads.poll();
        expect(waitFor([&] { pads.poll(); return pads.getNames().size() == real; }, 1000), "gone");
        expect(std::find(events.begin(), events.end(), std::pair { Button::RT, false }) != events.end(), "a held button is let go when the pad disappears");
    }
};
static GamepadTests gamepadTests;

/** KushTests [category]: all the tests, or one part of them, so parts can run side by side. */
int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    AppIdentity::testRoot() = juce::File::createTempFile("kush-tests");
    AppIdentity::testRoot().createDirectory();

    struct Runner : juce::UnitTestRunner
    {
        void logMessage(const juce::String& m) override { std::cout << m << std::endl; }
    } runner;
    runner.setAssertOnFailure(false);
    if (argc > 1)
        runner.runTestsInCategory(argv[1]);
    else
        runner.runAllTests();

    int failures = 0;
    for (int i = 0; i < runner.getNumResults(); ++i)
        failures += runner.getResult(i)->failures;
    std::cout << (failures == 0 ? "All passed" : std::to_string(failures) + " failures") << " (" << runner.getNumResults() << " tests)" << std::endl;
    AppIdentity::testRoot().deleteRecursively();
    return failures == 0 && runner.getNumResults() > 0 ? 0 : 1;
}
