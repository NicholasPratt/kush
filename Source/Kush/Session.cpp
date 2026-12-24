#include "Session.h"
#include "../Audio/Presets.h"
#include "../Audio/AnalogSynth.h"
#include "../Audio/ChorusEffect.h"
#include "../Audio/DoublerEffect.h"
#include "../Audio/Drive.h"
#include "../Audio/DrumSampler.h"
#include "../Audio/Dynamics.h"
#include "../Audio/KeySampler.h"
#include "../Audio/Pedalboard.h"
#include "../Audio/PitchCorrect.h"
#include "../Audio/ReverbEffect.h"
#include "../Audio/SpringReverb.h"
#include "../Audio/VocoderEffect.h"
#include "../Model/AppIdentity.h"
#include "../Model/TrackPalette.h"

namespace Kush
{
    namespace
    {
        constexpr int kReverbBus = 0, kEchoBus = 1;
        constexpr size_t kUndoSteps = 200;

        void setControl(te::Plugin& plugin, const juce::String& id, float value)
        {
            if (auto* p = plugin.getAutomatableParameterByID(id).get())
                p->setParameter(value, juce::sendNotification);
            else
                jassertfalse;   // a sound names a control its instrument doesn't have
        }

        void setChoice(EffectPlugin& plugin, const juce::String& id, const juce::String& choice)
        {
            for (auto& c : plugin.getControls())
                if (c.param->paramID == id && c.choices.contains(choice))
                    c.param->setParameter((float) c.choices.indexOf(choice), juce::sendNotification);
        }

        float normalised(te::AutomatableParameter* p) { return p->valueRange.convertTo0to1(p->getCurrentValue()); }
        /** Duck: dips a track under the drums. Shallow and quick, since the whole drum track keys it:
            a deep one holds the track down all through the beat, and it leaps out when the drums stop. */
        void setDuck(AudioEngine& engine, int track, CompressorEffect& comp, float amount)
        {
            if (track != 0 && comp.getKeySource() != engine.getAudioTrack(0))
                comp.setKeySource(engine.getAudioTrack(0));
            setControl(comp, "threshold", -18.0f);
            setControl(comp, "ratio", 3.0f);
            setControl(comp, "attack", 2.0f);
            setControl(comp, "release", 100.0f);
            setControl(comp, "keyFilter", 20.0f);
            setControl(comp, "mix", amount);
        }

        constexpr float duckByDefault(int track) { return track == 3 || track == 6 ? 0.45f : 0.3f; }
        const char* const kPumpPreset = "Sidechain Pump";

        void setNormalised(te::AutomatableParameter* p, float v)
        {
            p->setParameter(p->valueRange.convertFrom0to1(juce::jlimit(0.0f, 1.0f, v)), juce::sendNotification);
        }

        juce::String percent(float v) { return juce::String(juce::roundToInt(v * 100.0f)) + "%"; }

        struct VocalPreset
        {
            const char* name;
            float autoAmt, autoSpeed;       // PitchCorrect: 0..1 amount, ms speed (0=hard snap, 80=gentle)
            int airaMode;                   // VocoderEffect::Mode
            float airaMix, airaTone, airaChar;
            float pitchSt, formantSt;       // PitchEffect: semitones, formant shift
            float doublerMix, gateThresh;   // Doubler mix, Gate threshold dB
            float reverbSend, echoSend;
        };

        constexpr VocalPreset kVocalPresets[] {
            { "Studio Clean",     0.30f, 55.0f, VocoderEffect::Vocoder,   0.00f, 0.65f, 0.40f,  0.0f,  0.0f, 0.12f, -44.0f, 0.22f, 0.08f },
            { "Pop Auto-Tune",    0.96f,  2.0f, VocoderEffect::Vocoder,   0.00f, 0.70f, 0.45f,  0.0f,  0.0f, 0.25f, -42.0f, 0.28f, 0.16f },
            { "Robot Vocoder",    0.85f,  4.0f, VocoderEffect::Robot,     0.92f, 0.72f, 0.60f,  0.0f,  0.0f, 0.20f, -42.0f, 0.24f, 0.20f },
            { "Synth Choir",      0.75f, 15.0f, VocoderEffect::Choir,     0.85f, 0.78f, 0.70f,  0.0f,  1.2f, 0.45f, -44.0f, 0.42f, 0.22f },
            { "AIRA Vocoder",     0.65f, 10.0f, VocoderEffect::Vocoder,   0.95f, 0.75f, 0.65f,  0.0f,  0.0f, 0.18f, -42.0f, 0.30f, 0.25f },
            { "AIRA Scatter",     0.80f,  8.0f, VocoderEffect::Scatter,   0.85f, 0.65f, 0.68f,  0.0f,  0.0f, 0.22f, -40.0f, 0.26f, 0.30f },
            { "Megaphone Lo-Fi",  0.20f, 45.0f, VocoderEffect::Megaphone, 0.88f, 0.60f, 0.72f,  0.0f,  0.0f, 0.05f, -38.0f, 0.18f, 0.24f },
            { "Monster Sub",      0.50f, 18.0f, VocoderEffect::SubBass,   0.62f, 0.45f, 0.55f, -5.0f, -4.5f, 0.28f, -40.0f, 0.32f, 0.15f },
        };

        bool isOwnedByRig(const te::Plugin& p)
        {
            return Pedalboard::owns(p) || (bool) p.state["kushVocalStrip"];
        }

        EffectPlugin* vocalStage(AudioEngine& engine, int track, const char* xmlType)
        {
            if (auto* lane = engine.getAudioTrack(track))
                for (auto* p : lane->pluginList)
                    if ((bool) p->state["kushVocalStrip"] && p->getPluginType() == xmlType)
                        return dynamic_cast<EffectPlugin*>(p);
            return nullptr;
        }

        void removeVocalStrip(AudioEngine& engine, int track)
        {
            auto* lane = engine.getAudioTrack(track);
            if (!lane) return;
            std::vector<te::Plugin*> doomed;
            for (auto* p : lane->pluginList)
                if ((bool) p->state["kushVocalStrip"])
                    doomed.push_back(p);
            for (auto* p : doomed)
                p->deleteFromParent();
        }

        int pitchCorrectScaleFor(const Scales::Key& key)
        {
            // PitchCorrectEffect::scaleNames(): 0=Chromatic, 1=Major, 2=Minor, 3=Pentatonic Major, 4=Pentatonic Minor...
            const juce::String name(Scales::all[(size_t) juce::jlimit(0, (int) Scales::all.size() - 1, key.scale)].name);
            if (name.containsIgnoreCase("Major")) return 1;
            return 2; // Minor fits Aeolian, Dorian, Phrygian, Harmonic Minor cleanly
        }

        void syncKeyEffects(AudioEngine& engine, int track, const Scales::Key& key)
        {
            auto* lane = engine.getAudioTrack(track);
            if (!lane) return;
            const int pcScale = pitchCorrectScaleFor(key);
            const bool isMinor = (pcScale != 1);
            for (auto* p : lane->pluginList)
            {
                if (auto* pc = dynamic_cast<PitchCorrectEffect*>(p))
                {
                    if (pc->key)   pc->key->setParameter((float) key.root, juce::dontSendNotification);
                    if (pc->scale) pc->scale->setParameter((float) pcScale, juce::dontSendNotification);
                }
                else if (auto* voc = dynamic_cast<VocoderEffect*>(p))
                {
                    if (voc->key)        voc->key->setParameter((float) key.root, juce::dontSendNotification);
                    if (voc->minorScale) voc->minorScale->setParameter(isMinor ? 1.0f : 0.0f, juce::dontSendNotification);
                }
            }
        }
    }

    Session::Session() { newSong(); }

    Session::~Session()
    {
        if (capture) engine.getDeviceManager().removeAudioCallback(capture.get());
        engine.stop();
    }

    //==============================================================================
    void Session::edit(const std::function<void(Groove&)>& change, bool join, std::optional<double> bpm)
    {
        auto next = groove;
        change(next);
        if (bpm == getBpm()) bpm.reset();
        if (next == groove && !bpm)
            return;
        if (!join || past.empty())
        {
            past.push_back({ groove, bpm ? std::optional<double>(getBpm()) : std::nullopt });
            if (past.size() > kUndoSteps)
                past.erase(past.begin());
        }
        future.clear();
        applyEdit(std::move(next), bpm);
    }

    void Session::applyEdit(Groove next, std::optional<double> bpm)
    {
        groove = std::move(next);
        if (bpm && std::abs(*bpm - getBpm()) >= 1.0e-6)
            return setBpm(*bpm);  // also rebuilds the clips at the new tempo
        changed();
        render(false);
    }

    bool Session::restore(std::vector<HistoryEntry>& from, std::vector<HistoryEntry>& to)
    {
        if (from.empty()) return false;
        auto entry = std::move(from.back());
        from.pop_back();
        to.push_back({ std::move(groove), entry.bpm ? std::optional<double>(getBpm()) : std::nullopt });
        applyEdit(std::move(entry.song), entry.bpm);
        return true;
    }

    bool Session::undo() { return restore(past, future); }
    bool Session::redo() { return restore(future, past); }

    //==============================================================================
    te::TimePosition Session::timeAt(double beat)
    {
        return project.getEdit().tempoSequence.toTime(te::BeatPosition::fromBeats(beat));
    }

    double Session::beatNow() const
    {
        auto* edit = engine.getEdit();
        auto* context = edit->getTransport().getCurrentPlaybackContext();
        const auto time = context != nullptr && isPlaying() ? context->getPosition() : edit->getTransport().getPosition();
        return edit->tempoSequence.toBeats(time).inBeats();
    }

    std::vector<Session::Placed> Session::layout() const
    {
        std::vector<Placed> places;
        if (songMode)
        {
            double beat = 0;
            for (const int s : groove.songOrder())
            {
                const int repeats = groove.scenes[(size_t) s].repeats;
                places.push_back({ s, beat, repeats });
                beat += sceneBeats(s) * repeats;
            }
        }
        else
            for (int s = 0; s < kScenes; ++s)
                places.push_back({ s, (double) s * kSlotBeats, 1 });
        return places;
    }

