#pragma once
#include "Groove.h"

namespace Kush::Library
{
    struct Style
    {
        const char* name;
        int bpm, shuffle;
        // Each hexadecimal digit is a sixteenth-note position in one bar.
        const char *kick, *snare, *hat, *open, *perc, *bass, *stabs, *lead;
        const char *degrees, *chords; // scale steps, with 7 denoting an octave
    };

    inline constexpr const char* families[] {
        "Cosmic & electronic", "Disco & funk", "Wave & industrial", "Hip hop & beats",
        "House", "Techno", "Trance & hardcore", "Breaks & bass", "Jungle & DnB", "Club connections"
    };
    constexpr int perFamily = 8, variations = 64;
    constexpr int styleCount = perFamily * (int) std::size(families);
    constexpr int size = styleCount * variations;

    const Style& style(int preset);
    juce::String name(int preset);
    Pattern pattern(int preset, int track, const Scales::Key&, Section, int bars, bool fixedLength = false);
    Scene arrange(const Groove&, int scene, int preset, int onlyTrack);
    void setSection(Groove&, int scene, Section);
}
