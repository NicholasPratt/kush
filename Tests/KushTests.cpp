#include "../Source/Kush/GrooveLibrary.h"
#include <set>
#include "../Source/Kush/TitleLandscape.h"
#include "../Source/Kush/TitleScreen.h"
#include "../Source/Kush/CouchView.h"
#include "../Source/Kush/ModeGraphics.h"
#include "../Source/Kush/Session.h"
#include "../Source/Kush/Couch.h"
#include "../Source/Audio/DrumSampler.h"
#include "../Source/Audio/AnalogSynth.h"
#include "../Source/Audio/Pedalboard.h"
#include "../Source/Audio/VocoderEffect.h"
#include "../Source/Audio/Dynamics.h"
#include "../Source/Audio/HugeMaster.h"
#include "../Source/Model/AppIdentity.h"
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <iostream>
#include <complex>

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
        q.setSteps(32);
        q.add({ 8, 24, 64 });
        q.setSteps(48);
        expect(q.at(48, 60) == nullptr);
        expectEquals(q.at(40, 64)->length, 8);

        beginTest("A groove survives saving, and damage");
        auto g = starterGroove();
        g.swing = 30;
        g.concertA = 432;
        auto old = g.toTree();
        old.removeProperty("concertA", nullptr);
        expectEquals(Groove::fromTree(old).concertA, 440);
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

        beginTest("Library variations are distinct MIDI and all eight parts stay in range");
        const auto base = starterGroove();
        std::set<std::vector<int>> fingerprints;
        bool valid = true;
        for (int id = 0; id < Library::size; ++id)
        {
            const auto scene = Library::arrange(base, 0, id, -1);
            std::vector<int> print;
            for (int t = 0; t < kTracks; ++t)
            {
                const auto& part = scene.patterns[(size_t) t];
                print.push_back(-1);
                for (const auto& n : part.notes)
                {
                    valid &= n.step >= 0 && n.length > 0 && n.step + n.length <= part.steps;
                    valid &= t < 2 ? juce::isPositiveAndBelow(n.pitch - kFirstDrumNote, kDrumRows) : base.key.contains(n.pitch);
                    print.push_back(n.step * 128 + n.pitch);
                }
            }
            fingerprints.insert(std::move(print));
        }
        expect(valid);
        expectEquals((int) fingerprints.size(), Library::size);
        beginTest("Sections revoice linked parts and leave hand edits alone");
        auto tune = base;
        const int dubstepId = Library::findStyle("Deep Medi Dubstep") * Library::variations;
        expect(dubstepId >= 0, "Deep Medi Dubstep exists in lineage library");
        tune.scenes[0] = Library::arrange(base, 0, dubstepId, -1);
        auto& parts = tune.scenes[0].patterns;
        expect(parts[0].at(4, kFirstDrumNote) == nullptr, "half-time dubstep skips beat 2 kick");
        expect(parts[0].feel > 0);
        parts[5].add({ 2, 3, 69, 115 });
        const auto manual = parts[5];
        Library::setSection(tune, 0, Section::Breakdown);
        expect(parts[0].notes.empty() && parts[2].notes.empty() && !parts[6].notes.empty());
        Library::setSection(tune, 0, Section::Build);
        expect(parts[0].at(parts[0].steps - 2, kFirstDrumNote + 1) != nullptr);
        Library::setSection(tune, 0, Section::Drop);
        expect(parts[0].at(0, kFirstDrumNote + 9) != nullptr);
        expect(parts[5] == manual);
        parts[0] = Library::pattern(12, 0, tune.key, Section::Drop, 1, true);
        parts[5] = Library::pattern(12, 5, tune.key, Section::Drop, 19, true);
        tune.scenes[0] = Library::arrange(tune, 0, 24, -1);
        changeKey(tune, { 3, 1 });
        Library::setSection(tune, 0, Section::Build);
        expect(parts[0].steps == 16 && parts[5].steps == 19 * 16);
        expect(parts[5] == Library::pattern(24, 5, tune.key, Section::Build, 19, true));
        expect(Groove::fromTree(tune.toTree()) == tune);

        beginTest("All 112 genres resolve valid 8-track sound palettes, sliced breaks and full 8-scene songs");
        for (int sIdx = 0; sIdx < Library::styleCount; ++sIdx)
        {
            const auto& k = Library::kit(sIdx * Library::variations);
            for (int t = 0; t < kTracks; ++t)
                expect(findSound(k.sounds[(size_t) t]) != nullptr,
                       juce::String(Library::style(sIdx * Library::variations).name) + " track " + juce::String(t) + ": " + k.sounds[(size_t) t]);
        }
        const int jungleIdx = Library::findStyle("Jungle");
        expect(jungleIdx >= 0 && Library::kit(jungleIdx * Library::variations).usesBreak, "Jungle loads a real sliced Amen break");
        expectEquals(juce::String(Library::kit(jungleIdx * Library::variations).sounds[0]), juce::String("Amen Break"));
        const int dubIdx = Library::findStyle("Roots Dub");
        expect(dubIdx >= 0 && juce::String(Library::kit(dubIdx * Library::variations).sounds[5]).contains("Siren"), "Roots Dub loads a Dub Siren");

        Groove fullSong = starterGroove();
        Library::arrangeFullSong(fullSong, jungleIdx * Library::variations + 3);
        expectEquals(fullSong.tracks[0].sound, juce::String("Amen Break"));
        expect(fullSong.scenes[0].section == Section::Intro && fullSong.scenes[2].section == Section::Build
               && fullSong.scenes[3].section == Section::Drop && fullSong.scenes[4].section == Section::Breakdown
               && fullSong.scenes[6].section == Section::Drop && fullSong.scenes[7].section == Section::Outro);
        expect(!fullSong.scenes[2].patterns[4].automation.empty(), "Build scene includes automated filter sweep");
        for (int sc = 0; sc < kScenes; ++sc)
            expect(!fullSong.scenes[(size_t) sc].isEmpty(), "Full song fills all 8 scenes");

        beginTest("All 5 new genre synth engines render finite stereo audio (including Dub Siren echo tail & Vocal formants)");
        for (int m : { (int) PocketFM::DubSiren, (int) PocketFM::Acid303, (int) PocketFM::ReeseHoover,
                       (int) PocketFM::ChipLofi, (int) PocketFM::Vocal })
        {
            auto synth = std::make_unique<PocketFM::Synth>();
            synth->clear();
            synth->note(m == PocketFM::Acid303 || m == PocketFM::ReeseHoover ? 40 : 60, 0.95f, 48000.f);
            std::vector<float> L(4096), R(4096);
            synth->render(L.data(), R.data(), 4096, 48000.f, 440.f, 0.55f, 0.65f, m, 0.78f, 2.2f, 0.14f, 130.f, 0.01f, 0.35f, 0.65f, 0.25f);
            float peak = 0;
            bool ok = true;
            for (int i = 0; i < 4096; ++i)
            {
                ok &= std::isfinite(L[(size_t) i]) && std::isfinite(R[(size_t) i]);
                peak = std::max(peak, std::max(std::abs(L[(size_t) i]), std::abs(R[(size_t) i])));
            }
            expect(ok && peak > 0.02f, "Engine mode " + juce::String(m) + " renders audible finite output");
            if (m == PocketFM::DubSiren)
            {
                for (auto& v : synth->voices) v.released = true;
                std::vector<float> tailL(24000), tailR(24000);
                synth->render(tailL.data(), tailR.data(), 24000, 48000.f, 440.f, 0.55f, 0.45f, m, 0.80f, 2.2f, 0.12f, 130.f, 0.01f, 0.25f, 0.5f, 0.05f);
                float echoTail = 0;
                for (int i = 16000; i < 24000; ++i)
                    echoTail = std::max(echoTail, std::max(std::abs(tailL[(size_t) i]), std::abs(tailR[(size_t) i])));
                expect(echoTail > 0.005f, "Dub Siren produces tape echo repeats after note release");
            }
        }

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

        beginTest("Old scene audio moves into a Looper slot and the slot's part is kept");
        {
            Groove g;
            g.tracks[7] = { "Acid Drip", false };
            g.scenes[0].patterns[7].add({ 0, 4, 60, 100 });
            g.scenes[0].audioFile = "intro.wav";
            g.scenes[2].audioFile = "drop.wav";
            g.scenes[2].loopBars = 4;
            expectEquals(g.adoptSceneAudio(), 7, "the last track, when none is a Looper");
            expect(g.tracks[7].module() == Module::Looper);
            expect(g.scenes[0].loop(7).audioFile == "intro.wav" && g.scenes[2].loop(7).loopBars == 4);
            expect(!g.scenes[0].layers() && !g.scenes[2].layers(), "nothing left on the old row");
            expectEquals(g.adoptSceneAudio(), -1, "only once");
            g.switchModule(7, Module::Instrument);
            expect(g.tracks[7].sound == "Acid Drip" && g.scenes[0].patterns[7].notes.size() == 1, "switching back restores the part");

            Groove looped;
            looped.switchModule(3, Module::Looper);
            looped.scenes[1].audioFile = "vox.wav";
            expectEquals(looped.adoptSceneAudio(), 3, "an existing Looper track is used first");
            expect(looped.scenes[1].loop(3).audioFile == "vox.wav");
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

            // Each bank is one run, so X and Y reach all of it.
            juce::StringArray seen;
            juce::String last;
            for (auto& one : sounds())
                if (one.category != last)
                {
                    expect(!seen.contains(one.category), one.category + " is split in two");
                    seen.add(last = one.category);
                }
            for (auto* bank : { "Pumping", "Stabs", "Plucks", "Bells", "Keys", "Bass", "Strings" })
                expect(seen.contains(bank), bank);

            // Classic FM fully replaces Pocket FM with 900+ categorized dynamic presets including iconic TX81Z / DX7 patches
            int classicFmCount = 0;
            for (const auto& one : sounds())
            {
                expect(engineOf(one) != "Pocket FM", "legacy Pocket FM engine is fully replaced");
                if (engineOf(one) == "Classic FM") ++classicFmCount;
            }
            expect(classicFmCount >= 900, "Classic FM bank has 900+ categorized presets");
            for (auto* iconic : { "Lately Bass", "Solid Bass", "DX7 E.Piano 1", "Sparkly Tine EP", "Tubular Bells DX", "DX7 Brass 1", "M1 House Organ" })
                expect(findSound(iconic) != nullptr && engineOf(*findSound(iconic)) == "Classic FM", iconic);
            expect(typesFor(false, "Classic FM").size() >= 12, "Classic FM presets are organized into categories");

            // Velocity produces real dynamic range on Classic FM (soft vs hard DX7 E.Piano 1 & Lately Bass)
            for (auto* patch : { "Lately Bass", "DX7 E.Piano 1" })
            {
                s.setSound(2, *findSound(patch));
                auto* inst = dynamic_cast<AnalogSynth*>(s.getEngine().getInstrument(2));
                expect(inst != nullptr);
                if (inst)
                {
                    auto renderPeak = [&](int vel)
                    {
                        inst->reset();
                        te::PluginInitialisationInfo init { te::TimePosition::fromSeconds(0), 48000.0, 2048 };
                        inst->initialise(init);
                        juce::AudioBuffer<float> buf(2, 2048);
                        buf.clear();
                        te::MidiMessageArray midi;
                        midi.addMidiMessage(juce::MidiMessage::noteOn(1, 48, (juce::uint8) vel), 0.0, {});
                        juce::AudioChannelSet cs = juce::AudioChannelSet::stereo();
                        te::PluginRenderContext ctx(&buf, cs, 0, 2048, &midi, 0.0, te::TimeRange(), false, false, false, false);
                        inst->applyToBuffer(ctx);
                        return buf.getMagnitude(0, 2048);
                    };
                    const float soft = renderPeak(35), hard = renderPeak(127);
                    expect(soft > 0.01f && hard > soft * 2.0f && hard <= 1.2f, juce::String(patch) + " responds dynamically to velocity");
                }
            }
        }

        beginTest("Goblin Mode's Sound page goes deeper, by module");
        {
            Session deep;
            const auto names = [&](int track, bool wizard)
            {
                juce::StringArray result;
                for (auto& m : deep.getMacros(track, 0, wizard)) result.add(m.name);
                return result;
            };
            deep.setSound(2, *findSound("Acid Drip"));
            expect(!names(2, false).contains("Saw") && names(2, true).contains("Saw") && names(2, true).contains("LFO rate"), "the analog voice");
            deep.setSound(3, *findSound("Anthem Lead"));
            expect(names(3, true).contains("Volume") && !names(3, true).contains("Saw"), "a Pocket engine has no analog oscillators");
            expect(names(0, true).contains("Reverb send") && names(0, true).contains("Choke") && !names(0, false).contains("Choke"), "the drum pad's mix");
            for (auto& m : deep.getMacros(2, 0, true))
                if (m.name == "Voices")
                {
                    m.set(0.f);
                    m.set(m.get() + m.step);
                    expect(m.text() == "Poly I", "a list moves one choice per press: " + m.text());
                }
        }

        beginTest("Pump dips on the beat and swells back");
        {
            expect(AnalogSynth::pumpGain(0.03, 1.f) < .1f);
            expect(AnalogSynth::pumpGain(0.5, 1.f) > .8f);
            expect(AnalogSynth::pumpGain(3.95, 1.f) > .99f);
            expect(juce::exactlyEqual(AnalogSynth::pumpGain(0.03, 0.f), 1.f));
            Session s;
            s.setSound(5, *findSound("Pumping Anthem Lead"));
            auto macros = s.getMacros(5, 0);
            const auto pumpMacro = std::find_if(macros.begin(), macros.end(), [](auto& m) { return m.name == "Pump"; });
            expect(pumpMacro != macros.end() && pumpMacro->get() > .7f, "the pumping sounds come with it set");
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

        beginTest("A 1-bar beat supports recording a blank 19-bar lead");
        s.edit([](Groove& g) { g.scenes[0].patterns[5].setSteps(19 * 16); });
        expectEquals(notesIn(s, 0, 0), 11 * 19);
        expectEquals(s.getGroove().scenes[0].patterns[5].steps, 304);
        expect(s.undo());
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
        s.toggleHuge();
        s.edit([](Groove& g) { g.concertA = 432; });
        s.setSound(7, *findSound("Upright Piano"));
        s.setSound(0, *findSound("Basement Pressure"));
        s.setSound(2, *findSound("Velvet Snap Wub"));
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
        expect(s.hugeEnabled());
        for (int track : { 2, 4, 7 })
            expectEquals(s.getEngine().getInstrument(track)->getAutomatableParameterByID("concertA")->getCurrentValue(), 432.f);
        expectEquals(s.getMacros(0, 0)[2].name, juce::String("Bounce"));
        expectEquals(s.getMacros(2, 0)[3].name, juce::String("Wub speed"));
        expectEquals(s.getName(), name);
        expectWithinAbsoluteError(s.getBpm(), 141.0, 0.001);
        expectWithinAbsoluteError(s.mixer(3).volumeDb.load(), -20.0f, 0.1f);
        expectWithinAbsoluteError(s.getMacros(2, 0)[0].get(), 0.9f, 0.01f, "tweaks to a sound are kept");
        expectEquals(notesIn(s, 4, 2), 1);
        beginTest("Restart restores the last song and recovers interrupted playback edits");
        s.edit([](Groove& g) { g.scenes[2].octaves[2] = 1; });
        const auto interrupted = s.getGroove();
        expect(s.checkpoint(error), error);
        const auto copy = s.getProject().getAutosaveFile();
        expect(copy.existsAsFile());
        const auto bytes = copy.loadFileAsString();
        s.newSong();
        // Simulate the file left on disk after a crash instead of a clean close.
        expect(copy.replaceWithText(bytes));
        expectEquals(s.reopenLastSong(), "Recovered " + name);
        expect(s.needsSaving() && s.getGroove() == interrupted);
        expect(s.save(error), error);
        expect(!copy.existsAsFile());
        s.newSong();
        expectEquals(s.reopenLastSong(), name);
        expect(!s.needsSaving() && s.getGroove() == interrupted);
        s.newSong();
        expect(copy.replaceWithText("<broken"));
        expectEquals(s.reopenLastSong(), name);
        expect(!s.needsSaving() && s.getGroove() == interrupted);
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

        beginTest("Old scene audio reopens in a Looper slot, exports at bar boundaries and single play does not retrigger");
        expect(s.importLoop(0, file, error), error);   // the old Audio row's lane
        s.edit([](Groove& g) { g.scenes[0].loopBars = 1; g.scenes[0].repeats = 2; });
        expect(Groove::fromTree(s.getGroove().toTree()) == s.getGroove());
        const auto direct = Session::exportsFolder().getChildFile("direct.wav");
        expect(s.exportSong(direct, error), error);
        expect(peakOf(direct, 0, .3) > .01f, "loop audible before reopening");
        expect(s.save(error), error);
        const auto loopFolder = s.getProject().getFolder();
        expect(s.open(loopFolder, error), error);
        expect(s.getGroove().tracks[7].module() == Module::Looper && s.mixer(7).name == "Looper", s.mixer(7).name);
        expect(!s.getGroove().scenes[0].layers() && s.getGroove().scenes[0].loop(7).loopBars == 1, "moved into the slot");
        const auto layerClips = [&]
        {
            int count = 0;
            for (auto* clip : s.getEngine().getAudioTrack(7)->getClips())
                if ((bool) clip->state["kushLayer"])
                {
                    ++count;
                    if (auto* wave = dynamic_cast<te::WaveAudioClip*>(clip))
                        expect(peakOf(wave->getSourceFileReference().getFile(), 0, .3) > .01f);
                }
            return count;
        };
        expectEquals(layerClips(), 1, "one bar, looping in the scene");
        const auto loopFile = Session::exportsFolder().getChildFile("loop.wav");
        expect(s.exportSong(loopFile, error), error);
        expect(peakOf(loopFile, 0, .3) > .01f);
        expect(peakOf(loopFile, 2, .3) > .01f);
        s.edit([](Groove& g) { g.scenes[0].loop(7).loopBars = 0; });
        s.setSongMode(true);
        expectEquals(layerClips(), 1, "single play starts once across repeats");
        s.setSongMode(false);
        s.edit([](Groove& g) { g.switchModule(7, Module::Instrument); g.scenes[0] = {}; });

        beginTest("Track looper keeps four layers across module changes");
        s.edit([](Groove& g) { g.switchModule(2, Module::Looper); });
        expect(s.importLoop(0, file, error, 2), error);
        s.edit([](Groove& g)
        {
            auto& loop = g.scenes[0].loop(2);
            loop.overdubs.fill(loop.audioFile);
            loop.muted[2] = true;
        });
        const auto layered = s.getGroove();
        expectEquals(layered.scenes[0].loop(2).layers(), 4);
        expect(Groove::fromTree(layered.toTree()) == layered);
        int playing = 0;
        for (auto* clip : s.getEngine().getAudioTrack(2)->getClips())
            if ((bool) clip->state["kushLayer"]) ++playing;
        expectEquals(playing, 3);
        const auto layeredFile = Session::exportsFolder().getChildFile("layers.wav");
        expect(s.exportSong(layeredFile, error), error);
        expect(peakOf(layeredFile, 0, .3) > .01f, "Track loop audible in export");
        s.edit([](Groove& g) { g.switchModule(2, Module::Instrument); });
        expect(s.getGroove().scenes[0].isEmpty());
        expect(Groove::fromTree(s.getGroove().toTree()) == s.getGroove());
        s.edit([](Groove& g) { g.switchModule(2, Module::Looper); });
        expect(s.getGroove().scenes[0].loop(2) == layered.scenes[0].loop(2));
        s.edit([](Groove& g) { g.switchModule(2, Module::Instrument); g.scenes[0] = {}; });

        beginTest("The new sounds render through Huge in separate bars");
        s.toggleHuge();
        const char* patches[] { "Basement Pressure", "Tunnel Bass", "Velvet Glow Strings", "Velvet Snap Wub" };
        for (int i = 0; i < 4; ++i)
        {
            const int track = i ? i + 1 : 0;
            s.setSound(track, *findSound(patches[i]));
            s.edit([&](Groove& g) { g.scenes[(size_t) i].patterns[(size_t) track].add({ 0, 6, i ? 45 : 48, 127 }); });
        }
        expect(s.exportSong(file, error), error);
        for (int i = 0; i < 4; ++i)
        {
            const float peak = peakOf(file, i * 2., 1.);
            logMessage(juce::String(patches[i]) + " peak " + juce::String(peak));
            expect(peak > .01f && peak < .9f, patches[i]);
        }

        beginTest("The new engines render chords in their own bars");
        {
            s.edit([](Groove& g) { for (auto& scene : g.scenes) scene = {}; });
            const char* engines[] { "Anthem Lead", "Phat Pulse Bass", "Ensemble Strings", "Nylon Pluck" };
            for (int i = 0; i < 4; ++i)
            {
                s.setSound(i + 2, *findSound(engines[i]));
                s.edit([&](Groove& g)
                {
                    for (int pitch : { 48, 55, 64 })
                        g.scenes[(size_t) i].patterns[(size_t) i + 2].add({ 0, 6, pitch, 110 });
                });
            }
            expect(s.exportSong(file, error), error);
            for (int i = 0; i < 4; ++i)
            {
                const float peak = peakOf(file, i * 2., 1.);
                logMessage(juce::String(engines[i]) + " peak " + juce::String(peak));
                expect(peak > .01f && peak < .9f, engines[i]);
            }
        }

        beginTest("Exported A4 follows the song tuning");
        s.toggleHuge();
        s.edit([](Groove& g)
        {
            for (auto& scene : g.scenes) scene = {};
            g.concertA = 432;
            g.scenes[0].patterns[2].add({ 0, 16, 69, 110 });
        });
        s.setSound(2, *findSound("Tunnel Bass"));
        s.getMacros(2, 0)[2].set(0.f); // unmodulated sine
        expect(s.exportSong(file, error), error);
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
        expect(reader != nullptr);
        if (reader)
        {
            const int count = (int) reader->sampleRate;
            juce::AudioBuffer<float> audio(2, count);
            expect(reader->read(&audio, 0, count, count / 4, true, true));
            const auto* samples = audio.getReadPointer(0);
            int cycles = 0;
            for (int i = 1; i < count; ++i)
                if (samples[i - 1] <= 0 && samples[i] > 0) ++cycles;
            logMessage("A4 measured at " + juce::String(cycles) + " Hz");
            expect(std::abs(cycles - 432) <= 1);
        }
    }
};
static ExportTests exportTests;

