#pragma once

#include "Groove.h"
#include "LoopCapture.h"
#include "Sounds.h"
#include "../Project/Project.h"

namespace Kush
{
    /**
        The groovebox: the open song's Groove, and the engine playing it.

        The Groove is the source of truth. It's written into the Tracktion Edit as MIDI clips in
        one of two layouts. In a jam each scene has its own fixed slot on the timeline, and the
        engine loops one slot, so editing one scene never moves another. For the song, scenes
        are laid end to end with their repeats, which is also what gets exported.
    */
    class Session
    {
    public:
        Session();
        ~Session();

        const Groove& getGroove() const { return groove; }
        /** Changes the groove as one undo step, or as part of the last one if `join`. */
        void edit(const std::function<void(Groove&)>&, bool join = false, std::optional<double> bpm = {});
        bool undo();
        bool redo();
        bool canUndo() const { return !past.empty(); }
        bool canRedo() const { return !future.empty(); }

        // Transport
        bool isPlaying() const { return engine.getState() != AudioEngine::State::Stopped; }
        void play();
        void stop();
        void auditionScene(std::optional<Scene>);
        void togglePlay() { isPlaying() ? stop() : play(); }
        /** The scene being played or edited. */
        int getScene() const { return scene; }
        /** Goes to a scene. While playing, it comes in at the next bar. */
        void launch(int newScene);
        int getQueuedScene() const { return queued; }
        bool isSongMode() const { return songMode; }
        void setSongMode(bool);
        /** Where playback is in its scene, in steps (with a fraction), or -1 when stopped. */
        struct Position { int scene; double step, elapsed; int remaining; };
        Position position() const;
        double getStep() const { return position().step; }
        bool startLoopRecording(int slot, int bars, juce::String& error, int lane = -1, bool overdub = false);
        juce::String finishLoopRecording(bool cancel);
        bool capturing() const { return capture != nullptr; }
        bool takeReady() const { return capture && (capture->failed || capture->written == capture->total || !isPlaying()); }
        float takeProgress() const { return capture ? (float) capture->written.load() / capture->total : 0.f; }
        float inputPeak() const { return capture ? capture->inputPeak.load() : 0.f; }
        int takeBars() const { return captureBars; }
        bool importLoop(int slotIndex, const juce::File&, juce::String& error, int lane = -1);

        /** Keeps scene changes on time. Call it often. */
        void tick();

        double getBpm() const { return engine.bpm.load(); }
        void setBpm(double);
        /** Temporary tempo change for live Groove Library auditioning (never marks the song changed). */
        void previewBpm(double);
        void applySends(const std::array<float, kTracks>& reverb, const std::array<float, kTracks>& echo);

        // Playing live
        void noteOn(int track, int pitch, int velocity);
        void noteOff(int track, int pitch);

        // Sound and mix
        bool hugeEnabled() const;
        void toggleHuge();
        void setSound(int track, const Sound&);
        /** Looper sub-modules (Clean, Guitar Pedalboard, Bass Pedalboard, AIRA Vocal Strip). */
        LooperRig looperRig(int track) const { return groove.tracks[(size_t) track].looperRig(); }
        void setLooperRig(int track, LooperRig rig);
        static juce::StringArray looperPresets(LooperRig rig);
        void setLooperPreset(int track, int presetIndex);
        void stepLooperPreset(int track, int direction);
        int looperPresetIndex(int track) const;
        /** What plays in a track, which is also its name: "Super Saw", "Drum Kit", "Guitar", "Vocal"... */
        juce::String instrumentName(int track) const;
        /** One control on the Sound page, 0 to 1. */
        struct Macro
        {
            juce::String name;
            std::function<float()> get;
            std::function<void(float)> set;
            std::function<juce::String()> text;
            float step = .04f;   // one press of left or right; a whole choice for switches and lists
            bool perPad = false; // a drum pad's own control, rather than the whole track's
        };
        /** What can be shaped on a track. `drumRow` picks the pad on a drum track. */
        std::vector<Macro> drumMix(int track, int row);
        /** `deep`: Wizard Mode's extra controls, for the engine, the pad's mix or the slices. */
        std::vector<Macro> getMacros(int track, int drumRow, bool deep = false);
        /** What the Auto page's sticks can move: every Sound page control (a pad's are named "Pad 3 Tone")
            and the channel's high and low cuts. */
        std::vector<Macro> automatable(int track, int pad);
        std::optional<Macro> control(int track, const juce::String& name);
        /** Plays back a recorded value. Not an edit: the song is not marked as changed. */
        void automate(int track, const juce::String& name, float value);
        /** The right stick: opens or closes the track's filter, and adds bite. Amounts are -1 to 1. */
        void sweepFilter(int track, float cutoff, float resonance);
        TrackParams& mixer(int track) { return engine.getTrack(track); }
        void setPan(int track, float pan);
        void setVolume(int track, float db);
        void toggleMute(int track);
        void toggleSolo(int track);

