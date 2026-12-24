#pragma once

#include "../Model/Scales.h"
#include <juce_data_structures/juce_data_structures.h>
#include <array>
#include <vector>
#include <optional>
#include <map>

/**
    The song as Kush sees it: eight tracks by eight scenes, with a pattern of steps in each cell.
    Plain values with no audio in them, so undo is just keeping old copies.
*/
namespace Kush
{
    inline constexpr int kTracks = 8, kScenes = 8;
    inline constexpr int kStepsPerBar = 16, kStepsPerBeat = 4, kMaxSteps = 64 * kStepsPerBar;
    inline constexpr int kDrumRows = 16, kFirstDrumNote = 48;   // the Drum Sampler's pads
    inline constexpr int kMaxPartOctave = 4;   // how far a part can be moved up or down
    inline constexpr int kGhost = 45, kNormal = 95, kAccent = 127;

    struct Note
    {
        int step = 0, length = 1, pitch = 60, velocity = kNormal;
        bool operator==(const Note&) const = default;
    };

    enum class Section { Groove, Intro, Verse, Breakdown, Build, Drop, Bridge, Outro };
    inline constexpr const char* sectionNames[] { "Groove", "Intro", "Verse", "Breakdown", "Build up", "Drop", "Bridge", "Outro" };
    inline constexpr int kSections = (int) std::size(sectionNames);

    struct Pattern
    {
        int steps = kStepsPerBar;   // 1 to 64 bars
        std::vector<Note> notes;    // by step, then pitch

        bool fixedLength = false;
        int preset = -1;       // manual edits detach a part from the section arranger
        int feel = 0;          // local shuffle when the song swing is zero
        /** Recorded control moves, by the Sound page control's name: one value (0 to 1) per step, or -1 where none. */
        std::map<juce::String, std::vector<float>> automation;
        /** A lane's value at a step and its fraction, gliding between written steps; -1 when the lane is empty. */
        float automated(const juce::String& control, double step) const;

        /** The note of this pitch that starts here, or nullptr. */
        const Note* at(int step, int pitch) const;
        /** The note of this pitch sounding here, wherever it started, or nullptr. */
        const Note* covering(int step, int pitch) const;
        /** Adds a note, cutting short or replacing notes of the same pitch in its way. */
        void add(Note);
        bool remove(int step, int pitch);
        /** Changes the length in steps. Growing repeats what's there; shrinking drops what's past the end. */
        void setSteps(int newSteps);
        bool operator==(const Pattern&) const = default;
    };

    enum class Module { Instrument, Drums, Slicer, Looper };
    inline constexpr const char* moduleNames[] { "Instrument", "Drums", "Beat slicer", "Looper" };

    /** Live input & loop sub-modules inside the Looper: clean audio, Hachi guitar/bass pedalboards, or AIRA-inspired vocal strip. */
    enum class LooperRig { Clean, Guitar, Bass, Vocal };
    inline constexpr const char* looperRigNames[] { "Clean", "Guitar", "Bass guitar", "Vocal" };
    inline constexpr int kLooperRigs = (int) std::size(looperRigNames);

    struct Loop
    {
        juce::String audioFile;
        int audioBars = 1, loopBars = 0;
        std::array<juce::String, 3> overdubs {};
        std::array<bool, 4> muted {};
        int layers() const
        {
            if (audioFile.isEmpty()) return 0;
            int count = 1;
            for (auto& file : overdubs) if (file.isNotEmpty()) ++count;
            return count;
        }
        bool operator==(const Loop&) const = default;
    };

    struct Scene : Loop
    {
        std::array<Pattern, kTracks> patterns;
        std::array<int, kTracks> octaves {};
        int playbackPitch(int track, int pitch) const
        {
            const int shifted = pitch + 12 * octaves[(size_t) track];
            // Keep the pitch class at the ends of the MIDI range.
            if (shifted < 0) return pitch % 12;
            if (shifted > 127) return 127 - (127 - pitch) % 12;
            return shifted;
        }

