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

            const auto kit = [&](const juce::String& name, float pitch, float decay, float sweep, float metal)
            {
                Controls controls { { "synthesis", 1 }, pad(3, "Choke", 1), pad(4, "Choke", 1), pad(12, "Choke", 1) };
                for (int i = 1; i <= 16; ++i)
                {
                    const bool kick = i == 1 || i == 15;
                    controls.push_back(pad(i, "Tune", pitch));
                    controls.push_back(pad(i, "Decay", decay));
                    controls.push_back(pad(i, "Bend", sweep));
                    controls.push_back(pad(i, "Metal", kick ? metal * .18f : metal));
                    controls.push_back(pad(i, "Level", kick ? 0.f : -4.f));
                }
                all.push_back({ "Pulse 16", name, DrumSampler::xmlTypeName, std::move(controls), true });
            };
            kit("Basement Pressure", -1, .74f, .65f, .22f);
            kit("Chrome Insects", 4, .32f, .33f, .92f);
            kit("Deep Orbit", -4, .96f, .15f, .43f);
            kit("Rubber Circuit", 2, .55f, .98f, .63f);

            // Each family has a distinct tuning or oscillator recipe. The variations
            // move through short, sustained, bright and soft playing styles.
            constexpr const char* families[] { "Velvet", "Sunset", "Arcade", "Copper", "Hollow", "Jungle", "Lunar", "Neon",
                                               "Ocean", "Plastic", "Smoked", "Crystal", "Rust", "Violet", "Honey", "Midnight" };
            constexpr const char* styles[] { "Snap", "Skip", "Spark", "Jolt", "Bounce", "Rush", "Drift", "Glow",
                                             "Roll", "Wave", "Bloom", "Haze", "Cloud", "Tide", "Dream", "Mist" };
            for (int i = 0; i < 16; ++i)
                for (int j = 0; j < 16; ++j)
                    kit(juce::String(families[i]) + " " + styles[j] + " Kit", (float) (i - 8), .21f + .05f * (float) j,
                        .12f + .055f * ((i + 5 * j) % 16), .06f * ((7 * i + j) % 16));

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

            const auto fm = [&](const char* name, float ratio, float depth, float cutoff, float decay, float sustain, float release)
            {
                synth("Pocket FM", name, { { "pocketMode", 1 }, { "fmRatio", ratio }, { "envAmount", depth },
                    { "cutoff", cutoff }, { "attack", 0 }, { "decay", decay }, { "sustain", sustain }, { "release", release } });
            };
            fm("Tunnel Bass", 2, .52f, .46f, .26f, .39f, .06f);
            fm("Glass Canopy", 3.51f, .27f, .82f, .71f, .08f, .64f);
            fm("Sub Bloom", .5f, .24f, .36f, .42f, .75f, .14f);
            fm("Alloy Pluck", 7, .38f, .78f, .22f, 0, .18f);
            fm("Wire Stab", 1, .81f, .65f, .16f, .14f, .12f);
            fm("Midnight Rail FM", 1.41f, .46f, .69f, .55f, .29f, .38f);

            constexpr float ratios[] { .5f, 1, 1.01f, 1.41f, 1.5f, 2, 2.01f, 2.5f, 3, 3.5f, 4, 4.2f, 5, 5.5f, 6, 7 };
            constexpr const char* categories[] { "", "Pocket FM", "Strings", "Wub Bass" };
            constexpr const char* endings[] { "", " FM", " Strings", " Wub" };
            for (int mode = 1; mode <= 3; ++mode)
                for (int i = 0; i < 16; ++i)
                    for (int j = 0; j < 16; ++j)
                    {
                        const float family = (float) i / 15, length = (float) j / 15;
                        const float light = (float) ((i * 3 + j * 7) % 16) / 15;
                        const bool strings = mode == 2, bass = mode == 3;
                        const float depth = bass ? .6f + .4f * family : strings ? .08f + .87f * family : .08f + .7f * light;
                        const float character = bass ? (float) ((i + 4) % 9) / 8 : light;
                        Controls controls { { "pocketMode", (float) mode }, { "character", character }, { "fmRatio", ratios[i] },
                            { "cutoff", .39f + light * .48f }, { "resonance", .07f + family * (bass ? .6f : .3f) },
                            { "envAmount", depth }, { "attack", strings ? length * .81f : .02f },
                            { "decay", .1f + length * .72f }, { "sustain", (bass || strings ? .58f : .04f) + length * .39f },
                            { "release", .04f + length * (strings ? .85f : bass ? .14f : .38f) },
                            { "volume", bass ? -9.f : strings ? -4.f : -6.f } };
                        all.push_back({ categories[mode], juce::String(families[i]) + " " + styles[j] + endings[mode],
                                        AnalogSynth::xmlTypeName, std::move(controls) });
                    }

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
        static const Sound slices { "Break slicer", "Chopped break", DrumSampler::xmlTypeName, {}, true };
        if (name.length() == 38 && name.startsWith("Break ") && name.substring(6).containsOnly("0123456789abcdef"))
            return &slices;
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
        std::vector<const Sound*> banks;
        for (auto& s : sounds())
            if (s.drums == sound.drums && (banks.empty() || banks.back()->category != s.category))
                banks.push_back(&s);
        for (size_t i = 0; i < banks.size(); ++i)
            if (banks[i]->category == sound.category)
                return *banks[(direction < 0 ? i + banks.size() - 1 : i + 1) % banks.size()];
        return sound.category == "Break slicer" ? *findSound("Warehouse Kit") : sound;
    }
}
