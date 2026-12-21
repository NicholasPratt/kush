#pragma once
#include <array>
#include <cmath>
#include <algorithm>

namespace PocketFM
{
    // Phase in cycles. Polynomial sine keeps both operators table-free.
    inline float sine(float phase)
    {
        const float x = phase - std::floor(phase + 0.5f);
        const float y = 8 * x * (1 - 2 * std::abs(x));
        return y * (0.775f + 0.225f * std::abs(y));
    }

    struct Pair
    {
        float carrier = 0, mod = 0;

        float tick(float step, float ratio, float index)
        {
            carrier += step;
            carrier -= std::floor(carrier);
            mod += step * ratio;
            mod -= std::floor(mod);
            return sine(carrier + index * sine(mod));
        }
    };

    struct Drum
    {
        Pair osc;
        float amp, fall, sweep, sweepFall, step, metal, noise, previous;
        unsigned seed = 28771;

        void start(int pad, float rate, float decay, float bend, float fm)
        {
            static constexpr float hz[] = {49,185,3450,3050,480,330,102,145,213,1620,1210,4160,555,230,61,2550};
            static constexpr float tail[] = {1,.38f,.11f,.72f,.16f,.42f,.65f,.54f,.43f,1.8f,1.1f,.07f,.46f,.29f,.59f,.21f};
            static constexpr float air[] = {0,.74f,.79f,.76f,.1f,.94f,.03f,.04f,.05f,.72f,.42f,.88f,.02f,.62f,0,.95f};
            osc = {};
            step = hz[pad] / rate;
            noise = air[pad];
            metal = fm;
            amp = 1;
            fall = std::exp(-7 / (rate * tail[pad] * (.08f + decay)));
            sweep = bend * (pad == 0 || pad == 14 ? 6 : .9f);
            sweepFall = std::exp(-90 / rate);
            previous = 0;
        }

        float tick(float pitch)
        {
            seed = seed * 1664525u + 1013904223u;
            const float raw = float(seed >> 8) / 8388608.f - 1;
            const float hiss = (raw - previous) * .5f;
            previous = raw;
            const float body = osc.tick(std::min(.18f, step * pitch * (1 + sweep)),
                                        1.4142f, metal * (.18f + amp * .65f));
            sweep *= sweepFall;
            amp *= fall;
            return amp * .69f * (body * (1 - noise) + hiss * noise);
        }
    };

    // Band-limit the ramp discontinuity with a two-sample polynomial correction.
    inline float saw(float& phase, float step)
    {
        phase += step;
        phase -= std::floor(phase);
        float value = phase * 2 - 1;
        if (phase < step)
        {
            const float x = phase / step - 1;
            value += x * x;
        }
        else if (phase > 1 - step)
        {
            const float x = (phase - 1) / step + 1;
            value -= x * x;
        }
        return value;
    }

    struct Synth
    {
        struct Voice
        {
            Pair osc;
            float centre = .25f, sub = 0;
            int key = -1;
            float step = 0, level = 0, velocity = 0, contour = 1;
            bool released = false;
        };
        std::array<Voice, 6> voices {};
        float low = 0, band = 0, motion = 0;
        static constexpr float speeds[] { .25f, .5f, 1, 1.5f, 2, 3, 4, 6, 8 };
        static int speedIndex(float speed) { return (int) (speed * 8 + .5f); }

        void note(int key, float velocity, float rate)
        {
            if (std::none_of(voices.begin(), voices.end(), [](auto& v) { return v.key >= 0; })) motion = 0;
            Voice* pick = &voices.front();
            for (auto& v : voices)
            {
                if (v.key == key) { pick = &v; break; }
                if (v.key < 0 || v.level < pick->level) pick = &v;
            }
            *pick = {};
            pick->key = key;
            pick->step = 440 * std::exp2(float(key - 69) / 12) / rate;
            pick->velocity = velocity;
        }

        void render(float* left, float* right, int count, float rate, float concertA, float cutoff, float resonance,
                    int mode, float depth, float ratio, float character, float bpm, float attack, float decay, float sustain, float release)
        {
            const float rise = 1 / (rate * (.002f + attack * attack));
            const float drop = std::exp(-5 / (rate * (.04f + decay * 2)));
            const float fade = std::exp(-8 / (rate * (.01f + release * 2)));
            const float base = std::min(.72f, 450 * std::exp2(7 * cutoff) / rate);
            const float damping = 1.1f - .93f * resonance;
            for (int i = 0; i < count; ++i)
            {
                motion += (mode == 3 ? bpm / 60 * speeds[speedIndex(character)] : .36f) / rate;
                motion -= std::floor(motion);
                const float wave = sine(motion + .25f);
                const float f = mode == 3 ? base * (1 - depth * .48f * (1 - wave)) : base;
                float sum = 0;
                for (auto& v : voices)
                {
                    if (v.key < 0) continue;
                    if (v.released)
                    {
                        v.level *= fade;
                        if (v.level < .00001f) v.key = -1;
                    }
                    else v.level = std::min(1.f, v.level + rise);
                    const float env = sustain + (1 - sustain) * v.contour;
                    const float step = v.step * (concertA / 440.f);
                    float signal;
                    if (mode == 2)
                    {
                        const float spread = .001f + depth * .016f + wave * .0009f;
                        const float sides = saw(v.osc.carrier, step * (1 - spread))
                                          + saw(v.osc.mod, step * (1 + spread));
                        const float centre = saw(v.centre, step);
                        const float octave = saw(v.sub, std::min(.45f, step * 2));
                        signal = .37f * (sides + centre + character * octave);
                    }
                    else if (mode == 3)
                    {
                        const float grit = saw(v.centre, step) + .5f * saw(v.osc.mod, step * 1.007f);
                        v.sub += step * .5f;
                        v.sub -= std::floor(v.sub);
                        signal = .65f * grit + .55f * sine(v.sub);
                    }
                    else signal = v.osc.tick(step, ratio, depth * v.contour);
                    sum += signal * v.velocity * v.level * env;
                    v.contour *= drop;
                }
                low += f * band;
                band += f * (sum - low - damping * band);
                const float driven = mode == 3 ? 2.4f * low / (1 + std::abs(low)) : low;
                left[i] = right[i] = driven * .42f;
            }
        }
    };
}