    void Session::render(bool everything)
    {
        for (int t = 0; t < kTracks; ++t)
        {
            const auto& track = groove.tracks[(size_t) t];
            const bool changedSound = appliedSounds[(size_t) t] != track.sound;
            if (changedSound) applySound(t);
            if (!track.drums && (everything || changedSound || rendered.concertA != groove.concertA))
                if (auto* instrument = engine.getInstrument(t))
                    setControl(*instrument, "concertA", (float) groove.concertA);
            if (everything || changedSound || !(rendered.sceneKey(scene) == groove.sceneKey(scene)))
                syncKeyEffects(engine, t, groove.sceneKey(scene));
        }

        // Each track is named after what plays in it. A second track with the same instrument gets a number.
        juce::StringArray names;
        for (int t = 0; t < kTracks; ++t)
        {
            const auto name = instrumentName(t);
            int same = 1;
            for (auto& earlier : names)
                if (earlier == name) ++same;
            names.add(name);
            const auto label = same > 1 ? name + " " + juce::String(same) : name;
            if (mixer(t).name != label) mixer(t).name = label;
        }

        // Every scene has a clip on every track, even with nothing in it, so writing the first
        // note into one changes a clip's notes and not the shape of what's playing.
        const auto next = layout();
        const bool moved = everything || renderedSong != songMode
            || !std::equal(next.begin(), next.end(), placed.begin(), placed.end(), [](const Placed& a, const Placed& b)
                           { return a.scene == b.scene && a.repeats == b.repeats && juce::exactlyEqual(a.beat, b.beat); });
        placed = next;
        renderedSong = songMode;

        for (auto& place : placed)
        {
            const auto& now = groove.scenes[(size_t) place.scene];
            const auto& was = rendered.scenes[(size_t) place.scene];
            for (int t = 0; t < kTracks; ++t)
                if (moved || groove.swing != rendered.swing || now.steps() != was.steps()
                    || now.octaves[(size_t) t] != was.octaves[(size_t) t]
                    || now.patterns[(size_t) t] != was.patterns[(size_t) t])
                    writeClip(t, place);
        }
        if (moved)   // clips of places that no longer exist
            for (int t = 0; t < kTracks; ++t)
            {
                const auto clips = engine.getAudioTrack(t)->getClips();
                for (int i = clips.size(); --i >= 0;)
                {
                    const int s = clips[i]->state.getProperty("kushScene", -1);
                    if (std::none_of(placed.begin(), placed.end(), [s](const Placed& p) { return p.scene == s; }))
                        clips[i]->removeFromParent();
                }
            }
        bool audioChanged = moved;
        for (int i = 0; i < kScenes; ++i)
        {
            const auto& a = groove.scenes[(size_t) i];
            const auto& b = rendered.scenes[(size_t) i];
            audioChanged |= a.loop(-1) != b.loop(-1) || a.loops != b.loops || a.steps() != b.steps();
        }
        if (audioChanged) renderAudio();
        rendered = groove;
        storeGroove();
        if (queued < 0)
            loopCurrent();
    }

    bool Session::startLoopRecording(int slot, int bars, juce::String& error, int lane, bool overdub)
    {
        if (capture || !juce::isPositiveAndBelow(slot, kScenes)) return false;
        if (lane < -1 || lane >= kTracks) return false;
        const auto& loop = std::as_const(groove.scenes[(size_t) slot]).loop(lane);
        if (overdub)
        {
            if (!loop.layers() || loop.layers() >= 4) { error = "Choose a loop with space for another layer"; return false; }
            bars = loop.loopBars ? loop.loopBars : loop.audioBars;
        }
        captureScene = slot;
        captureLane = lane;
        addingLayer = overdub;
        auto& devices = engine.getDeviceManager();
        auto* device = devices.getCurrentAudioDevice();
        const int inputs = device ? std::min(2, device->getActiveInputChannels().countNumberOfSetBits()) : 0;
        if (!inputs || !device->isPlaying())
        {
            error = "Enable an input in Audio settings first";
            return false;
        }
        const double rate = device->getCurrentSampleRate();
        const int latency = device->getInputLatencyInSamples() + device->getOutputLatencyInSamples();
        if (project.isUntitled() && !save(error)) return false;
        captureBars = juce::jlimit(1, kMaxSteps / kStepsPerBar, bars);
        auto next = std::make_unique<LoopCapture>(juce::roundToInt(rate * 240.0 * captureBars / getBpm()),
                                                  std::max(0, latency), inputs, rate);
        const auto folder = project.getAudioFolder();
        takeFile = folder.getNonexistentChildFile("Scene " + juce::String(slot + 1) + " take", ".wav");
        if (folder.createDirectory().failed() || !next->open(takeFile))
        {
            error = "Cannot create recording in the song folder";
            return false;
        }
        stop();
        launch(slot);
        previousClick = engine.metronomeOn.exchange(true);
        const bool oldCount = engine.playbackCountInOn.exchange(true);
        play();
        engine.playbackCountInOn = oldCount;
        auto& transport = project.getEdit().getTransport();
        next->countingIn = [&transport] { return std::isfinite(transport.getPlaybackCountInEndSeconds()); };
        capture = std::move(next);
        devices.addAudioCallback(capture.get());
        return true;
    }

    juce::String Session::finishLoopRecording(bool cancel)
    {
        if (!capture) return {};
        auto& devices = engine.getDeviceManager();
        // removeAudioCallback also calls audioDeviceStopped, so snapshot the device status first.
        const bool failed = capture->failed.load();
        devices.removeAudioCallback(capture.get());
        const int frames = capture->written.load();
        const int total = capture->total;
        capture.reset(); // flush and close before the engine opens the WAV
        engine.metronomeOn = previousClick;
        stop();
        if (cancel || !frames || failed)
        {
            takeFile.deleteFile();
            return failed ? "Audio input interrupted. Take discarded" : "Recording cancelled";
        }
        juce::WavAudioFormat wav;
        auto stream = takeFile.createInputStream();
        std::unique_ptr<juce::AudioFormatReader> reader(stream ? wav.createReaderFor(stream.release(), true) : nullptr);
        if (!reader || reader->lengthInSamples != frames)
            return "Incomplete recording. Previous loop kept";
        const int bars = juce::jlimit(1, captureBars, (int) std::ceil((double) frames * captureBars / total));
        edit([&](Groove& g)
        {
            auto& slot = g.scenes[(size_t) captureScene].loop(captureLane);
            if (addingLayer)
                slot.overdubs[(size_t) slot.layers() - 1] = takeFile.getFileName();
            else
            {
                slot = {};
                slot.audioFile = takeFile.getFileName();
                slot.audioBars = slot.loopBars = bars;
            }
        });
        play();
        return "Recorded " + juce::String(bars) + (bars == 1 ? " bar" : " bars");
    }

