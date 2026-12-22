#include "Sounds.h"
#include "../Audio/AnalogSynth.h"
#include "../Audio/PocketFM.h"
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

            // The newer engines, by type. Each recipe has variations, and a pumping version in "Pumping".
            struct Recipe
            {
                const char* category;
                const char* name;
                int mode;
                float cutoff, resonance, depth, character, attack, decay, sustain, release, volume = 0, ratio = 2;
            };
            using M = PocketFM::Mode;
            constexpr Recipe recipes[] {
                // Super Saw: depth detunes, character spreads the saws across the stereo field.
                { "Leads", "Anthem Lead", M::SuperSaw, .66f, .18f, .42f, .55f, .01f, .5f, .8f, .32f },
                { "Leads", "Trance Lead", M::SuperSaw, .72f, .12f, .55f, .7f, 0, .45f, .75f, .45f },
                { "Leads", "Hands Up Lead", M::SuperSaw, .82f, .1f, .32f, .4f, 0, .35f, .7f, .25f },
                { "Leads", "Arena Saw Lead", M::SuperSaw, .58f, .35f, .6f, .8f, .03f, .6f, .85f, .5f },
                { "Pads", "Hyper Pad", M::SuperSaw, .5f, .1f, .7f, 1, .55f, .8f, .9f, .7f },
                { "Pads", "Aurora Saws", M::SuperSaw, .42f, .15f, .85f, 1, .75f, .9f, .95f, .85f },
                { "Pads", "Cathedral Saws", M::SuperSaw, .56f, .05f, .5f, .9f, .45f, .7f, .85f, .9f },
                { "Stabs", "Rave Stab", M::SuperSaw, .62f, .2f, .5f, .7f, 0, .26f, 0, .2f },
                { "Stabs", "Euphoric Chord", M::SuperSaw, .7f, .12f, .6f, .9f, 0, .4f, .25f, .35f },
                { "Stabs", "Big Room Stab", M::SuperSaw, .78f, .25f, .4f, .6f, 0, .2f, 0, .15f },
                { "Bass", "Saw Wall Bass", M::SuperSaw, .4f, .2f, .2f, .15f, 0, .35f, .7f, .1f, -4 },
                { "Plucks", "Saw Pluck", M::SuperSaw, .55f, .22f, .4f, .75f, 0, .2f, 0, .28f },
                // Phat Pulse: depth moves the pulse widths, character brings in the sub.
                { "Bass", "Phat Pulse Bass", M::PhatPulse, .34f, .3f, .2f, .8f, 0, .32f, .6f, .08f, -5 },
                { "Bass", "Rubber Square Bass", M::PhatPulse, .3f, .45f, .05f, 1, 0, .25f, .4f, .06f, -5 },
                { "Bass", "Wide Pulse Bass", M::PhatPulse, .4f, .2f, .6f, .6f, 0, .4f, .7f, .1f, -5 },
                { "Leads", "Pulse Lead", M::PhatPulse, .6f, .25f, .5f, .3f, 0, .5f, .8f, .25f },
                { "Leads", "Chip Lead", M::PhatPulse, .92f, 0, 0, 0, 0, .3f, .9f, .1f },
                { "Leads", "Square Hero Lead", M::PhatPulse, .7f, .35f, .3f, .4f, .02f, .45f, .85f, .3f },
                { "Pads", "PWM Pad", M::PhatPulse, .46f, .1f, .9f, .25f, .6f, .8f, .9f, .7f },
                { "Pads", "Velour Pulse Pad", M::PhatPulse, .38f, .18f, 1, .4f, .8f, .9f, .95f, .85f },
                { "Keys", "Pulse Keys", M::PhatPulse, .5f, .15f, .4f, .2f, 0, .45f, .3f, .3f },
                { "Brass", "Pulse Brass", M::PhatPulse, .52f, .22f, .45f, .3f, .12f, .5f, .75f, .3f },
                { "Stabs", "House Pulse Stab", M::PhatPulse, .58f, .3f, .25f, .35f, 0, .22f, 0, .18f },
                { "Sequences", "Pulse Sequence", M::PhatPulse, .48f, .4f, .35f, .5f, 0, .18f, 0, .12f },
                // String Machine: depth adds the octave above, character is the ensemble's swirl.
                { "Strings", "Ensemble Strings", M::StringMachine, .5f, .05f, .5f, .8f, .35f, .7f, .9f, .6f },
                { "Strings", "Octave Ensemble", M::StringMachine, .6f, .05f, 1, .9f, .3f, .7f, .9f, .55f },
                { "Strings", "Chamber Machine", M::StringMachine, .44f, .1f, .3f, .6f, .25f, .6f, .85f, .5f },
                { "Strings", "Silk Machine", M::StringMachine, .38f, .08f, .6f, 1, .55f, .8f, .9f, .8f },
                { "Pads", "Machine Pad", M::StringMachine, .34f, .12f, .7f, 1, .8f, .9f, .95f, .9f },
                { "Pads", "Frozen Ensemble", M::StringMachine, .3f, .2f, .9f, 1, .9f, .9f, 1, 1 },
                { "Brass", "Machine Brass", M::StringMachine, .48f, .22f, .5f, .4f, .1f, .5f, .8f, .3f },
                { "Organs", "Machine Organ", M::StringMachine, .62f, 0, .8f, .5f, 0, .3f, 1, .12f },
                { "Stabs", "Disco String Stab", M::StringMachine, .6f, .1f, .6f, .9f, 0, .28f, 0, .3f },
                // Karplus: depth is how long the string rings, character how hard it is picked.
                { "Plucks", "Nylon Pluck", M::Karplus, .55f, .05f, .45f, .35f, 0, .9f, 1, .3f },
                { "Plucks", "Steel Pluck", M::Karplus, .8f, .05f, .6f, .8f, 0, .9f, 1, .35f },
                { "Plucks", "Harp Pluck", M::Karplus, .7f, 0, .75f, .5f, 0, .9f, 1, .6f },
                { "Plucks", "Muted Pluck", M::Karplus, .45f, .1f, .15f, .4f, 0, .9f, 1, .12f },
                { "Plucks", "Koto Pluck", M::Karplus, .75f, .2f, .5f, .9f, 0, .9f, 1, .4f },
                { "Bass", "Plucked Bass", M::Karplus, .36f, .15f, .4f, .3f, 0, .9f, 1, .12f, 3 },
                { "Bass", "Upright Pluck Bass", M::Karplus, .3f, .05f, .55f, .2f, 0, .9f, 1, .15f, 3 },
                { "Keys", "Dulcimer Keys", M::Karplus, .82f, .1f, .8f, .85f, 0, .9f, 1, .5f },
                { "Keys", "Glass Harp", M::Karplus, .9f, 0, .95f, .6f, 0, .9f, 1, .8f },
                { "Sequences", "Pluck Sequence", M::Karplus, .6f, .3f, .3f, .6f, 0, .9f, 1, .15f },
                { "Textures", "Rain Strings", M::Karplus, .7f, .05f, 1, 1, 0, .9f, 1, 1 },
                // Pocket FM, filed by type: depth is the growl, ratio the colour.
                { "Keys", "FM Bell Keys", M::FM, .85f, 0, .35f, 0, 0, .7f, .1f, .6f, 0, 3.5f },
                { "Keys", "FM Electric Keys", M::FM, .7f, 0, .3f, 0, 0, .55f, .2f, .35f, 0, 1 },
                { "Bass", "FM Rubber Bass", M::FM, .45f, .1f, .6f, 0, 0, .25f, .5f, .08f, -7, 1 },
                { "Plucks", "FM Marimba", M::FM, .8f, 0, .3f, 0, 0, .3f, 0, .2f, 0, 4 },
                { "Leads", "FM Reed Lead", M::FM, .65f, .1f, .55f, 0, .05f, .5f, .8f, .2f, 0, 2 },
                { "Textures", "FM Glass Cloud", M::FM, .9f, 0, .2f, 0, .7f, .9f, .9f, .9f, 0, 7 },
            };
            struct Variation { const char* word; float cutoff, resonance, depth, character, attack, decay, sustain, release; };
            constexpr Variation variations[] {
                { "", 0, 0, 0, 0, 0, 0, 0, 0 },
                { "Bright", .15f, 0, 0, .1f, 0, 0, 0, 0 },
                { "Dark", -.17f, -.05f, 0, 0, 0, 0, 0, 0 },
                { "Wide", 0, 0, .2f, .25f, 0, 0, 0, 0 },
                { "Soft", -.08f, 0, 0, 0, .25f, 0, 0, .15f },
                { "Tight", 0, 0, 0, 0, -1, -.5f, -.5f, -.5f },   // negative envelope values scale down
                { "Long", 0, 0, 0, 0, 0, .2f, 0, .25f },
                { "Hollow", 0, .3f, 0, 0, 0, 0, 0, 0 },
                { "Pumping", 0, 0, 0, 0, 0, 0, 0, 0 },
            };
            constexpr float engineVolume[] { -6, -6, -4, -9, -2, -4, -2, 1 };   // even levels across engines
            int number = 0;
            for (auto& r : recipes)
            {
                ++number;
                for (auto& v : variations)
                {
                    const auto shape = [](float value, float by) { return juce::jlimit(0.f, 1.f, by < 0 ? value * (1 + by) : value + by); };
                    const bool pumping = juce::String(v.word) == "Pumping";
                    Controls controls { { "pocketMode", (float) r.mode }, { "fmRatio", r.ratio },
                        { "cutoff", shape(r.cutoff, v.cutoff) }, { "resonance", juce::jlimit(0.f, 1.f, r.resonance + v.resonance) },
                        { "envAmount", shape(r.depth, v.depth) }, { "character", shape(r.character, v.character) },
                        { "attack", v.attack < 0 ? 0.f : shape(r.attack, v.attack) }, { "decay", shape(r.decay, v.decay) },
                        { "sustain", shape(r.sustain, v.sustain) }, { "release", shape(r.release, v.release) },
                        { "volume", juce::exactlyEqual(r.volume, 0.f) ? engineVolume[r.mode] : r.volume } };
                    if (pumping)
                    {
                        // Most pump on the beat; every third recipe pumps twice as fast.
                        controls.push_back({ "pump", .75f });
                        controls.push_back({ "pumpRate", number % 3 == 0 ? 1.f : 0.f });
                    }
                    const auto name = juce::String(v.word).isEmpty() ? juce::String(r.name) : juce::String(v.word) + " " + r.name;
                    all.push_back({ pumping ? "Pumping" : r.category, name, AnalogSynth::xmlTypeName, std::move(controls) });
                }
            }

            const juce::StringArray banks { "Upright Piano", "FM Electric Piano", "Harpsichord", "Orchestral Strings", "Finger Bass" };
            for (int i = 0; i < banks.size(); ++i)
                all.push_back({ "Sampled", banks[i], KeySampler::xmlTypeName, { { "soundBank", (float) (i + 1) } } });

            for (auto& p : kPatches)
                synth(p.category, p.name, { { "saw", (float) p.saw }, { "pulse", (float) p.pulse }, { "sub", (float) p.sub }, { "cutoff", (float) p.cutoff }, { "resonance", (float) p.resonance },
                                            { "envAmount", (float) p.envelope }, { "attack", (float) p.attack }, { "decay", (float) p.decay }, { "sustain", (float) p.sustain }, { "release", (float) p.release },
                                            { "voiceMode", (float) p.voice }, { "range", (float) p.octave }, { "chorus", (float) p.chorus }, { "pwm", (float) p.pwm }, { "lfoAmount", (float) p.filterLfo },
                                            { "glide", (float) p.glide }, { "noise", (float) p.noise } });

            // Bring each type together in one bank, whichever engine plays it. Drums keep their order.
            static const juce::StringArray order { "Techno", "Pumping", "Bass", "Leads", "Stabs", "Plucks", "Keys", "Pads", "Strings",
                                                   "Brass", "Organs", "Sequences", "Textures", "Pocket FM", "Wub Bass", "Sampled" };
            const auto rank = [](const Sound& s) { return s.drums ? -1 : order.contains(s.category) ? order.indexOf(s.category) : order.size(); };
            std::stable_sort(all.begin(), all.end(), [&](const Sound& a, const Sound& b) { return rank(a) < rank(b); });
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

    juce::String engineOf(const Sound& sound)
    {
        if (sound.drums) return sound.category == "Pulse 16" ? "Pulse 16" : sound.category == "Break slicer" ? "Slicer" : "Drum Kit";
        if (sound.instrument == KeySampler::xmlTypeName) return "Sampler";
        static const char* names[] { "Analog", "Pocket FM", "Pocket Strings", "Wub", "Super Saw", "Phat Pulse", "String Machine", "Karplus" };
        for (auto& [id, value] : sound.controls)
            if (id == "pocketMode")
                return names[juce::jlimit(0, 7, juce::roundToInt(value))];
        return names[0];
    }

    juce::StringArray enginesFor(bool drums)
    {
        static const juce::StringArray order { "Drum Kit", "Pulse 16", "Super Saw", "Phat Pulse", "String Machine", "Karplus",
                                               "Analog", "Pocket FM", "Pocket Strings", "Wub", "Sampler" };
        juce::StringArray result;
        for (auto& engine : order)
            for (auto& s : sounds())
                if (s.drums == drums && engineOf(s) == engine)
                {
                    result.add(engine);
                    break;
                }
        return result;
    }

    juce::StringArray typesFor(bool drums, const juce::String& engine)
    {
        juce::StringArray result;
        for (auto& s : sounds())
            if (s.drums == drums && engineOf(s) == engine)
                result.addIfNotAlreadyThere(s.category);
        return result;
    }

    std::vector<const Sound*> soundsFor(bool drums, const juce::String& engine, const juce::String& type)
    {
        std::vector<const Sound*> result;
        for (auto& s : sounds())
            if (s.drums == drums && s.category == type && engineOf(s) == engine)
                result.push_back(&s);
        return result;
    }
}