struct LoudnessTests : juce::UnitTest
{
    LoudnessTests() : UnitTest("Track sounds", "Loudness") {}
    void runTest() override
    {
        beginTest("Huge lifts quiet audio, tames loud audio and leaves silence alone");
        for (const float level : { 0.f, .05f, .85f })
        {
            HugeMaster shape;
            shape.prepare(48000);
            float peak = 0;
            for (int i = 0; i < 144000; ++i)
            {
                const float sample = level * std::sin(.013f * (float) i);
                float pair[] { sample, sample };
                shape.process(pair, 2, true);
                if (i > 120000) peak = std::max(peak, std::abs(pair[0]));
            }
            logMessage(juce::String(level) + " -> " + juce::String(peak));
            expect(level == 0.f ? peak < .00001f : level < .1f ? peak > .1f : peak < .6f);
        }

        beginTest("Huge adds substantial loudness, mono sub tightness and stereo high width");
        {
            HugeMaster shape;
            shape.prepare(48000);
            double drySumSq = 0, wetSumSq = 0;
            double dryHighSide = 0, wetHighSide = 0;
            double drySubSide = 0, wetSubSide = 0;
            float wetPeak = 0;
            constexpr float sr = 48000.f;
            for (int i = 0; i < 96000; ++i)
            {
                const float t = (float) i / sr;
                const float beatPhase = std::fmod(t * 2.f, 1.f);
                const float kickEnv = std::exp(-beatPhase * 14.f);
                const float sub = 0.14f * std::sin(2.f * juce::MathConstants<float>::pi * 55.f * t) * (0.4f + 0.6f * kickEnv);
                const float padL = 0.08f * std::sin(2.f * juce::MathConstants<float>::pi * 440.f * t)
                                 + 0.05f * std::sin(2.f * juce::MathConstants<float>::pi * 3200.f * t);
                const float padR = 0.08f * std::sin(2.f * juce::MathConstants<float>::pi * 443.f * t + 1.1f)
                                 + 0.05f * std::sin(2.f * juce::MathConstants<float>::pi * 3212.f * t + 1.4f);
                float pair[] { sub + padL, sub + padR };
                const float dL = pair[0], dR = pair[1];
                shape.process(pair, 2, true);
                if (i >= 48000)
                {
                    drySumSq += 0.5 * (dL * dL + dR * dR);
                    wetSumSq += 0.5 * (pair[0] * pair[0] + pair[1] * pair[1]);
                    const float dSide = 0.5f * (dL - dR);
                    const float wSide = 0.5f * (pair[0] - pair[1]);
                    dryHighSide += dSide * dSide;
                    wetHighSide += wSide * wSide;
                    wetPeak = std::max(wetPeak, std::max(std::abs(pair[0]), std::abs(pair[1])));
                }
            }
            const float dryRms = (float) std::sqrt(drySumSq / 48000.0);
            const float wetRms = (float) std::sqrt(wetSumSq / 48000.0);
            const float liftDb = juce::Decibels::gainToDecibels(wetRms / dryRms);

            // Measure mid/high stereo widening on a stereo chord (> 400 Hz)
            HugeMaster wideShape;
            wideShape.prepare(48000);
            double dryHighMid = 0, wetHighMid = 0;
            dryHighSide = 0; wetHighSide = 0;
            for (int i = 0; i < 48000; ++i)
            {
                const float t = (float) i / sr;
                const float pL = 0.14f * std::sin(2.f * juce::MathConstants<float>::pi * 440.f * t)
                               + 0.08f * std::sin(2.f * juce::MathConstants<float>::pi * 3200.f * t);
                const float pR = 0.14f * std::sin(2.f * juce::MathConstants<float>::pi * 440.f * t + 0.9f)
                               + 0.08f * std::sin(2.f * juce::MathConstants<float>::pi * 3200.f * t + 1.1f);
                float pair[] { pL, pR };
                wideShape.process(pair, 2, true);
                if (i >= 24000)
                {
                    const float dM = 0.5f * (pL + pR), dS = 0.5f * (pL - pR);
                    const float wM = 0.5f * (pair[0] + pair[1]), wS = 0.5f * (pair[0] - pair[1]);
                    dryHighMid += dM * dM; dryHighSide += dS * dS;
                    wetHighMid += wM * wM; wetHighSide += wS * wS;
                }
            }
            const float dryHighRatio = (float) std::sqrt(dryHighSide / std::max(dryHighMid, 1e-12));
            const float wetHighRatio = (float) std::sqrt(wetHighSide / std::max(wetHighMid, 1e-12));
            const float widthRatio = wetHighRatio / std::max(dryHighRatio, 1e-6f);

            // Also verify stereo sub (< 130 Hz) gets tightened toward mono
            HugeMaster subShape;
            subShape.prepare(48000);
            double drySubMid = 0, wetSubMid = 0;
            for (int i = 0; i < 48000; ++i)
            {
                const float t = (float) i / sr;
                const float sL = 0.18f * std::sin(2.f * juce::MathConstants<float>::pi * 55.f * t);
                const float sR = 0.18f * std::sin(2.f * juce::MathConstants<float>::pi * 55.f * t + 0.8f);
                float pair[] { sL, sR };
                subShape.process(pair, 2, true);
                if (i >= 24000)
                {
                    const float dM = 0.5f * (sL + sR), dS = 0.5f * (sL - sR);
                    const float wM = 0.5f * (pair[0] + pair[1]), wS = 0.5f * (pair[0] - pair[1]);
                    drySubMid += dM * dM; drySubSide += dS * dS;
                    wetSubMid += wM * wM; wetSubSide += wS * wS;
                }
            }
            const float drySubRatio = (float) std::sqrt(drySubSide / std::max(drySubMid, 1e-12));
            const float wetSubRatio = (float) std::sqrt(wetSubSide / std::max(wetSubMid, 1e-12));
            logMessage("Groove RMS lift: +" + juce::String(liftDb, 1) + " dB, wet peak: " + juce::String(wetPeak, 3)
                     + ", high width x" + juce::String(widthRatio, 2)
                     + ", sub side/mid: " + juce::String(drySubRatio, 2) + " -> " + juce::String(wetSubRatio, 2));
            expect(liftDb > 4.5f, "Huge should deliver a clear >4.5 dB RMS loudness lift on grooves");
            expect(wetPeak < 0.99f && std::isfinite(wetPeak), "Huge peaks stay clean and finite");
            expect(widthRatio > 1.25f, "Huge should noticeably widen stereo mids/highs");
            expect(wetSubRatio < drySubRatio * 0.65f, "Huge should tighten sub-bass toward mono");
        }

        beginTest("Huge doesn't turn up the other instruments when the drums stop");
        {
            HugeMaster shape;
            shape.prepare(48000);
            constexpr double tau = juce::MathConstants<double>::twoPi;
            juce::Random random(1);
            // How loud a steady pad comes out: its 440 Hz bin over the last 3 s of each part.
            const auto padLevel = [&](bool drums)
            {
                std::complex<double> bin;
                for (int i = 0; i < 8 * 48000; ++i)
                {
                    const double t = i / 48000.0, beat = std::fmod(t * 2, 1.0) / 2;
                    double x = 0.1 * std::sin(tau * 440 * t);
                    if (drums)
                        x += 0.6 * std::exp(-9 * beat) * std::sin(tau * 55 * beat) + 0.15 * std::exp(-40 * beat) * (random.nextFloat() * 2 - 1);
                    float pair[] { (float) x, (float) x };
                    shape.process(pair, 2, true);
                    if (i >= 5 * 48000) bin += std::polar((double) pair[0], -tau * 440 * t);
                }
                return juce::Decibels::gainToDecibels(std::abs(bin));
            };
            const double with = padLevel(true), without = padLevel(false);
            logMessage("Pad when the drums stop: " + juce::String(without - with, 1) + " dB");
            expect(std::abs(without - with) < 1.5);
        }

        beginTest("Ducking is gentle in new songs, and softened in old ones");
        {
            Session song;
            const auto duckOf = [](Session& from, int track) -> CompressorEffect*
            {
                for (auto* p : from.getEngine().getAudioTrack(track)->pluginList)
                    if (auto* c = dynamic_cast<CompressorEffect*>(p)) return c;
                return nullptr;
            };
            for (int t = 2; t < kTracks; ++t)
            {
                auto* duck = duckOf(song, t);
                expect(duck != nullptr && duck->mix->getCurrentValue() < .5f && duck->threshold->getCurrentValue() > -20.f);
            }
            const auto makeOld = [](CompressorEffect& c, float amount)
            {
                c.state.setProperty("kushAmount", amount, nullptr);
                c.threshold->setParameter(-34.f, juce::sendNotification);
                c.ratio->setParameter(8.f, juce::sendNotification);
                c.mix->setParameter(amount, juce::sendNotification);
            };
            makeOld(*duckOf(song, 6), .9f);
            makeOld(*duckOf(song, 7), .75f);   // someone's own amount
            // A general preset evens out its own track; keyed from the drums its makeup would leap out.
            song.setMixFxSlotPreset(5, 0, 1);
            expect(duckOf(song, 5)->getKeySource() == nullptr);
            song.setMixFxSlotPreset(4, 0, 0);
            expect(duckOf(song, 4)->getKeySource() == song.getEngine().getAudioTrack(0), "Sidechain Pump still pumps");
            juce::String error;
            expect(song.save(error), error);
            const auto folder = song.getProject().getFolder();
            song.newSong();
            expect(song.open(folder, error), error);
            expectWithinAbsoluteError(duckOf(song, 6)->mix->getCurrentValue(), .45f, .01f);
            expectWithinAbsoluteError(duckOf(song, 7)->mix->getCurrentValue(), .75f, .01f);
            for (int t : { 6, 7 })
                expectWithinAbsoluteError(duckOf(song, t)->threshold->getCurrentValue(), -18.f, .1f);
            expect(duckOf(song, 4)->getKeySource() != nullptr);
        }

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
        s.edit([](Groove& g) { g.scenes[0].repeats = 2; });
        s.setSongMode(true);
        expect(s.isPlaying() && s.isSongMode());
        expect(waitFor([&] { auto p = s.position(); return p.scene == 0 && p.remaining == 2; }, 2000));
        expect(waitFor([&] { auto p = s.position(); return p.scene == 0 && p.remaining == 1 && p.elapsed >= 16; }, 2500));
        expect(waitFor([&] { return s.position().scene == 1; }, 2500));
        s.launch(1);
        expect(!s.isSongMode() && s.isPlaying());
        s.stop();
        for (int i = 0; i < 200; ++i) { pump(5); s.tick(); }
        expect(!s.isPlaying(), "stopped on purpose stays stopped");
        expectEquals(s.getStep(), -1.0);
    }
};
static PlaybackTests playbackTests;

