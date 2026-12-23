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

    /** Yamaha TX81Z Wave 5 (compressed half-sine) — the gritty asymmetric secret behind Lately & Solid Bass. */
    inline float txWave5(float phase) { return phase < 0.5f ? sine(phase * 2.0f) : 0.0f; }

    /** The engines after Analog: 1 Classic FM (4-op TX81Z / DX7), 2 Strings, 3 Wub, 4 Super Saw,
        5 Phat Pulse, 6 String Machine, 7 Karplus. */
    enum Mode { FM = 1, Strings, Wub, SuperSaw, PhatPulse, StringMachine, Karplus };

    struct Synth
    {
        static constexpr int kVoices = 6, kLine = 4096, kEnsemble = 4096;
        struct Voice
        {
            Pair osc;
            float centre = .25f, sub = 0;
            int key = -1;
            float step = 0, level = 0, velocity = 0, contour = 1, snap = 1, swell = 0;
            bool released = false;
            std::array<float, 8> phase {};   // the oscillators of modes 4 to 8, and their LFOs
            float fmFb = 0, fmFbPrev = 0;    // 2-sample-averaged operator self-feedback (Yamaha DX/TX style)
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
            const float snapDrop = std::exp(-5 / (rate * (.022f + decay * .22f)));
            const float swellRise = 1 / (rate * (.04f + attack * .85f + decay * .35f));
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
                float peakDyn = 0;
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
                    peakDyn = std::max(peakDyn, v.velocity * (0.35f * v.contour + 0.65f * v.snap));
                    float signal, signalR = 0;
                    bool stereo = false;
                    if (mode == FM)
                    {
                        if (depth < 0.001f)
                        {
                            v.phase[0] = wrap(v.phase[0] + step);
                            signal = sine(v.phase[0]);
                        }
                        else
                        {
                        // 4-Operator Dynamic FM Engine with 4 authentic Yamaha TX81Z / DX7 topologies:
                        //   0.00..0.25 : TX81Z Algorithm 2 (Lately Bass / Solid Bass: Op3(Wave5)+Op4(FB)->Op2->Op1)
                        //   0.25..0.50 : DX7 Algorithm 5 (Sparkly E.Piano 1 / Crystal Tines: dual stereo pairs)
                        //   0.50..0.75 : DX7 Bells / Marimba / Log Drum / M1 Organ (dual parallel + fast click)
                        //   0.75..1.00 : DX7 Brass / FM Leads / Shimmer Pads (4-op feedback stack + modulator swell)
                        const float vel = std::clamp(v.velocity, 0.05f, 1.0f);
                        const float dyn = 0.36f + 0.88f * vel;
                        const float modEnv = 0.16f + 0.84f * v.contour;
                        if (character < 0.25f)
                        {
                            // TX81Z Algorithm 2: (Op3 Wave5 + Op4 high-feedback) -> Op2 -> Op1 Carrier
                            const float subFactor = character < 0.13f ? 0.5f : 1.0f;
                            const float d1 = std::min(.45f, step * subFactor);
                            const float d2 = std::min(.45f, step * std::max(1.0f, ratio * 2.0f));
                            const float d3 = std::min(.45f, step);
                            const float d4 = std::min(.45f, step * ratio);
                            v.phase[0] = wrap(v.phase[0] + d1);
                            v.phase[1] = wrap(v.phase[1] + d2);
                            v.phase[2] = wrap(v.phase[2] + d3);
                            v.phase[3] = wrap(v.phase[3] + d4);
                            const float fbAmt = (0.28f + 0.62f * depth) * dyn;
                            const float op4 = sine(v.phase[3] + fbAmt * 0.5f * (v.fmFb + v.fmFbPrev));
                            v.fmFbPrev = v.fmFb;
                            v.fmFb = op4;
                            const float op3 = txWave5(v.phase[2]);
                            const float op3Idx = (0.45f + 1.15f * depth) * dyn * (0.25f + 0.75f * v.snap);
                            const float op4Idx = (0.35f + 0.95f * depth) * dyn * (0.30f + 0.70f * v.contour);
                            const float op2 = sine(v.phase[1] + 0.42f * (op3 * op3Idx + op4 * op4Idx));
                            const float op2Idx = (0.55f + 1.55f * depth) * dyn * (0.22f + 0.78f * v.contour);
                            const float core = sine(v.phase[0] + op2 * op2Idx);
                            const float punch = 0.28f * sine(v.phase[0]) * (0.6f + 0.4f * v.snap);
                            const float side = 0.09f * op2 * v.snap * depth;
                            signal = 0.92f * (core + punch + side);
                            signalR = 0.92f * (core + punch - side);
                            stereo = true;
                        }
                        else if (character < 0.50f)
                        {
                            // DX7 Algorithm 5: Warm 1:1 Rhodes Body Pair + Sparkly High-Ratio Bell Tine Pair
                            const float tineMul = std::max(3.5f, ratio * 2.0f);
                            const float spreadDet = 0.0014f + 0.0022f * ((character - 0.25f) * 4.0f);
                            const float d1 = step;
                            const float d2 = std::min(.45f, step * 1.0f);
                            const float d3L = std::min(.45f, step * (1.0f - spreadDet));
                            const float d3R = std::min(.45f, step * (1.0f + spreadDet));
                            const float d4 = std::min(.45f, step * tineMul);
                            v.phase[0] = wrap(v.phase[0] + d1);
                            v.phase[1] = wrap(v.phase[1] + d2);
                            v.phase[2] = wrap(v.phase[2] + d3L);
                            v.phase[3] = wrap(v.phase[3] + d3R);
                            v.phase[4] = wrap(v.phase[4] + d4);
                            // Body pair: warm fundamental that barks softly when played hard
                            const float bodyIdx = (0.14f + 0.62f * depth) * dyn * modEnv;
                            const float body = sine(v.phase[0] + bodyIdx * sine(v.phase[1]));
                            // Tine pair: glassy sparkling bell strike scaling quadratically with velocity
                            const float tineVel = (0.28f + 1.15f * vel * vel) * (0.35f + 0.95f * depth);
                            const float tineMod = sine(v.phase[4]) * tineVel * (0.10f + 0.90f * v.snap);
                            const float tineL = sine(v.phase[2] + tineMod);
                            const float tineR = sine(v.phase[3] + tineMod);
                            const float tineMix = (0.26f + 0.34f * depth) * (0.18f + 0.82f * v.snap);
                            const float shimmer = 1.0f + 0.08f * wave;
                            signal = 0.78f * (body + tineMix * tineL * shimmer);
                            signalR = 0.78f * (body + tineMix * tineR * (2.0f - shimmer));
                            stereo = true;
                        }
                        else if (character < 0.75f)
                        {
                            // DX7 Bells / Mallets / Marimba / M1 Percussive Organs
                            const float fine = (character - 0.50f) * 4.0f;
                            const float d1 = step;
                            const float d2 = std::min(.45f, step * ratio);
                            const float d3L = std::min(.45f, step * (ratio > 2.2f ? 2.0f : 1.0f) * (1.0f - 0.002f * (0.4f + fine)));
                            const float d3R = std::min(.45f, step * (ratio > 2.2f ? 2.0f : 1.0f) * (1.0f + 0.002f * (0.4f + fine)));
                            const float d4 = std::min(.45f, step * ratio * (fine < 0.5f ? 1.4142f : 2.0f));
                            v.phase[0] = wrap(v.phase[0] + d1);
                            v.phase[1] = wrap(v.phase[1] + d2);
                            v.phase[2] = wrap(v.phase[2] + d3L);
                            v.phase[3] = wrap(v.phase[3] + d3R);
                            v.phase[4] = wrap(v.phase[4] + d4);
                            const float idx1 = (0.25f + 1.35f * depth) * dyn * modEnv;
                            const float core = sine(v.phase[0] + idx1 * sine(v.phase[1]));
                            const float clickIdx = (0.35f + 1.45f * depth) * dyn * v.snap;
                            const float bellL = sine(v.phase[2] + clickIdx * sine(v.phase[4]));
                            const float bellR = sine(v.phase[3] + clickIdx * sine(v.phase[4]));
                            const float bellAmt = 0.32f + 0.35f * depth;
                            signal = 0.76f * (core + bellAmt * bellL * (0.25f + 0.75f * v.snap));
                            signalR = 0.76f * (core + bellAmt * bellR * (0.25f + 0.75f * v.snap));
                            stereo = true;
                        }
                        else
                        {
                            // DX7 Brass / Swelling Horns / FM Leads / Shimmer Pads (Feedback + Modulator Swell)
                            const float fine = (character - 0.75f) * 4.0f;
                            const float det = 0.0018f + 0.0035f * fine;
                            const float d1L = std::min(.45f, step * (1.0f - det));
                            const float d1R = std::min(.45f, step * (1.0f + det));
                            const float d2 = std::min(.45f, step * ratio);
                            const float d3 = std::min(.45f, step * std::min(8.0f, ratio * 2.0f));
                            v.phase[0] = wrap(v.phase[0] + d1L);
                            v.phase[1] = wrap(v.phase[1] + d1R);
                            v.phase[2] = wrap(v.phase[2] + d2);
                            v.phase[3] = wrap(v.phase[3] + d3);
                            const float fbAmt = (0.22f + 0.55f * depth) * dyn;
                            const float op3 = sine(v.phase[3] + fbAmt * 0.5f * (v.fmFb + v.fmFbPrev));
                            v.fmFbPrev = v.fmFb;
                            v.fmFb = op3;
                            const float bloom = attack > 0.06f ? v.swell : (0.35f + 0.65f * v.contour);
                            const float mod2 = sine(v.phase[2] + op3 * (0.35f + 0.85f * depth) * bloom);
                            const float cIdx = (0.28f + 1.25f * depth) * dyn * bloom * (1.0f + 0.08f * wave);
                            signal = 0.76f * sine(v.phase[0] + cIdx * mod2);
                            signalR = 0.76f * sine(v.phase[1] + cIdx * mod2);
                            stereo = true;
                        }
                        }
                    }
                    else if (mode == SuperSaw)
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
                    else signal = 0;
                    const float gain = v.velocity * v.level * env;
                    sum += signal * gain;
                    sumR += (stereo ? signalR : signal) * gain;
                    v.contour *= drop;
                    v.snap *= snapDrop;
                    v.swell = std::min(1.f, v.swell + swellRise);
                }
                const float f = mode == Wub ? base * (1 - depth * .48f * (1 - wave))
                              : (mode == FM && depth >= 0.001f) ? std::min(.78f, base * (0.58f + 0.85f * peakDyn))
                              : (mode == SuperSaw || mode == PhatPulse) ? std::min(.76f, base * (0.78f + 0.42f * peakDyn))
                              : base;
                low += f * band;
                band += f * (sum - low - damping * band);
                lowR += f * bandR;
                bandR += f * (sumR - lowR - damping * bandR);
                float outL = mode == Wub ? 2.4f * low / (1 + std::abs(low))
                           : (mode == FM && depth >= 0.001f) ? 1.35f * low / (1 + 0.25f * std::abs(low))
                           : low;
                float outR = mode == Wub ? 2.4f * lowR / (1 + std::abs(lowR))
                           : (mode == FM && depth >= 0.001f) ? 1.35f * lowR / (1 + 0.25f * std::abs(lowR))
                           : lowR;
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
