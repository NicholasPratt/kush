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
        5 Phat Pulse, 6 String Machine, 7 Karplus, 8 Dub Siren, 9 Acid 303, 10 Reese & Hoover, 11 Chip & Lo-Fi, 12 Vocal Synth. */
    enum Mode { FM = 1, Strings, Wub, SuperSaw, PhatPulse, StringMachine, Karplus, DubSiren, Acid303, ReeseHoover, ChipLofi, Vocal };

    struct Synth
    {
        static constexpr int kVoices = 6, kLine = 4096, kEnsemble = 4096, kDubDelay = 16384;
        struct Voice
        {
            Pair osc;
            float centre = .25f, sub = 0;
            int key = -1;
            float step = 0, level = 0, velocity = 0, contour = 1, snap = 1, swell = 0;
            bool released = false;
            std::array<float, 8> phase {};   // the oscillators of modes 4 to 11, and their LFOs
            float fmFb = 0, fmFbPrev = 0;    // 2-sample-averaged operator self-feedback (Yamaha DX/TX style)
            float excite = 0, previous = 0;  // Karplus: the pick's filter and the loop filter
            int burst = 0, write = 0;
        };
        std::array<Voice, kVoices> voices {};
        std::array<std::array<float, kLine>, kVoices> lines {};   // Karplus: one string per voice
        std::array<float, kEnsemble> ensemble {};
        std::array<float, kDubDelay> dubL {}, dubR {};            // Dub Siren: stereo tape echo loop
        int ensembleWrite = 0, dubWrite = 0;
        float ensembleSlow = 0, ensembleFast = 0;
        float dubLpL = 0, dubLpR = 0;
        float acidFreq = 0, acidEnv = 0, acidAccent = 0;
        float acidS[4] {};
        // Klatt 3-formant parallel stereo resonator state for Mode 12 (Vocal Synth)
        float voxLowL[3] {}, voxBandL[3] {}, voxLowR[3] {}, voxBandR[3] {};
        float voxVowel = 0, voxShift = 1.f;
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
            dubL.fill(0);
            dubR.fill(0);
            ensembleWrite = dubWrite = 0;
            ensembleSlow = ensembleFast = dubLpL = dubLpR = 0;
            acidFreq = acidEnv = acidAccent = 0;
            for (auto& s : acidS) s = 0;
            for (int k = 0; k < 3; ++k) voxLowL[k] = voxBandL[k] = voxLowR[k] = voxBandR[k] = 0;
            voxVowel = 0; voxShift = 1.f;
            low = band = lowR = bandR = motion = 0;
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
                    else if (mode == DubSiren)
                    {
                        // Authentic Jamaican Sound-System Dub Siren box (4 classic circuits via character)
                        const float lfoHz = 0.7f + ratio * 2.1f;
                        v.phase[1] = wrap(v.phase[1] + lfoHz / rate);
                        const float sweepDepth = 0.25f + depth * 1.15f;
                        if (character < 0.25f)
                        {
                            // Classic NJD Square Siren: analog LFO sweeps square VCO up & down
                            const float lfo = v.phase[1] < 0.5f ? 1.f : -1.f;
                            const float tri = 1.f - 4.f * std::abs(v.phase[1] - 0.5f);
                            const float mod = 0.55f * tri + 0.45f * lfo;
                            const float d = std::min(.45f, step * std::exp2(mod * sweepDepth * 0.85f));
                            v.phase[0] = wrap(v.phase[0] + d);
                            signal = 0.72f * pulseAt(v.phase[0], d, 0.5f);
                        }
                        else if (character < 0.50f)
                        {
                            // Lickshot / Laser Sweeper: sharp downward pitch zap + rapid flutter
                            const float laser = std::exp2(sweepDepth * 2.2f * v.snap + 0.22f * sine(v.phase[1] * 2.f));
                            const float d = std::min(.45f, step * laser);
                            v.phase[0] = wrap(v.phase[0] + d);
                            v.phase[2] = wrap(v.phase[2] + std::min(.45f, d * 1.5f));
                            signal = 0.65f * sawAt(v.phase[0], d) + 0.35f * sine(v.phase[2]);
                        }
                        else if (character < 0.75f)
                        {
                            // Space Echo Triangle Wailer: liquid smooth rising/falling analog wail
                            const float wail = sine(v.phase[1]);
                            const float d = std::min(.45f, step * std::exp2(wail * sweepDepth * 0.95f));
                            v.phase[0] = wrap(v.phase[0] + d);
                            const float tri = 4.f * std::abs(v.phase[0] - 0.5f) - 1.f;
                            signal = 0.62f * tri + 0.45f * sine(v.phase[0]);
                        }
                        else
                        {
                            // Sound-System Airhorn / Rave Klaxon: detuned brass horn cluster + trill
                            const float trill = 1.f + 0.04f * depth * sine(v.phase[1] * 3.f);
                            const float d0 = std::min(.45f, step * trill);
                            const float d1 = std::min(.45f, step * 1.008f * trill);
                            const float d2 = std::min(.45f, step * 1.1892f * trill); // minor 3rd horn cluster
                            v.phase[0] = wrap(v.phase[0] + d0);
                            v.phase[2] = wrap(v.phase[2] + d1);
                            v.phase[3] = wrap(v.phase[3] + d2);
                            const float hornL = 0.45f * (sawAt(v.phase[0], d0) + 0.85f * pulseAt(v.phase[2], d1, 0.35f) + 0.6f * sawAt(v.phase[3], d2));
                            const float hornR = 0.45f * (sawAt(v.phase[2], d1) + 0.85f * pulseAt(v.phase[0], d0, 0.35f) + 0.6f * sawAt(v.phase[3], d2));
                            signal = hornL;
                            signalR = hornR;
                            stereo = true;
                        }
                    }
                    else if (mode == Acid303)
                    {
                        // Roland TB-303 Acid Bassline: legato slide, saw<->303 square morph, diode-ladder filter below
                        const float slideRate = 1.f / (rate * (0.004f + std::clamp((ratio - 0.5f) / 7.5f, 0.f, 1.f) * 0.075f));
                        if (acidFreq <= 0.f) acidFreq = step;
                        acidFreq += std::min(1.f, slideRate) * (step - acidFreq);
                        const float d = std::min(.45f, acidFreq);
                        v.phase[0] = wrap(v.phase[0] + d);
                        const float rawSaw = sawAt(v.phase[0], d);
                        // TB-303 square is derived by waveshaping the saw into an asymmetric hollow pulse
                        const float rawSq = pulseAt(v.phase[0], d, 0.44f) * (0.75f + 0.25f * rawSaw);
                        const float oscMix = rawSaw * (1.f - character) + rawSq * character;
                        const float accentBoost = v.velocity >= 0.82f ? 1.38f : 1.0f;
                        acidAccent = std::max(acidAccent, v.velocity >= 0.82f ? 1.f : 0.f);
                        acidEnv = std::max(acidEnv, v.contour * (0.55f + 0.45f * v.snap));
                        signal = 0.92f * oscMix * accentBoost;
                    }
                    else if (mode == ReeseHoover)
                    {
                        // UK Bass / Jungle / DnB / Rave / Amapiano powerhouse (4 modes via character)
                        if (character < 0.25f)
                        {
                            // Classic Neuro / Jungle Reese: stereo detuned saws + phase beating + mono sub
                            const float det = 0.006f + 0.018f * depth;
                            const float d0 = std::min(.45f, step * (1.f - det));
                            const float d1 = std::min(.45f, step * (1.f + det));
                            const float d2 = std::min(.45f, step * (1.f - 0.45f * det));
                            const float d3 = std::min(.45f, step * (1.f + 0.45f * det));
                            const float dSub = step * 0.5f;
                            v.phase[0] = wrap(v.phase[0] + d0);
                            v.phase[1] = wrap(v.phase[1] + d1);
                            v.phase[2] = wrap(v.phase[2] + d2);
                            v.phase[3] = wrap(v.phase[3] + d3);
                            v.phase[4] = wrap(v.phase[4] + dSub);
                            const float subSine = 0.55f * sine(v.phase[4]);
                            const float sL = 0.42f * (sawAt(v.phase[0], d0) + 0.8f * sawAt(v.phase[2], d2));
                            const float sR = 0.42f * (sawAt(v.phase[1], d1) + 0.8f * sawAt(v.phase[3], d3));
                            signal = std::tanh((sL + subSine) * (1.3f + 0.9f * depth));
                            signalR = std::tanh((sR + subSine) * (1.3f + 0.9f * depth));
                            stereo = true;
                        }
                        else if (character < 0.50f)
                        {
                            // Alpha Juno Hoover / Mentasm: pitch-enveloped swooping PWM saw-pulse chorus
                            v.phase[5] = wrap(v.phase[5] + (3.2f + 3.5f * depth) / rate);
                            const float pitchSwoop = std::exp2(0.45f * depth * v.snap - 0.18f * depth * (1.f - v.contour));
                            const float pw = 0.5f + 0.38f * sine(v.phase[5]);
                            const float d0 = std::min(.45f, step * pitchSwoop);
                            const float d1 = std::min(.45f, step * pitchSwoop * 1.009f);
                            const float d2 = std::min(.45f, step * pitchSwoop * 0.991f);
                            const float dSub = std::min(.45f, step * pitchSwoop * 0.5f);
                            v.phase[0] = wrap(v.phase[0] + d0);
                            v.phase[1] = wrap(v.phase[1] + d1);
                            v.phase[2] = wrap(v.phase[2] + d2);
                            v.phase[3] = wrap(v.phase[3] + dSub);
                            const float a = sawAt(v.phase[0], d0) + 0.8f * pulseAt(v.phase[1], d1, pw);
                            const float b = sawAt(v.phase[2], d2) + 0.8f * pulseAt(v.phase[0], d0, 1.f - pw);
                            const float subSq = 0.65f * pulseAt(v.phase[3], dSub, 0.5f);
                            signal = 0.42f * (a + subSq);
                            signalR = 0.42f * (b + subSq);
                            stereo = true;
                        }
                        else if (character < 0.75f)
                        {
                            // 90s Rave / Dub Techno Parallel Chord Stab (minor 7th / 9th from a single note!)
                            static constexpr float chordMul[5] { 1.0f, 1.189207f, 1.498307f, 1.781797f, 2.244924f };
                            float cL = 0, cR = 0;
                            const int tones = depth > 0.55f ? 5 : 4;
                            for (int c = 0; c < tones; ++c)
                            {
                                const float det = 1.f + (c % 2 ? 0.0025f : -0.0025f) * (1.f + depth);
                                const float dc = std::min(.45f, step * chordMul[c] * det);
                                v.phase[(size_t) c] = wrap(v.phase[(size_t) c] + dc);
                                const float w = 0.65f * sawAt(v.phase[(size_t) c], dc) + 0.45f * pulseAt(v.phase[(size_t) c], dc, 0.35f);
                                cL += w * (c % 2 == 0 ? 0.34f : 0.22f);
                                cR += w * (c % 2 == 1 ? 0.34f : 0.22f);
                            }
                            signal = cL;
                            signalR = cR;
                            stereo = true;
                        }
                        else
                        {
                            // 808 Sub Glide & South African Amapiano Log Drum (woody FM knock + pitch drop!)
                            const bool logDrum = character >= 0.88f;
                            const float dropSemis = logDrum ? (1.4f + 1.2f * depth) : (0.85f + 0.9f * depth);
                            const float d = std::min(.45f, step * std::exp2(dropSemis * v.snap * v.snap));
                            v.phase[0] = wrap(v.phase[0] + d);
                            float core = sine(v.phase[0]);
                            if (logDrum)
                            {
                                // Signature woody hollow FM mallet knock on the attack
                                const float dKnock = std::min(.45f, d * 2.42f);
                                v.phase[1] = wrap(v.phase[1] + dKnock);
                                const float knock = sine(v.phase[0] + (1.4f + 1.6f * depth) * v.snap * sine(v.phase[1]));
                                core = 0.65f * core + 0.65f * knock * (0.25f + 0.75f * v.snap);
                            }
                            const float drive = 1.2f + 2.2f * depth;
                            signal = std::tanh(core * drive) * 0.98f;
                        }
                    }
                    else if (mode == ChipLofi)
                    {
                        // Chiptune / Grime Eski / Lo-Fi Dusty Tape Keys / Reggae Bubble Organ
                        if (character < 0.25f)
                        {
                            // NES / Game Boy Pulse + fast 3-note chip arpeggio + 4-bit triangle sub
                            v.phase[5] = wrap(v.phase[5] + (14.f + ratio * 3.f) / rate);
                            static constexpr float arpMul[3] { 1.0f, 1.189207f, 1.498307f };
                            const float mul = depth > 0.38f ? arpMul[(int) (v.phase[5] * 3.f) % 3] : 1.0f;
                            const float d = std::min(.45f, step * mul);
                            const float dSub = std::min(.45f, step * 0.5f);
                            v.phase[0] = wrap(v.phase[0] + d);
                            v.phase[1] = wrap(v.phase[1] + dSub);
                            const float duty = character < 0.12f ? 0.125f : 0.25f;
                            const float triRaw = 4.f * std::abs(v.phase[1] - 0.5f) - 1.f;
                            const float tri4bit = std::round(triRaw * 7.f) / 7.f;
                            signal = 0.62f * pulseAt(v.phase[0], d, duty) + 0.42f * tri4bit;
                        }
                        else if (character < 0.50f)
                        {
                            // Grime Eski / Icy Square Pluck: razor-sharp cold square + brittle metallic overtone
                            const float d0 = step;
                            const float d1 = std::min(.45f, step * 2.996f);
                            v.phase[0] = wrap(v.phase[0] + d0);
                            v.phase[1] = wrap(v.phase[1] + d1);
                            const float ice = pulseAt(v.phase[0], d0, 0.32f) * (0.4f + 0.6f * v.snap)
                                            + 0.45f * depth * sine(v.phase[1]) * v.snap;
                            signal = 0.85f * ice;
                        }
                        else if (character < 0.75f)
                        {
                            // Lo-Fi Dusty Tape Keys: warm Rhodes harmonics + tape wow/flutter + vinyl hiss
                            v.phase[5] = wrap(v.phase[5] + 0.65f / rate);
                            v.phase[6] = wrap(v.phase[6] + 4.3f / rate);
                            const float wow = 1.f + (0.0045f * depth) * (0.7f * sine(v.phase[5]) + 0.3f * sine(v.phase[6]));
                            const float d0 = std::min(.45f, step * wow);
                            const float d1 = std::min(.45f, step * 2.f * wow);
                            const float d2 = std::min(.45f, step * 3.f * wow);
                            const float d3 = std::min(.45f, step * 7.f * wow);
                            v.phase[0] = wrap(v.phase[0] + d0);
                            v.phase[1] = wrap(v.phase[1] + d1);
                            v.phase[2] = wrap(v.phase[2] + d2);
                            v.phase[3] = wrap(v.phase[3] + d3);
                            const float keys = 0.72f * sine(v.phase[0]) + 0.28f * sine(v.phase[1])
                                             + 0.14f * sine(v.phase[2]) * v.contour + 0.16f * sine(v.phase[3]) * v.snap;
                            const float dust = (random() * 2.f - 1.f) * 0.012f * depth;
                            signal = std::tanh((keys + dust) * 1.25f);
                            signalR = std::tanh((keys - dust * 0.7f + 0.06f * sine(v.phase[1] + 0.2f)) * 1.25f);
                            stereo = true;
                        }
                        else
                        {
                            // Reggae Bubble / Hammond Drawbar Organ + stereo Leslie rotary modulation
                            v.phase[5] = wrap(v.phase[5] + (0.8f + ratio * 0.85f) / rate);
                            const float leslie = sine(v.phase[5]);
                            const float d0 = std::min(.45f, step * 0.5f);   // 16'
                            const float d1 = step;                           // 8'
                            const float d2 = std::min(.45f, step * 1.5f);   // 5-1/3'
                            const float d3 = std::min(.45f, step * 2.0f);   // 4'
                            const float d4 = std::min(.45f, step * 3.0f);   // 2-2/3' perc
                            v.phase[0] = wrap(v.phase[0] + d0);
                            v.phase[1] = wrap(v.phase[1] + d1);
                            v.phase[2] = wrap(v.phase[2] + d2);
                            v.phase[3] = wrap(v.phase[3] + d3);
                            v.phase[4] = wrap(v.phase[4] + d4);
                            const float org = 0.42f * sine(v.phase[0]) + 0.52f * sine(v.phase[1])
                                            + 0.24f * depth * sine(v.phase[2]) + 0.30f * sine(v.phase[3])
                                            + 0.26f * v.snap * sine(v.phase[4]);
                            const float rotL = 1.f + 0.24f * depth * leslie;
                            const float rotR = 1.f - 0.24f * depth * leslie;
                            signal = std::tanh(org * 1.15f) * rotL;
                            signalR = std::tanh(org * 1.15f) * rotR;
                            stereo = true;
                        }
                    }
                    else if (mode == Vocal)
                    {
                        // Klatt-style 3-Formant Vocal Generator (Chops, Dream Choir, Funk Talkbox, SAM Speech)
                        // Glottal pulse + vibrato + breathy aspiration; 3-formant vocal tract runs on the summed bus below.
                        v.phase[5] = wrap(v.phase[5] + (character < 0.50f ? 5.3f : 4.2f) / rate);
                        const float vibDepth = character >= 0.75f ? 0.002f : (0.006f + 0.012f * depth) * v.swell;
                        const float vib = 1.f + vibDepth * sine(v.phase[5]);
                        const float d0 = std::min(.45f, step * vib);
                        const float breath = (random() * 2.f - 1.f) * (character < 0.50f ? 0.12f : 0.06f);
                        if (character < 0.25f)
                        {
                            // Stutter House / UKG / Liquid Vocal Chops: bright glottal source + formant glide per note
                            v.phase[0] = wrap(v.phase[0] + d0);
                            v.phase[1] = wrap(v.phase[1] + std::min(.45f, d0 * 1.003f));
                            const float glottal = 0.65f * sawAt(v.phase[0], d0) + 0.45f * pulseAt(v.phase[1], d0, 0.28f);
                            const float noteVowel = (float) ((v.key % 7) + (v.velocity > 0.75f ? 2 : 0)) * 0.75f + (1.f - v.contour) * 1.2f * depth;
                            voxVowel = noteVowel;
                            voxShift = 0.85f + 0.55f * std::clamp((ratio - 0.5f) / 3.5f, 0.f, 1.f);
                            signal = glottal + breath;
                            signalR = 0.65f * sawAt(v.phase[1], d0) + 0.45f * pulseAt(v.phase[0], d0, 0.34f) - breath * 0.6f;
                            stereo = true;
                        }
                        else if (character < 0.50f)
                        {
                            // Cathedral / Dream Choir: wide stereo 3-voice detuned vocal ensemble ("Ooh -> Aah")
                            const float d1 = std::min(.45f, d0 * (1.f - 0.0045f * (1.f + depth)));
                            const float d2 = std::min(.45f, d0 * (1.f + 0.0045f * (1.f + depth)));
                            v.phase[0] = wrap(v.phase[0] + d0);
                            v.phase[1] = wrap(v.phase[1] + d1);
                            v.phase[2] = wrap(v.phase[2] + d2);
                            const float gC = sawAt(v.phase[0], d0);
                            const float gL = 0.55f * gC + 0.65f * sawAt(v.phase[1], d1) + breath;
                            const float gR = 0.55f * gC + 0.65f * sawAt(v.phase[2], d2) - breath;
                            voxVowel = 4.2f - 2.6f * depth * v.swell; // morphs UW ("oo") -> AA ("ah")
                            voxShift = 0.78f + 0.42f * std::clamp((ratio - 0.5f) / 3.5f, 0.f, 1.f);
                            signal = gL * 0.75f;
                            signalR = gR * 0.75f;
                            stereo = true;
                        }
                        else if (character < 0.75f)
                        {
                            // Roger Troutman / Daft Punk Funk Talkbox: bold sawtooth sweeping "OO -> AA -> EE"
                            v.phase[0] = wrap(v.phase[0] + d0);
                            v.phase[1] = wrap(v.phase[1] + std::min(.45f, d0 * 0.5f));
                            const float talk = 0.85f * sawAt(v.phase[0], d0) + 0.35f * pulseAt(v.phase[1], d0 * 0.5f, 0.5f);
                            voxVowel = 3.8f * (1.f - v.contour) + 0.4f + 2.2f * depth * v.snap;
                            voxShift = 0.82f + 0.45f * std::clamp((ratio - 0.5f) / 3.5f, 0.f, 1.f);
                            signal = std::tanh(talk * 1.4f) + breath * 0.5f;
                        }
                        else
                        {
                            // SAM / Retro 8-Bit Robot Speech: quantized pulse glottis + phoneme syllable stepper
                            v.phase[0] = wrap(v.phase[0] + d0);
                            v.phase[2] = wrap(v.phase[2] + (3.5f + ratio * 1.8f) / rate);
                            const float raw = pulseAt(v.phase[0], d0, 0.22f) + 0.35f * sawAt(v.phase[0], d0);
                            const float bit = std::round(raw * 7.f) / 7.f;
                            voxVowel = std::floor(v.phase[2] * 5.f + (float) (v.key % 5));
                            voxShift = 0.75f + 0.50f * depth;
                            signal = bit + breath * 0.4f;
                        }
                    }
                    else signal = 0;
                    const float gain = v.velocity * v.level * env;
                    sum += signal * gain;
                    sumR += (stereo ? signalR : signal) * gain;
                    v.contour *= drop;
                    v.snap *= snapDrop;
                    v.swell = std::min(1.f, v.swell + swellRise);
                }
                float outL = 0, outR = 0;
                if (mode == Acid303)
                {
                    // Resonant 4-stage diode-ladder filter with asymmetric feedback soft-clipping
                    const float envSweep = (0.2f + 3.2f * depth * acidEnv) * (1.f + 0.65f * acidAccent);
                    const float fc = std::min(0.42f, (90.f * std::exp2(5.6f * cutoff) * (1.f + envSweep)) / rate);
                    const float k = std::min(3.85f, (0.35f + 3.35f * resonance) * (1.f + 0.16f * acidAccent));
                    const float fb = std::tanh(acidS[3] * 1.35f);
                    float x = std::tanh((sum - k * fb) * 1.25f);
                    for (int st = 0; st < 4; ++st)
                    {
                        acidS[st] += fc * (x - acidS[st]);
                        x = acidS[st];
                    }
                    outL = outR = std::tanh(x * 1.95f) * 1.15f;
                    acidEnv *= drop;
                    acidAccent *= snapDrop;
                }
                else if (mode == Vocal)
                {
                    // Klatt 3-formant parallel vocal tract filterbank (AA, AE, EH, IY, OW, UW)
                    static constexpr float kF[6][3] {
                        { 730.f, 1090.f, 2440.f }, // AA ("ah")
                        { 660.f, 1720.f, 2410.f }, // AE ("a")
                        { 530.f, 1840.f, 2480.f }, // EH ("eh")
                        { 270.f, 2290.f, 3010.f }, // IY ("ee")
                        { 570.f,  840.f, 2410.f }, // OW ("oh")
                        { 300.f,  870.f, 2240.f }, // UW ("oo")
                    };
                    static constexpr float kG[3] { 1.0f, 0.62f, 0.28f };
                    const float pos = std::fmod(std::max(0.f, voxVowel + cutoff * 5.f), 6.f);
                    const int i0 = ((int) pos) % 6, i1 = (i0 + 1) % 6;
                    const float frac = pos - std::floor(pos);
                    const float dampV = std::clamp(0.24f - 0.16f * resonance, 0.06f, 0.28f);
                    float vL = 0, vR = 0;
                    for (int k = 0; k < 3; ++k)
                    {
                        const float hz = (kF[i0][k] + frac * (kF[i1][k] - kF[i0][k])) * voxShift;
                        const float fL = std::min(0.68f, 6.283185f * hz / rate);
                        const float fR = std::min(0.68f, 6.283185f * hz * (k == 1 ? 1.035f : 0.985f) / rate);
                        voxLowL[k] += fL * voxBandL[k];
                        voxBandL[k] += fL * (sum - voxLowL[k] - dampV * voxBandL[k]);
                        voxLowR[k] += fR * voxBandR[k];
                        voxBandR[k] += fR * (sumR - voxLowR[k] - dampV * voxBandR[k]);
                        vL += voxBandL[k] * kG[k];
                        vR += voxBandR[k] * kG[k];
                    }
                    outL = std::tanh(vL * 1.45f) * 1.1f;
                    outR = std::tanh(vR * 1.45f) * 1.1f;
                }
                else
                {
                    const float f = mode == Wub ? base * (1 - depth * .48f * (1 - wave))
                                  : (mode == FM && depth >= 0.001f) ? std::min(.78f, base * (0.58f + 0.85f * peakDyn))
                                  : (mode == SuperSaw || mode == PhatPulse || mode == ReeseHoover) ? std::min(.76f, base * (0.78f + 0.42f * peakDyn))
                                  : base;
                    low += f * band;
                    band += f * (sum - low - damping * band);
                    lowR += f * bandR;
                    bandR += f * (sumR - lowR - damping * bandR);
                    outL = mode == Wub ? 2.4f * low / (1 + std::abs(low))
                         : (mode == FM && depth >= 0.001f) ? 1.35f * low / (1 + 0.25f * std::abs(low))
                         : mode == ReeseHoover ? 1.55f * low / (1 + 0.30f * std::abs(low))
                         : low;
                    outR = mode == Wub ? 2.4f * lowR / (1 + std::abs(lowR))
                         : (mode == FM && depth >= 0.001f) ? 1.35f * lowR / (1 + 0.25f * std::abs(lowR))
                         : mode == ReeseHoover ? 1.55f * lowR / (1 + 0.30f * std::abs(lowR))
                         : lowR;
                }
                if (mode == DubSiren)
                {
                    // Built-in BPM-synced ping-pong dub tape echo with analog LP darkening
                    const float beatSec = 60.f / std::max(60.f, bpm);
                    const int tapL = std::clamp((int) (beatSec * 0.75f * rate), 1024, kDubDelay - 2);
                    const int tapR = std::clamp((int) (beatSec * 0.50f * rate), 1024, kDubDelay - 2);
                    const float dL = dubL[(size_t) ((dubWrite - tapL + kDubDelay) & (kDubDelay - 1))];
                    const float dR = dubR[(size_t) ((dubWrite - tapR + kDubDelay) & (kDubDelay - 1))];
                    dubLpL += 0.18f * (dL - dubLpL);
                    dubLpR += 0.18f * (dR - dubLpR);
                    const float fb = 0.48f + 0.24f * std::clamp(depth, 0.f, 1.f);
                    dubL[(size_t) dubWrite] = std::tanh(outL + fb * dubLpR);
                    dubR[(size_t) dubWrite] = std::tanh(outR + fb * dubLpL);
                    dubWrite = (dubWrite + 1) & (kDubDelay - 1);
                    outL = outL * 0.78f + dubLpL * 0.68f;
                    outR = outR * 0.78f + dubLpR * 0.68f;
                }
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