namespace Kush
{
    struct TitleTests : juce::UnitTest
    {
        TitleTests() : UnitTest("Opening animation", "Couch") {}
        void runTest() override
        {
            beginTest("Title loops indefinitely and consumes the first Start press");
            CouchView view;
            const auto frame = [&](double time)
            {
                view.titleTime = time;
                return view.createComponentSnapshot(view.getLocalBounds());
            };
            view.snapshotHour = 12;
            auto first = frame(0), next = frame(12), loop = frame(48);
            expect(first.getPixelAt(420, 70) != next.getPixelAt(420, 70));
            expect(first.getPixelAt(420, 70) == loop.getPixelAt(420, 70));
            view.snapshotHour = 23;
            auto night = frame(48);
            expect(first.getPixelAt(100, 630) != night.getPixelAt(100, 630));
            expectEquals(TitleScreen::promptAlpha(5), 0.f, "the prompts wait ten seconds");
            expectEquals(TitleScreen::promptAlpha(10.5), .5f);
            expectEquals(TitleScreen::promptAlpha(20), 1.f);
            expectEquals(TitleScreen::promptAlpha(30.5), .5f);
            expectEquals(TitleScreen::promptAlpha(40), 0.f, "and leave after thirty");
            expectEquals(TitleLandscape::daylight(0), 0.f);
            expectEquals(TitleLandscape::daylight(7), .5f);
            expectEquals(TitleLandscape::daylight(12), 1.f);
            expectEquals(TitleLandscape::daylight(18), .5f);
            expectEquals(TitleLandscape::daylight(23), 0.f);
            expect(view.title != nullptr);
            int toggles = 0;
            view.getCouch().onToggleFullScreen = [&] { ++toggles; };
            view.routeButton(Button::Y, true);
            view.routeButton(Button::Y, false);
            view.pointerDown({ 1100, 49 }, false);
            expectEquals(toggles, 2);
            expect(view.title != nullptr);
            view.routeButton(Button::Start, true);
            view.routeButton(Button::Start, false);
            expect(view.title == nullptr && !view.getSession().isPlaying());
            expect(view.getCouch().menuTitle().contains("Compositions"));
            frame(0);
            view.pointerDown({ 550, 174 }, false);
            view.releasePointer();
            expect(!view.getCouch().isMenuOpen());

            beginTest("Mouse navigation, dragging and release in a letterboxed window");
            view.setSize(960, 720);
            auto& c = view.getCouch();
            auto& s = view.getSession();
            s.getEngine().getMaster().volumeDb = -60.f;
            const auto click = [&](float x, float y, bool right = false)
            {
                frame(0);
                view.pointerDown({ x * .75f, y * .75f + 90 }, right);
                view.releasePointer();
            };
            const auto press = [&](float x, float y)
            {
                frame(0);
                view.pointerDown({ x * .75f, y * .75f + 90 }, false);
            };
            const auto clickSwitch = [&](bool song)
            {
                frame(0);
                const auto& t = view.targets[view.targets.size() - (song ? 1 : 2)];
                click(t.bounds.getCentreX(), t.bounds.getCentreY());
            };
            clickSwitch(true);
            expect(s.isSongMode());
            clickSwitch(true);
            expect(s.isSongMode(), "clicking the chosen half changes nothing");
            clickSwitch(false);
            expect(!s.isSongMode());
            click(110, 298);
            expectEquals(c.track(), 2);
            expect(c.isMenuOpen() && c.menuItems().front().name == "Module");
            click(105, 350);
            click(110, 185);
            expectEquals(c.track(), 0);
            expect(c.isMenuOpen());
            click(105, 350);
            click(600, 50);
            expect(c.page() == Couch::Page::Steps);
            press(265, 556);
            if (view.drag) view.drag({ 396, 556 });
            else expect(false, "drum grid starts a stroke");
            view.releasePointer();
            const auto& pattern = s.getGroove().scenes[0].patterns[0];
            for (int i = 1; i <= 3; ++i) expect(pattern.at(i, kFirstDrumNote) != nullptr);
            click(998, 124);  // grow to two bars
            click(1190, 607);
            expectEquals(c.cursorStep() / kStepsPerBar, 1);
            click(1110, 607);
            expectEquals(c.cursorStep() / kStepsPerBar, 0);
            expect(s.undo());
            click(658, 50);
            expect(c.page() == Couch::Page::Jam);
            press(1078, 399);
            expect(c.isJamPadDown(7));
            view.releasePointer();
            expect(!c.isJamPadDown(7));
            click(742, 50);
            expect(c.page() == Couch::Page::Sound);
            press(300, 250);
            if (view.drag) view.drag({ 440, 250 });
            else expect(false, "sound slider starts a drag");
            view.releasePointer();
            expect(s.getMacros(0, 0)[0].get() > .7f);
            click(826, 50);
            expect(c.page() == Couch::Page::Mix);
            click(190, 594);
            expect(s.hugeEnabled());
            click(268, 300);
            expectEquals(c.track(), 1);
            expect(s.mixer(1).volumeDb.load() < -16.f);
            click(1190, 676);
            expect(c.isMenuOpen());
            click(410, 172);
            expect(c.menuItems().front().name == "Swing");
            click(864, 172);
            expect(c.menuItems().front().name == "Tempo");
            const auto bpm = s.getBpm();
            click(933, 218);
            expectEquals(s.getBpm(), bpm + 1);
            click(346, 218);
            expectEquals(s.getBpm(), bpm);
            click(190, 594);
            expect(!c.isMenuOpen() && s.hugeEnabled(), "outside click closes menu without touching the mix");

            beginTest("Track menu items open cascading pickers by click, and Looper rigs/presets have pickers");
            click(470, 50);   // Scenes page
            expect(c.page() == Couch::Page::Scenes);
            click(110, 298);  // Track 2 header -> Track options
            expect(c.isMenuOpen() && c.menuItems().front().name == "Module");
            // Clicking the middle of Module opens the cascading instrument picker (not just stepping sideways)
            click(640, 174);
            expectEquals(c.menuTitle(), juce::String("Choose an instrument"));
            // Click Looper (5th item, row index 4: y = 98 + 56 + 4 * 40 + 20 = 334)
            click(640, 334);
            expectEquals(c.menuTitle(), juce::String("Looper  /  Rigs"));
            // Click Guitar (2nd item, row index 1: y = 98 + 56 + 1 * 40 + 20 = 214)
            click(640, 214);
            expect(s.looperRig(2) == LooperRig::Guitar && !c.isMenuOpen() && c.page() == Couch::Page::Sound);
            // Re-open Track options on Track 2 and open the 55-preset Guitar list from Preset row
            click(470, 50);
            click(110, 298);
            expect(c.isMenuOpen() && c.menuItems()[1].name == "Rig" && c.menuItems()[2].name == "Preset");
            click(640, 254);  // Middle of Preset row (index 2)
            expectEquals(c.menuTitle(), juce::String("Guitar  /  Presets"));
            expect(c.menuItems().size() > 12, "all 55 guitar presets are browsable");
            const int beforeJump = c.menuRow();
            view.routeButton(Button::RT, true);
            view.routeButton(Button::RT, false);
            expect(c.menuRow() != beforeJump, "RT fast-scrolls long menus");
            click(105, 350);  // close picker level -> Track options
            click(105, 350);  // close Track options
            expect(!c.isMenuOpen());

            beginTest("Right controller stick drives a mouse pointer to click and drag any control");
            c.startQuest();
            expect(c.isQuestVisible());
            frame(0);
            // Move right stick to activate the virtual pointer and move it to the Goblin Quest Skip button
            const auto skipBounds = view.targets.back().bounds;
            view.stickPointer = { 640.0f, 360.0f };
            Sticks moveRight { 0.0f, 0.0f, 1.0f, 0.0f };
            view.tickStickPointer(0.1, moveRight);
            expect(view.stickPointerActive && view.stickPointer.x > 640.0f, "right stick activates and moves pointer");
            expectEquals(moveRight.rightX, 0.0f, "right stick is consumed by pointer outside Auto");
            // Render with pointer active (verifies paintStickPointer runs cleanly)
            frame(0);
            view.stickPointer = skipBounds.getCentre();
            view.routeButton(Button::A, true);
            view.routeButton(Button::A, false);
            expect(!c.isQuestVisible(), "A clicks the mouse-only Skip button under the pointer");

            // Options -> Intro quest toggles Replay / Skip
            view.routeButton(Button::Back, true); view.routeButton(Button::Back, false);
            view.routeButton(Button::LT, true); view.routeButton(Button::LT, false);
            view.routeButton(Button::LT, true); view.routeButton(Button::LT, false);
            expect(c.menuItems().front().name == "Feel the kick");
            int questRow = -1;
            for (int i = 0; i < (int) c.menuItems().size(); ++i)
                if (c.menuItems()[(size_t) i].name == "Intro quest") questRow = i;
            expect(questRow >= 0 && c.menuItems()[(size_t) questRow].value == "Replay");
            c.menuItems()[(size_t) questRow].choose();
            expect(c.isQuestVisible());
            view.routeButton(Button::Back, true); view.routeButton(Button::Back, false);
            view.routeButton(Button::LT, true); view.routeButton(Button::LT, false);
            view.routeButton(Button::LT, true); view.routeButton(Button::LT, false);
            expectEquals(c.menuItems()[(size_t) questRow].value, juce::String("Skip"));
            c.menuItems()[(size_t) questRow].choose();
            expect(!c.isQuestVisible(), "Options Intro quest skips an active quest");
            view.routeButton(Button::Back, true); view.routeButton(Button::Back, false);

            // Hold A + move right stick drags a Sound page slider smoothly
            click(742, 50);   // Sound page (track 2 is Guitar rig, switch to track 0 drums)
            view.routeButton(Button::LB, true); view.routeButton(Button::LB, false);
            view.routeButton(Button::LB, true); view.routeButton(Button::LB, false);
            expectEquals(c.track(), 0);
            frame(0);
            Sticks wake { 0.0f, 0.0f, 0.5f, 0.0f };
            view.tickStickPointer(0.05, wake);
            view.stickPointer = { 300.0f, 250.0f };
            const float beforeDrag = s.getMacros(0, 0)[0].get();
            view.routeButton(Button::A, true);
            Sticks dragRight { 0.0f, 0.0f, 1.0f, 0.0f };
            view.tickStickPointer(0.25, dragRight);
            view.routeButton(Button::A, false);
            expect(s.getMacros(0, 0)[0].get() > beforeDrag + 0.05f, "holding A and pushing right stick drags sliders");

            // D-pad hides virtual pointer immediately; Auto page keeps right stick for automation (except in menus)
            view.routeButton(Button::Down, true); view.routeButton(Button::Down, false);
            expect(!view.stickPointerActive, "D-pad exits pointer mode");
            click(910, 50);   // Auto page
            expect(c.page() == Couch::Page::Auto);
            Sticks autoStick { 0.0f, 0.0f, 0.8f, 0.6f };
            view.tickStickPointer(0.05, autoStick);
            expect(!view.stickPointerActive && autoStick.rightX > 0.7f && autoStick.rightY > 0.5f, "Auto page keeps right stick for automation");
            view.routeButton(Button::Back, true); view.routeButton(Button::Back, false);
            expect(c.isMenuOpen());
            Sticks menuStick { 0.0f, 0.0f, 0.6f, 0.0f };
            view.tickStickPointer(0.05, menuStick);
            expect(view.stickPointerActive && menuStick.rightX == 0.0f, "pointer activates in menus even when opened from Auto");
            view.routeButton(Button::Back, true); view.routeButton(Button::Back, false);

            beginTest("Workarounds for R3 actions: Jam Record, Drum Voices, and Undo/Redo");
            // 1. Jam Record header button (workaround for Jam R3)
            click(658, 50);   // Jam page
            expect(c.page() == Couch::Page::Jam && !c.isRecording());
            frame(0);
            Sticks wakeJam { 0.0f, 0.0f, 0.5f, 0.0f };
            view.tickStickPointer(0.05, wakeJam);
            view.stickPointer = { 1160.0f, 134.0f };   // Jam header Record pill
            view.routeButton(Button::R3, true);
            view.routeButton(Button::R3, false);
            expect(c.isRecording(), "R3 clicks Jam Record pill under pointer");
            view.routeButton(Button::R3, true);
            view.routeButton(Button::R3, false);
            expect(!c.isRecording(), "clicking Jam Record pill again stops recording");
            s.stop();

            // 2. Mix Drum Voices button on drum strip & Track options -> Drum mixer (workaround for Mix R3)
            click(826, 50);   // Mix page
            expect(c.page() == Couch::Page::Mix && c.isDrums());
            frame(0);
            view.stickPointer = { 150.0f, 520.0f };   // Voices pill on Track 0 (Drum Kit) strip
            view.routeButton(Button::A, true);
            view.routeButton(Button::A, false);
            expect(c.hints().front().text == "Voice", "Voices pill opens Drum Voices mixer");
            view.routeButton(Button::B, true); view.routeButton(Button::B, false);
            expect(c.hints().front().text != "Voice");

            // 3. Undo & Redo via Back -> Song menu and footer pills (workaround for L3 / R3 Redo)
            const int notesBefore = (int) s.getGroove().scenes[0].patterns[0].notes.size();
            s.edit([](Groove& g) { g.scenes[0].patterns[0].notes.clear(); });
            expect(s.canUndo() && !s.canRedo());
            view.routeButton(Button::Back, true); view.routeButton(Button::Back, false);
            view.routeButton(Button::LT, true); view.routeButton(Button::LT, false);   // Song tab
            bool ranUndo = false, ranRedo = false;
            for (auto& item : c.menuItems())
                if (item.name == "Undo") { item.choose(); ranUndo = true; break; }
            expect(ranUndo && (int) s.getGroove().scenes[0].patterns[0].notes.size() == notesBefore && s.canRedo(), "Song -> Undo restores edit");
            for (auto& item : c.menuItems())
                if (item.name == "Redo") { item.choose(); ranRedo = true; break; }
            expect(ranRedo && s.getGroove().scenes[0].patterns[0].notes.empty(), "Song -> Redo reapplies edit");
            s.undo();
            view.routeButton(Button::Back, true); view.routeButton(Button::Back, false);

            // 4. Goblin Mode and Wizard Mode render visually distinct pixel pointers
            auto renderPointer = [&](bool wizard)
            {
                juce::Image img(juce::Image::ARGB, 80, 80, true);
                juce::Graphics g(img);
                AudioReactor ar;
                ar.clock = 1.25;
                ModeGraphics::paintModePointer(g, { 20.0f, 20.0f }, wizard, true, false, ar,
                                               juce::Colour(0xff8be78b), juce::Colour(0xff6a3ec4),
                                               juce::Colour(0xff0d0a14), 1.0f);
                return img;
            };
            const auto gobPtr = renderPointer(false);
            const auto wizPtr = renderPointer(true);
            int ptrDiff = 0;
            for (int y = 0; y < 80; ++y)
                for (int x = 0; x < 80; ++x)
                    if (gobPtr.getPixelAt(x, y) != wizPtr.getPixelAt(x, y))
                        ++ptrDiff;
            expect(ptrDiff > 120, "Goblin Mode and Wizard Mode draw distinct mouse pointers");
        }
    };
    static TitleTests titleTests;
}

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

        beginTest("Copy a clip into an empty square and undo without touching its source");
        const auto source = pattern(0);
        expect(!source.notes.empty());
        tap(c, Button::Y);
        tap(c, Button::Right);
        expect(c.clipAction() == "Paste clip");
        tap(c, Button::Y);
        expect(s.getGroove().scenes[1].patterns[0] == source);
        expect(s.undo());
        expect(s.getGroove().scenes[1].patterns[0].notes.empty());
        tap(c, Button::Left);
        beginTest("Drum sends are independent by pad");
        auto kick = s.drumMix(0, 0);
        auto snare = s.drumMix(0, 1);
        expectEquals((int) kick.size(), 5);
        if (kick.size() == 5 && snare.size() == 5)
        {
            const float previous = snare[2].get();
            kick[2].set(.75f);
            expect(kick[2].get() > .7f);
            expectEquals(snare[2].get(), previous);
            kick[2].set(0);
            expectEquals(kick[4].get(), 0.f);
            kick[4].set(.8f);
            expect(kick[4].get() > .79f);
            expectEquals(snare[4].get(), 0.f);
            kick[4].set(0);
        }
        s.newSong();

        beginTest("Jam length follows the selected track and mixer controls follow its type");
        {
            Couch controls(s);
            tap(controls, Button::RT);
            tap(controls, Button::RT);
            for (int i = 0; i < 3; ++i)
            {
                controls.tick(.016, { 0, 1 });
                controls.tick(.016, {});
            }
            expectEquals(pattern(0).steps, 64);
            expectEquals(pattern(1).steps, 16);
            for (int i = 0; i < 3; ++i) expect(s.undo());
            tap(controls, Button::RT);
            tap(controls, Button::RT);
            tap(controls, Button::R3);
            expect(controls.hints().front().text == "Voice");
            tap(controls, Button::RB);
            tap(controls, Button::RB);
            expect(controls.hints().front().text == "Louder");
            for (auto& item : controls.menuItems())
                expect(item.name != "Drum mixer" && item.name != "Break slicer");
        }
        s.newSong();

        beginTest("Left of the scene grid opens options for the selected track");
        {
            Couch controller(s);
            tap(controller, Button::Left);
            tap(controller, Button::Down);
            tap(controller, Button::A);
            expect(controller.isMenuOpen());
            expectEquals(controller.track(), 1);
            expect(controller.menuItems().front().name == "Module");
            tap(controller, Button::Right);
            expect(controller.isBreak());
            tap(controller, Button::Left);
            expect(!controller.isBreak() && controller.isDrums());
            tap(controller, Button::B);
            tap(controller, Button::Right);
            expectEquals(controller.sceneCursor(), 0);
            tap(controller, Button::Right);
            expectEquals(controller.sceneCursor(), 1);
        }
        s.newSong();

        beginTest("Double tapping a header edits only that scene");
        {
            Session song;
            Couch controller(song);
            tap(controller, Button::Up);
            tap(controller, Button::Right);
            tap(controller, Button::A);
            expect(!controller.isMenuOpen());
            tap(controller, Button::A);
            expect(controller.isMenuOpen());
            const auto originalSong = song.getGroove();
            for (int row = 1; row <= 3; ++row)
            {
                tap(controller, Button::Down);
                tap(controller, Button::Right);
            }
            const auto& edited = song.getGroove();
            expectEquals(edited.scenes[1].repeats, 2);
            expect(edited.scenes[1].section == Section::Intro);
            expect(edited.sceneKey(1) != edited.key);
            expect(edited.scenes[0] == originalSong.scenes[0]);
            expect(Groove::fromTree(edited.toTree()) == edited);
            tap(controller, Button::B);
            expect(!controller.isMenuOpen());
        }

        beginTest("A looper opens its own screen for the scene");
        {
            Session song;
            Couch controller(song);
            song.edit([](Groove& g) { g.switchModule(2, Module::Looper); });
            expect(song.mixer(2).name == "Looper", song.mixer(2).name);
            tap(controller, Button::RB);
            tap(controller, Button::RB);
            tap(controller, Button::Right);
            expectEquals(controller.track(), 2);
            tap(controller, Button::Y);
            expect(!controller.isMenuOpen() && controller.loopPage(), "a screen, not a menu");
            expectEquals(controller.targetScene(), 1, "for the scene it was opened on");
            juce::StringArray names;
            for (auto& item : controller.looperItems()) names.add(item.name);
            expect(names.contains("Record length") && names.contains("Record audio"), names.joinIntoString(", "));
            expect(names[controller.loopRow()] == "Record audio", "the cursor starts on Record");
            tap(controller, Button::Up);
            expect(names[controller.loopRow()] == "Record length");
            tap(controller, Button::Right);
            tap(controller, Button::Right);
            expect(controller.looperItems()[(size_t) controller.loopRow()].value == "3 bars");
            tap(controller, Button::B);
            expect(!controller.loopPage() && controller.page() == Couch::Page::Scenes);
        }

        beginTest("Track menus cascade from the kind of instrument to the sound, and tracks take its name");
        {
            Session song;
            Couch controller(song);
            song.setSound(2, *findSound("Acid Drip"));
            expect(song.mixer(2).name == "Analog", song.mixer(2).name);
            for (int i = 0; i < 2; ++i) tap(controller, Button::RB);
            tap(controller, Button::Left);
            tap(controller, Button::A);
            expect(controller.isMenuOpen() && controller.menuItems()[0].name == "Module");
            tap(controller, Button::A);   // Module: what kind of instrument
            auto rows = controller.menuItems();
            expect(rows.size() == 5 && rows[(size_t) controller.menuRow()].name == "Synth", "starts on the kind playing");
            tap(controller, Button::A);   // Synth: its engines
            rows = controller.menuItems();
            int at = -1;
            for (int i = 0; i < (int) rows.size(); ++i) if (rows[(size_t) i].name == "Super Saw") at = i;
            expect(at >= 0);
            while (controller.menuRow() != at) tap(controller, at > controller.menuRow() ? Button::Down : Button::Up);
            tap(controller, Button::A);   // Super Saw: its types
            rows = controller.menuItems();
            expect(rows[0].name == "Pumping" && controller.menuTitle().contains("Super Saw"), controller.menuTitle());
            tap(controller, Button::A);   // Pumping: its sounds
            tap(controller, Button::A);   // the first one
            expectEquals(song.getGroove().tracks[2].sound, juce::String("Pumping Anthem Lead"));
            expect(song.mixer(2).name == "Super Saw", song.mixer(2).name);
            tap(controller, Button::B);
            expect(controller.menuItems()[(size_t) controller.menuRow()].name == "Pumping", "B goes back up one level");
            tap(controller, Button::B);
            tap(controller, Button::B);
            tap(controller, Button::B);
            expect(controller.isMenuOpen() && controller.menuItems()[(size_t) controller.menuRow()].name == "Module", "and back to the Module row");
            // Under Module: Engine, Type and Preset step through sounds directly.
            rows = controller.menuItems();
            expect(rows[1].name == "Engine" && rows[1].value == "Super Saw" && rows[2].name == "Type" && rows[3].name == "Preset");
            tap(controller, Button::Down);
            tap(controller, Button::Down);   // Type
            tap(controller, Button::Right);
            const auto* moved = findSound(song.getGroove().tracks[2].sound);
            expect(engineOf(*moved) == "Super Saw" && moved->category != "Pumping", "the next Super Saw type");
            tap(controller, Button::A);       // lists that engine's types
            expect(controller.menuItems()[(size_t) controller.menuRow()].name == moved->category);
            tap(controller, Button::B);
            expectEquals(controller.menuRow(), 2, "B returns to the Type row");
            song.setSound(5, *findSound("Hyper Pad"));
            expect(song.mixer(5).name == "Super Saw 2", "a second Super Saw is numbered");
        }

        beginTest("All bars finds, fixes and removes off-key notes");
        {
            Session song;
            Couch couch(song);
            song.edit([](Groove& g)
            {
                auto& p = g.scenes[0].patterns[2];
                p = {};
                p.setSteps(64);
                p.add({ 0, 2, 45, 100 });
                p.add({ 20, 2, 46, 100 });   // A# isn't in A minor
                p.add({ 50, 4, 48, 100 });
            });
            const auto notes = [&]() -> const std::vector<Note>& { return song.getGroove().scenes[0].patterns[2].notes; };
            const auto step = [&](Button b, int expected) { tap(couch, b); expectEquals(couch.cursorStep(), expected); };
            tap(couch, Button::RT); tap(couch, Button::RB); tap(couch, Button::RB);
            expect(couch.page() == Couch::Page::Steps && !couch.isOverview());
            tap(couch, Button::R3);
            expect(couch.isOverview());
            step(Button::Y, 20);
            expect(couch.isOutOfKey(couch.cursorPitch()));
            step(Button::Right, 50);
            step(Button::Right, 0);
            step(Button::Left, 50);
            step(Button::Left, 20);
            tap(couch, Button::Up);
            expect(notes()[1] == Note { 20, 2, 47, 100 }, "moved onto the key");
            step(Button::Y, 20);
            expect(couch.message() == "Every note is in key");
            tap(couch, Button::B);
            expectEquals((int) notes().size(), 2);
            expect(couch.selectedNote() != nullptr, "goes to the nearest one left");
            tap(couch, Button::L3);
            expectEquals((int) notes().size(), 3);
            const auto flick = [&](float x, float y, int bar)
            {
                couch.tick(.016, { x, y });
                couch.tick(.016, { x, y });
                couch.tick(.016, {});
                expectEquals(couch.cursorStep() / kStepsPerBar, bar);
            };
            couch.selectBar(0);
            flick(1, 0, 1);
            expectEquals(couch.cursorStep(), 20, "the bar's first note");
            flick(1, 0, 2);   // empty
            expect(couch.selectedNote() == nullptr);
            flick(1, 0, 3);
            flick(1, 0, 0);
            flick(-1, 0, 3);
            flick(0, 1, 3);   // one line: nowhere to go
            song.edit([](Groove& g) { g.scenes[0].patterns[2].setSteps(128); });
            flick(0, -1, 7);
            flick(0, 1, 3);
            tap(couch, Button::A);
            expect(!couch.isOverview() && couch.page() == Couch::Page::Steps);
        }

        beginTest("The Scenes page switches between one scene and the whole song");
        tap(c, Button::R3);
        expect(s.isSongMode() && !s.isPlaying());
        tap(c, Button::R3);
        expect(!s.isSongMode() && !s.canUndo());
        tap(c, Button::R3);
        tap(c, Button::A);
        expect(!s.isSongMode(), "playing a scene goes back to scenes");

        beginTest("Groove previews cancel cleanly and applying a scene is undoable");
        const auto beforePreview = s.getGroove();
        const auto beforeTempo = s.getBpm();
        for (auto& item : c.menuItems()) expect(item.name != "Groove library");
        tap(c, Button::Up); tap(c, Button::A); tap(c, Button::A); tap(c, Button::A);
        tap(c, Button::RB); tap(c, Button::Right);
        expect(s.getGroove() == beforePreview && !s.needsSaving());
        expect(notesIn(s, 5, 0) > 0);
        tap(c, Button::B);
        expectEquals(notesIn(s, 5, 0), 0);
        expect(!s.needsSaving() && !s.canUndo());
        expectEquals(s.getBpm(), beforeTempo);
        tap(c, Button::A);
        tap(c, Button::A);
        tap(c, Button::B);
        tap(c, Button::Down);
        expect(pattern(5).preset >= 0);
        const double presetTempo = Library::style(pattern(5).preset).bpm;
        expectEquals(s.getBpm(), presetTempo);
        tap(c, Button::L3);
        expect(s.getGroove() == beforePreview);
        expectEquals(s.getBpm(), beforeTempo);
        expect(s.redo());
        expectEquals(s.getBpm(), presetTempo);
        expect(s.undo());
        beginTest("Part octave changes rendered bass notes in one scene and survives saving");
        tap(c, Button::RB);
        tap(c, Button::RB);
        const auto beforeOctave = s.getGroove();
        const auto bassPitch = [&]() -> int
        {
            for (auto* clip : s.getEngine().getAudioTrack(2)->getClips())
                if ((int) clip->state.getProperty("kushScene", -1) == 0)
                    return dynamic_cast<te::MidiClip*>(clip)->getSequence().getNotes()[0]->getNoteNumber();
            return -1;
        };
        const int originalPitch = bassPitch();
        tap(c, Button::Left);
        tap(c, Button::A);
        for (int i = 0; i < 5; ++i) tap(c, Button::Down);   // past Module, Engine, Type, Preset and Pattern length
        expect(c.menuItems()[(size_t) c.menuRow()].name == "Octave");
        tap(c, Button::Right);
        tap(c, Button::B);
        expectEquals(bassPitch(), originalPitch + 12);
        auto expected = beforeOctave;
        expected.scenes[0].octaves[2] = 1;
        expect(s.getGroove() == expected);
        expect(Groove::fromTree(expected.toTree()) == expected);
        tap(c, Button::L3);
        expectEquals(bassPitch(), originalPitch);
        tap(c, Button::LB);
        tap(c, Button::LB);

        beginTest("Controller tuning and undo keep the pattern intact");
        const auto original = s.getGroove();
        tap(c, Button::Back);
        const auto pageBeforeMenu = c.page();
        tap(c, Button::Down);
        tap(c, Button::LT);
        expect(c.menuItems().front().name == "Tempo");
        expectEquals(c.menuRow(), 0);
        tap(c, Button::RT);
        expect(c.page() == pageBeforeMenu);
        for (int i = 0; i < (int) c.menuItems().size() && c.menuItems()[(size_t) c.menuRow()].name != "Tuning"; ++i)
            tap(c, Button::Down);
        tap(c, Button::Left); tap(c, Button::Left);
        expectEquals(s.getGroove().concertA, 432);
        tap(c, Button::Back);
        tap(c, Button::L3); tap(c, Button::L3);
        expect(s.getGroove() == original);

        beginTest("The Sound page only shapes: pads, preview and the master switch");
        while (c.page() != Couch::Page::Mix) tap(c, Button::LT);
        tap(c, Button::B);
        expect(s.hugeEnabled());
        tap(c, Button::B);
        expect(!s.hugeEnabled());
        tap(c, Button::LT);
        expect(c.page() == Couch::Page::Sound);
        // The Sound page shapes the sound; only the track header chooses it.
        const auto soundBefore = s.getGroove().tracks[0].sound;
        for (auto b : { Button::X, Button::Y, Button::B, Button::Left, Button::Right })
            tap(c, b);
        expectEquals(s.getGroove().tracks[0].sound, soundBefore);
        expectEquals(c.cursorPitch(), kFirstDrumNote, "left and right pick the pad instead: one each way");
        tap(c, Button::Right);
        expectEquals(c.cursorPitch(), kFirstDrumNote + 1);
        c.button(Button::A, true);
        tap(c, Button::Down);
        expectEquals(c.cursorPitch(), kFirstDrumNote);
        c.button(Button::A, false);
        tap(c, Button::RT);
        tap(c, Button::RT);
        s.newSong();

        beginTest("Wizard keeps the slicer simple and Goblin reveals playback controls");
        {
            const auto before = s.getGroove();
            Couch controller(s);
            auto openSlicer = [&]
            {
                for (auto b : { Button::Back, Button::RT, Button::A }) tap(controller, b);
            };
            auto toggleMode = [&]
            {
                for (auto b : { Button::Back, Button::Back, Button::LT, Button::LT, Button::Down, Button::A, Button::Back })
                    tap(controller, b);
            };
            openSlicer();
            expect(controller.menuItems().back().name == "Pitch");
            toggleMode();
            openSlicer();
            expect(controller.menuItems().back().name == "Resolution");
            toggleMode();
            expect(s.getGroove() == before);
        }
        beginTest("Module changes restore the original notes and octave after saving");
        {
            auto song = s.getGroove();
            song.scenes[0].patterns[3].add({ 2, 4, 65, 96 });
            song.scenes[0].octaves[3] = 1;
            const auto originalPart = song.scenes[0].patterns[3];
            song.switchModule(3, Module::Drums);
            expect(song.scenes[0].patterns[3].notes.empty());
            song = Groove::fromTree(song.toTree());
            song.switchModule(3, Module::Instrument);
            expect(song.scenes[0].patterns[3] == originalPart);
            expectEquals(song.scenes[0].octaves[3], 1);
        }
        beginTest("Beat detection follows attacks and the slicer falls back to a regular grid");
        {
            Breaks sample;
            sample.rate = 10000;
            sample.length = 4;
            sample.audio.setSize(1, 40000);
            sample.audio.clear();
            for (int beat = 0; beat < 8; ++beat) sample.audio.setSample(0, beat * 5000, .8f);
            expectEquals(sample.estimateBars(90), 2);
            sample.audio.setSample(0, 2660, .8f);
            sample.analyse();
            expect(std::abs(sample.boundaries[1] - 2660) <= 20);
            sample.transients = false;
            sample.analyse();
            expectEquals(sample.boundaries[1], 2500);
            sample.gritty = true;
            sample.colour(sample.audio);
            expectWithinAbsoluteError(sample.audio.getSample(0, 0), 1638.f / 2048, .00001f);
        }
        beginTest("Video links accept IDs and YouTube hosts only");
        expectEquals(VideoImport::videoID("https://youtu.be/abcdEF_12-3?t=9"), juce::String("abcdEF_12-3"));
        expectEquals(VideoImport::videoID("https://www.youtube.com/watch?v=abcdEF_12-3"), juce::String("abcdEF_12-3"));
        expect(VideoImport::videoID("https://example.org/watch?v=abcdEF_12-3").isEmpty());
        beginTest("Cut a break, remix it, undo and reopen with the audio");
        tap(c, Button::Back);
        tap(c, Button::RT);
        for (int i = 0; i < (int) c.menuItems().size() && c.menuItems()[(size_t) c.menuRow()].name != "Break slicer"; ++i)
            tap(c, Button::Down);
        tap(c, Button::A);
        expect(c.slicer() && c.slicer()->audio.getNumSamples() > 0);
        tap(c, Button::Down);
        tap(c, Button::A);
        expect(c.isBreak());
        expectEquals((int) pattern(0).notes.size(), 16);
        tap(c, Button::Y);
        tap(c, Button::L3);
        tap(c, Button::L3);
        expect(!c.isBreak());
        c.redoAction();
        expect(c.isBreak());
        juce::String error;
        expect(s.save(error), error);
        const auto folder = Session::listSongs()[0];
        s.newSong();
        expect(s.open(folder, error), error);
        if (auto* drums = dynamic_cast<DrumSampler*>(s.getEngine().getInstrument(0)))
            for (int i = 0; i < 16; ++i)
                expect(drums->getPadSample(i) && drums->getPadSample(i)->lengthSeconds() < .3);
        else expect(false);
        s.newSong();
        tap(c, Button::LT);

        beginTest("Goblin beat one rotates only the selected pattern and preserves wrapped sustains");
        {
            s.setSetting("KushWizard", "1");
            Couch editor(s);
            tap(editor, Button::RT);
            const int pad = editor.cursorPitch();
            const auto previous = s.getGroove();
            s.edit([&](Groove& g)
            {
                auto& part = g.scenes[0].patterns[0];
                part = {};
                part.add({ 4, 2, pad, 100 });
                part.add({ 2, 5, pad + 1, 80 });
            });
            const auto before = s.getGroove();
            for (int i = 0; i < 5; ++i) tap(editor, Button::Right);
            tap(editor, Button::X);
            expect(editor.isMenuOpen() && editor.menuItems().front().name == "Set as beat one");
            tap(editor, Button::A);
            expectEquals(editor.cursorStep(), 0);
            expect(pattern(0).at(0, pad) && pattern(0).at(14, pad + 1) && pattern(0).at(0, pad + 1));
            expect(pattern(1) == before.scenes[0].patterns[1]);
            expect(s.undo() && s.getGroove() == before);
            for (int i = 0; i < 4; ++i) tap(editor, Button::Right);
            tap(editor, Button::X);
            tap(editor, Button::Down);
            tap(editor, Button::Down);
            tap(editor, Button::Right);
            expect(pattern(0).at(4, pad) && pattern(0).at(4, pad)->velocity == 101);
            tap(editor, Button::B);
            expect(s.undo() && s.getGroove() == before);
            expect(s.undo() && s.getGroove() == previous);
            s.setSetting("KushWizard", "0");
        }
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

        beginTest("Right stick does not accidentally sweep the filter outside Auto");
        const float cutoff = s.getMacros(4, 0)[0].get();
        for (int i = 0; i < 20; ++i) c.tick(1.0 / 60, { 0, 0, 0, 1.0f });
        expectEquals(s.getMacros(4, 0)[0].get(), cutoff);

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
        const auto restoredSong = Groove::fromTree(s.getGroove().toTree());
        expect(restoredSong == s.getGroove(), "and leaves a song that saves");
    }
};
static CouchTests couchTests;

