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
    };

    /** Every sound, techno ones first. Names are unique: songs refer to them by name. */
    const std::vector<Sound>& sounds();
    const Sound* findSound(const juce::String& name);
    /** The sound `by` places along among those of the same kind (drums or not), wrapping round. */
    const Sound& neighbourOf(const Sound&, int by);
    /** The first sound of the next or previous category of the same kind. */
    const Sound& nextCategory(const Sound&, int direction);
}
