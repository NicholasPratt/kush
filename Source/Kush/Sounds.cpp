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
            // Genre-authentic tuned & shaped drum kits
            all.push_back({ "Kits", "Sound System Dub Kit", DrumSampler::xmlTypeName, {
                pad(1, "Tune", -3.0f), pad(1, "Tone", -0.35f), pad(1, "Level", 2.0f),
                pad(2, "Tune", 1.5f), pad(2, "Decay", 0.55f), pad(2, "Tone", 0.25f),
                pad(3, "Decay", 0.35f), pad(3, "Level", -7.0f), pad(4, "Level", -7.0f),
                pad(5, "Tune", 2.0f), pad(5, "Level", 2.0f), pad(16, "Level", -3.0f)
            }, true, true });
            all.push_back({ "Kits", "808 Sub Kit", DrumSampler::xmlTypeName, {
                pad(1, "Tune", -5.0f), pad(1, "Decay", 1.0f), pad(1, "Tone", -0.35f), pad(1, "Level", 2.5f),
                pad(2, "Tune", 1.0f), pad(2, "Decay", 0.45f), pad(3, "Tune", 3.0f), pad(3, "Decay", 0.3f), pad(3, "Level", -5.5f),
                pad(4, "Tune", 2.0f), pad(4, "Level", -5.0f), pad(6, "Tune", 1.0f), pad(6, "Level", 1.5f),
                pad(13, "Tune", 2.0f), pad(13, "Level", 2.0f)
            }, true });
            all.push_back({ "Kits", "909 Club Kit", DrumSampler::xmlTypeName, {
                pad(1, "Tune", 0.5f), pad(1, "Tone", 0.2f), pad(1, "Decay", 0.65f), pad(1, "Level", 2.0f),
                pad(2, "Tune", 2.0f), pad(2, "Tone", 0.25f), pad(3, "Tune", 1.0f), pad(3, "Level", -5.5f),
                pad(4, "Tune", 1.5f), pad(4, "Decay", 0.72f), pad(4, "Level", -4.5f), pad(6, "Level", 1.0f), pad(11, "Level", -3.5f)
            }, true });
            all.push_back({ "Kits", "Boom Bap Dusty Kit", DrumSampler::xmlTypeName, {
                pad(1, "Tune", -3.5f), pad(1, "Tone", -0.45f), pad(1, "Distortion", 0.25f), pad(1, "Level", 2.0f),
                pad(2, "Tune", -2.0f), pad(2, "Tone", -0.25f), pad(2, "Distortion", 0.22f), pad(2, "Level", 1.5f),
                pad(3, "Tune", -2.5f), pad(3, "Tone", -0.4f), pad(3, "Decay", 0.35f), pad(3, "Level", -6.5f),
                pad(4, "Tune", -2.0f), pad(4, "Tone", -0.35f), pad(4, "Level", -7.0f)
            }, true, true });
            all.push_back({ "Kits", "Jungle Break Kit", DrumSampler::xmlTypeName, {
                pad(1, "Tune", 3.5f), pad(1, "Decay", 0.42f), pad(1, "Tone", 0.15f), pad(1, "Level", 1.5f),
                pad(2, "Tune", 4.5f), pad(2, "Decay", 0.45f), pad(2, "Tone", 0.35f), pad(2, "Distortion", 0.20f), pad(2, "Level", 2.0f),
                pad(3, "Tune", 3.0f), pad(3, "Decay", 0.32f), pad(3, "Level", -5.0f), pad(4, "Tune", 3.0f), pad(4, "Level", -5.0f),
                pad(11, "Tune", 2.5f), pad(11, "Level", -4.0f), pad(14, "Tune", 5.0f), pad(14, "Decay", 0.35f)
            }, true, true });
            all.push_back({ "Kits", "Gabber Overdrive Kit", DrumSampler::xmlTypeName, {
                pad(1, "Tune", 1.0f), pad(1, "Decay", 0.88f), pad(1, "Tone", 0.45f), pad(1, "Distortion", 0.85f), pad(1, "Level", 2.5f),
                pad(2, "Distortion", 0.45f), pad(3, "Tune", 2.5f), pad(3, "Level", -5.0f), pad(4, "Tune", 2.5f), pad(4, "Level", -4.5f),
                pad(6, "Distortion", 0.35f), pad(6, "Level", 1.5f)
            }, true });
            all.push_back({ "Kits", "Afro Perc Kit", DrumSampler::xmlTypeName, {
                pad(1, "Tune", -2.0f), pad(1, "Tone", -0.25f), pad(1, "Level", 1.5f),
                pad(3, "Decay", 0.35f), pad(3, "Level", -6.0f), pad(5, "Tune", 3.0f), pad(5, "Level", 2.0f),
                pad(7, "Tune", 2.0f), pad(7, "Level", 1.5f), pad(8, "Tune", 3.0f), pad(8, "Level", 1.5f),
                pad(9, "Tune", 4.0f), pad(9, "Level", 1.5f), pad(16, "Level", 1.0f)
            }, true, true });
            all.push_back({ "Kits", "Digital Dancehall Kit", DrumSampler::xmlTypeName, {
                pad(1, "Tune", -1.5f), pad(1, "Decay", 0.65f), pad(1, "Level", 2.0f),
                pad(2, "Tune", 3.0f), pad(2, "Decay", 0.48f), pad(2, "Tone", 0.35f), pad(2, "Level", 2.0f),
                pad(3, "Tune", 2.0f), pad(3, "Decay", 0.28f), pad(3, "Level", -6.0f),
                pad(5, "Tune", 4.0f), pad(5, "Level", 2.0f), pad(13, "Tune", 3.0f), pad(13, "Level", 1.0f)
            }, true });
            // 6 Built-in Vintage 16-Slice Breaks (room-glued, bus-compressed, tempo-locked Akai S950 style!)
            all.push_back({ "Sliced Breaks", "Amen Break",          DrumSampler::xmlTypeName, {}, true, true, 1 });
            all.push_back({ "Sliced Breaks", "Think Break",         DrumSampler::xmlTypeName, {}, true, true, 2 });
            all.push_back({ "Sliced Breaks", "Apache Break",        DrumSampler::xmlTypeName, {}, true, true, 3 });
            all.push_back({ "Sliced Breaks", "Funky Drummer Break", DrumSampler::xmlTypeName, {}, true, true, 4 });
            all.push_back({ "Sliced Breaks", "Tech Break",          DrumSampler::xmlTypeName, {}, true, true, 5 });
            all.push_back({ "Sliced Breaks", "Hot Pants Break",     DrumSampler::xmlTypeName, {}, true, true, 6 });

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

            constexpr float ratios[] { .5f, 1, 1.01f, 1.41f, 1.5f, 2, 2.01f, 2.5f, 3, 3.5f, 4, 4.2f, 5, 5.5f, 6, 7 };
            constexpr const char* categories[] { "", "", "Strings", "Wub Bass" };
            constexpr const char* endings[] { "", "", " Strings", " Wub" };
            for (int mode = 2; mode <= 3; ++mode)
                for (int i = 0; i < 16; ++i)
                    for (int j = 0; j < 16; ++j)
                    {
                        const float family = (float) i / 15, length = (float) j / 15;
                        const float light = (float) ((i * 3 + j * 7) % 16) / 15;
                        const bool strings = mode == 2, bass = mode == 3;
                        const float depth = bass ? .6f + .4f * family : .08f + .87f * family;
                        const float character = bass ? (float) ((i + 4) % 9) / 8 : light;
                        Controls controls { { "pocketMode", (float) mode }, { "character", character }, { "fmRatio", ratios[i] },
                            { "cutoff", .39f + light * .48f }, { "resonance", .07f + family * (bass ? .6f : .3f) },
                            { "envAmount", depth }, { "attack", strings ? length * .81f : .02f },
                            { "decay", .1f + length * .72f }, { "sustain", .58f + length * .39f },
                            { "release", .04f + length * (strings ? .85f : .14f) },
                            { "volume", bass ? -9.f : -4.f } };
                        all.push_back({ categories[mode], juce::String(families[i]) + " " + styles[j] + endings[mode],
                                        AnalogSynth::xmlTypeName, std::move(controls) });
                    }

            // Classic FM (4-Op TX81Z / DX7): 100 iconic FM archetypes x 9 dynamic variations = 900 categorized sounds!
            struct ClassicFmRecipe
            {
                const char* category;
                const char* name;
                float algo;     // <0.25 TX81Z Bass, <0.50 DX7 E.Piano/Tines, <0.75 Bells/Mallets/Organs, >=0.75 Brass/Leads/Pads
                float ratio;    // 0.5..8.0
                float depth;    // FM modulation index
                float cutoff, resonance, attack, decay, sustain, release, volume;
            };
            constexpr ClassicFmRecipe classicFm[] {
                // --- BASS (12 iconic TX81Z / DX7 / House / Garage / Amapiano FM basses) ---
                { "Bass", "Lately Bass",        .06f, 2.0f,  .78f, .52f, .16f, .00f, .24f, .38f, .08f, -3.f },
                { "Bass", "Solid Bass",         .16f, 2.0f,  .74f, .56f, .18f, .00f, .22f, .34f, .07f, -3.f },
                { "Bass", "TX81Z Sub",          .04f, 1.0f,  .54f, .40f, .10f, .00f, .30f, .56f, .10f, -2.f },
                { "Bass", "Garage Rubber",      .18f, 1.5f,  .82f, .54f, .24f, .00f, .20f, .28f, .07f, -3.f },
                { "Bass", "TX81Z Slap",         .20f, 3.0f,  .88f, .68f, .20f, .00f, .16f, .18f, .06f, -3.f },
                { "Bass", "Donk FM",            .22f, 2.0f,  .90f, .64f, .34f, .00f, .14f, .05f, .06f, -3.f },
                { "Bass", "DX7 Bass 1",         .08f, 1.0f,  .68f, .58f, .14f, .00f, .26f, .42f, .09f, -3.f },
                { "Bass", "M1 Organ Bass",      .60f, 2.0f,  .66f, .62f, .12f, .00f, .18f, .44f, .06f, -3.f },
                { "Bass", "Amapiano Log Drum",  .10f, 1.0f,  .86f, .48f, .28f, .00f, .17f, .06f, .08f, -2.f },
                { "Bass", "Berlin FM Sub",      .05f, 1.5f,  .62f, .44f, .22f, .00f, .34f, .60f, .12f, -3.f },
                { "Bass", "Acid FM Growl",      .23f, 2.5f,  .94f, .50f, .48f, .00f, .22f, .26f, .09f, -4.f },
                { "Bass", "Funk Finger FM",     .15f, 1.0f,  .64f, .54f, .16f, .00f, .28f, .32f, .08f, -3.f },
                { "Bass", "Tunnel Bass",        .16f, 2.0f,  .52f, .46f, .10f, .00f, .26f, .39f, .06f, -3.f },

                // --- KEYS (12 iconic DX7 Sparkly Electric Pianos, Tines & Clavs) ---
                { "Keys", "DX7 E.Piano 1",      .30f, 7.0f,  .68f, .78f, .06f, .00f, .52f, .24f, .42f, -3.f },
                { "Keys", "Sparkly Tine EP",    .34f, 7.0f,  .84f, .88f, .08f, .00f, .48f, .22f, .46f, -3.f },
                { "Keys", "Crystal Suitcase EP",.40f, 7.0f,  .76f, .84f, .06f, .00f, .56f, .28f, .52f, -3.f },
                { "Keys", "Full Tines 80s",     .36f, 6.0f,  .72f, .82f, .05f, .00f, .60f, .30f, .48f, -3.f },
                { "Keys", "Velvet DX Rhodes",   .28f, 3.5f,  .56f, .68f, .08f, .00f, .54f, .26f, .38f, -3.f },
                { "Keys", "Dream Bell EP",      .44f, 7.0f,  .88f, .90f, .10f, .00f, .64f, .20f, .62f, -3.f },
                { "Keys", "Wurlitzer Bite FM",  .27f, 2.0f,  .66f, .72f, .16f, .00f, .40f, .24f, .26f, -3.f },
                { "Keys", "FM Clavinet",        .68f, 3.0f,  .82f, .86f, .18f, .00f, .18f, .06f, .12f, -3.f },
                { "Keys", "Glass Celeste EP",   .46f, 7.5f,  .86f, .92f, .08f, .00f, .44f, .12f, .50f, -3.f },
                { "Keys", "Neon Lounge EP",     .38f, 5.0f,  .64f, .76f, .10f, .00f, .58f, .32f, .44f, -3.f },
                { "Keys", "Dyno Tine EP",       .32f, 6.5f,  .80f, .86f, .12f, .00f, .46f, .22f, .36f, -3.f },
                { "Keys", "Midnight Rhodes FM", .42f, 4.0f,  .58f, .64f, .08f, .01f, .62f, .34f, .52f, -3.f },

                // --- BELLS (10 iconic DX7 Tubular Bells, Chimes, Vibes & Music Boxes) ---
                { "Bells", "Tubular Bells DX",  .54f, 3.5f,  .86f, .90f, .06f, .00f, .72f, .08f, .78f, -4.f },
                { "Bells", "Crystal Chimes",    .58f, 5.5f,  .82f, .94f, .08f, .00f, .60f, .05f, .72f, -4.f },
                { "Bells", "Glass Bell Tower",  .52f, 2.76f, .88f, .88f, .10f, .00f, .78f, .10f, .82f, -4.f },
                { "Bells", "Fairy Music Box",   .62f, 7.0f,  .70f, .92f, .04f, .00f, .38f, .00f, .45f, -4.f },
                { "Bells", "Ice Glockenspiel",  .56f, 4.2f,  .76f, .95f, .06f, .00f, .46f, .00f, .58f, -4.f },
                { "Bells", "FM Vibraphone",     .64f, 3.0f,  .52f, .76f, .06f, .00f, .64f, .18f, .60f, -3.f },
                { "Bells", "Temple Gong FM",    .51f, 1.41f, .92f, .82f, .14f, .01f, .88f, .12f, .86f, -4.f },
                { "Bells", "Celesta Sparkle",   .48f, 7.0f,  .78f, .92f, .06f, .00f, .42f, .08f, .52f, -3.f },
                { "Bells", "Frost Bell Chime",  .60f, 6.0f,  .80f, .90f, .12f, .00f, .56f, .06f, .68f, -4.f },
                { "Bells", "Cathedral Carillon",.55f, 2.82f, .90f, .86f, .08f, .00f, .82f, .10f, .85f, -4.f },

                // --- PLUCKS (9 iconic DX7 Marimba, Kalimba, Steel Pan & Woody Mallets) ---
                { "Plucks", "Bamboo Marimba",   .66f, 4.0f,  .64f, .78f, .08f, .00f, .20f, .00f, .18f, -3.f },
                { "Plucks", "FM Kalimba",       .62f, 3.5f,  .70f, .82f, .10f, .00f, .24f, .00f, .24f, -3.f },
                { "Plucks", "Steel Pan FM",     .57f, 2.0f,  .76f, .84f, .14f, .00f, .32f, .04f, .30f, -3.f },
                { "Plucks", "Woody Perc Pluck", .68f, 3.0f,  .62f, .70f, .16f, .00f, .16f, .00f, .14f, -3.f },
                { "Plucks", "Harp Tine Pluck",  .35f, 5.0f,  .66f, .86f, .06f, .00f, .34f, .00f, .38f, -3.f },
                { "Plucks", "Crystal Pizzicato",.59f, 4.5f,  .72f, .88f, .10f, .00f, .18f, .00f, .20f, -3.f },
                { "Plucks", "Muted Funk Guitar",.70f, 2.0f,  .74f, .74f, .18f, .00f, .15f, .00f, .12f, -3.f },
                { "Plucks", "Koto String FM",   .63f, 2.5f,  .80f, .84f, .12f, .00f, .26f, .00f, .28f, -3.f },
                { "Plucks", "Log Mallet Pluck", .12f, 1.5f,  .72f, .62f, .20f, .00f, .18f, .00f, .16f, -3.f },

                // --- LEADS (10 dynamic FM solo & synth leads) ---
                { "Leads", "Lately Lead",       .21f, 2.0f,  .80f, .76f, .20f, .00f, .44f, .68f, .22f, -4.f },
                { "Leads", "Glass Bell Lead",   .39f, 5.0f,  .76f, .86f, .12f, .00f, .48f, .62f, .34f, -4.f },
                { "Leads", "Singing FM Lead",   .80f, 1.0f,  .68f, .74f, .16f, .03f, .52f, .78f, .30f, -4.f },
                { "Leads", "Cyber Sync Lead",   .92f, 3.0f,  .88f, .82f, .28f, .00f, .40f, .72f, .20f, -4.f },
                { "Leads", "80s Fusion Lead",   .82f, 2.0f,  .74f, .78f, .18f, .02f, .46f, .76f, .26f, -4.f },
                { "Leads", "Metallic Acid Lead",.24f, 3.5f,  .92f, .68f, .46f, .00f, .28f, .48f, .18f, -4.f },
                { "Leads", "Soft Whistle FM",   .78f, 1.0f,  .42f, .72f, .10f, .05f, .54f, .84f, .36f, -3.f },
                { "Leads", "Harmonic Saw Lead", .88f, 1.0f,  .84f, .80f, .22f, .00f, .44f, .74f, .24f, -4.f },
                { "Leads", "Neon Solo FM",      .86f, 2.0f,  .78f, .84f, .16f, .01f, .48f, .70f, .28f, -4.f },
                { "Leads", "Velocity Bite Lead",.94f, 1.5f,  .86f, .78f, .26f, .00f, .38f, .66f, .22f, -4.f },

                // --- BRASS (8 iconic DX7 Swelling Brass & Synth Horns) ---
                { "Brass", "DX7 Brass 1",       .78f, 1.0f,  .78f, .76f, .14f, .09f, .50f, .76f, .26f, -4.f },
                { "Brass", "80s Fanfare Brass", .84f, 1.0f,  .86f, .82f, .16f, .11f, .48f, .78f, .30f, -4.f },
                { "Brass", "Flugelhorn FM",     .76f, 1.0f,  .56f, .64f, .10f, .12f, .54f, .72f, .28f, -3.f },
                { "Brass", "Velvet Horn Swell", .82f, 2.0f,  .68f, .68f, .12f, .18f, .60f, .82f, .38f, -4.f },
                { "Brass", "Funk Stab Brass",   .88f, 1.0f,  .88f, .84f, .18f, .02f, .26f, .30f, .14f, -4.f },
                { "Brass", "Poly FM Brass",     .86f, 2.0f,  .76f, .78f, .14f, .08f, .46f, .74f, .28f, -4.f },
                { "Brass", "Muted Trumpet FM",  .90f, 3.0f,  .66f, .70f, .24f, .06f, .42f, .64f, .20f, -4.f },
                { "Brass", "Synth Horn Section",.80f, 1.5f,  .74f, .74f, .14f, .14f, .56f, .80f, .34f, -4.f },

                // --- ORGANS (8 iconic M1 House & Classic FM Organs) ---
                { "Organs", "M1 House Organ",   .65f, 2.0f,  .72f, .80f, .10f, .00f, .22f, .64f, .10f, -3.f },
                { "Organs", "Percussive Jazz",  .68f, 3.0f,  .66f, .78f, .08f, .00f, .18f, .76f, .08f, -3.f },
                { "Organs", "Rave Organ Stab",  .66f, 2.0f,  .84f, .84f, .16f, .00f, .20f, .28f, .12f, -3.f },
                { "Organs", "Gospel Drawbar FM",.72f, 2.0f,  .62f, .76f, .08f, .00f, .34f, .88f, .14f, -3.f },
                { "Organs", "Garage B3 Organ",  .64f, 1.5f,  .70f, .74f, .12f, .00f, .24f, .70f, .10f, -3.f },
                { "Organs", "Hollow Pipe FM",   .70f, 3.0f,  .56f, .72f, .10f, .02f, .40f, .90f, .18f, -3.f },
                { "Organs", "Click Tonewheel",  .67f, 4.0f,  .68f, .80f, .10f, .00f, .16f, .80f, .08f, -3.f },
                { "Organs", "Deep Church FM",   .74f, 1.0f,  .60f, .66f, .08f, .03f, .50f, .92f, .28f, -3.f },

                // --- STABS (8 club-ready FM chord stabs) ---
                { "Stabs", "Rave FM Stab",      .22f, 2.0f,  .86f, .78f, .22f, .00f, .20f, .04f, .18f, -4.f },
                { "Stabs", "Garage Chord Stab", .66f, 2.0f,  .78f, .76f, .16f, .00f, .22f, .06f, .20f, -4.f },
                { "Stabs", "Detroit Chord FM",  .38f, 3.0f,  .74f, .72f, .20f, .00f, .26f, .10f, .28f, -4.f },
                { "Stabs", "Metallic Tech Stab",.56f, 2.5f,  .90f, .82f, .28f, .00f, .18f, .00f, .18f, -4.f },
                { "Stabs", "House Piano Stab",  .32f, 5.0f,  .80f, .86f, .10f, .00f, .24f, .08f, .20f, -3.f },
                { "Stabs", "Crystal Hit Stab",  .58f, 4.0f,  .84f, .88f, .14f, .00f, .22f, .04f, .24f, -4.f },
                { "Stabs", "Warehouse FM Chord",.90f, 1.5f,  .82f, .68f, .26f, .00f, .28f, .08f, .24f, -4.f },
                { "Stabs", "Dub Chord FM",      .42f, 2.0f,  .68f, .60f, .24f, .00f, .30f, .06f, .34f, -4.f },

                // --- PADS (8 lush evolving DX7 glass & shimmer pads) ---
                { "Pads", "Crystal Cloud Pad",  .46f, 7.0f,  .66f, .78f, .08f, .52f, .80f, .84f, .76f, -4.f },
                { "Pads", "Ice Choir FM",       .86f, 2.0f,  .62f, .72f, .10f, .60f, .84f, .88f, .80f, -4.f },
                { "Pads", "Orbital Shimmer Pad",.48f, 5.5f,  .72f, .82f, .10f, .48f, .78f, .82f, .78f, -4.f },
                { "Pads", "Aurora Bell Pad",    .60f, 3.5f,  .64f, .80f, .08f, .58f, .86f, .86f, .84f, -4.f },
                { "Pads", "Velvet DX Pad",      .80f, 1.0f,  .54f, .64f, .08f, .64f, .88f, .90f, .82f, -4.f },
                { "Pads", "Glass Horizon Pad",  .44f, 6.0f,  .70f, .84f, .08f, .50f, .80f, .84f, .74f, -4.f },
                { "Pads", "Cosmic Tine Pad",    .42f, 7.0f,  .74f, .80f, .12f, .46f, .76f, .80f, .78f, -4.f },
                { "Pads", "Deep Warmth FM",     .78f, 1.0f,  .48f, .56f, .10f, .70f, .90f, .92f, .86f, -4.f },

                // --- STRINGS (5 lush DX7 synth strings) ---
                { "Strings", "Warm DX Strings",     .82f, 1.0f, .58f, .68f, .08f, .38f, .74f, .88f, .60f, -4.f },
                { "Strings", "Glass Ensemble FM",   .88f, 2.0f, .64f, .78f, .08f, .42f, .76f, .86f, .66f, -4.f },
                { "Strings", "Bow Shimmer Strings", .86f, 1.5f, .62f, .74f, .10f, .34f, .70f, .84f, .58f, -4.f },
                { "Strings", "Velvet Synth Strings",.79f, 1.0f, .52f, .64f, .08f, .46f, .80f, .90f, .68f, -4.f },
                { "Strings", "Celestial Choir Str", .90f, 3.0f, .66f, .80f, .10f, .50f, .82f, .88f, .74f, -4.f },

                // --- SEQUENCES (5 punchy dynamic FM arps & step sequences) ---
                { "Sequences", "Clockwork FM Seq",  .62f, 3.0f, .78f, .80f, .18f, .00f, .16f, .04f, .12f, -3.f },
                { "Sequences", "Bouncing Tine Seq", .34f, 6.0f, .76f, .84f, .12f, .00f, .20f, .06f, .16f, -3.f },
                { "Sequences", "Sub Pluck Seq",     .14f, 2.0f, .80f, .58f, .22f, .00f, .18f, .08f, .10f, -3.f },
                { "Sequences", "Acid Step FM",      .23f, 2.5f, .88f, .54f, .42f, .00f, .18f, .06f, .10f, -4.f },
                { "Sequences", "Liquid Arp FM",     .58f, 4.0f, .74f, .82f, .20f, .00f, .22f, .04f, .18f, -3.f },

                // --- TEXTURES (5 evolving crystalline FM textures) ---
                { "Textures", "Ice Crystal Drone",  .56f, 4.2f, .76f, .84f, .14f, .72f, .92f, .84f, .88f, -4.f },
                { "Textures", "Shimmering Mist FM", .47f, 7.0f, .72f, .86f, .10f, .68f, .90f, .86f, .90f, -4.f },
                { "Textures", "Metallic Wind FM",   .94f, 2.76f,.82f, .76f, .28f, .76f, .92f, .82f, .90f, -4.f },
                { "Textures", "Space Bell Texture", .54f, 3.5f, .84f, .88f, .12f, .54f, .88f, .78f, .88f, -4.f },
                { "Textures", "Ethereal Glass",     .45f, 6.5f, .70f, .88f, .08f, .62f, .90f, .86f, .88f, -4.f },
            };
            static_assert(std::size(classicFm) == 101);
            struct FmStyle { const char* word; float cutoff, res, depth, ratioMul, attack, decay, sustain, release; };
            constexpr FmStyle fmStyles[] {
                { "",        0.00f,  0.00f,  0.00f, 1.00f,  0.00f,  0.00f,  0.00f,  0.00f },
                { "Bright",  0.14f,  0.04f,  0.12f, 1.00f,  0.00f,  0.00f,  0.00f,  0.00f },
                { "Warm",   -0.14f, -0.04f, -0.10f, 1.00f,  0.02f,  0.08f,  0.08f,  0.08f },
                { "Punch",   0.06f,  0.10f,  0.18f, 1.00f, -1.00f, -0.25f, -0.20f, -0.20f },
                { "Sparkle", 0.16f,  0.02f,  0.14f, 1.50f,  0.00f,  0.04f,  0.00f,  0.10f },
                { "Deep",   -0.18f,  0.06f,  0.08f, 0.50f,  0.00f,  0.10f,  0.12f,  0.06f },
                { "Tight",   0.04f,  0.06f,  0.06f, 1.00f, -1.00f, -0.45f, -0.45f, -0.45f },
                { "Wide",    0.04f,  0.00f,  0.05f, 1.00f,  0.04f,  0.16f,  0.10f,  0.24f },
                { "Pumping", 0.05f,  0.04f,  0.08f, 1.00f,  0.00f,  0.00f,  0.00f,  0.00f },
            };
            int fmNum = 0;
            for (const auto& r : classicFm)
            {
                ++fmNum;
                for (const auto& st : fmStyles)
                {
                    const auto shape = [](float val, float by) { return juce::jlimit(0.f, 1.f, by < 0 ? val * (1.f + by) : val + by); };
                    const bool pumping = juce::String(st.word) == "Pumping";
                    const float ratio = juce::jlimit(0.5f, 8.0f, r.ratio * st.ratioMul);
                    Controls controls {
                        { "pocketMode", (float) PocketFM::FM },
                        { "character", r.algo },
                        { "fmRatio", ratio },
                        { "cutoff", shape(r.cutoff, st.cutoff) },
                        { "resonance", juce::jlimit(0.f, 0.85f, r.resonance + st.res) },
                        { "envAmount", shape(r.depth, st.depth) },
                        { "attack", st.attack < 0 ? 0.f : shape(r.attack, st.attack) },
                        { "decay", shape(r.decay, st.decay) },
                        { "sustain", shape(r.sustain, st.sustain) },
                        { "release", shape(r.release, st.release) },
                        { "volume", r.volume },
                    };
                    if (pumping)
                    {
                        controls.push_back({ "pump", .75f });
                        controls.push_back({ "pumpRate", fmNum % 3 == 0 ? 1.f : 0.f });
                    }
                    const auto name = juce::String(st.word).isEmpty() ? juce::String(r.name) : juce::String(st.word) + " " + r.name;
                    all.push_back({ pumping ? "Pumping" : r.category, name, AnalogSynth::xmlTypeName, std::move(controls) });
                }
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

            // Dedicated genre-authentic synth engine banks: Dub Siren (8), Acid 303 (9), Reese & Hoover (10), Chip & Lo-Fi (11)
            struct PocketBank
            {
                int mode;
                const char* category;
                const char* name;
                float character, ratio, depth, cutoff, resonance, attack, decay, sustain, release, volume;
            };
            constexpr PocketBank genreSynths[] {
                // --- DUB SIREN (Mode 8) ---
                { 8, "Dub Siren", "King Tubby Dub Siren",  .10f, 2.2f, .78f, .64f, .36f, .00f, .55f, .78f, .35f, -5.f },
                { 8, "Dub Siren", "Jah Shaka Alarm",       .16f, 4.8f, .90f, .72f, .44f, .00f, .45f, .82f, .30f, -5.f },
                { 8, "Dub Siren", "Lickshot Laser Siren",  .34f, 3.2f, .86f, .78f, .42f, .00f, .32f, .18f, .28f, -5.f },
                { 8, "Dub Siren", "Dancehall Zapper",      .42f, 5.5f, .92f, .84f, .48f, .00f, .24f, .12f, .22f, -5.f },
                { 8, "Dub Siren", "Space Echo Wailer",     .60f, 1.4f, .82f, .58f, .30f, .02f, .70f, .85f, .55f, -5.f },
                { 8, "Dub Siren", "Tubby Spring Wailer",   .68f, 0.9f, .74f, .52f, .28f, .04f, .80f, .88f, .62f, -5.f },
                { 8, "Dub Siren", "Sound System Airhorn",  .84f, 3.6f, .62f, .76f, .24f, .00f, .42f, .80f, .24f, -6.f },
                { 8, "Dub Siren", "Rave Klaxon Siren",     .92f, 6.2f, .76f, .82f, .32f, .00f, .38f, .75f, .22f, -6.f },
                { 8, "Dub Siren", "Steppers Dub Alarm",    .12f, 3.4f, .84f, .66f, .40f, .00f, .40f, .65f, .32f, -5.f },
                { 8, "Dub Siren", "Kingston Siren Echo",   .56f, 1.8f, .88f, .60f, .34f, .01f, .62f, .80f, .50f, -5.f },

                // --- ACID 303 (Mode 9) ---
                { 9, "Acid 303", "Acid 303 Squelch",       .08f, 2.4f, .86f, .32f, .82f, .00f, .26f, .12f, .08f, -2.f },
                { 9, "Acid 303", "TB-303 Hollow Square",   .92f, 2.2f, .82f, .30f, .78f, .00f, .28f, .16f, .08f, -2.f },
                { 9, "Acid 303", "Goa 303 Spiral",         .15f, 3.0f, .92f, .44f, .88f, .00f, .22f, .18f, .10f, -3.f },
                { 9, "Acid 303", "Acid Techno Scream",     .04f, 1.8f, .95f, .48f, .92f, .00f, .24f, .22f, .09f, -3.f },
                { 9, "Acid 303", "Liquid 303 Bubble",      .45f, 2.8f, .76f, .36f, .72f, .00f, .30f, .14f, .10f, -2.f },
                { 9, "Acid 303", "Psy Acid Zap",           .20f, 1.5f, .90f, .40f, .85f, .00f, .16f, .06f, .06f, -2.f },
                { 9, "Acid 303", "New Beat Acid Chug",     .65f, 2.0f, .72f, .24f, .74f, .00f, .32f, .28f, .10f, -2.f },
                { 9, "Acid 303", "Big Beat Acid Riff",     .00f, 2.6f, .88f, .42f, .80f, .00f, .28f, .25f, .10f, -2.f },
                { 9, "Acid 303", "303 Sub Slide",          .85f, 4.2f, .58f, .22f, .56f, .00f, .36f, .40f, .12f, -1.f },
                { 9, "Acid 303", "Electro 303 Funk",       .75f, 1.6f, .80f, .38f, .68f, .00f, .20f, .12f, .07f, -2.f },

                // --- REESE & HOOVER (Mode 10) ---
                { 10, "Bass",  "Neuro Reese",              .12f, 2.0f, .84f, .56f, .34f, .01f, .42f, .82f, .16f, -3.f },
                { 10, "Bass",  "Jungle Classic Reese",     .08f, 2.0f, .68f, .42f, .22f, .02f, .48f, .86f, .18f, -2.f },
                { 10, "Bass",  "Techstep Growl Reese",     .18f, 2.0f, .92f, .62f, .42f, .01f, .38f, .80f, .14f, -3.f },
                { 10, "Bass",  "Liquid Warm Reese",        .06f, 2.0f, .52f, .36f, .16f, .03f, .55f, .88f, .22f, -2.f },
                { 10, "Leads", "Mentasm Hoover",           .36f, 2.0f, .82f, .74f, .26f, .01f, .46f, .76f, .20f, -4.f },
                { 10, "Leads", "Gabber Screaming Hoover",  .42f, 2.0f, .94f, .84f, .36f, .00f, .40f, .82f, .16f, -4.f },
                { 10, "Stabs", "Rave Chord Stab",          .60f, 2.0f, .78f, .74f, .22f, .00f, .22f, .08f, .16f, -4.f },
                { 10, "Stabs", "Dub Techno Chord",         .56f, 2.0f, .64f, .44f, .36f, .00f, .28f, .04f, .24f, -4.f },
                { 10, "Stabs", "UKG Chord Stab",           .66f, 2.0f, .68f, .62f, .18f, .00f, .18f, .06f, .14f, -4.f },
                { 10, "Bass",  "808 Glide Sub",            .80f, 2.0f, .54f, .44f, .10f, .00f, .62f, .72f, .22f, -1.f },
                { 10, "Bass",  "808 Distorted Knock",      .82f, 2.0f, .88f, .58f, .18f, .00f, .52f, .64f, .18f, -2.f },
                { 10, "Bass",  "Amapiano Log Drum Pro",    .94f, 2.0f, .78f, .56f, .22f, .00f, .24f, .08f, .12f, -1.f },
                { 10, "Bass",  "Dub Sub Pressure",         .78f, 2.0f, .26f, .32f, .06f, .00f, .68f, .82f, .24f, -1.f },
                { 10, "Bass",  "Miami 808 Boom",           .81f, 2.0f, .64f, .46f, .12f, .00f, .74f, .76f, .26f, -1.f },

                // --- CHIP & LO-FI (Mode 11) ---
                { 11, "Leads",  "NES Pulse Arp",           .16f, 3.2f, .74f, .88f, .10f, .00f, .34f, .68f, .10f, -4.f },
                { 11, "Leads",  "Game Boy 25% Lead",       .20f, 2.0f, .22f, .86f, .08f, .00f, .38f, .72f, .10f, -4.f },
                { 11, "Bass",   "8-Bit Square Bass",       .08f, 1.5f, .18f, .68f, .12f, .00f, .28f, .54f, .08f, -3.f },
                { 11, "Plucks", "Eski Grime Pluck",        .36f, 2.0f, .78f, .86f, .24f, .00f, .15f, .02f, .10f, -3.f },
                { 11, "Leads",  "Grime Ice Square",        .42f, 2.0f, .64f, .82f, .20f, .00f, .26f, .36f, .12f, -3.f },
                { 11, "Keys",   "Lo-Fi Tape Keys",         .60f, 2.0f, .62f, .62f, .08f, .01f, .54f, .34f, .40f, -3.f },
                { 11, "Keys",   "Dusty Vinyl Rhodes",      .66f, 2.0f, .78f, .56f, .10f, .01f, .58f, .38f, .44f, -3.f },
                { 11, "Keys",   "Vaporwave Tape EP",       .70f, 2.0f, .92f, .58f, .12f, .03f, .66f, .48f, .56f, -3.f },
                { 11, "Organs", "Reggae Bubble Organ",     .86f, 2.4f, .66f, .72f, .12f, .00f, .22f, .58f, .14f, -3.f },
                { 11, "Organs", "Gospel House Organ",      .90f, 5.2f, .84f, .80f, .14f, .00f, .34f, .74f, .18f, -3.f },
                { 11, "Organs", "Kwaito Organ",            .82f, 1.6f, .52f, .62f, .10f, .00f, .26f, .50f, .14f, -3.f },
                { 11, "Organs", "Roots Skank Organ",       .88f, 2.8f, .72f, .74f, .16f, .00f, .14f, .08f, .10f, -3.f },

                // --- VOCAL SYNTH (Mode 12: Klatt 3-Formant Chops, Choir, Talkbox, SAM Robot) ---
                { 12, "Vocal Synth", "Stutter Vocal Chops",   .10f, 2.6f, .68f, .42f, .55f, .00f, .26f, .22f, .14f, -2.f },
                { 12, "Vocal Synth", "UKG Pitched Vox",       .16f, 3.2f, .74f, .54f, .60f, .00f, .22f, .18f, .12f, -2.f },
                { 12, "Vocal Synth", "Jersey Club Vox Chop",  .20f, 3.6f, .82f, .60f, .64f, .00f, .16f, .08f, .08f, -2.f },
                { 12, "Vocal Synth", "Cathedral Dream Choir", .34f, 1.8f, .72f, .36f, .48f, .42f, .76f, .86f, .68f, -3.f },
                { 12, "Vocal Synth", "Angelic Trance Choir",  .42f, 2.5f, .80f, .52f, .54f, .32f, .72f, .84f, .64f, -3.f },
                { 12, "Vocal Synth", "Dark Burial Vox",       .14f, 1.3f, .62f, .28f, .52f, .06f, .48f, .42f, .46f, -2.f },
                { 12, "Vocal Synth", "Zapp Funk Talkbox",     .60f, 2.0f, .84f, .46f, .66f, .01f, .36f, .58f, .16f, -2.f },
                { 12, "Vocal Synth", "French Robot Talkbox",  .68f, 2.4f, .90f, .58f, .72f, .00f, .30f, .52f, .14f, -2.f },
                { 12, "Vocal Synth", "SAM 8-Bit Speech",      .84f, 2.2f, .72f, .48f, .68f, .00f, .32f, .56f, .12f, -2.f },
                { 12, "Vocal Synth", "Kraftwerk Robot Vox",   .92f, 1.6f, .66f, .40f, .62f, .00f, .38f, .64f, .16f, -2.f },
            };
            for (const auto& s : genreSynths)
                all.push_back({ s.category, s.name, AnalogSynth::xmlTypeName,
                    { { "pocketMode", (float) s.mode }, { "character", s.character }, { "fmRatio", s.ratio },
                      { "envAmount", s.depth }, { "cutoff", s.cutoff }, { "resonance", s.resonance },
                      { "attack", s.attack }, { "decay", s.decay }, { "sustain", s.sustain },
                      { "release", s.release }, { "volume", s.volume } } });

            for (auto& p : kPatches)
                synth(p.category, p.name, { { "saw", (float) p.saw }, { "pulse", (float) p.pulse }, { "sub", (float) p.sub }, { "cutoff", (float) p.cutoff }, { "resonance", (float) p.resonance },
                                            { "envAmount", (float) p.envelope }, { "attack", (float) p.attack }, { "decay", (float) p.decay }, { "sustain", (float) p.sustain }, { "release", (float) p.release },
                                            { "voiceMode", (float) p.voice }, { "range", (float) p.octave }, { "chorus", (float) p.chorus }, { "pwm", (float) p.pwm }, { "lfoAmount", (float) p.filterLfo },
                                            { "glide", (float) p.glide }, { "noise", (float) p.noise } });

            // Bring each type together in one bank, whichever engine plays it. Drums keep their order.
            static const juce::StringArray order { "Techno", "Acid 303", "Dub Siren", "Vocal Synth", "Pumping", "Bass", "Leads", "Stabs", "Plucks", "Bells", "Keys", "Pads", "Strings",
                                                   "Brass", "Organs", "Sequences", "Textures", "Wub Bass", "Sampled" };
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
        if (sound.drums)
            return sound.builtInBreak > 0 ? "Sliced Breaks"
                 : sound.category == "Pulse 16" ? "Pulse 16"
                 : sound.category == "Break slicer" ? "Slicer" : "Drum Kit";
        if (sound.instrument == KeySampler::xmlTypeName) return "Sampler";
        static const char* names[] { "Analog", "Classic FM", "Pocket Strings", "Wub", "Super Saw", "Phat Pulse", "String Machine", "Karplus",
                                     "Dub Siren", "Acid 303", "Reese & Hoover", "Chip & Lo-Fi", "Vocal Synth" };
        for (auto& [id, value] : sound.controls)
            if (id == "pocketMode")
                return names[juce::jlimit(0, 12, juce::roundToInt(value))];
        return names[0];
    }

    juce::StringArray enginesFor(bool drums)
    {
        static const juce::StringArray order { "Drum Kit", "Sliced Breaks", "Pulse 16", "Classic FM", "Dub Siren", "Acid 303", "Reese & Hoover",
                                               "Chip & Lo-Fi", "Vocal Synth", "Super Saw", "Phat Pulse", "String Machine", "Karplus",
                                               "Analog", "Pocket Strings", "Wub", "Sampler" };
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
