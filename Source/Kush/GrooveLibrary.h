#pragma once
#include "Groove.h"
#include <array>

namespace Kush::Library
{
    enum class Idiom
    {
        Dub,
        Acid,
        Jungle,
        TrapDrill,
        Amapiano,
        JazzSoul,
        TranceRave,
        FunkDisco,
        TechnoClub,
        Chiptune
    };

    struct Kit
    {
        std::array<const char*, kTracks> sounds; // exact Sound names from Sounds.cpp
        std::array<float, kTracks> reverb;       // 0..1 reverb bus send per track
        std::array<float, kTracks> echo;         // 0..1 echo/dub delay bus send per track
        bool usesBreak = false;                  // true when track 0 is a 16-slice breakbeat
    };

    struct Style
    {
        const char* name;
        const char* badge; // short iconic engine/character tag for the family tree UI
        int bpm, shuffle;
        int root, scale;   // default Scales::Key (root 0..11, scale 0..11)
        Idiom idiom;
        int kitIndex;      // index into curated genre kits
        // Each hexadecimal digit is a sixteenth-note position in one bar.
        const char *kick, *snare, *hat, *open, *perc, *bass, *stabs, *lead;
        const char *degrees, *chords; // scale steps, with 7 denoting an octave
    };

    struct FamilyInfo
    {
        const char* name;
        int parent;            // parent lineage index (-1 = foundational root)
        const char* ancestry;  // lineage trail shown in the Family Tree header
    };

    // 14 historically-rooted musical lineages (8 genres per lineage = 112 genres x 64 presets = 7,168 grooves)
    inline constexpr FamilyInfo familyTree[] {
        { "Dub & Sound System",        -1, "ROOT  /  Kingston Sound System -> Sub, Siren & Tape Echo" },
        { "Funk, Disco & Boogie",      -1, "ROOT  /  1970s Groove Engine -> Pocket, Slap & Four-on-Floor" },
        { "Afro, Latin & Global",      -1, "ROOT  /  Diaspora Polyrhythm -> Amapiano, Afro & Dembow" },
        { "Cosmic, Synth & Retro",     -1, "ROOT  /  Kosmische & Analog -> Synthwave, Vapor & 8-Bit" },
        { "Wave & Industrial",         -1, "ROOT  /  Post-Punk Machines -> Darkwave, EBM & Industrial" },
        { "Hip Hop, Boom Bap & Lo-Fi",  1, "Funk & Dub  ->  Breakbeats, MPC Swing & Dusty Crates" },
        { "Trap, Drill & Modern Rap",   5, "Hip Hop  ->  808 Glide Sub, Triplet Hats & Drill" },
        { "House & Modern Club",        1, "Disco & Funk  ->  Chicago 4x4, Acid, Stutter & Afro House" },
        { "Detroit & Modern Techno",    7, "House & Electro  ->  Detroit, Dub, Melodic & Hard Techno" },
        { "Trance, Rave & Hardcore",    8, "Techno & Acid  ->  Goa, Psy, Supersaws & Gabber" },
        { "UK Sound System & Bass",     0, "Dub & House  ->  2-Step Garage, Grime, Dubstep & Riddim" },
        { "Jungle & Drum and Bass",    10, "Dub & Breaks  ->  Amen Chops, Reese Sub, Liquid & Neuro" },
        { "US Club & Pop-Electro",      1, "Electro & House  ->  Baltimore, Jersey, Footwork & Hyperpop" },
        { "Jazz, Soul & Organic",      -1, "ROOT  /  Live Harmony -> Acid Jazz, Bossa, Breaks & Organic" }
    };
    inline constexpr const char* families[] {
        "Dub & Sound System", "Funk, Disco & Boogie", "Afro, Latin & Global", "Cosmic, Synth & Retro",
        "Wave & Industrial", "Hip Hop, Boom Bap & Lo-Fi", "Trap, Drill & Modern Rap", "House & Modern Club",
        "Detroit & Modern Techno", "Trance, Rave & Hardcore", "UK Sound System & Bass", "Jungle & Drum and Bass",
        "US Club & Pop-Electro", "Jazz, Soul & Organic"
    };

    constexpr int perFamily = 8, variations = 64;
    constexpr int familyCount = (int) std::size(families);
    constexpr int styleCount = perFamily * familyCount;
    constexpr int size = styleCount * variations;

    const Style& style(int preset);
    const Kit& kit(int preset);
    int findStyle(const char* name);
    juce::String name(int preset);
    Pattern pattern(int preset, int track, const Scales::Key&, Section, int bars, bool fixedLength = false);
    Scene arrange(const Groove&, int scene, int preset, int onlyTrack);
    /** Builds a full 8-scene structured song (Intro -> Verse -> Build -> Drop -> Breakdown -> Build -> Peak Drop -> Outro)
        with genre-authentic sounds, key/scale, swing, and filter automation sweeps. */
    void arrangeFullSong(Groove&, int preset);
    /** Applies the genre's 8-track sound palette (skipping Looper tracks) and key/swing to a Groove. */
    void applyGenrePalette(Groove&, int preset, bool applyKey = true);
    void setSection(Groove&, int scene, Section);
}
