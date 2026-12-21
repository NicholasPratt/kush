#include "Sounds.h"
#include "../Audio/AnalogSynth.h"
#include "../Audio/DrumSampler.h"
#include "../Audio/KeySampler.h"
#include <algorithm>
#include <iterator>

namespace Kush
{
    namespace
    {
        // The engine's factory synth patches, from the same data its own preset list uses.
        struct SynthPatch
        {
            const char* category;
            const char* name;
            double saw, pulse, sub, cutoff, resonance, envelope, attack, decay, sustain, release;
            int voice, octave, chorus;
            double pwm, filterLfo, glide, noise;
        };
        constexpr SynthPatch kPatches[] {
#include "../Audio/AnalogSynthPresets.inc"
        };

        std::vector<Sound> makeSounds()
        {
            using Controls = std::vector<std::pair<juce::String, float>>;
            std::vector<Sound> all;

            const auto pad = [](int number, const char* control, float value) { return std::pair { "pad" + juce::String(number) + control, value }; };
            all.push_back({ "Kits", "Warehouse Kit", DrumSampler::xmlTypeName, { pad(1, "Tune", -2.0f), pad(1, "Level", 2.0f), pad(3, "Level", -7.0f), pad(4, "Level", -6.0f), pad(6, "Level", -4.0f) }, true });
            all.push_back({ "Kits", "Tight Kit", DrumSampler::xmlTypeName, { pad(1, "Decay", 0.5f), pad(2, "Decay", 0.5f), pad(3, "Decay", 0.4f), pad(3, "Level", -7.0f), pad(4, "Decay", 0.35f), pad(4, "Level", -6.0f), pad(6, "Decay", 0.6f), pad(13, "Level", -8.0f) }, true });
            all.push_back({ "Kits", "Subterranean Kit", DrumSampler::xmlTypeName, { pad(1, "Tune", -5.0f), pad(1, "Tone", -0.4f), pad(2, "Tune", -4.0f), pad(3, "Tune", -3.0f), pad(3, "Level", -8.0f), pad(4, "Tune", -3.0f), pad(4, "Level", -8.0f), pad(6, "Tune", -3.0f), pad(6, "Tone", -0.4f) }, true });
            all.push_back({ "Kits", "Rave Kit", DrumSampler::xmlTypeName, { pad(1, "Tune", 1.0f), pad(1, "Tone", 0.3f), pad(1, "Level", 2.0f), pad(3, "Tune", 2.0f), pad(3, "Level", -6.0f), pad(4, "Tune", 2.0f), pad(4, "Level", -5.0f), pad(6, "Tone", 0.3f) }, true });
            all.push_back({ "Kits", "Straight Electronic Kit", DrumSampler::xmlTypeName, {}, true });
            all.push_back({ "Kits", "Acoustic Kit", DrumSampler::xmlTypeName, {}, true, true });

            const auto synth = [&](const char* category, const char* name, Controls controls)
            {
                // Mono plays six voices in unison, far louder than one voice of a chord.
                for (auto& [id, value] : controls)
                    if (id == "voiceMode" && juce::exactlyEqual(value, (float) AnalogSynth::Mono))
                    {
                        controls.push_back({ "volume", -16.0f });
                        break;
                    }
                all.push_back({ category, name, AnalogSynth::xmlTypeName, std::move(controls) });
            };
            constexpr float mono = AnalogSynth::Mono, poly = AnalogSynth::PolyI;
            synth("Techno", "Acid Drip", { { "saw", 1.0f }, { "sub", 0.0f }, { "cutoff", 0.28f }, { "resonance", 0.78f }, { "envAmount", 0.55f }, { "attack", 0.0f }, { "decay", 0.24f }, { "sustain", 0.0f }, { "release", 0.1f }, { "voiceMode", mono }, { "glide", 0.12f }, { "chorus", 0.0f } });
            synth("Techno", "Square Acid", { { "saw", 0.0f }, { "pulse", 1.0f }, { "pwm", 0.0f }, { "sub", 0.0f }, { "cutoff", 0.3f }, { "resonance", 0.7f }, { "envAmount", 0.5f }, { "attack", 0.0f }, { "decay", 0.3f }, { "sustain", 0.0f }, { "release", 0.1f }, { "voiceMode", mono }, { "glide", 0.15f }, { "chorus", 0.0f } });
            synth("Techno", "Concrete Sub", { { "saw", 0.0f }, { "sub", 1.0f }, { "cutoff", 0.22f }, { "resonance", 0.1f }, { "envAmount", 0.15f }, { "attack", 0.0f }, { "decay", 0.4f }, { "sustain", 0.5f }, { "release", 0.12f }, { "voiceMode", mono }, { "chorus", 0.0f } });
            synth("Techno", "Dub Stab", { { "saw", 0.8f }, { "pulse", 0.5f }, { "sub", 0.2f }, { "cutoff", 0.38f }, { "resonance", 0.35f }, { "envAmount", 0.4f }, { "attack", 0.0f }, { "decay", 0.25f }, { "sustain", 0.0f }, { "release", 0.25f }, { "voiceMode", poly }, { "chorus", 1.0f } });
            synth("Techno", "Laser Tag", { { "saw", 0.7f }, { "pulse", 0.7f }, { "sub", 0.0f }, { "cutoff", 0.45f }, { "resonance", 0.6f }, { "envAmount", 0.6f }, { "attack", 0.0f }, { "decay", 0.2f }, { "sustain", 0.1f }, { "release", 0.2f }, { "voiceMode", mono }, { "glide", 0.08f }, { "chorus", 1.0f } });
            synth("Techno", "Smoke Machine", { { "saw", 0.7f }, { "pulse", 0.4f }, { "sub", 0.3f }, { "noise", 0.12f }, { "cutoff", 0.36f }, { "resonance", 0.25f }, { "envAmount", 0.15f }, { "lfoAmount", 0.12f }, { "lfoRate", 0.15f }, { "attack", 0.5f }, { "decay", 0.6f }, { "sustain", 0.8f }, { "release", 0.6f }, { "voiceMode", poly }, { "chorus", 3.0f } });
            synth("Techno", "Hoover", { { "saw", 1.0f }, { "pulse", 1.0f }, { "sub", 0.6f }, { "cutoff", 0.7f }, { "resonance", 0.15f }, { "envAmount", 0.1f }, { "lfoRate", 0.6f }, { "attack", 0.05f }, { "decay", 0.5f }, { "sustain", 0.8f }, { "release", 0.25f }, { "voiceMode", mono }, { "glide", 0.35f }, { "chorus", 3.0f } });
            synth("Techno", "Steam Hiss", { { "saw", 0.0f }, { "sub", 0.0f }, { "noise", 1.0f }, { "hpf", 3.0f }, { "cutoff", 0.7f }, { "resonance", 0.4f }, { "envAmount", 0.3f }, { "attack", 0.0f }, { "decay", 0.2f }, { "sustain", 0.0f }, { "release", 0.2f }, { "voiceMode", poly }, { "chorus", 0.0f } });

            const juce::StringArray banks { "Upright Piano", "FM Electric Piano", "Harpsichord", "Orchestral Strings", "Finger Bass" };
            for (int i = 0; i < banks.size(); ++i)
                all.push_back({ "Sampled", banks[i], KeySampler::xmlTypeName, { { "soundBank", (float) (i + 1) } } });

            for (auto& p : kPatches)
                synth(p.category, p.name, { { "saw", (float) p.saw }, { "pulse", (float) p.pulse }, { "sub", (float) p.sub }, { "cutoff", (float) p.cutoff }, { "resonance", (float) p.resonance },
                                            { "envAmount", (float) p.envelope }, { "attack", (float) p.attack }, { "decay", (float) p.decay }, { "sustain", (float) p.sustain }, { "release", (float) p.release },
                                            { "voiceMode", (float) p.voice }, { "range", (float) p.octave }, { "chorus", (float) p.chorus }, { "pwm", (float) p.pwm }, { "lfoAmount", (float) p.filterLfo },
                                            { "glide", (float) p.glide }, { "noise", (float) p.noise } });
            return all;
        }
    }

    const std::vector<Sound>& sounds()
    {
        static const auto all = makeSounds();
        return all;
    }

    const Sound* findSound(const juce::String& name)
    {
        for (auto& s : sounds())
            if (s.name == name)
                return &s;
        return nullptr;
    }

    const Sound& neighbourOf(const Sound& sound, int by)
    {
        std::vector<const Sound*> same;
        for (auto& s : sounds())
            if (s.drums == sound.drums)
                same.push_back(&s);
        const auto at = std::find_if(same.begin(), same.end(), [&](const Sound* s) { return s->name == sound.name; });
        const int size = (int) same.size(), index = at == same.end() ? 0 : (int) (at - same.begin());
        return *same[(size_t) (((index + by) % size + size) % size)];
    }

    const Sound& nextCategory(const Sound& sound, int direction)
    {
        const Sound* s = &sound;
        for (size_t i = 0; i < sounds().size() && s->category == sound.category; ++i)
            s = &neighbourOf(*s, direction);
        if (direction < 0)   // landed on the category's last sound: go to its first
            while (neighbourOf(*s, -1).category == s->category && &neighbourOf(*s, -1) != s && neighbourOf(*s, -1).category != sound.category)
                s = &neighbourOf(*s, -1);
        return *s;
    }
}