struct JamTests : juce::UnitTest
{
    JamTests() : UnitTest("Jam", "Jam") {}
    void runTest() override
    {
        beginTest("Looper skips count-in and input latency and stops at the exact frame");
        const auto take = AppIdentity::testRoot().getChildFile("capture.wav");
        {
            LoopCapture capture(5, 2, 2, 48000);
            if (!capture.open(take)) { expect(false, "Cannot open test capture"); return; }
            float left[] { 0, 0, .5f, .4f }, right[] { .2f, .2f, -.5f, -.4f };
            const float* inputs[] { left, right };
            float output[] { 1, 1, 1, 1 };
            float* outputs[] { output };
            bool counting = true;
            capture.countingIn = [&] { return counting; };
            const auto send = [&] { capture.audioDeviceIOCallbackWithContext(inputs, 2, outputs, 1, 4, {}); };
            send();
            expectEquals(capture.written.load(), 0);
            expectEquals(capture.inputPeak.load(), .5f);
            counting = false;
            send();
            expectEquals(capture.written.load(), 2);
            send();
            expectEquals(capture.written.load(), 5);
            expectEquals(output[0], 0.f);
            expect(!capture.failed);
        }
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> reader(wav.createReaderFor(take.createInputStream().release(), true));
        expect(reader && reader->lengthInSamples == 5 && reader->numChannels == 2);
        if (reader)
        {
            juce::AudioBuffer<float> recorded(2, 5);
            reader->read(&recorded, 0, 5, 0, true, true);
            expectWithinAbsoluteError(recorded.getSample(0, 0), .5f, .0001f);
            expectWithinAbsoluteError(recorded.getSample(1, 0), -.5f, .0001f);
        }
        beginTest("Jam reaches more than four octaves on every melodic track and in every key");
        {
            Session song;
            Couch couch(song);
            for (int scale = 0; scale < (int) Scales::all.size(); ++scale)
                for (int root = 0; root < 12; ++root)
                {
                    song.edit([&](Groove& g) { changeKey(g, { root, scale }); });
                    while (couch.track() < 2) { couch.button(Button::RB, true); couch.button(Button::RB, false); }
                    for (int t = 2; t < kTracks; ++t)
                    {
                        for (int i = 0; i < 12; ++i) couch.shiftJamOctave(-1);
                        const int low = couch.jamPitch(0), lowest = couch.jamOctave();
                        for (int i = 0; i < 12; ++i) couch.shiftJamOctave(1);
                        expect(couch.jamOctave() - lowest >= 5 && couch.jamPitch(7) - low > 60);
                        for (int pad = 1; pad < 8; ++pad) expect(couch.jamPitch(pad) > couch.jamPitch(pad - 1), "no doubled pads at the top");
                        const int kept = couch.jamOctave();
                        couch.button(Button::RB, true); couch.button(Button::RB, false);
                        couch.button(Button::LB, true); couch.button(Button::LB, false);
                        expectEquals(couch.jamOctave(), kept, "each track keeps its own");
                        couch.button(Button::RB, true); couch.button(Button::RB, false);
                    }
                    while (couch.track() != 0) { couch.button(Button::RB, true); couch.button(Button::RB, false); }
                }
        }
        beginTest("Losing the input aborts the take without writing silence");
        {
            LoopCapture capture(100, 0, 1, 44100);
            capture.audioDeviceIOCallbackWithContext(nullptr, 0, nullptr, 0, 32, {});
            expect(capture.failed.load());
            expectEquals(capture.written.load(), 0);
        }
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
        beginTest("Notes show while they're recorded, and light their pads as the loop plays them");
        s.edit([](Groove& g) { g.scenes[0].patterns[2].notes.clear(); });
        expect(waitFor([&] { return s.getStep() >= 3.9 && s.getStep() < 4.4; }, 6000, tick));
        c.button(Button::A, true);
        expect(waitFor([&] { return s.getStep() >= 6.6; }, 3000, tick));
        const auto fresh = c.notesBeingRecorded(0);
        expect(notes().empty() && fresh.size() == 1, "shown before it's written");
        if (!fresh.empty())
            expect(fresh[0].step == 4 && fresh[0].length >= 2 && fresh[0].pitch == c.jamPitch(5));
        c.button(Button::A, false);
        expect(waitFor([&] { return notes().size() == 1; }, 1000, tick));
        expect(c.notesBeingRecorded(0).empty());
        const auto onlyLit = [&](int pad, int octaves)
        {
            const auto glow = c.jamGlow();
            for (int i = 0; i < 8; ++i)
                if ((glow[(size_t) i].level > 0) != (i == pad)) return false;
            return glow[(size_t) pad].octaves == octaves;
        };
        expect(waitFor([&] { return s.getStep() > 4.1 && s.getStep() < 5.5 && onlyLit(5, 0); }, 6000, tick));
        c.shiftJamOctave(1);
        expect(waitFor([&] { return s.getStep() > 4.1 && s.getStep() < 5.5 && onlyLit(5, -1); }, 6000, tick), "from another octave");
        c.shiftJamOctave(-1);
        expect(waitFor([&] { return s.getStep() > 9; }, 3000, tick));
        for (auto& pad : c.jamGlow()) expect(pad.level == 0);

        beginTest("Keyboard recording preserves pitch and touch");
        c.midiNote(66, 73);
        expect(c.midiDown(66));
        c.releaseMidi();
        expect(!c.midiDown(66));
        expect(waitFor([&] { return std::any_of(notes().begin(), notes().end(), [](auto& n) {
            return n.pitch == 66 && n.velocity == 73;
        }); }, 1500, tick));
        s.stop();
    }
};
static JamTests jamTests;

