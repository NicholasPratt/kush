#pragma once

#include <juce_core/juce_core.h>
#include <vector>

namespace Kush
{
    /** A sound a track can use: one of the engine's instruments with its controls set. */
    struct Sound
    {
        juce::String category, name, instrument;             // instrument: the engine's plugin type
        std::vector<std::pair<juce::String, float>> controls; // the ones that differ from the defaults
        bool drums = false, acoustic = false;                 // acoustic: which factory kit
        int builtInBreak = 0;                                 // 1..6: built-in 16-slice vintage breakbeat in DrumSampler
    };

    /** Every sound, techno ones first. Names are unique: songs refer to them by name. */
    const std::vector<Sound>& sounds();
    const Sound* findSound(const juce::String& name);
    /** The sound `by` places along among those of the same kind (drums or not), wrapping round. */
    const Sound& neighbourOf(const Sound&, int by);
    /** The first sound of the next or previous category of the same kind. */
    const Sound& nextCategory(const Sound&, int direction);

    /** What plays a sound: a synth engine ("Super Saw"), "Sampler", "Drum Kit" or "Pulse 16". */
    juce::String engineOf(const Sound&);
    /** The engines with sounds of this kind, in browsing order. */
    juce::StringArray enginesFor(bool drums);
    /** The types (banks) an engine has sounds in, in list order. */
    juce::StringArray typesFor(bool drums, const juce::String& engine);
    /** An engine's sounds of one type, in list order. */
    std::vector<const Sound*> soundsFor(bool drums, const juce::String& engine, const juce::String& type);
}
