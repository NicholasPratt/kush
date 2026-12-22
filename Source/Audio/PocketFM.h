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

    // PolyBLEP: smooths an oscillator's jump at phase 0, `dt` being its step.
    inline float blep(float t, float dt)
    {
        if (t < dt) { t /= dt; return t + t - t * t - 1; }
        if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; }
        return 0;
    }
    inline float wrap(float phase) { return phase - std::floor(phase); }
    inline float sawAt(float phase, float dt) { return 2 * phase - 1 - blep(phase, dt); }
    /** A band-limited pulse, high for `width` of the cycle: the difference of two saws. */
    inline float pulseAt(float phase, float dt, float width) { return sawAt(phase, dt) - sawAt(wrap(phase + 1 - width), dt); }

    /** The engines after Analog: 1 Pocket FM, 2 Strings, 3 Wub, 4 Super Saw, 5 Phat Pulse,
        6 String Machine, 7 Karplus. `depth` and `character` mean something different to each. */
    enum Mode { FM = 1, Strings, Wub, SuperSaw, PhatPulse, StringMachine, Karplus };

    struct Synth
    {
        static constexpr int kVoices = 6, kLine = 4096, kEnsemble = 4096;
        struct Voice
        {
            Pair osc;
            float centre = .25f, sub = 0;
            int key = -1;
            float step = 0, level = 0, velocity = 0, contour = 1;
            bool released = false;
            std::array<float, 8> phase {};   // the oscillators of modes 4 to 6, and their LFOs
            float excite = 0, previous = 0;  // Karplus: the pick's filter and the loop filter
            int burst = 0, write = 0;
        };
        std::array<Voice, kVoices> voices {};
        std::array<std::array<float, kLine>, kVoices> lines {};   // Karplus: one string per voice
        std::array<float, kEnsemble> ensemble {};
        int ensembleWrite = 0;
        float ensembleSlow = 0, ensembleFast = 0;
        float low = 0, band = 0, lowR = 0, bandR = 0, motion = 0;
        unsigned seed = 5381;
        static constexpr float speeds[] { .25f, .5f, 1, 1.5f, 2, 3, 4, 6, 8 };
        static int speedIndex(float speed) { return (int) (speed * 8 + .5f); }

        /** Silences everything, in place: the strings are too big to copy on the audio thread. */
        void clear()
        {
            for (auto& v : voices) v = {};
            for (auto& line : lines) line.fill(0);
            ensemble.fill(0);
            ensembleWrite = 0;
            ensembleSlow = ensembleFast = low = band = lowR = bandR = motion = 0;
        }

        float random()
        {
            seed = seed * 1664525u + 1013904223u;
            return float(seed >> 8) / 16777216.f;
        }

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
            // Free-running phases: a stack of saws only sounds wide when they start apart.
            for (auto& p : pick->phase) p = random();
            lines[(size_t) (pick - voices.data())].fill(0);
            pick->burst = std::clamp((int) (1 / pick->step), 2, kLine - 2);
        }

        void render(float* left, float* right, int count, float rate, float concertA, float cutoff, float resonance,
                    int mode, float depth, float ratio, float character, float bpm, float attack, float decay, float sustain, float release)
        {
            static constexpr float detune[7] { -.11002313f, -.06288439f, -.01952356f, 0, .01991221f, .06216538f, .10745242f };
            static constexpr float spread[7] { -1, .8f, -.5f, 0, .5f, -.8f, 1 };
            const float rise = 1 / (rate * (.002f + attack * attack));
            const float drop = std::exp(-5 / (rate * (.04f + decay * 2)));
            const float fade = std::exp(-8 / (rate * (.01f + release * 2)));
            const float base = std::min(.72f, 450 * std::exp2(7 * cutoff) / rate);
            const float damping = 1.1f - .93f * resonance;
            const float sawSpread = .04f + .96f * depth * depth;
            const float ringSeconds = .3f + 8 * depth * depth, loopFilter = .5f - .42f * depth;
            const float pick = .06f + .94f * character * std::sqrt(character);
            for (int i = 0; i < count; ++i)
            {
                motion += (mode == Wub ? bpm / 60 * speeds[speedIndex(character)] : .36f) / rate;
                motion -= std::floor(motion);
                const float wave = sine(motion + .25f);
                const float f = mode == Wub ? base * (1 - depth * .48f * (1 - wave)) : base;
                float sum = 0, sumR = 0;
                for (size_t n = 0; n < voices.size(); ++n)
                {
                    auto& v = voices[n];
                    if (v.key < 0) continue;
                    if (v.released)
                    {
                        v.level *= fade;
                        if (v.level < .00001f) v.key = -1;
                    }
                    else v.level = std::min(1.f, v.level + rise);
                    const float env = sustain + (1 - sustain) * v.contour;
                    const float step = std::min(.45f, v.step * (concertA / 440.f));
                    float signal, signalR = 0;
                    bool stereo = false;
                    if (mode == SuperSaw)
                    {
                        // Seven saws, the outer ones pulled furthest and panned widest.
                        signal = 0;
                        for (size_t k = 0; k < 7; ++k)
                        {
                            const float dt = std::min(.45f, step * (1 + detune[k] * sawSpread));
                            v.phase[k] = wrap(v.phase[k] + dt);
                            const float s = sawAt(v.phase[k], dt) * (k == 3 ? 1.f : .62f);
                            const float pan = spread[k] * character;
                            signal += s * (1 - pan);
                            signalR += s * (1 + pan);
                        }
                        signal *= .2f;
                        signalR *= .2f;
                        stereo = true;
                    }
                    else if (mode == PhatPulse)
                    {
                        // Two pulses whose widths drift apart on slow LFOs, over a square an octave down.
                        v.phase[5] = wrap(v.phase[5] + .41f / rate);
                        v.phase[6] = wrap(v.phase[6] + .57f / rate);
                        const float w1 = .5f - .42f * depth * (.5f + .5f * sine(v.phase[5]));
                        const float w2 = .5f - .42f * depth * (.5f + .5f * sine(v.phase[6]));
                        const float apart = .0018f + .004f * depth;
                        const float d1 = step * (1 - apart), d2 = step * (1 + apart), d3 = step * .5f;
                        v.phase[0] = wrap(v.phase[0] + d1);
                        v.phase[1] = wrap(v.phase[1] + d2);
                        v.phase[2] = wrap(v.phase[2] + d3);
                        const float a = pulseAt(v.phase[0], d1, w1), b = pulseAt(v.phase[1], d2, w2);
                        const float bottom = .75f * character * pulseAt(v.phase[2], d3, .5f);
                        signal = .3f * (a + .5f * b + bottom);
                        signalR = .3f * (b + .5f * a + bottom);
                        stereo = true;
                    }
                    else if (mode == StringMachine)
                    {
                        // An organ-style divide-down: 8' and 4' saws. The ensemble comes after the filter.
                        const float d0 = step, d1 = step * 1.0035f, d2 = std::min(.45f, step * 2);
                        v.phase[0] = wrap(v.phase[0] + d0);
                        v.phase[1] = wrap(v.phase[1] + d1);
                        v.phase[2] = wrap(v.phase[2] + d2);
                        signal = .42f * (sawAt(v.phase[0], d0) + .4f * sawAt(v.phase[1], d1) + .85f * depth * sawAt(v.phase[2], d2));
                    }
                    else if (mode == Karplus)
                    {
                        // A plucked string: a burst of filtered noise circling a delay line one period long.
                        auto& line = lines[n];
                        const float period = std::min((float) kLine - 3, 1 / step);
                        const float feedback = std::exp(-6.9f * period / (rate * ringSeconds));
                        float read = (float) v.write - (period - loopFilter);
                        if (read < 0) read += kLine;
                        const int r0 = (int) read;
                        const float frac = read - (float) r0;
                        const float y = line[(size_t) r0] + frac * (line[(size_t) ((r0 + 1) & (kLine - 1))] - line[(size_t) r0]);
                        const float loop = (1 - loopFilter) * y + loopFilter * v.previous;
                        v.previous = y;
                        float in = 0;
                        if (v.burst > 0)
                        {
                            v.excite += pick * ((random() * 2 - 1) - v.excite);
                            in = v.excite;
                            --v.burst;
                        }
                        line[(size_t) v.write] = in + feedback * loop;
                        v.write = (v.write + 1) & (kLine - 1);
                        signal = 1.4f * y;
                    }
                    else if (mode == Strings)
                    {
                        const float spread = .001f + depth * .016f + wave * .0009f;
                        const float sides = saw(v.osc.carrier, step * (1 - spread))
                                          + saw(v.osc.mod, step * (1 + spread));
                        const float centre = saw(v.centre, step);
                        const float octave = saw(v.sub, std::min(.45f, step * 2));
                        signal = .37f * (sides + centre + character * octave);
                    }
                    else if (mode == Wub)
                    {
                        const float grit = saw(v.centre, step) + .5f * saw(v.osc.mod, step * 1.007f);
                        v.sub += step * .5f;
                        v.sub -= std::floor(v.sub);
                        signal = .65f * grit + .55f * sine(v.sub);
                    }
                    else signal = v.osc.tick(step, ratio, depth * v.contour);
                    const float gain = v.velocity * v.level * env;
                    sum += signal * gain;
                    sumR += (stereo ? signalR : signal) * gain;
                    v.contour *= drop;
                }
                low += f * band;
                band += f * (sum - low - damping * band);
                lowR += f * bandR;
                bandR += f * (sumR - lowR - damping * bandR);
                float outL = mode == Wub ? 2.4f * low / (1 + std::abs(low)) : low;
                float outR = mode == Wub ? 2.4f * lowR / (1 + std::abs(lowR)) : lowR;
                if (mode == StringMachine)
                {
                    // Three delays swept by a slow and a fast LFO, a third of a cycle apart.
                    ensembleSlow = wrap(ensembleSlow + .63f / rate);
                    ensembleFast = wrap(ensembleFast + 5.9f / rate);
                    ensemble[(size_t) ensembleWrite] = outL;
                    float taps[3];
                    for (int t = 0; t < 3; ++t)
                    {
                        const float ms = 6 + character * (2.2f * sine(ensembleSlow + t / 3.f) + .35f * sine(ensembleFast + t / 3.f));
                        float read = (float) ensembleWrite - ms * .001f * rate;
                        if (read < 0) read += kEnsemble;
                        const int r0 = (int) read;
                        const float frac = read - (float) r0;
                        taps[t] = ensemble[(size_t) r0] + frac * (ensemble[(size_t) ((r0 + 1) & (kEnsemble - 1))] - ensemble[(size_t) r0]);
                    }
                    ensembleWrite = (ensembleWrite + 1) & (kEnsemble - 1);
                    const float dry = outL * (1 - .55f * character);
                    outL = dry + character * (.7f * taps[0] + .45f * taps[1]);
                    outR = dry + character * (.7f * taps[2] + .45f * taps[1]);
                }
                left[i] = outL * .42f;
                right[i] = outR * .42f;
            }
        }
    };
}