class AutomationTests : public juce::UnitTest
{
public:
    AutomationTests() : juce::UnitTest("Automation", "Automation") {}

    void runTest() override
    {
        beginTest("The Auto page: sticks move controls, record into the scene and play back");
        Session s;
        s.getEngine().getMaster().volumeDb = -60.0f;
        Couch c(s);
        const bool wasAdvanced = c.isAdvanced();
        if (wasAdvanced) c.toggleMode();
        const auto tap = [&](Button b) { c.button(b, true); c.button(b, false); };
        for (int i = 0; i < 5; ++i) tap(Button::RT);
        expect(c.page() == Couch::Page::Auto);
        expectEquals(juce::String(Couch::nameOf(c.page())), juce::String("Auto"));

        expectEquals(c.axisControl(3), juce::String("High cut"), "drums sweep the channel");
        tap(Button::RB); tap(Button::RB);
        expectEquals(c.track(), 2);
        expectEquals(c.axisControl(3), juce::String("Brightness"), "a synth sweeps its filter");
        expectEquals(c.axisControl(2), juce::String("Bite"));
        expectEquals(c.axisControl(0), juce::String("Reverb"));
        expectEquals(c.axisControl(1), juce::String("Echo"));

        // Played live: the right stick opens the filter and leaves it there. Nothing is written.
        auto brightness = [&] { return s.control(2, "Brightness")->get(); };
        s.control(2, "Brightness")->set(.3f);
        c.tick(.25, { 0, 0, 0, 1 });
        expect(brightness() > .45f, "pushed up, it opens: " + juce::String(brightness()));
        c.tick(.25, {});
        expect(brightness() > .45f, "and stays");
        expect(s.getGroove().scenes[0].patterns[2].automation.empty());
        c.tick(.05, { 0, -1, 0, 0 });
        expectEquals(c.autoRow(), 0, "the left stick moves a control here, not the cursor");
        for (int i = 0; i < 10; ++i) c.tick(.05, {});

        // Wizard Mode keeps the sticks fixed; Goblin Mode chooses.
        tap(Button::Down); tap(Button::Down); tap(Button::Down);
        expectEquals(c.autoRow(), 3);
        tap(Button::Right);
        expectEquals(c.axisControl(3), juce::String("Brightness"));
        c.toggleMode();
        tap(Button::Right);
        expect(c.axisControl(3) != "Brightness", "Goblin Mode picks another control");
        tap(Button::Left);
        expectEquals(c.axisControl(3), juce::String("Brightness"));
        tap(Button::Right);
        c.toggleMode();
        expectEquals(c.axisControl(3), juce::String("Brightness"), "and Wizard Mode goes back to the usual");

        // Drum pads have their own controls, by name.
        expect(s.control(0, "Pad 2 Tone").has_value() && s.control(0, "High cut").has_value());

        if (s.getEngine().getDeviceManager().getCurrentAudioDevice() == nullptr)
        {
            logMessage("  recording skipped: no audio device here");
            if (wasAdvanced) c.toggleMode();
            return;
        }
        s.setBpm(120);   // a step is 125 ms
        double last = juce::Time::getMillisecondCounterHiRes();
        Sticks sticks;
        const auto tick = [&]
        {
            const double now = juce::Time::getMillisecondCounterHiRes();
            c.tick((now - std::exchange(last, now)) / 1000.0, sticks);
        };
        const auto lane = [&]() -> std::vector<float>
        {
            const auto& a = s.getGroove().scenes[0].patterns[2].automation;
            const auto it = a.find("Brightness");
            return it == a.end() ? std::vector<float> {} : it->second;
        };
        s.control(2, "Brightness")->set(.2f);
        tap(Button::Y);
        expect(c.isAutoArmed());
        s.play();
        expect(waitFor([&] { return s.getStep() >= 2 && s.getStep() < 3; }, 6000, tick));
        sticks.rightY = 1;
        expect(waitFor([&] { return s.getStep() >= 6; }, 3000, tick));
        sticks = {};
        expect(waitFor([&] { return !lane().empty(); }, 1000, tick), "written when the stick is let go");
        const auto written = lane();
        expect(Groove::fromTree(s.getGroove().toTree()) == s.getGroove(), "recorded moves save and load exactly");
        if (written.size() >= 8)
        {
            expect(written[0] < 0 && written[1] < 0, "untouched steps stay empty");
            expect(written[3] >= 0 && written[5] > written[3], "the stick's climb is in the lane");
        }
        tap(Button::Y);
        expect(!c.isAutoArmed());

        // Playback follows the lane wherever the control was left.
        s.edit([](Groove& g) { auto& p = g.scenes[0].patterns[2]; p.automation["Brightness"].assign((size_t) p.steps, .1f); });
        s.control(2, "Brightness")->set(.9f);
        expect(waitFor([&] { return std::abs(brightness() - .1f) < .01f; }, 1000, tick), "the recorded value plays: " + juce::String(brightness()));
        tap(Button::L3);
        expectEquals(lane().size(), written.size(), "undo takes back the last change");
        tap(Button::X);
        expect(lane().empty(), "X clears the lane");
        s.stop();
        if (wasAdvanced) c.toggleMode();
    }
};
static AutomationTests automationTests;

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

