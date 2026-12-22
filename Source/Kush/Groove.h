#pragma once

#include "../Model/Scales.h"
#include <juce_data_structures/juce_data_structures.h>
#include <array>
#include <vector>
#include <optional>

/**
    The song as Kush sees it: eight tracks by eight scenes, with a pattern of steps in each cell.
    Plain values with no audio in them, so undo is just keeping old copies.
*/
namespace Kush
{
    inline constexpr int kTracks = 8, kScenes = 8;
    inline constexpr int kStepsPerBar = 16, kStepsPerBeat = 4, kMaxSteps = 64 * kStepsPerBar;
    inline constexpr int kDrumRows = 16, kFirstDrumNote = 48;   // the Drum Sampler's pads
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

    struct Scene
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

        juce::String audioFile;
        int audioBars = 1;
        int loopBars = 0; // zero plays once per scene launch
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