    bool Session::importLoop(int slotIndex, const juce::File& file, juce::String& error, int lane)
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
        if (!reader || reader->lengthInSamples <= 0 || reader->sampleRate <= 0)
        {
            error = "Cannot read audio";
            return false;
        }
        if (!juce::isPositiveAndBelow(slotIndex, kScenes) || lane < -1 || lane >= kTracks) return false;
        if (project.isUntitled() && !save(error)) return false;
        const auto folder = project.getAudioFolder();
        auto target = folder.getNonexistentChildFile(file.getFileNameWithoutExtension(), file.getFileExtension());
        if (!folder.createDirectory().wasOk() || !file.copyFileTo(target))
        {
            error = "Cannot copy audio into the song";
            return false;
        }
        const int bars = juce::jlimit(1, kMaxSteps / kStepsPerBar,
            (int) std::ceil(reader->lengthInSamples / reader->sampleRate * getBpm() / 240.0));
        edit([&](Groove& g)
        {
            auto& slot = g.scenes[(size_t) slotIndex].loop(lane);
            slot = {};
            slot.audioFile = target.getFileName();
            slot.audioBars = slot.loopBars = bars;
        });
        return true;
    }

    void Session::renderAudio()
    {
        auto& edit = project.getEdit();
        te::AudioTrack* lane = nullptr;
        for (auto* track : te::getAudioTracks(edit))
            if ((bool) track->state["kushLooper"]) lane = track;
        if (lane)
        {
            const auto clips = lane->getClips();
            for (int i = clips.size(); --i >= 0;) clips[i]->removeFromParent();
        }
        for (int t = 0; t < kTracks; ++t)
        {
            auto clips = engine.getAudioTrack(t)->getClips();
            for (auto* clip : clips)
                if ((bool) clip->state["kushLayer"]) clip->removeFromParent();
        }
        for (auto place : placed)
        for (int t = -1; t < kTracks; ++t)
        {
            const auto& slot = std::as_const(groove.scenes[(size_t) place.scene]).loop(t);
            if (!slot.layers()) continue;
            if (t < 0 && !lane)
            {
                lane = edit.insertNewAudioTrack(te::TrackInsertPoint::getEndOfTracks(edit), nullptr, false).get();
                if (!lane) return;
                lane->state.setProperty("kushLooper", true, nullptr);
                lane->setName("Looper");
            }
            auto* destination = t < 0 ? lane : engine.getAudioTrack(t);
            for (int layer = 0; layer < slot.layers(); ++layer)
            {
                const auto& name = layer ? slot.overdubs[(size_t) layer - 1] : slot.audioFile;
                if (slot.muted[(size_t) layer] || name.isEmpty() || name.containsAnyOf("/\\:")) continue;
                const auto file = project.getAudioFolder().getChildFile(name);
                if (!file.existsAsFile()) continue;
                const double end = place.beat + sceneBeats(place.scene) * place.repeats;
                const double stride = slot.loopBars ? slot.loopBars * 4.0 : end - place.beat;
                // Explicit boundaries leave silence after a short file until the next downbeat.
                for (double beat = place.beat; beat < end; beat += stride)
                {
                    const te::ClipPosition range { { timeAt(beat), timeAt(std::min(end, beat + stride)) }, {} };
                    if (auto clip = destination->insertWaveClip(file.getFileNameWithoutExtension(), file, range, false))
                    {
                        clip->getSourceFileReference().setToFile(file, te::SourceFileReference::PathStyle::chooseBest, false);
                        clip->setAutoTempo(false);
                        clip->state.setProperty("kushLayer", true, nullptr);
                        clip->setGainDB(0);
                    }
                }
            }
        }
    }

    void Session::auditionScene(std::optional<Scene> candidate)
    {
        if (!candidate && !audition) return;
        audition = std::move(candidate);
        for (const auto& place : placed)
            if (place.scene == scene)
                for (int t = 0; t < kTracks; ++t) writeClip(t, place);
        loopCurrent();
    }

    void Session::writeClip(int trackIndex, const Placed& place)
    {
        auto* track = engine.getAudioTrack(trackIndex);
        const double beats = sceneBeats(place.scene);
        const te::TimeRange range { timeAt(place.beat), timeAt(place.beat + beats * place.repeats) };

        te::MidiClip* clip = nullptr;
        for (auto* c : track->getClips())
            if ((int) c->state.getProperty("kushScene", -1) == place.scene)
                clip = dynamic_cast<te::MidiClip*>(c);
        if (clip == nullptr)
        {
            clip = track->insertMIDIClip("Scene " + juce::String(place.scene + 1), range, nullptr).get();
            if (clip == nullptr)
                return;
            clip->state.setProperty("kushScene", place.scene, nullptr);
        }
        else if (clip->getPosition().time != range)
            clip->setPosition({ range, {} });

        auto& sequence = clip->getSequence();
        sequence.clear(nullptr);
        if (groove.tracks[(size_t) trackIndex].module() == Module::Looper) return;
        const auto& pattern = playingScene(place.scene).patterns[(size_t) trackIndex];
        if (pattern.notes.empty())
            return;
        const int sceneSteps = playingScene(place.scene).steps(), total = sceneSteps * place.repeats;
        const int swing = groove.swing > 0 ? groove.swing : pattern.feel;
        const auto late = [swing](int step) { return (step & 1) != 0 ? swing / 200.0 : 0.0; };
        for (int offset = 0; offset < total; offset += pattern.steps)
            for (auto& n : pattern.notes)
            {
                const int step = offset + n.step;
                if (step >= total)
                    break;
                const int sceneEnd = (step / sceneSteps + 1) * sceneSteps;
                const int end = std::min(step + n.length, sceneEnd);
                // Let go just before the next note, so repeated notes sound again.
                const double start = step + late(step), length = std::max(0.25, end + (end < sceneEnd ? late(end) : 0.0) - start - 0.05);
                sequence.addNote(playingScene(place.scene).playbackPitch(trackIndex, n.pitch), te::BeatPosition::fromBeats(start / kStepsPerBeat),
                                 te::BeatDuration::fromBeats(length / kStepsPerBeat), n.velocity, 0, nullptr);
            }
    }

    void Session::storeGroove()
    {
        auto& state = project.getEdit().state;
        state.removeChild(state.getChildWithName(Groove::treeType), nullptr);
        state.appendChild(groove.toTree(), nullptr);
    }

    //==============================================================================
    void Session::loopCurrent()
    {
        double from = scene * kSlotBeats, to = from + sceneBeats(scene);
        if (songMode)
        {
            from = 0;
            to = 0;
            for (auto& p : placed)
                to = std::max(to, p.beat + sceneBeats(p.scene) * p.repeats);
            if (to <= 0)
                to = 4;
        }
        engine.punchIn = engine.toSamples(timeAt(from));
        engine.punchOut = engine.toSamples(timeAt(to));
        engine.loopOn = true;
        engine.syncNow();
        const double now = beatNow();
        if (!isPlaying())
            engine.setPosition(engine.punchIn.load());
        else if (now >= to || now < from - 0.01)   // the scene got shorter than where it's playing
            engine.setPosition(engine.toSamples(timeAt(from + std::fmod(std::max(0.0, now - from), to - from))));
    }

    void Session::play()
    {
        if (isPlaying())
            return;
        loopCurrent();
        engine.play();
        wantsToPlay = true;
    }

    void Session::stop()
    {
        wantsToPlay = false;
        engine.stop();
        engine.allNotesOff();
        if (queued >= 0)
            scene = std::exchange(queued, -1);
        loopCurrent();
    }

    void Session::launch(int newScene)
    {
        newScene = juce::jlimit(0, kScenes - 1, newScene);
        if (!isPlaying() || songMode)
        {
            const bool wasPlaying = isPlaying();
            if (wasPlaying)
                stop();
            scene = newScene;
            if (songMode)
            {
                songMode = false;
                render(true);
            }
            loopCurrent();
            if (wasPlaying)
                play();
            return;
        }
        if (newScene == scene && queued < 0)
            return;

        // Playback runs on past the loop and the engine jumps at the bar line, on the audio thread.
        const double now = beatNow(), start = scene * kSlotBeats, end = start + sceneBeats(scene);
        jumpBeat = std::min(end, start + (std::floor((now - start) / 4.0) + 1.0) * 4.0);
        queued = newScene;
        engine.loopOn = false;
        engine.syncNow();
        project.getEdit().getTransport().setPosition(timeAt(newScene * kSlotBeats), timeAt(jumpBeat));
    }

    void Session::tick()
    {
        // The engine stops when audio or MIDI devices change (headphones, a new keyboard). Carry on.
        if (const auto now = juce::Time::getMillisecondCounter(); isPlaying() || !wantsToPlay)
            resumeAt = now + 300;
        else if (now >= resumeAt)
        {
            resumeAt = now + 300;
            if (queued >= 0)
                scene = std::exchange(queued, -1);
            play();
        }
        if (queued < 0)
            return;
        const double now = beatNow(), start = queued * kSlotBeats;
        const bool arrived = now >= start && now < start + kSlotBeats && !(queued == scene && now >= jumpBeat - 0.25 && jumpBeat < start + kSlotBeats);
        const bool missed = now > jumpBeat + 0.3 && now < scene * kSlotBeats + kSlotBeats && queued != scene;
        if (!arrived && !missed && isPlaying())
            return;
        scene = std::exchange(queued, -1);
        loopCurrent();   // also moves the playhead there, if the jump was missed
    }

    void Session::setSongMode(bool song)
    {
        if (songMode == song)
            return;
        const bool wasPlaying = isPlaying();
        stop();
        songMode = song;
        render(true);
        if (wasPlaying)
            play();
    }

    Session::Position Session::position() const
    {
        if (!isPlaying())
            return { scene, -1, -1, 0 };
        const double now = beatNow();
        for (auto& p : placed)
        {
            const double beats = sceneBeats(p.scene);
            if (now >= p.beat && now < p.beat + beats * p.repeats && (songMode || p.scene == scene))
                return { p.scene, std::fmod(now - p.beat, beats) * kStepsPerBeat,
                         (now - p.beat) * kStepsPerBeat, p.repeats - (int) ((now - p.beat) / beats) };
        }
        return { scene, 0, 0, 0 };
    }

    void Session::previewBpm(double bpm)
    {
        bpm = juce::jlimit(60.0, 200.0, bpm);
        if (std::abs(bpm - getBpm()) < 1.0e-6)
            return;
        engine.bpm = bpm;
        for (int t = 0; t < kTracks; ++t)
        {
            if (auto* drums = dynamic_cast<DrumSampler*>(engine.getInstrument(t)))
            {
                const auto fk = drums->getFactoryKit();
                if (DrumSampler::isBuiltInBreak(fk))
                {
                    const float tune = juce::jlimit(-12.f, 12.f, (float) (12.0 * std::log2(bpm / DrumSampler::nativeBreakBpm(fk))));
                    for (auto& pad : drums->pads)
                        pad.tune->setParameter(tune, juce::sendNotification);
                }
            }
        }
        engine.syncNow();
        loopCurrent();
    }

    void Session::applySends(const std::array<float, kTracks>& reverb, const std::array<float, kTracks>& echo)
    {
        for (int t = 0; t < kTracks; ++t)
        {
            mixer(t).sendLevels[(size_t) kReverbBus] = juce::jlimit(0.0f, 1.0f, reverb[(size_t) t]);
            mixer(t).sendLevels[(size_t) kEchoBus] = juce::jlimit(0.0f, 1.0f, echo[(size_t) t]);
        }
        engine.syncNow();
    }

    void Session::setBpm(double bpm)
    {
        bpm = juce::jlimit(60.0, 200.0, bpm);
        if (std::abs(bpm - getBpm()) < 1.0e-6)
            return;
        engine.bpm = bpm;
        for (int t = 0; t < kTracks; ++t)
        {
            if (auto* drums = dynamic_cast<DrumSampler*>(engine.getInstrument(t)))
            {
                const auto fk = drums->getFactoryKit();
                if (DrumSampler::isBuiltInBreak(fk))
                {
                    const float tune = juce::jlimit(-12.f, 12.f, (float) (12.0 * std::log2(bpm / DrumSampler::nativeBreakBpm(fk))));
                    for (auto& pad : drums->pads)
                        pad.tune->setParameter(tune, juce::sendNotification);
                }
            }
        }
        engine.syncNow();
        changed();
        render(true);
    }

    //==============================================================================
    void Session::noteOn(int track, int pitch, int velocity)
    {
        engine.getAudioTrack(track)->injectLiveMidiMessage(juce::MidiMessage::noteOn(1, pitch, (juce::uint8) velocity), {});
    }

    void Session::noteOff(int track, int pitch)
    {
        engine.getAudioTrack(track)->injectLiveMidiMessage(juce::MidiMessage::noteOff(1, pitch), {});
    }

    bool Session::hugeEnabled() const
    {
        if (auto* limiter = dynamic_cast<LimiterEffect*>(insert(AudioEngine::kMasterBus, LimiterEffect::xmlTypeName)))
            return limiter->huge->getCurrentValue() > .5f;
        return false;
    }

    void Session::toggleHuge()
    {
        if (auto* limiter = ensureInsert(AudioEngine::kMasterBus, LimiterEffect::xmlTypeName))
        {
            setControl(*limiter, "huge", hugeEnabled() ? 0.f : 1.f);
            changed();
        }
    }

    void Session::setSound(int track, const Sound& sound)
    {
        edit([&](Groove& g)
        {
            g.switchModule(track, sound.drums ? Module::Drums : Module::Instrument);
            g.tracks[(size_t) track].sound = sound.name;
        });
    }

    juce::StringArray Session::looperPresets(LooperRig rig)
    {
        switch (rig)
        {
            case LooperRig::Guitar: return Pedalboard::presets(Pedalboard::Kind::Guitar);
            case LooperRig::Bass:   return Pedalboard::presets(Pedalboard::Kind::Bass);
            case LooperRig::Vocal:
            {
                juce::StringArray names;
                for (const auto& p : kVocalPresets) names.add(p.name);
                return names;
            }
            case LooperRig::Clean:
            default: return {};
        }
    }

    int Session::looperPresetIndex(int track) const
    {
        const auto& ts = groove.tracks[(size_t) juce::jlimit(0, kTracks - 1, track)];
        const auto list = looperPresets(ts.looperRig());
        const int idx = list.indexOf(ts.looperPreset());
        return idx >= 0 ? idx : 0;
    }

    void Session::setLooperRig(int track, LooperRig rig)
    {
        if (!juce::isPositiveAndBelow(track, kTracks)) return;
        const auto presets = looperPresets(rig);
        juce::String soundName = "Looper";
        if (rig == LooperRig::Guitar) soundName = "Guitar: " + (presets.isEmpty() ? juce::String("Rock / Porch Light Clean") : presets[0]);
        else if (rig == LooperRig::Bass) soundName = "Bass: " + (presets.isEmpty() ? juce::String("Rock / Pocket Fingerstyle") : presets[0]);
        else if (rig == LooperRig::Vocal) soundName = "Vocal: " + (presets.isEmpty() ? juce::String("Studio Clean") : presets[0]);
        edit([&](Groove& g)
        {
            g.switchModule(track, Module::Looper);
            g.tracks[(size_t) track].sound = soundName;
        });
    }

    void Session::setLooperPreset(int track, int presetIndex)
    {
        if (!juce::isPositiveAndBelow(track, kTracks)) return;
        const auto rig = looperRig(track);
        const auto presets = looperPresets(rig);
        if (presets.isEmpty()) return;
        const int idx = ((presetIndex % presets.size()) + presets.size()) % presets.size();
        const juce::String prefix = rig == LooperRig::Guitar ? "Guitar: " : rig == LooperRig::Bass ? "Bass: " : "Vocal: ";
        edit([&](Groove& g)
        {
            g.tracks[(size_t) track].sound = prefix + presets[idx];
        });
    }

    void Session::stepLooperPreset(int track, int direction)
    {
        setLooperPreset(track, looperPresetIndex(track) + direction);
    }

    juce::String Session::instrumentName(int track) const
    {
        const auto& wanted = groove.tracks[(size_t) track];
        switch (wanted.module())
        {
            case Module::Looper:
                switch (wanted.looperRig())
                {
                    case LooperRig::Guitar: return "Guitar";
                    case LooperRig::Bass:   return "Bass";
                    case LooperRig::Vocal:  return "Vocal";
                    case LooperRig::Clean:  return "Looper";
                }
                return "Looper";
            case Module::Slicer: return "Slicer";
            case Module::Instrument:
            case Module::Drums: break;
        }
        if (const auto* sound = findSound(wanted.sound))
            return engineOf(*sound);
        return wanted.drums ? "Drum Kit" : "Analog";
    }

    void Session::applySound(int track)
    {
        auto& wanted = groove.tracks[(size_t) track];
        if (wanted.module() == Module::Looper)
        {
            const auto rig = wanted.looperRig();
            engine.removeInstrument(track);
            if (rig == LooperRig::Guitar || rig == LooperRig::Bass)
            {
                removeVocalStrip(engine, track);
                engine.setTrackMidi(track, false);
                const auto kind = rig == LooperRig::Guitar ? Pedalboard::Kind::Guitar : Pedalboard::Kind::Bass;
                if (Pedalboard::configure(engine, track, kind))
                    Pedalboard::recall(engine, track, looperPresetIndex(track));
            }
            else if (rig == LooperRig::Vocal)
            {
                if (Pedalboard::kind(engine, track) != Pedalboard::Kind::None)
                    Pedalboard::remove(engine, track);
                engine.setTrackMidi(track, false);
                const auto ensureVocal = [&](const char* type) -> EffectPlugin*
                {
                    if (auto* existing = vocalStage(engine, track, type))
                        return existing;
                    auto& editRef = *engine.getEdit();
                    juce::ValueTree state(te::IDs::PLUGIN);
                    state.setProperty(te::IDs::type, type, nullptr);
                    state.setProperty("kushVocalStrip", true, nullptr);
                    if (auto ptr = editRef.getPluginCache().createNewPlugin(state))
                    {
                        if (auto* fx = dynamic_cast<EffectPlugin*>(ptr.get()))
                        {
                            fx->setTempo(engine.bpm.load());
                            auto* lane = engine.getAudioTrack(track);
                            lane->pluginList.insertPlugin(ptr, 0, nullptr);
                            return fx;
                        }
                    }
                    return nullptr;
                };
                // Insert in reverse order at index 0 so signal flows: Gate -> PitchCorrect -> Vocoder -> Pitch -> Doubler
                auto* dbl  = ensureVocal(DoublerEffect::xmlTypeName);
                auto* pit  = ensureVocal(PitchEffect::xmlTypeName);
                auto* voc  = ensureVocal(VocoderEffect::xmlTypeName);
                auto* autoP = ensureVocal(PitchCorrectEffect::xmlTypeName);
                auto* gate = ensureVocal(GateEffect::xmlTypeName);

                const auto& vp = kVocalPresets[(size_t) juce::jlimit(0, (int) std::size(kVocalPresets) - 1, looperPresetIndex(track))];
                if (gate)
                {
                    setControl(*gate, "threshold", vp.gateThresh);
                    setControl(*gate, "floor", -36.0f);
                }
                if (autoP)
                {
                    setControl(*autoP, "amount", vp.autoAmt);
                    setControl(*autoP, "speed", vp.autoSpeed);
                }
                if (voc)
                {
                    setControl(*voc, "mode", (float) vp.airaMode);
                    setControl(*voc, "mix", vp.airaMix);
                    setControl(*voc, "tone", vp.airaTone);
                    setControl(*voc, "character", vp.airaChar);
                }
                if (pit)
                {
                    setControl(*pit, "pitch", vp.pitchSt);
                    setControl(*pit, "formant", vp.formantSt);
                    setControl(*pit, "mix", (std::abs(vp.pitchSt) > 0.1f || std::abs(vp.formantSt) > 0.1f) ? 1.0f : 0.0f);
                }
                if (dbl)
                {
                    setControl(*dbl, "mix", vp.doublerMix);
                }
                mixer(track).sendLevels[(size_t) kReverbBus] = vp.reverbSend;
                mixer(track).sendLevels[(size_t) kEchoBus]   = vp.echoSend;
                syncKeyEffects(engine, track, groove.sceneKey(scene));
            }
            else
            {
                if (Pedalboard::kind(engine, track) != Pedalboard::Kind::None)
                    Pedalboard::remove(engine, track);
                removeVocalStrip(engine, track);
            }
            appliedSounds[(size_t) track] = wanted.sound;
            return;
        }
        // Switching back to a MIDI/instrument/drum track: clear any Pedalboard or Vocal strip cleanly
        if (Pedalboard::kind(engine, track) != Pedalboard::Kind::None)
            Pedalboard::remove(engine, track);
        removeVocalStrip(engine, track);
        if (!engine.isTrackMidi(track))
            engine.setTrackMidi(track, true);
        const auto* sound = findSound(wanted.sound);
        if (sound == nullptr)   // from a newer Kush
            sound = findSound(wanted.drums ? "Warehouse Kit" : "Acid Drip");

        auto* plugin = dynamic_cast<EffectPlugin*>(engine.getInstrument(track));
        if (plugin == nullptr || plugin->getPluginType() != sound->instrument)
        {
            juce::String error;
            plugin = dynamic_cast<EffectPlugin*>(engine.setInstrument(track, sound->instrument, error));
            if (plugin == nullptr)
                return;
        }
        if (auto* drums = dynamic_cast<DrumSampler*>(plugin))
        {
            const auto kit = sound->builtInBreak > 0
                ? static_cast<DrumSampler::FactoryKit>((int) DrumSampler::FactoryKit::amenBreak + sound->builtInBreak - 1)
                : sound->acoustic ? DrumSampler::FactoryKit::acoustic : DrumSampler::FactoryKit::electronic;
            if (sound->category == "Break slicer")
            {
                const auto folder = exportsFolder().getChildFile("Slices").getChildFile(wanted.sound);
                drums->loadFactoryKit(DrumSampler::FactoryKit::empty);
                for (int pad = 0; pad < kDrumRows; ++pad)
                {
                    juce::String error;
                    if (!drums->loadPad(pad, folder.getChildFile(juce::String(pad) + ".wav"), error))
                        return;
                }
            }
            else if (wanted.sound == "Break empty")
                drums->loadFactoryKit(DrumSampler::FactoryKit::empty);
            else if (drums->getFactoryKit() != kit)
                drums->loadFactoryKit(kit);
        }
        for (auto& c : plugin->getControls())
            c.param->setParameter(c.value->getDefault(), juce::sendNotification);
        for (auto& [id, value] : sound->controls)
            setControl(*plugin, id, value);
        if (sound->builtInBreak > 0)
        {
            auto* drums = static_cast<DrumSampler*>(plugin);
            const auto kit = static_cast<DrumSampler::FactoryKit>((int) DrumSampler::FactoryKit::amenBreak + sound->builtInBreak - 1);
            const double nativeBpm = DrumSampler::nativeBreakBpm(kit);
            const float tune = juce::jlimit(-12.f, 12.f, (float) (12.0 * std::log2(getBpm() / nativeBpm)));
            for (auto& pad : drums->pads)
            {
                pad.tune->setParameter(tune, juce::sendNotification);
                pad.choke->setParameter(1.f, juce::sendNotification);
            }
        }
        else if (sound->category == "Break slicer")
        {
            auto* drums = static_cast<DrumSampler*>(plugin);
            const auto settings = exportsFolder().getChildFile("Slices").getChildFile(wanted.sound).getChildFile("playback.txt");
            const auto values = juce::StringArray::fromLines(settings.loadFileAsString());
            const bool configured = values.size() >= 3 && values[0].getDoubleValue() > 0;
            const auto seconds = configured ? values[0].getDoubleValue() : drums->getPadSample(0)->lengthSeconds();
            const int pitch = configured ? values[1].getIntValue() : 0;
            const auto tune = juce::jlimit(-24.f, 24.f, (float) (12 * std::log2(seconds * getBpm() / 15) + pitch));
            for (auto& pad : drums->pads)
            {
                pad.tune->setParameter(tune, juce::sendNotification);
                pad.choke->setParameter(configured && values[2] == "poly" ? 0.f : 1.f, juce::sendNotification);
            }
        }
        appliedSounds[(size_t) track] = wanted.sound;
    }

    EffectPlugin* Session::insert(int track, const char* type) const
    {
        for (auto* p : engine.getInserts(track))
            if (!isOwnedByRig(*p) && p->getPluginType() == type)
                return dynamic_cast<EffectPlugin*>(p);
        return nullptr;
    }

    EffectPlugin* Session::ensureInsert(int track, const char* type)
    {
        if (auto* existing = insert(track, type))
            return existing;
        juce::String error;
        auto* added = dynamic_cast<EffectPlugin*>(engine.addEffect(track, type, error));
        jassert(added != nullptr);
        return added;
    }

    std::vector<Session::Macro> Session::drumMix(int track, int row)
    {
        std::vector<Macro> result;
        if (!juce::isPositiveAndBelow(row, kDrumRows)) return result;
        if (auto* kit = dynamic_cast<DrumSampler*>(engine.getInstrument(track)))
        {
            auto& pad = kit->pads[(size_t) row];
            auto add = [&](const char* name, te::AutomatableParameter* p)
            {
                result.push_back({ name, [p] { return normalised(p); },
                    [this, p](float v) { setNormalised(p, juce::jlimit(0.f, 1.f, v)); changed(); },
                    [p] { return p->getCurrentValueAsStringWithLabel(); } });
            };
            add("Level", pad.level);
            add("Pan", pad.pan);
            add("Reverb", pad.sends[0]);
            add("Delay", pad.sends[1]);
            add("Distortion", pad.distortion);
        }
        return result;
    }

    std::vector<Session::Macro> Session::getMacros(int track, int drumRow, bool deep)
    {
        std::vector<Macro> macros;
        auto* plugin = engine.getInstrument(track);
        const auto add = [&](const char* name, te::AutomatableParameter* p)
        {
            const auto range = p->valueRange;
            const float span = range.end - range.start;
            // Switches and lists step a whole choice at a time.
            const float step = range.interval >= 1.f && span > 0 && span <= 16 ? 1.f / span : .04f;
            macros.push_back({ name, [p] { return normalised(p); },
                               [this, p](float v) { setNormalised(p, v); changed(); },
                               [p] { return p->getCurrentValueAsStringWithLabel(); }, step });
        };
        if (auto* synth = dynamic_cast<AnalogSynth*>(plugin))
        {
            const int mode = juce::roundToInt(synth->pocketMode->getCurrentValue());
            add("Brightness", synth->cutoff);
            add("Bite", synth->resonance);
            // What the engine's depth and character controls do, by engine (PocketFM::Mode).
            static const char* depthNames[] { "Punch", "FM Depth", "Fullness", "Wobble", "Detune", "Motion", "Octaves", "Ring",
                                              "Siren Sweep", "Env Mod", "Growl", "Texture", "Formant" };
            static const char* characterNames[] { "", "Algorithm", "Shimmer", "", "Width", "Sub", "Ensemble", "Pick",
                                                  "Circuit", "Saw / Sq", "Topology", "Voicing", "Voice Type" };
            const int kind = juce::jlimit(0, 12, mode);
            add(depthNames[kind], synth->envAmount);
            if (kind == PocketFM::FM)
            {
                add("Algorithm", synth->character);
                auto* algo = synth->character;
                macros.back().text = [algo]
                {
                    const float c = algo->getCurrentValue();
                    if (c < 0.25f) return juce::String("TX81Z Bass");
                    if (c < 0.50f) return juce::String("DX7 Tines");
                    if (c < 0.75f) return juce::String("Bells / Organ");
                    return juce::String("Brass / Synth");
                };
                add("Ratio", synth->fmRatio);
            }
            else if (kind == PocketFM::DubSiren)
            {
                add("Circuit", synth->character);
                auto* ch = synth->character;
                macros.back().text = [ch]
                {
                    const float c = ch->getCurrentValue();
                    if (c < 0.25f) return juce::String("NJD Square");
                    if (c < 0.50f) return juce::String("Lickshot Laser");
                    if (c < 0.75f) return juce::String("Space Wailer");
                    return juce::String("Sound Klaxon");
                };
                add("LFO Rate", synth->fmRatio);
            }
            else if (kind == PocketFM::Acid303)
            {
                add("Saw / Sq", synth->character);
                add("Slide", synth->fmRatio);
            }
            else if (kind == PocketFM::ReeseHoover)
            {
                add("Topology", synth->character);
                auto* ch = synth->character;
                macros.back().text = [ch]
                {
                    const float c = ch->getCurrentValue();
                    if (c < 0.25f) return juce::String("Neuro Reese");
                    if (c < 0.50f) return juce::String("Mentasm Hoover");
                    if (c < 0.75f) return juce::String("Rave Chord");
                    return c >= 0.88f ? juce::String("Log Drum") : juce::String("808 Sub");
                };
            }
            else if (kind == PocketFM::ChipLofi)
            {
                add("Voicing", synth->character);
                auto* ch = synth->character;
                macros.back().text = [ch]
                {
                    const float c = ch->getCurrentValue();
                    if (c < 0.25f) return juce::String("NES Pulse Arp");
                    if (c < 0.50f) return juce::String("Grime Eski");
                    if (c < 0.75f) return juce::String("Lo-Fi Tape");
                    return juce::String("Bubble Organ");
                };
                add("Rate / Speed", synth->fmRatio);
            }
            else if (kind == PocketFM::Vocal)
            {
                add("Voice Type", synth->character);
                auto* ch = synth->character;
                macros.back().text = [ch]
                {
                    const float c = ch->getCurrentValue();
                    if (c < 0.25f) return juce::String("Vocal Chops");
                    if (c < 0.50f) return juce::String("Dream Choir");
                    if (c < 0.75f) return juce::String("Funk Talkbox");
                    return juce::String("SAM Robot");
                };
                add("Throat / Rate", synth->fmRatio);
            }
            else if (kind >= PocketFM::SuperSaw)
                add(characterNames[kind], synth->character);
            else if (mode == 3)
            {
                add("Wub speed", synth->character);
                auto* speed = synth->character;
                macros.back().text = [speed]
                {
                    static const char* labels[] { "4 beats", "2 beats", "1 beat", "2/3 beat", "1/2 beat", "1/3 beat", "1/4 beat", "1/6 beat", "1/8 beat" };
                    return juce::String(labels[PocketFM::Synth::speedIndex(speed->getCurrentValue())]);
                };
                macros.back().step = .125f;
            }
            else if (mode == 2) add("Shimmer", synth->character);
            else add("Slide", synth->glide);
            add("Fade in", synth->attack);
            add("Fade down", synth->decay);
            add("Hold level", synth->sustain);
            add("Fade out", synth->release);
            add("Pump", synth->pump);
            add("Pump rate", synth->pumpRate);
            if (deep && kind == 0)
            {
                // The analog voice itself: oscillators, filter, modulation and chorus.
                add("Saw", synth->saw);
                add("Pulse", synth->pulse);
                add("Pulse width", synth->pwm);
                add("PWM source", synth->pwmSource);
                add("Sub", synth->sub);
                add("Noise", synth->noise);
                add("Range", synth->range);
                add("Low cut", synth->hpf);
                add("Key follow", synth->keyFollow);
                add("Invert env", synth->envInvert);
                add("Filter LFO", synth->lfoAmount);
                add("Vibrato", synth->lfoPitch);
                add("LFO rate", synth->lfoRate);
                add("LFO delay", synth->lfoDelay);
                add("LFO shape", synth->lfoShape);
                add("Voices", synth->voiceMode);
                add("Chorus", synth->chorus);
                add("Env type", synth->envModel);
                add("Hiss & hum", synth->analog);
            }
            else if (deep)
                add("Volume", synth->volume);   // the Pocket engines' own shape is already above
        }
        else if (auto* drums = dynamic_cast<DrumSampler*>(plugin))
        {
            auto& pad = drums->pads[(size_t) juce::jlimit(0, kDrumRows - 1, drumRow)];
            add("Pitch", pad.tune);
            add("Length", pad.decay);
            if (drums->synthesis->getCurrentValue() > .5f)
            {
                add("Bounce", pad.bend);
                add("Clang", pad.metal);
            }
            add("Tone", pad.tone);
            add("Distortion", pad.distortion);
            add("Level", pad.level);
            add("Pan", pad.pan);
            if (deep)
            {
                // The pad's own mix and shape: its channel in the drum mixer, or one slice of a break.
                add("Attack", pad.attack);
                add("Choke", pad.choke);
                add("Reverb send", pad.sends[0]);
                add("Echo send", pad.sends[1]);
            }
            for (auto& m : macros) m.perPad = true;
            if (deep)
            {
                add("Kit volume", drums->volume);
                add("Touch", drums->velocity);
            }
        }
        else if (auto* keys = dynamic_cast<KeySampler*>(plugin))
        {
            add("Tone", keys->tone);
            add("Attack", keys->attack);
            add("Decay", keys->decay);
            add("Sustain", keys->sustain);
            add("Release", keys->release);
            if (deep)
            {
                add("Fine tune", keys->fine);
                add("Start", keys->start);
                add("Loop", keys->loop);
                add("Loop start", keys->loopStart);
                add("Touch", keys->velocity);
                add("Volume", keys->volume);
            }
        }
        else if (groove.tracks[(size_t) track].module() == Module::Looper)
        {
            const auto rig = looperRig(track);
            if (rig == LooperRig::Guitar || rig == LooperRig::Bass)
            {
                const auto chain = Pedalboard::pedals(engine, track);
                const auto addPedal = [&](const char* label, EffectPlugin* fx, const char* paramId)
                {
                    if (!fx) return;
                    if (auto* p = fx->getAutomatableParameterByID(paramId).get())
                        add(label, p);
                };
                addPedal("Wah",        chain[0], "mix");
                addPedal("Comp",       chain[1], "ratio");
                addPedal("Drive",      chain[2], "drive");
                addPedal("Tone",       chain[2], "tone");
                addPedal("Mod",        chain[3], "mix");
                addPedal("Delay",      chain[4], "mix");
                addPedal(rig == LooperRig::Bass ? "Limit" : "Amp verb", chain[5], rig == LooperRig::Bass ? "gain" : "mix");
                if (deep)
                {
                    if (auto* g = Pedalboard::gate(engine, track))
                        addPedal("Noise gate", g, "threshold");
                    addPedal("Amp model", chain[2], "model");
                    addPedal("Mod type",  chain[3], "mode");
                    addPedal("Delay fb",  chain[4], "feedback");
                    if (auto* cab = Pedalboard::cabinet(engine, track))
                        addPedal("Cabinet", cab, "cab");
                }
            }
            else if (rig == LooperRig::Vocal)
            {
                const auto addVocal = [&](const char* label, const char* xml, const char* paramId)
                {
                    if (auto* fx = vocalStage(engine, track, xml))
                        if (auto* p = fx->getAutomatableParameterByID(paramId).get())
                            add(label, p);
                };
                addVocal("Auto-Correct", PitchCorrectEffect::xmlTypeName, "amount");
                addVocal("Snap speed",   PitchCorrectEffect::xmlTypeName, "speed");
                addVocal("AIRA mode",    VocoderEffect::xmlTypeName,      "mode");
                addVocal("AIRA mix",     VocoderEffect::xmlTypeName,      "mix");
                addVocal("AIRA tone",    VocoderEffect::xmlTypeName,      "tone");
                addVocal("AIRA grit",    VocoderEffect::xmlTypeName,      "character");
                addVocal("Pitch",        PitchEffect::xmlTypeName,        "pitch");
                if (!macros.empty() && macros.back().name == "Pitch")
                {
                    auto* fx = vocalStage(engine, track, PitchEffect::xmlTypeName);
                    auto inner = macros.back().set;
                    macros.back().set = [fx, inner](float v)
                    {
                        inner(v);
                        if (fx && std::abs(v - 0.5f) > 0.01f) setControl(*fx, "mix", 1.0f);
                    };
                }
                addVocal("Formant",      PitchEffect::xmlTypeName,        "formant");
                if (!macros.empty() && macros.back().name == "Formant")
                {
                    auto* fx = vocalStage(engine, track, PitchEffect::xmlTypeName);
                    auto inner = macros.back().set;
                    macros.back().set = [fx, inner](float v)
                    {
                        inner(v);
                        if (fx && std::abs(v - 0.5f) > 0.01f) setControl(*fx, "mix", 1.0f);
                    };
                }
                addVocal("Doubler",      DoublerEffect::xmlTypeName,      "mix");
                if (deep)
                {
                    addVocal("Noise gate", GateEffect::xmlTypeName,    "threshold");
                    addVocal("Pitch mix",  PitchEffect::xmlTypeName,   "mix");
                    addVocal("Wide voice", DoublerEffect::xmlTypeName, "width");
                }
            }
        }

        // Effects that do nothing at zero are switched off there, so they cost nothing.
        const auto amount = [&](const char* name, const char* type, std::function<void(EffectPlugin&, float)> apply)
        {
            const auto get = [this, track, type = type]
            {
                auto* fx = insert(track, type);
                return fx != nullptr && fx->isEnabled() ? (float) fx->state.getProperty("kushAmount", 0.0f) : 0.0f;
            };
            macros.push_back({ name, get, [this, track, type, apply](float v)
            {
                v = juce::jlimit(0.0f, 1.0f, v);
                if (v < 0.005f && insert(track, type) == nullptr)
                    return;
                auto* fx = ensureInsert(track, type);
                if (fx == nullptr)
                    return;
                fx->state.setProperty("kushAmount", v, nullptr);
                apply(*fx, v);
                fx->setEnabled(v >= 0.005f);
                changed();
            }, [get] { return percent(get()); } });
        };
        amount("Dirt", DriveEffect::xmlTypeName, [](EffectPlugin& fx, float v)
        {
            setChoice(fx, "model", "Tube");
            setChoice(fx, "cab", "Off");
            setControl(fx, "drive", 6.0f + 30.0f * v);
            setControl(fx, "level", -4.0f - 14.0f * v);
            setControl(fx, "mix", juce::jmin(1.0f, v * 2.0f));
        });
        if (track != 0)
            amount("Duck", CompressorEffect::xmlTypeName, [this, track](EffectPlugin& fx, float v)
            {
                setDuck(engine, track, static_cast<CompressorEffect&>(fx), v);
            });

        const auto send = [&](const char* name, int bus)
        {
            auto* level = &engine.getTrack(track).sendLevels[(size_t) bus];
            macros.push_back({ name, [level] { return level->load(); },
                               [this, level](float v) { level->store(juce::jlimit(0.0f, 1.0f, v)); changed(); },
                               [level] { return percent(level->load()); } });
        };
        send("Echo", kEchoBus);
        send("Reverb", kReverbBus);
        return macros;
    }

    std::vector<Session::Macro> Session::automatable(int track, int pad)
    {
        auto controls = getMacros(track, pad, true);
        for (auto& m : controls)
            if (m.perPad) m.name = "Pad " + juce::String(pad + 1) + " " + m.name;
        // The channel's own filters: what other instruments sweep when there is no synth filter.
        auto* channel = &mixer(track);
        const auto cut = [&](const char* name, std::atomic<float> TrackParams::* hz, float lowest, float highest)
        {
            const float octaves = std::log2(highest / lowest);
            controls.push_back({ name,
                [channel, hz, lowest, octaves] { return juce::jlimit(0.f, 1.f, std::log2((channel->*hz).load() / lowest) / octaves); },
                [this, channel, hz, lowest, octaves](float v) { (channel->*hz) = lowest * std::exp2(juce::jlimit(0.f, 1.f, v) * octaves); changed(); },
                [channel, hz] { const float f = (channel->*hz).load(); return f >= 1000 ? juce::String(f / 1000, 1) + " kHz" : juce::String(juce::roundToInt(f)) + " Hz"; } });
        };
        cut("High cut", &TrackParams::highCut, 80.f, 20000.f);
        cut("Low cut", &TrackParams::lowCut, 20.f, 4000.f);
        return controls;
    }

    std::optional<Session::Macro> Session::control(int track, const juce::String& name)
    {
        // "Pad 3 Tone" is the third pad's Tone.
        const int pad = name.startsWith("Pad ") ? juce::jlimit(0, kDrumRows - 1, name.substring(4).getIntValue() - 1) : 0;
        for (auto& m : automatable(track, pad))
            if (m.name == name)
                return m;
        return std::nullopt;
    }

    void Session::automate(int track, const juce::String& name, float value)
    {
        if (auto m = control(track, name); m && std::abs(m->get() - value) > .002f)
        {
            const bool was = touched;
            m->set(value);
            touched = was;
        }
    }

    void Session::sweepFilter(int track, float cutoff, float resonance)
    {
        if (juce::exactlyEqual(cutoff, 0.0f) && juce::exactlyEqual(resonance, 0.0f))
            return;
        if (auto* synth = dynamic_cast<AnalogSynth*>(engine.getInstrument(track)))
        {
            setNormalised(synth->cutoff, normalised(synth->cutoff) + cutoff);
            setNormalised(synth->resonance, normalised(synth->resonance) + resonance);
        }
        else
        {
            // Other instruments have no filter of their own: use the channel's high and low cuts.
            const auto sweep = [](std::atomic<float>& hz, float by) { hz = juce::jlimit(20.0f, 20000.0f, hz.load() * std::exp2(by * 10.0f)); };
            sweep(mixer(track).highCut, cutoff);
            sweep(mixer(track).lowCut, resonance);
            mixer(track).highCut = juce::jmax(80.0f, mixer(track).highCut.load());
            mixer(track).lowCut = juce::jmin(4000.0f, mixer(track).lowCut.load());
        }
        changed();
    }

    void Session::setPan(int track, float pan)
    {
        mixer(track).pan = juce::jlimit(-1.f, 1.f, pan);
        changed();
    }

    void Session::setVolume(int track, float db)
    {
        mixer(track).volumeDb = juce::jlimit(-60.0f, 6.0f, db);
        changed();
    }

    void Session::toggleMute(int track) { mixer(track).mute = !mixer(track).mute.load(); changed(); }
    void Session::toggleSolo(int track) { mixer(track).solo = !mixer(track).solo.load(); changed(); }

    //==============================================================================
    float Session::getSend(int track, int bus) const
    {
        if (!juce::isPositiveAndBelow(track, kTracks) || !juce::isPositiveAndBelow(bus, AudioEngine::kStereoBusCount))
            return 0.0f;
        return const_cast<AudioEngine&>(engine).getTrack(track).sendLevels[(size_t) bus].load();
    }

    void Session::setSend(int track, int bus, float amount)
    {
        if (!juce::isPositiveAndBelow(track, kTracks) || !juce::isPositiveAndBelow(bus, AudioEngine::kStereoBusCount))
            return;
        engine.getTrack(track).sendLevels[(size_t) bus].store(juce::jlimit(0.0f, 1.0f, amount));
        changed();
    }

    const std::vector<Session::MixFxChoice>& Session::mixFxChoices()
    {
        static const std::vector<MixFxChoice> choices {
            { "Drive",    DriveEffect::xmlTypeName,        "Warm crunchy tube overdrive" },
            { "Duck",     CompressorEffect::xmlTypeName,   "Pumps out of the kick drum's way" },
            { "Chorus",   ChorusEffect::xmlTypeName,       "Lush vintage stereo swirl" },
            { "Phaser",   "hachiChorus:phaser",            "Analog 4/8-stage sweeping phaser" },
            { "Flanger",  "hachiChorus:flanger",           "Bucket-brigade jet-sweep flanger" },
            { "Filter",   FilterEffect::xmlTypeName,       "Sweeping resonant filter + LFO" },
            { "Wah",      EnvelopeFilter::xmlTypeName,     "Funky touch-sensitive auto-wah" },
            { "Echo",     DelayEffect::xmlTypeName,        "Beat-synced bouncing stereo delay" },
            { "Reverb",   ReverbEffect::xmlTypeName,       "Spacious room & shimmering hall" },
            { "Spring",   SpringReverb::xmlTypeName,       "Dubby vintage spring reverb tank" },
            { "AutoPan",  AutoPanEffect::xmlTypeName,      "Rhythmic left-to-right stereo sway" },
            { "Doubler",  DoublerEffect::xmlTypeName,      "Wide double-tracked stereo thickness" },
            { "Vocoder",  VocoderEffect::xmlTypeName,      "AIRA-style 12-band synth vocoder" },
            { "AutoTune", PitchCorrectEffect::xmlTypeName, "Key-locked vocal pitch correction" },
            { "Pitch",    PitchEffect::xmlTypeName,        "Octave & formant pitch shifter" },
            { "Punch",    TransientShaper::xmlTypeName,    "Adds extra snap & attack punch" },
        };
        return choices;
    }

    namespace
    {
        std::vector<te::Plugin*> userInserts(const AudioEngine& engine, int track)
        {
            std::vector<te::Plugin*> out;
            for (auto* p : engine.getInserts(track))
                if (!isOwnedByRig(*p))
                    out.push_back(p);
            return out;
        }

        juce::String fxChoiceId(te::Plugin& p)
        {
            const auto type = p.getPluginType();
            if (type == ChorusEffect::xmlTypeName)
            {
                const auto tagged = p.state.getProperty("kushFxId").toString();
                if (tagged.isNotEmpty())
                    return tagged;
                if (auto* chorus = dynamic_cast<ChorusEffect*>(&p))
                {
                    const int mode = juce::roundToInt(chorus->mode->getCurrentValue());
                    if (mode == ChorusEffect::Phaser)  return "hachiChorus:phaser";
                    if (mode == ChorusEffect::Flanger) return "hachiChorus:flanger";
                }
            }
            return type;
        }

        const Session::MixFxChoice* findFxChoice(const juce::String& xmlType)
        {
            for (const auto& c : Session::mixFxChoices())
                if (xmlType == c.xmlType)
                    return &c;
            return nullptr;
        }

        void applyMixFxAmount(AudioEngine& engine, int track, EffectPlugin& fx, float v)
        {
            v = juce::jlimit(0.0f, 1.0f, v);
            fx.state.setProperty("kushAmount", v, nullptr);
            const auto type = fx.getPluginType();
            const auto id = fxChoiceId(fx);
            if (type == DriveEffect::xmlTypeName)
            {
                setChoice(fx, "model", "Tube");
                setChoice(fx, "cab", "Off");
                setControl(fx, "drive", 6.0f + 30.0f * v);
                setControl(fx, "level", -4.0f - 14.0f * v);
                setControl(fx, "mix", juce::jmin(1.0f, v * 2.0f));
            }
            else if (type == CompressorEffect::xmlTypeName)
            {
                setDuck(engine, track, static_cast<CompressorEffect&>(fx), v);
            }
            else if (id == "hachiChorus:phaser")
            {
                setChoice(fx, "mode", "Analog Phaser");
                setChoice(fx, "stages", v > 0.6f ? "8" : "4");
                setControl(fx, "rate", 0.22f + 0.65f * v);
                setControl(fx, "depth", 0.45f + 0.50f * v);
                setControl(fx, "manual", 0.35f + 0.22f * v);
                setControl(fx, "feedback", 0.18f + 0.52f * v);
                setControl(fx, "stereoPhase", 90.0f * v);
                setControl(fx, "mix", juce::jmin(1.0f, 0.25f + 0.75f * v));
            }
            else if (id == "hachiChorus:flanger")
            {
                setChoice(fx, "mode", "BBD Flanger");
                setControl(fx, "rate", 0.18f + 0.48f * v);
                setControl(fx, "depth", 0.45f + 0.50f * v);
                setControl(fx, "manual", 0.32f + 0.15f * v);
                setControl(fx, "feedback", 0.20f + 0.60f * v);
                setControl(fx, "stereoPhase", 80.0f * v);
                setControl(fx, "mix", juce::jmin(1.0f, 0.25f + 0.75f * v));
            }
            else if (type == ChorusEffect::xmlTypeName)
            {
                setControl(fx, "mix", v);
                setControl(fx, "depth", 0.35f + 0.55f * v);
            }
            else if (type == FilterEffect::xmlTypeName)
            {
                setControl(fx, "cutoff", 160.0f * std::pow(45.0f, 1.0f - v * 0.85f));
                setControl(fx, "resonance", 0.15f + 0.55f * v);
                setControl(fx, "lfoDepth", v * 1.8f);
                setControl(fx, "mix", juce::jmin(1.0f, 0.25f + v * 0.75f));
            }
            else if (type == EnvelopeFilter::xmlTypeName)
            {
                setControl(fx, "mix", v);
                setControl(fx, "sweep", 2.0f + 3.5f * v);
            }
            else if (type == DelayEffect::xmlTypeName)
            {
                setControl(fx, "sync", 1.0f);
                setChoice(fx, "division", "1/8 D");
                setControl(fx, "pingPong", 1.0f);
                setControl(fx, "feedback", 0.22f + 0.45f * v);
                setControl(fx, "mix", v * 0.85f);
            }
            else if (type == ReverbEffect::xmlTypeName)
            {
                setControl(fx, "decay", 1.4f + 4.5f * v);
                setControl(fx, "shimmer", v * 0.35f);
                setControl(fx, "mix", v * 0.85f);
            }
            else if (type == SpringReverb::xmlTypeName)
            {
                setControl(fx, "decay", 0.35f + 0.55f * v);
                setControl(fx, "wet", v);
                setControl(fx, "dry", 1.0f);
            }
            else if (type == AutoPanEffect::xmlTypeName)
            {
                setControl(fx, "sync", 1.0f);
                setChoice(fx, "division", "1/2");
                setControl(fx, "depth", v);
            }
            else if (type == DoublerEffect::xmlTypeName)
            {
                setControl(fx, "mix", v);
                setControl(fx, "width", 0.55f + 0.45f * v);
            }
            else if (type == VocoderEffect::xmlTypeName)
            {
                setControl(fx, "mix", v);
                setControl(fx, "tone", 0.5f + 0.45f * v);
            }
            else if (type == PitchCorrectEffect::xmlTypeName)
            {
                setControl(fx, "amount", v);
                setControl(fx, "speed", 65.0f * (1.0f - v * 0.92f));
            }
            else if (type == PitchEffect::xmlTypeName)
            {
                setControl(fx, "pitch", 12.0f);
                setControl(fx, "mix", v * 0.75f);
            }
            else if (type == TransientShaper::xmlTypeName)
            {
                setControl(fx, "attack", v * 12.0f);
                setControl(fx, "sustain", -v * 4.0f);
            }
            else if (auto* mix = fx.getAutomatableParameterByID("mix").get())
            {
                setNormalised(mix, v);
            }
        }

        std::vector<juce::ValueTree> mixFxPresetsFor(EffectPlugin& fx, const juce::String& choiceId)
        {
            std::vector<juce::ValueTree> list;
            const auto all = Presets::factoryPresets(fx);
            juce::String wantCategory;
            if (choiceId == "hachiChorus")              wantCategory = "Chorus";
            else if (choiceId == "hachiChorus:phaser")  wantCategory = "Phaser";
            else if (choiceId == "hachiChorus:flanger") wantCategory = "Flanger";

            for (const auto& preset : all)
            {
                if (preset["name"].toString() == "Default")
                    continue;
                if (wantCategory.isNotEmpty() && preset["category"].toString() != wantCategory)
                    continue;
                list.push_back(preset);
            }
            if (list.empty() && !all.empty())
                list.push_back(all.front());
            // For Duck (Compressor), put Sidechain Pump first so it pumps on the kick right away.
            if (choiceId == CompressorEffect::xmlTypeName)
            {
                auto it = std::find_if(list.begin(), list.end(),
                    [](const juce::ValueTree& t) { return t["name"].toString() == kPumpPreset; });
                if (it != list.end() && it != list.begin())
                    std::rotate(list.begin(), it, it + 1);
            }
            return list;
        }

        void applyMixFxPreset(AudioEngine& engine, int track, EffectPlugin& fx, const juce::String& choiceId, int presetIndex, const Scales::Key& key)
        {
            const auto presets = mixFxPresetsFor(fx, choiceId);
            if (presets.empty()) return;
            const int count = (int) presets.size();
            const int idx = ((presetIndex % count) + count) % count;
            juce::String error;
            fx.applyPreset(presets[(size_t) idx], {}, error);
            if (choiceId == CompressorEffect::xmlTypeName && track != 0)
            {
                // The other presets have makeup gain to offset their own compression. Keyed from the
                // drums, that gain would boost the track whenever the drums stop.
                auto& comp = static_cast<CompressorEffect&>(fx);
                auto* key = presets[(size_t) idx]["name"].toString() == kPumpPreset ? engine.getAudioTrack(0) : nullptr;
                if (comp.getKeySource() != key)
                    comp.setKeySource(key);
            }
            if (choiceId.contains(":"))
                fx.state.setProperty("kushFxId", choiceId, nullptr);
            fx.state.setProperty("kushPresetIndex", idx, nullptr);
            fx.state.setProperty("kushPresetName", presets[(size_t) idx]["name"].toString(), nullptr);
            syncKeyEffects(engine, track, key);
        }

        float readMixFxAmount(EffectPlugin& fx)
        {
            if (fx.state.hasProperty("kushAmount"))
                return juce::jlimit(0.0f, 1.0f, (float) fx.state.getProperty("kushAmount", 0.5f));
            const auto type = fx.getPluginType();
            if (type == SpringReverb::xmlTypeName)
                if (auto* wet = fx.getAutomatableParameterByID("wet").get())
                    return normalised(wet);
            if (type == AutoPanEffect::xmlTypeName)
                if (auto* d = fx.getAutomatableParameterByID("depth").get())
                    return normalised(d);
            if (type == TransientShaper::xmlTypeName)
                if (auto* a = fx.getAutomatableParameterByID("attack").get())
                    return juce::jlimit(0.0f, 1.0f, a->getCurrentValue() / 12.0f);
            if (type == PitchCorrectEffect::xmlTypeName)
                if (auto* a = fx.getAutomatableParameterByID("amount").get())
                    return normalised(a);
            if (auto* mix = fx.getAutomatableParameterByID("mix").get())
                return normalised(mix);
            return 0.5f;
        }
    }

    Session::MixFxSlot Session::getMixFxSlot(int track, int slot) const
    {
        MixFxSlot out;
        if (!juce::isPositiveAndBelow(track, kTracks) || !juce::isPositiveAndBelow(slot, kMixFxSlots))
            return out;
        const auto inserts = userInserts(engine, track);
        if (slot >= (int) inserts.size())
            return out;
        if (auto* fx = dynamic_cast<EffectPlugin*>(inserts[(size_t) slot]))
        {
            out.xmlType = fxChoiceId(*fx);
            if (const auto* choice = findFxChoice(out.xmlType))
            {
                out.name = choice->name;
                out.hint = choice->hint;
            }
            else
            {
                out.name = fx->getName();
                out.hint = "Insert effect";
            }
            const auto presets = mixFxPresetsFor(*fx, out.xmlType);
            out.presetCount = (int) presets.size();
            if (out.presetCount > 0)
            {
                int idx = (int) fx->state.getProperty("kushPresetIndex", -1);
                const auto savedName = fx->state.getProperty("kushPresetName").toString();
                if (!juce::isPositiveAndBelow(idx, out.presetCount) && savedName.isNotEmpty())
                    for (int i = 0; i < out.presetCount; ++i)
                        if (presets[(size_t) i]["name"].toString() == savedName) { idx = i; break; }
                if (!juce::isPositiveAndBelow(idx, out.presetCount))
                {
                    const auto currentPreset = fx->state.getProperty("presetName").toString();
                    for (int i = 0; i < out.presetCount; ++i)
                        if (presets[(size_t) i]["name"].toString() == currentPreset) { idx = i; break; }
                }
                out.presetIndex = juce::jlimit(0, out.presetCount - 1, idx < 0 ? 0 : idx);
                out.presetName = presets[(size_t) out.presetIndex]["name"].toString();
            }
            out.enabled = fx->isEnabled();
            out.amount = readMixFxAmount(*fx);
            out.valueText = !out.enabled ? juce::String("Bypass")
                          : out.presetName.isNotEmpty() ? out.presetName : percent(out.amount);
        }
        return out;
    }

    void Session::setMixFxSlotType(int track, int slot, const juce::String& xmlType)
    {
        if (!juce::isPositiveAndBelow(track, kTracks) || !juce::isPositiveAndBelow(slot, kMixFxSlots))
            return;
        auto inserts = userInserts(engine, track);
        if (slot < (int) inserts.size())
            engine.removeInsert(*inserts[(size_t) slot]);
        if (xmlType.isNotEmpty())
        {
            const auto pluginXml = xmlType.upToFirstOccurrenceOf(":", false, false);
            juce::String error;
            if (auto* added = dynamic_cast<EffectPlugin*>(engine.addEffect(track, pluginXml, error)))
            {
                if (xmlType.contains(":"))
                    added->state.setProperty("kushFxId", xmlType, nullptr);
                applyMixFxPreset(engine, track, *added, xmlType, 0, groove.sceneKey(scene));
                added->setEnabled(true);
            }
        }
        changed();
    }

    void Session::setMixFxSlotPreset(int track, int slot, int presetIndex)
    {
        if (!juce::isPositiveAndBelow(track, kTracks) || !juce::isPositiveAndBelow(slot, kMixFxSlots))
            return;
        const auto inserts = userInserts(engine, track);
        if (slot >= (int) inserts.size())
            return;
        if (auto* fx = dynamic_cast<EffectPlugin*>(inserts[(size_t) slot]))
        {
            applyMixFxPreset(engine, track, *fx, fxChoiceId(*fx), presetIndex, groove.sceneKey(scene));
            fx->setEnabled(true);
            changed();
        }
    }

    void Session::stepMixFxSlotPreset(int track, int slot, int direction)
    {
        if (direction == 0) return;
        const auto current = getMixFxSlot(track, slot);
        if (current.xmlType.isEmpty() || current.presetCount <= 0) return;
        setMixFxSlotPreset(track, slot, current.presetIndex + direction);
    }

    void Session::cycleMixFxSlot(int track, int slot, int direction)
    {
        if (!juce::isPositiveAndBelow(track, kTracks) || !juce::isPositiveAndBelow(slot, kMixFxSlots))
            return;
        const auto& choices = mixFxChoices();
        const auto current = getMixFxSlot(track, slot);
        int idx = -1;
        for (int i = 0; i < (int) choices.size(); ++i)
            if (current.xmlType == choices[(size_t) i].xmlType)
                idx = i;

        std::vector<juce::String> usedElsewhere;
        const auto inserts = userInserts(engine, track);
        for (int i = 0; i < (int) inserts.size(); ++i)
            if (i != slot)
                usedElsewhere.push_back(fxChoiceId(*inserts[(size_t) i]));

        const int total = (int) choices.size();
        const int step = direction >= 0 ? 1 : -1;
        for (int attempt = 0; attempt < total; ++attempt)
        {
            idx = (idx + step + total) % total;
            const juce::String candidate = choices[(size_t) idx].xmlType;
            if (track == 0 && candidate == CompressorEffect::xmlTypeName)
                continue;
            if (std::find(usedElsewhere.begin(), usedElsewhere.end(), candidate) == usedElsewhere.end())
            {
                setMixFxSlotType(track, slot, candidate);
                return;
            }
        }
    }

    void Session::setMixFxSlotAmount(int track, int slot, float amount)
    {
        if (!juce::isPositiveAndBelow(track, kTracks) || !juce::isPositiveAndBelow(slot, kMixFxSlots))
            return;
        const auto inserts = userInserts(engine, track);
        if (slot >= (int) inserts.size())
            return;
        if (auto* fx = dynamic_cast<EffectPlugin*>(inserts[(size_t) slot]))
        {
            applyMixFxAmount(engine, track, *fx, amount);
            fx->setEnabled(amount >= 0.005f);
            changed();
        }
    }

    void Session::toggleMixFxSlot(int track, int slot)
    {
        if (!juce::isPositiveAndBelow(track, kTracks) || !juce::isPositiveAndBelow(slot, kMixFxSlots))
            return;
        const auto inserts = userInserts(engine, track);
        if (slot >= (int) inserts.size())
            return;
        if (auto* fx = dynamic_cast<EffectPlugin*>(inserts[(size_t) slot]))
        {
            fx->setEnabled(!fx->isEnabled());
            changed();
        }
    }

    void Session::clearMixFxSlot(int track, int slot)
    {
        setMixFxSlotType(track, slot, {});
    }

    //==============================================================================
    void Session::setUpTracks()
    {
        static const std::array<const char*, kTracks> names { "Drums", "Perc", "Bass", "Sub", "Stab", "Lead", "Pad", "Keys" };
        for (int t = 0; t < kTracks; ++t)
        {
            engine.setTrackMidi(t, true);
            mixer(t).name = names[(size_t) t];
            mixer(t).colour = kTrackPalette[(size_t) t];
            mixer(t).monitor = (int) MonitorMode::Off;
            appliedSounds[(size_t) t].clear();
        }
        constexpr float levels[kTracks] { -3, -9, -8, -8, -11, -13, -15, -11 };
        constexpr float reverbs[kTracks] { 0, 0.15f, 0, 0, 0.3f, 0.25f, 0.4f, 0.25f };
        constexpr float echoes[kTracks] { 0, 0, 0, 0, 0.35f, 0.25f, 0, 0.15f };
        for (int t = 0; t < kTracks; ++t)
        {
            mixer(t).volumeDb = levels[t];
            mixer(t).sendLevels[(size_t) kReverbBus] = reverbs[t];
            mixer(t).sendLevels[(size_t) kEchoBus] = echoes[t];
        }

        engine.setBusReverbEnabled(false);   // Hachi's spring; this is a bigger room
        const auto busFor = [](int bus) { return AudioEngine::kFirstStereoBus + bus; };
        if (auto* reverb = ensureInsert(busFor(kReverbBus), ReverbEffect::xmlTypeName))
        {
            setControl(*reverb, "decay", 3.5f);
            setControl(*reverb, "size", 200.0f);
            setControl(*reverb, "lowCut", 250.0f);
            setControl(*reverb, "mix", 1.0f);
        }
        if (auto* echo = ensureInsert(busFor(kEchoBus), DelayEffect::xmlTypeName))
        {
            setChoice(*echo, "division", "1/8 D");
            setControl(*echo, "feedback", 0.55f);
            setControl(*echo, "lowCut", 300.0f);
            setControl(*echo, "highCut", 4000.0f);
            setControl(*echo, "pingPong", 1.0f);
            setControl(*echo, "mix", 1.0f);
        }
        if (auto* limiter = ensureInsert(AudioEngine::kMasterBus, LimiterEffect::xmlTypeName))
            setControl(*limiter, "ceiling", -1.0f);
    }

    juce::File Session::libraryRoot() const
    {
        auto root = AppIdentity::songsRoot();
        return profile == 0 ? root : root.getSiblingFile("Kush Profiles").getChildFile("Player " + juce::String(profile));
    }

    void Session::selectProfile(int id)
    {
        profile = id;
        newSong();
    }

    void Session::newSong()
    {
        wantsToPlay = false;
        engine.stop();
        project.newProject();
        past.clear();
        future.clear();
        scene = 0;
        queued = -1;
        songMode = false;
        placed.clear();
        engine.countInOn = false;
        engine.bpm = 130.0;
        engine.syncNow();
        setUpTracks();
        groove = starterGroove();
        do
            songName = Kush::songName(random);
        while (libraryRoot().getChildFile(songName).exists());
        render(true);
        for (int t = 2; t < kTracks; ++t)
            for (auto& m : getMacros(t, 0))
                if (m.name == "Duck")
                    m.set(duckByDefault(t));
        engine.syncNow();
        project.getEdit().getUndoManager().clearUndoHistory();
        touched = false;
    }

    bool Session::open(const juce::File& folder, juce::String& error)
    {
        const auto file = folder.getChildFile(Project::kProjectFileName);
        const auto copy = folder.getChildFile(Project::kAutosaveFileName);
        if (copy.existsAsFile() && copy.getLastModificationTime() >= file.getLastModificationTime())
        {
            if (loadSong(copy, true, error))
                return true;
            error.clear();
        }
        return loadSong(file, false, error);
    }

    bool Session::loadSong(const juce::File& file, bool recovery, juce::String& error)
    {
        const auto folder = file.getParentDirectory();
        const auto xml = juce::XmlDocument::parse(file);
        if (xml == nullptr || xml->getChildByName(Groove::treeType) == nullptr)
        {
            error = folder.getFileName() + " isn't a Kush song.";
            return false;
        }
        wantsToPlay = false;
        engine.stop();
        if (!(recovery ? project.recover(file, error) : project.load(folder, error)))
            return false;
        past.clear();
        future.clear();
        scene = 0;
        queued = -1;
        songMode = false;
        placed.clear();
        groove = Groove::fromTree(project.getEdit().state.getChildWithName(Groove::treeType));
        const bool adopted = groove.adoptSceneAudio() >= 0;   // songs from before the Audio row became a slot
        songName = folder.getFileName();
        for (int t = 0; t < kTracks; ++t)   // the instruments come back with the Edit, tweaks and all
            appliedSounds[(size_t) t] = engine.getInstrument(t) != nullptr && groove.tracks[(size_t) t].module() != Module::Looper ? groove.tracks[(size_t) t].sound : juce::String();
        softenOldDucks();
        render(true);
        touched = recovery || adopted;
        rememberSong();
        return true;
    }

    void Session::softenOldDucks()
    {
        // Songs used to start with every melodic track ducked 60-90 % at -34 dB and 8:1.
        const auto is = [](te::AutomatableParameter* p, float v) { return std::abs(p->getCurrentValue() - v) < 0.01f; };
        for (int t = 1; t < kTracks; ++t)
            for (auto* p : userInserts(engine, t))
                if (auto* comp = dynamic_cast<CompressorEffect*>(p))
                {
                    const auto preset = comp->state["kushPresetName"].toString();
                    if (preset.isNotEmpty())
                    {
                        if (preset != kPumpPreset && comp->getKeySource() != nullptr)
                            comp->setKeySource(nullptr);
                    }
                    else if (comp->state.hasProperty("kushAmount") && is(comp->threshold, -34.0f) && is(comp->ratio, 8.0f))
                    {
                        float v = comp->state["kushAmount"];
                        if (std::abs(v - 2.0f * duckByDefault(t)) < 0.01f)
                            v = duckByDefault(t);
                        comp->state.setProperty("kushAmount", v, nullptr);
                        setDuck(engine, t, *comp, v);
                    }
                }
    }

    void Session::rememberSong()
    {
        const auto path = project.getFolder().getFullPathName();
        if (getSetting("KushLastSong", {}) == path) return;
        setSetting("KushLastSong", path);
        engine.getTracktion().getPropertyStorage().getPropertiesFile().saveIfNeeded();
    }

    juce::String Session::reopenLastSong()
    {
        const auto path = getSetting("KushLastSong", {});
        juce::File folder;
        if (juce::File::isAbsolutePath(path) && juce::File(path).getParentDirectory() == libraryRoot())
            folder = juce::File(path);
        else
        {
            const auto songs = listSongs(libraryRoot());
            if (songs.empty()) return {};
            folder = songs.front();
        }
        juce::String error;
        if (!open(folder, error))
            return "Couldn't reopen " + folder.getFileName();
        return touched ? "Recovered " + songName : songName;
    }

    bool Session::checkpoint(juce::String& error)
    {
        if (!touched || audition) return true;
        if (project.isUntitled()) return save(error);
        engine.syncNow();
        storeGroove();
        project.markDirty();
        return project.autosave(error);
    }

    bool Session::save(juce::String& error)
    {
        auditionScene(std::nullopt);
        engine.syncNow();
        storeGroove();
        const bool saved = project.isUntitled() ? project.saveAs(libraryRoot().getChildFile(songName), error)
                                                : project.save(error);
        if (saved)
        {
            touched = false;
            rememberSong();
        }
        return saved;
    }

    std::vector<juce::File> Session::listSongs(juce::File root)
    {
        std::vector<juce::File> songs;
        if (root == juce::File()) root = AppIdentity::songsRoot();
        for (auto& folder : root.findChildFiles(juce::File::findDirectories | juce::File::ignoreHiddenFiles, false))
            if (folder.getChildFile(Project::kProjectFileName).existsAsFile())
                songs.push_back(folder);
        std::sort(songs.begin(), songs.end(), [](const juce::File& a, const juce::File& b)
        {
            const auto saved = [](const juce::File& f) { return f.getChildFile(Project::kProjectFileName).getLastModificationTime(); };
            return saved(a) > saved(b);
        });
        return songs;
    }

    juce::File Session::exportsFolder()
    {
        return AppIdentity::testing() ? AppIdentity::testRoot().getChildFile("Exports")
                                      : juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("Kush");
    }

    bool Session::exportSong(const juce::File& file, juce::String& error)
    {
        if (groove.songOrder().empty())
        {
            error = "There's nothing to export yet.";
            return false;
        }
        const bool wasSong = songMode;
        stop();
        setSongMode(true);
        project.handleSampleRateChange();   // re-reads the clips now: the export asks it how long the song is
        file.getParentDirectory().createDirectory();
        const bool exported = project.exportMix(file, error);
        setSongMode(wasSong);
        return exported;
    }

    juce::String Session::getSetting(const juce::String& name, const juce::String& fallback) const
    {
        return const_cast<AudioEngine&>(engine).getTracktion().getPropertyStorage().getPropertiesFile().getValue(name, fallback);
    }

    void Session::setSetting(const juce::String& name, const juce::String& value)
    {
        engine.getTracktion().getPropertyStorage().getPropertiesFile().setValue(name, value);
    }
}