struct VisualsTests : juce::UnitTest
{
    VisualsTests() : UnitTest("Themes & Audio Reactor", "Visuals") {}

    static double relativeLuminance(juce::uint32 argb)
    {
        const auto c = juce::Colour(argb);
        const auto lin = [](float v) { return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
        return 0.2126 * lin(c.getFloatRed()) + 0.7152 * lin(c.getFloatGreen()) + 0.0722 * lin(c.getFloatBlue());
    }

    static double contrast(juce::uint32 a, juce::uint32 b)
    {
        const double l1 = relativeLuminance(a), l2 = relativeLuminance(b);
        return (std::max(l1, l2) + 0.05) / (std::min(l1, l2) + 0.05);
    }

    void runTest() override
    {
        beginTest("Every theme maintains couch-readable WCAG contrast");
        expectEquals((int) kThemeSpecs.size(), (int) std::size(Couch::themes));
        for (size_t i = 0; i < kThemeSpecs.size(); ++i)
        {
            const auto& t = kThemeSpecs[i];
            expect(juce::String(t.name) == Couch::themes[i], t.name);
            expect(contrast(t.inks[3], t.inks[0]) >= 7.0, juce::String(t.name) + " text on back");
            expect(contrast(t.inks[3], t.inks[1]) >= 7.0, juce::String(t.name) + " text on panel");
            expect(contrast(t.inks[4], t.inks[1]) >= 4.0, juce::String(t.name) + " dim on panel");
            expect(contrast(t.inks[5], t.inks[0]) >= 4.5, juce::String(t.name) + " accent on back");
            expect(contrast(t.inks[5], t.inks[1]) >= 4.0, juce::String(t.name) + " accent on panel");
        }

        beginTest("Audio reactor responds to stereo signal and settles to zero in silence");
        AudioReactor r;
        std::array<float, kTracks> meters { 0.8f, 0.3f, 0.7f, 0.6f, 0.2f, 0.4f, 0.2f, 0.1f };
        std::vector<MasterAnalysis::Point> scope(256);
        for (size_t i = 0; i < scope.size(); ++i)
            scope[i] = { 0.6f * std::sin((float) i * 0.12f), 0.6f * std::cos((float) i * 0.12f) };
        for (int f = 0; f < 10; ++f)
            r.update(1.0 / 60.0, meters, 0.8f, 0.9f, scope, true, 0.5f, 0.3f, true);
        expect(r.bass > 0.3f && r.energy > 0.3f && r.stereo > 0.2f && r.filterGlow > 0.3f);

        expect(r.scopeMix > .5f);
        meters.fill(0.0f);
        scope.clear();
        for (int f = 0; f < 90; ++f)
            r.update(1.0 / 60.0, meters, 0.0f, 0.0f, scope, false, 0.0f, 0.0f, false);
        expect(r.scopeMix == 0.f);
        expect(r.energy < 0.05f && r.bass < 0.05f && r.filterGlow < 0.05f);

        beginTest("Eyecandy menu mode cycles cleanly");
        Session s;
        Couch c(s);
        expectEquals(c.visualMode(), 1);
        for (auto button : { Button::Back, Button::LT, Button::LT })
        {
            c.button(button, true);
            c.button(button, false);
        }
        expect(c.menuItems().front().name == "Feel the kick");
        for (auto& item : c.menuItems())
            if (item.name == "Eyecandy")
            {
                item.change(1);
                expectEquals(c.visualMode(), 2);
                item.change(1);
                expectEquals(c.visualMode(), 0);
                item.change(1);
                expectEquals(c.visualMode(), 1);
            }

        beginTest("Goblin and Wizard mode graphics render distinct mascots and flourish hooks");
        {
            juce::String lastFlourish;
            c.onFlourish = [&](const juce::String& kind) { lastFlourish = kind; };
            const bool initial = c.isAdvanced();
            c.toggleMode();
            expect(c.isAdvanced() == !initial && c.isWizard() == !initial && c.isGoblin() == initial, "toggleMode flips Goblin (casual) and Wizard (pro)");
            expectEquals(lastFlourish, juce::String(c.isWizard() ? "mode:wizard" : "mode:goblin"), "Wizard is the deep pro mode; Goblin is default couch fun");
            c.toggleMode();
            expect(c.isAdvanced() == initial, "toggleMode restores the mode");

            // Verify pixel mascot, glinting border and dripping slime paint cleanly to an image
            auto renderMode = [&](bool wizard)
            {
                juce::Image img(juce::Image::ARGB, 240, 140, true);
                juce::Graphics g(img);
                AudioReactor ar;
                ar.clock = 1.35;
                ar.kickPulse = 0.7f;
                ar.bass = 0.6f;
                ModeGraphics::paintModeShowcaseCard(g, { 8.0f, 8.0f, 224.0f, 124.0f }, wizard, ar, true,
                                                    juce::Colour(0xff0d0a14), juce::Colour(0xff1a1526),
                                                    juce::Colour(0xfff4effc), juce::Colour(0xffb4aaca),
                                                    juce::Colour(0xff8be78b), juce::Colour(0xff6a3ec4), 1.0f);
                return img;
            };
            const auto goblinImg = renderMode(false);
            const auto wizardImg = renderMode(true);
            int diffPixels = 0;
            for (int y = 0; y < goblinImg.getHeight(); y += 2)
                for (int x = 0; x < goblinImg.getWidth(); x += 2)
                    if (goblinImg.getPixelAt(x, y) != wizardImg.getPixelAt(x, y))
                        ++diffPixels;
            expect(diffPixels > 400, "Goblin and Wizard mode showcases render distinct pixel artwork");

            // Verify synth-specific Goblin & Wizard animations render distinct visuals
            auto renderSynthMascot = [&](bool wizard)
            {
                juce::Image img(juce::Image::ARGB, 160, 110, true);
                juce::Graphics g(img);
                AudioReactor ar;
                ar.clock = 1.65;
                ar.kickPulse = 0.65f;
                ar.bass = 0.7f;
                ModeGraphics::paintSynthMascotScene(g, { 4.0f, 4.0f, 152.0f, 102.0f }, wizard, ar, true,
                                                    juce::Colour(0xff8be78b), 0.75f, 0.6f, 0.5f, 0.4f, 1.0f);
                return img;
            };
            const auto synthGoblin = renderSynthMascot(false);
            const auto synthWizard = renderSynthMascot(true);
            int synthDiff = 0;
            for (int y = 0; y < synthGoblin.getHeight(); y += 2)
                for (int x = 0; x < synthGoblin.getWidth(); x += 2)
                    if (synthGoblin.getPixelAt(x, y) != synthWizard.getPixelAt(x, y))
                        ++synthDiff;
            expect(synthDiff > 300, "Synth Goblin and Synth Wizard render distinct animated dioramas");
        }

        beginTest("Mixer sends and insert FX slots work with Xbox controller navigation");
        {
            Session ms;
            Couch mc(ms);
            const auto tap = [&](Button b) { mc.button(b, true); mc.button(b, false); };
            while (mc.page() != Couch::Page::Mix) tap(Button::RT);
            expect(!mc.isMixRackOpen());
            // Move to track 2 (Bass) and tap A to open Sends & FX Rack
            tap(Button::Right);
            tap(Button::Right);
            expectEquals(mc.track(), 2);
            tap(Button::A);
            expect(mc.isMixRackOpen(), "Tapping A opens the Sends & FX Rack");
            expectEquals(mc.mixRackCursor(), 0);

            // Adjust Reverb send with Right D-pad
            const float revBefore = ms.getSend(2, Session::kReverbSend);
            tap(Button::Right);
            tap(Button::Right);
            expect(ms.getSend(2, Session::kReverbSend) > revBefore + 0.08f, "Right increases Reverb send");

            // Move to Echo send and adjust
            tap(Button::Down);
            expectEquals(mc.mixRackCursor(), 1);
            const float echBefore = ms.getSend(2, Session::kEchoSend);
            tap(Button::Right);
            expect(ms.getSend(2, Session::kEchoSend) > echBefore + 0.04f, "Right increases Echo send");

            // Move to FX Slot 2 (row 3) and add an effect with A, tweak with Right, bypass with X, clear with Y
            tap(Button::Down);
            tap(Button::Down);
            expectEquals(mc.mixRackCursor(), 3);
            expect(ms.getMixFxSlot(2, 1).xmlType.isEmpty(), "Slot 2 starts empty");
            tap(Button::A);
            const auto added = ms.getMixFxSlot(2, 1);
            expect(added.xmlType.isNotEmpty() && added.enabled && added.presetName.isNotEmpty(), "A loads an effect with its first Hachi preset");
            const auto presetBefore = added.presetName;
            tap(Button::Right);
            const auto stepped = ms.getMixFxSlot(2, 1);
            expect(stepped.presetCount > 1 && stepped.presetName != presetBefore, "Right steps to the next Hachi effect preset");
            tap(Button::X);
            expect(!ms.getMixFxSlot(2, 1).enabled, "X bypasses FX slot");
            tap(Button::X);
            expect(ms.getMixFxSlot(2, 1).enabled, "X re-enables FX slot");
            tap(Button::Y);
            expect(ms.getMixFxSlot(2, 1).xmlType.isEmpty(), "Y clears FX slot");

            // B closes the rack back to the 8-track Mixer
            tap(Button::B);
            expect(!mc.isMixRackOpen(), "B closes Sends & FX Rack");

            // Every one of the 16 Hachi FX (including Phaser & Flanger) loads real factory presets and steps cleanly
            ms.setMixFxSlotType(2, 0, "hachiChorus");
            ms.setMixFxSlotType(2, 1, "hachiChorus:phaser");
            ms.setMixFxSlotType(2, 2, "hachiChorus:flanger");
            expectEquals(ms.getMixFxSlot(2, 0).name, juce::String("Chorus"));
            expectEquals(ms.getMixFxSlot(2, 1).name, juce::String("Phaser"));
            expectEquals(ms.getMixFxSlot(2, 2).name, juce::String("Flanger"));
            expectEquals(ms.getMixFxSlot(2, 1).presetName, juce::String("Four-Stage Swirl"));
            expectEquals(ms.getMixFxSlot(2, 2).presetName, juce::String("Slow Jet"));
            ms.stepMixFxSlotPreset(2, 1, 1);
            ms.stepMixFxSlotPreset(2, 2, 1);
            expectEquals(ms.getMixFxSlot(2, 1).presetName, juce::String("Eight-Stage Orbit"));
            expectEquals(ms.getMixFxSlot(2, 2).presetName, juce::String("Inverted Comb"));
            for (const auto& ch : Session::mixFxChoices())
            {
                ms.setMixFxSlotType(3, 1, ch.xmlType);
                const auto slot = ms.getMixFxSlot(3, 1);
                expect(slot.presetCount >= 3 && slot.presetName.isNotEmpty(), juce::String(ch.name) + " exposes Hachi presets");
            }
        }

        beginTest("Guitar, Bass, and AIRA Vocal looper sub-modules and VocoderEffect DSP work cleanly");
        {
            Session rs;
            // Guitar Pedalboard sub-module inside Looper
            rs.setLooperRig(7, LooperRig::Guitar);
            expect(rs.getGroove().tracks[7].module() == Module::Looper, "Guitar is a Looper sub-module");
            expect(rs.looperRig(7) == LooperRig::Guitar);
            expect(Pedalboard::kind(rs.getEngine(), 7) == Pedalboard::Kind::Guitar, "Hachi guitar pedalboard configured");
            expectEquals(rs.instrumentName(7), juce::String("Guitar"));
            rs.stepLooperPreset(7, 1);
            expectEquals(rs.looperPresetIndex(7), 1);
            const auto gMacros = rs.getMacros(7, 0, false);
            expect(gMacros.size() >= 7, "Guitar Sound page exposes Pedalboard controls");

            // Bass Pedalboard sub-module
            rs.setLooperRig(7, LooperRig::Bass);
            expect(Pedalboard::kind(rs.getEngine(), 7) == Pedalboard::Kind::Bass, "Hachi bass pedalboard configured");
            expectEquals(rs.instrumentName(7), juce::String("Bass"));

            // AIRA Vocal Strip sub-module + key-lock sync + Mixer FX slot isolation
            rs.setLooperRig(7, LooperRig::Vocal);
            expect(Pedalboard::kind(rs.getEngine(), 7) == Pedalboard::Kind::None, "Pedalboard cleared when switching to Vocal");
            expectEquals(rs.instrumentName(7), juce::String("Vocal"));
            const auto vMacros = rs.getMacros(7, 0, false);
            auto hasName = [&](const char* n) { return std::any_of(vMacros.begin(), vMacros.end(), [&](auto& m) { return m.name == n; }); };
            expect(hasName("Auto-Correct") && hasName("AIRA mode") && hasName("AIRA mix") && hasName("Formant"), "Vocal strip exposes Auto-Correct & AIRA controls");

            // Independent Mixer FX slots still work on top of Vocal Strip without colliding!
            expectEquals(rs.getMixFxSlot(7, 0).name, juce::String("Duck"), "Track 7 keeps its user Duck FX in slot 1");
            expect(rs.getMixFxSlot(7, 1).xmlType.isEmpty(), "Vocal strip does not occupy user Mixer FX slot 2");
            rs.setMixFxSlotType(7, 1, "hachiChorus");
            expectEquals(rs.getMixFxSlot(7, 1).name, juce::String("Chorus"));

            // Verify VocoderEffect DSP across all 6 Roland AIRA modes produces clean, finite stereo output
            VocoderEffect* voc = nullptr;
            for (auto* p : rs.getEngine().getAudioTrack(7)->pluginList)
                if (auto* v = dynamic_cast<VocoderEffect*>(p)) voc = v;
            expect(voc != nullptr, "Vocal strip includes VocoderEffect");
            if (voc)
            {
                te::PluginInitialisationInfo init { te::TimePosition::fromSeconds(0), 48000.0, 256 };
                voc->initialise(init);
                voc->mix->setParameter(1.0f, juce::dontSendNotification);
                for (int mode = 0; mode <= VocoderEffect::SubBass; ++mode)
                {
                    voc->mode->setParameter((float) mode, juce::dontSendNotification);
                    juce::AudioBuffer<float> buf(2, 256);
                    for (int ch = 0; ch < 2; ++ch)
                        for (int i = 0; i < 256; ++i)
                            buf.setSample(ch, i, 0.4f * std::sin(2.0f * juce::MathConstants<float>::pi * 220.0f * (float) i / 48000.0f));
                    juce::AudioChannelSet cs = juce::AudioChannelSet::stereo();
                    te::PluginRenderContext ctx(&buf, cs, 0, 256, nullptr, 0.0, te::TimeRange(), false, false, false, false);
                    voc->applyToBuffer(ctx);
                    float peak = 0.0f;
                    bool finite = true;
                    for (int ch = 0; ch < 2; ++ch)
                        for (int i = 0; i < 256; ++i)
                        {
                            const float x = buf.getSample(ch, i);
                            finite &= std::isfinite(x);
                            peak = juce::jmax(peak, std::abs(x));
                        }
                    expect(finite && peak > 0.001f && peak <= 1.2f, "VocoderEffect mode " + juce::String(mode) + " renders finite audio");
                }
            }
        }

        beginTest("Goblin Quest gamified onboarding advances, skips, and replays from Options");
        {
            Session qs;
            Couch qc(qs);
            const auto tap = [&](Button b) { qc.button(b, true); qc.button(b, false); };
            qc.startQuest();
            expect(qc.isQuestVisible() && qc.onboarding().currentStep() == 0);
            // Step 0: Start playback
            tap(Button::Start);
            expectEquals(qc.onboarding().currentStep(), 1);
            // Step 1: Jam 3 pads
            while (qc.page() != Couch::Page::Jam) tap(Button::RT);
            tap(Button::A); tap(Button::B); tap(Button::X);
            expectEquals(qc.onboarding().currentStep(), 2);
            // Step 2: Roll in Steps
            tap(Button::LT);
            tap(Button::Y);
            expectEquals(qc.onboarding().currentStep(), 3);
            // Step 3: Sculpt in Sound
            tap(Button::RT); tap(Button::RT);
            tap(Button::Down); tap(Button::Right);
            expectEquals(qc.onboarding().currentStep(), 4);
            // Step 4: HUGE in Mix
            tap(Button::RT);
            tap(Button::B);
            expectEquals(qc.onboarding().currentStep(), 5);
            // Step 5: Launch Scene 2 in Scenes
            while (qc.page() != Couch::Page::Scenes) tap(Button::LT);
            tap(Button::Right); tap(Button::A);
            expect(!qc.onboarding().active && qc.onboarding().finishedBanner, "Completing all 6 steps celebrates mastery");
            // Skippable & replayable from Options
            qc.startQuest();
            expect(qc.isQuestVisible());
            qc.skipQuest();
            expect(!qc.isQuestVisible(), "Skip hides Goblin Quest cleanly");
            qs.stop();
        }
    }
};
static VisualsTests visualsTests;

struct TapTempoTests : juce::UnitTest
{
    TapTempoTests() : UnitTest("Tap tempo", "tempo") {}
    void runTest() override
    {
        beginTest("Average four intervals and restart after a pause");
        TapTempo taps;
        expectEquals(taps.tap(0), 0);
        expectEquals(taps.tap(500), 120);
        expectEquals(taps.tap(550), 0);
        expectEquals(taps.tap(1010), 119);
        taps.tap(1500);
        expectEquals(taps.tap(2000), 120);
        expectEquals(taps.tap(2600), 114);
        expectEquals(taps.tap(4000), 0);
        expectEquals(taps.tap(4600), 100);

        beginTest("Y is scoped to the Song tempo row");
        Session s;
        Couch c(s);
        auto press = [&](Button b) { c.button(b, true); c.button(b, false); };
        press(Button::Back);
        press(Button::LT);
        expect(c.hints().front().text == "Tap tempo");
        const auto before = s.getBpm();
        press(Button::Y);
        expectEquals(s.getBpm(), before);
        expect(c.message().contains("Tap Y"));
        press(Button::Right);
        expectEquals(s.getBpm(), before + 1.0);
        press(Button::Down);
        expect(c.hints().front().text != "Tap tempo");
    }
};
static TapTempoTests tapTempoTests;

struct LibraryTests : juce::UnitTest
{
    LibraryTests() : UnitTest("Profile library", "library") {}
    void runTest() override
    {
        beginTest("Create, duplicate, archive and restore within a separate profile");
        Session s;
        Couch c(s);
        auto tap = [&](Button b) { c.button(b, true); c.button(b, false); };
        const auto original = Session::listSongs();
        c.showLibrary();
        tap(Button::Down);
        tap(Button::A);
        tap(Button::Up);
        tap(Button::A);
        expect(s.profileId() > 0);
        tap(Button::A);
        expect(!c.isMenuOpen());
        juce::String error;
        expect(s.save(error), error);
        c.showLibrary();
        expect(Session::listSongs() == original);
        expect(Session::listSongs(s.libraryRoot()).size() == 1);
        beginTest("Rename profile and song with the controller keyboard");
        auto rename = [&]
        {
            tap(Button::Up);
            for (int i = 0; i < 3; ++i) tap(Button::Left);
            tap(Button::A); // clear
            tap(Button::Down);
            for (int i = 0; i < 3; ++i) tap(Button::Right);
            tap(Button::A);
            tap(Button::Y);
            tap(Button::Right);
            tap(Button::A);
            tap(Button::Start);
        };
        const auto folder = s.libraryRoot();
        for (int i = 0; i < 3; ++i) tap(Button::Down);
        tap(Button::A);
        rename();
        expect(c.menuTitle().startsWith("Ab  /"));
        expect(s.libraryRoot() == folder);
        tap(Button::Down);
        tap(Button::A);
        for (int i = 0; i < 3; ++i) tap(Button::Down);
        tap(Button::A);
        rename();
        expectEquals(c.menuTitle(), juce::String("Ab"));
        expect(folder.getChildFile("Ab").isDirectory());
        tap(Button::Up);
        tap(Button::Up);
        tap(Button::Up);
        tap(Button::A);
        expectEquals(s.getName(), juce::String("Ab"));
        c.showLibrary();
        tap(Button::Up);
        tap(Button::A);
        tap(Button::Down);
        tap(Button::A);
        expect(Session::listSongs(s.libraryRoot()).size() == 2);
        tap(Button::Up);
        tap(Button::A);
        tap(Button::Down);
        tap(Button::Down);
        tap(Button::A);
        expect(Session::listSongs(s.libraryRoot()).size() == 1);
        tap(Button::Down);
        tap(Button::Down);
        tap(Button::A);
        tap(Button::Down);
        tap(Button::A);
        tap(Button::A);
        expect(Session::listSongs(s.libraryRoot()).size() == 2);
        tap(Button::B);
        tap(Button::Up);
        tap(Button::A);
        tap(Button::A);
        expect(!c.isMenuOpen());
    }
};
static LibraryTests libraryTests;

struct JoinTests : juce::UnitTest
{
    JoinTests() : UnitTest("Join consecutive scenes", "join") {}
    void runTest() override
    {
        beginTest("Flatten repeats and short parts, preserve pitches and automation, then undo");
        Session s;
        s.edit([](Groove& g)
        {
            g.scenes = {};
            for (int i = 0; i < 4; ++i)
                g.scenes[(size_t) i].patterns[2].add({ 2, 3, 60 + i, 100 });
            g.scenes[0].repeats = 2;
            g.scenes[1].patterns[0].steps = 32;
            g.scenes[1].octaves[2] = 1;
            g.scenes[1].patterns[2].automation["Cutoff"] = std::vector<float>(16, .5f);
        });
        auto before = s.getGroove();
        Couch c(s);
        auto tap = [&](Button b) { c.button(b, true); c.button(b, false); };
        tap(Button::Up);
        tap(Button::A);
        tap(Button::A);
        tap(Button::Up);
        tap(Button::Right);
        tap(Button::A);
        const auto& result = s.getGroove();
        const auto& p = result.scenes[0].patterns[2];
        expectEquals(p.steps, 80);
        expect(p.at(2, 60) && p.at(18, 60) && p.at(34, 73) && p.at(50, 73) && p.at(66, 62));
        expectEquals(p.automated("Cutoff", 50), .5f);
        expect(result.scenes[0].repeats == 1 && result.scenes[1].isEmpty() && result.scenes[2].isEmpty());
        expect(result.scenes[3] == before.scenes[3]);
        expect(s.undo() && s.getGroove() == before);
        beginTest("Reject unsupported joins without partial edits");
        auto g = before;
        g.scenes[1].audioFile = "loop.wav";
        auto unchanged = g;
        expect(g.joinScenes(0, 2).failed() && g == unchanged);
        g = before;
        g.scenes[0].patterns[2].steps = kMaxSteps;
        unchanged = g;
        expect(g.joinScenes(0, 2).failed() && g == unchanged);
    }
};
static JoinTests joinTests;

/** KushTests [category]: all the tests, or one part of them, so parts can run side by side. */
int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc == 3 && juce::String(argv[1]) == "--snapshots")
    {
        auto folder = juce::File::getCurrentWorkingDirectory().getChildFile(argv[2]);
        writeSnapshots(folder);
        return folder.getChildFile("10-slicer.png").getSize() > 0 ? 0 : 1;
    }
    AppIdentity::testRoot() = juce::File::createTempFile("kush-tests");
    AppIdentity::testRoot().createDirectory();
    {
        // Settings outlive a run: start from the defaults, whatever the last one left.
        Session s;
        s.setSetting("KushWizard", "0");
        s.setSetting("KushVisuals", "1");
    }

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