        // Negative lane: the old scene-wide audio row. Songs move it into a Looper track when they open.
        std::map<int, Loop> loops;
        Loop& loop(int lane) { return lane < 0 ? static_cast<Loop&>(*this) : loops[lane]; }
        const Loop& loop(int lane) const
        {
            static const Loop empty;
            return lane < 0 ? static_cast<const Loop&>(*this) : loops.count(lane) ? loops.at(lane) : empty;
        }
        std::map<int, std::pair<Pattern, int>> parked;
        int repeats = 1;   // how many times the song plays it

        Section section = Section::Groove;
        std::optional<Scales::Key> key;

        /** As long as its longest pattern, including empty recording space; shorter ones loop inside it. */
        int steps() const;
        bool isEmpty() const;
        bool operator==(const Scene&) const = default;
    };

    struct TrackSettings
    {
        juce::String sound;    // a name from SoundBank
        bool drums = false;
        std::array<juce::String, 4> savedSounds {};
        LooperRig looperRig() const
        {
            if (sound == "Guitar" || sound.startsWith("Guitar: ")) return LooperRig::Guitar;
            if (sound == "Bass"   || sound.startsWith("Bass: "))   return LooperRig::Bass;
            if (sound == "Vocal"  || sound.startsWith("Vocal: "))  return LooperRig::Vocal;
            return LooperRig::Clean;
        }
        juce::String looperPreset() const
        {
            return sound.contains(": ") ? sound.fromFirstOccurrenceOf(": ", false, false) : juce::String();
        }
        Module module() const
        {
            if (sound == "Looper" || looperRig() != LooperRig::Clean) return Module::Looper;
            if (sound.startsWith("Break ")) return Module::Slicer;
            return drums ? Module::Drums : Module::Instrument;
        }
        bool operator==(const TrackSettings&) const = default;
    };

    struct Groove
    {
        std::array<Scene, kScenes> scenes;
        std::array<TrackSettings, kTracks> tracks;
        Scales::Key key { 9, 1 };   // A minor
        static constexpr std::array<int, 8> tunings { 415, 424, 432, 436, 440, 442, 444, 448 };
        int concertA = 440;
        int swing = 0;              // 0 to 66: how late every second step is, as a % of half a step

        /** The scenes the song plays, in order: those with something in them. */
        std::vector<int> songOrder() const;
        juce::Result joinScenes(int first, int count);
        void switchModule(int track, Module);
        /** Moves the old Audio row's scene audio into a Looper track (an existing Looper, or the last track),
            so every loop lives in a slot like any other. Returns the track, or -1 if there was nothing to move. */
        int adoptSceneAudio();

        Scales::Key sceneKey(int index) const { return scenes[(size_t) index].key.value_or(key); }
        void setSceneKey(int index, std::optional<Scales::Key>);

        juce::ValueTree toTree() const;
        /** Reads a saved groove. Values out of range are corrected, and unusable notes dropped. */
        static Groove fromTree(const juce::ValueTree&);
        bool operator==(const Groove&) const = default;

        static inline const juce::Identifier treeType { "KUSH" };
    };

    /** The styles "Roll one" can write, picked from what the track is for. */
    enum class Role { Drums, Percussion, Bass, Stab, Lead, Pad };
    Role roleOf(int track);

    /** Writes a new techno pattern for a role: always in key, never the same twice. */
    Pattern rollOne(Role, const Scales::Key&, int steps, juce::Random&);

    /** The nth note of the key (0 = the root) counted up from the root at or above `from`. */
    int noteInKey(const Scales::Key&, int from, int degree);

    /** Moves the groove to another key: notes keep their octave, and land on the new scale. */
    void changeKey(Groove&, Scales::Key);

    /** The song a new session opens with: something already playing in the first scene. */
    Groove starterGroove();
    /** A name for a song nobody has named, e.g. "Velvet Basement". */
    juce::String songName(juce::Random&);
}