        // Mixer bus sends & per-track insert FX slots
        static constexpr int kReverbSend = 0, kEchoSend = 1;
        static constexpr int kMixFxSlots = 3;
        float getSend(int track, int bus) const;
        void setSend(int track, int bus, float amount);
        struct MixFxChoice { const char* name; const char* xmlType; const char* hint; };
        static const std::vector<MixFxChoice>& mixFxChoices();
        struct MixFxSlot
        {
            juce::String name = "Empty";
            juce::String xmlType;
            juce::String hint;
            juce::String presetName;
            int presetIndex = 0;
            int presetCount = 0;
            bool enabled = false;
            float amount = 0.0f;
            juce::String valueText;
        };
        MixFxSlot getMixFxSlot(int track, int slot) const;
        void setMixFxSlotType(int track, int slot, const juce::String& xmlType);
        void cycleMixFxSlot(int track, int slot, int direction);
        void stepMixFxSlotPreset(int track, int slot, int direction);
        void setMixFxSlotPreset(int track, int slot, int presetIndex);
        void setMixFxSlotAmount(int track, int slot, float amount);
        void toggleMixFxSlot(int track, int slot);
        void clearMixFxSlot(int track, int slot);

        // Songs save themselves: a new one gets a name and a folder when it's first changed.
        void newSong();
        bool open(const juce::File& folder, juce::String& error);
        bool save(juce::String& error);
        bool checkpoint(juce::String& error);
        juce::String reopenLastSong();
        bool needsSaving() const { return touched; }
        juce::File libraryRoot() const;
        void selectProfile(int id);
        int profileId() const { return profile; }
        juce::String getName() const { return songName; }
        static std::vector<juce::File> listSongs(juce::File root = {});   // most recent first
        /** Renders the song (the scenes in order, with repeats) to a WAV. */
        bool exportSong(const juce::File&, juce::String& error);
        static juce::File exportsFolder();

        juce::String getSetting(const juce::String& name, const juce::String& fallback) const;
        void setSetting(const juce::String& name, const juce::String& value);

        AudioEngine& getEngine() { return engine; }
        Project& getProject() { return project; }

        /** Beats between the starts of scene slots in a jam: the longest scene and a bar's gap. */
        static constexpr int kSlotBeats = kMaxSteps / kStepsPerBeat + 4;

    private:
        struct Placed { int scene; double beat; int repeats; };   // where scenes are on the timeline now
        std::vector<Placed> layout() const;
        void render(bool everything);
        void renderAudio();
        void writeClip(int track, const Placed&);
        void loopCurrent();
        void setUpTracks();
        void applySound(int track);
        void changed() { touched = true; }
        void storeGroove();
        void rememberSong();
        bool loadSong(const juce::File& file, bool recovery, juce::String& error);
        void softenOldDucks();
        te::TimePosition timeAt(double beat);
        double beatNow() const;
        std::optional<Scene> audition;
        const Scene& playingScene(int s) const { return audition && scene == s ? *audition : groove.scenes[(size_t) s]; }
        double sceneBeats(int s) const { return playingScene(s).steps() / (double) kStepsPerBeat; }
        EffectPlugin* insert(int track, const char* type) const;
        EffectPlugin* ensureInsert(int track, const char* type);

        AudioEngine engine;
        Project project { engine };
        std::unique_ptr<LoopCapture> capture;
        juce::File takeFile;
        int captureBars = 1, captureLane = -1, captureScene = 0;
        bool addingLayer = false;
        bool previousClick = false;
        Groove groove, rendered;
        std::vector<Placed> placed;
        bool renderedSong = false;
        struct HistoryEntry
        {
            Groove song;
            std::optional<double> bpm;
        };
        std::vector<HistoryEntry> past, future;
        bool restore(std::vector<HistoryEntry>& from, std::vector<HistoryEntry>& to);
        void applyEdit(Groove, std::optional<double> bpm);
        int scene = 0, queued = -1;
        double jumpBeat = 0;
        bool wantsToPlay = false;       // until stop(): playback resumes if something else stops it
        juce::uint32 resumeAt = 0;
        bool songMode = false, touched = false;
        int profile = 0;
        juce::String songName;
        juce::Random random;
        std::array<juce::String, kTracks> appliedSounds;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Session)
    };
}
