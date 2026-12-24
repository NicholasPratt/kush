#pragma once

#include <algorithm>
#include <cmath>

// Five-stage mastering enhancer for the HUGE button:
// 1. Dynamic Pultec-style EQ (chest-thump sub boost, mud scoop, presence & glossy air)
// 2. Club-tight Mid/Side enhancer (mono-focused sub < 130 Hz, widescreen mids & highs)
// 3. Parallel bus glue + transient snap (punchy attacks with thick, cohesive body)
// 4. RMS rider that remembers the full mix, so a breakdown stays quieter than the drop around it
// 5. Analog even-harmonic warmth + transparent soft-knee saturation into the master limiter
struct HugeMaster
{
    float subLp[2] {}, lowMidLp[2] {}, presLp[2] {}, airLp[2] {};
    float sideLowLp1 = 0.f, sideLowLp2 = 0.f;
    float fastEnv = 0.f, slowEnv = 0.f, glueEnv = 0.f;
    float bassPower = 0.f, airPower = 0.f, power = 0.f, fullPower = 0.f;
    float evenDc[2] {};
    float gain = 1.f, mix = 0.f;

    float subPole = 0.f, lowMidPole = 0.f, presPole = 0.f, airPole = 0.f, sidePole = 0.f;
    float dcPole = 0.f, detector = 0.f, average = 0.f, down = 0.f, up = 0.f, fade = 0.f, learn = 0.f, forget = 0.f;
    float fastAtk = 0.f, fastRel = 0.f, slowAtk = 0.f, slowRel = 0.f, glueAtk = 0.f, glueRel = 0.f;

    void prepare(float rate)
    {
        *this = {};
        rate = std::max(rate, 8000.f);
        subPole    = 1.f - std::exp(-6.283185f * 95.f   / rate);
        lowMidPole = 1.f - std::exp(-6.283185f * 340.f  / rate);
        presPole   = 1.f - std::exp(-6.283185f * 2400.f / rate);
        airPole    = 1.f - std::exp(-6.283185f * 6500.f / rate);
        sidePole   = 1.f - std::exp(-6.283185f * 140.f  / rate);
        dcPole     = 1.f - std::exp(-6.283185f * 10.f   / rate);
        detector   = 1.f - std::exp(-25.f / rate);
        average    = 1.f - std::exp(-5.f  / rate);
        down       = 1.f - std::exp(-18.f / rate);
        up         = 1.f - std::exp(-2.8f / rate);
        fade       = 1.f / (0.035f * rate);
        learn      = 1.f - std::exp(-2.f / rate);
        forget     = 1.f - std::exp(-0.0138f / rate);   // 0.06 dB a second
        fastAtk    = 1.f - std::exp(-1.f / (0.0015f * rate));
        fastRel    = 1.f - std::exp(-1.f / (0.045f  * rate));
        slowAtk    = 1.f - std::exp(-1.f / (0.025f  * rate));
        slowRel    = 1.f - std::exp(-1.f / (0.120f  * rate));
        glueAtk    = 1.f - std::exp(-1.f / (0.008f  * rate));
        glueRel    = 1.f - std::exp(-1.f / (0.095f  * rate));
    }

    void process(float* input, int channels, bool enabled)
    {
        const int count = std::min(channels, 2);
        const float scale = count == 2 ? 0.5f : 1.f;

        // 1. Dynamic Pultec-style tonal shaping (never cuts bass or air negative)
        float sub[2] {}, mud[2] {}, pres[2] {}, air[2] {};
        float bass = 0.f, highEnergy = 0.f;
        for (int ch = 0; ch < count; ++ch)
        {
            const float s = input[ch];
            subLp[ch]    += subPole    * (s - subLp[ch]);
            lowMidLp[ch] += lowMidPole * (s - lowMidLp[ch]);
            presLp[ch]   += presPole   * (s - presLp[ch]);
            airLp[ch]    += airPole    * (s - airLp[ch]);
            sub[ch]  = subLp[ch];
            mud[ch]  = lowMidLp[ch] - subLp[ch];
            pres[ch] = airLp[ch] - presLp[ch];
            air[ch]  = s - airLp[ch];
            bass += sub[ch] * sub[ch];
            highEnergy += air[ch] * air[ch];
        }
        bassPower += detector * (bass * scale - bassPower);
        airPower  += detector * (highEnergy * scale - airPower);

        const float bottom   = 0.24f + 0.56f / (1.f + 35.f * bassPower);
        const float mudCut   = -0.14f - 0.12f * (1.f - 1.f / (1.f + 25.f * bassPower));
        const float presence = 0.16f;
        const float sparkle  = 0.20f + 0.48f / (1.f + 150.f * airPower);

        float shaped[2] {};
        for (int ch = 0; ch < count; ++ch)
            shaped[ch] = input[ch] + bottom * sub[ch] + mudCut * mud[ch] + presence * pres[ch] + sparkle * air[ch];

        // 2. Club-tight Mid/Side stereo widener (2-pole HPF: tight mono sub < 140 Hz, wide mids/highs)
        if (count == 2)
        {
            const float mid  = 0.5f * (shaped[0] + shaped[1]);
            const float side = 0.5f * (shaped[0] - shaped[1]);
            sideLowLp1 += sidePole * (side - sideLowLp1);
            const float sideHp1 = side - sideLowLp1;
            sideLowLp2 += sidePole * (sideHp1 - sideLowLp2);
            const float sideHp2 = sideHp1 - sideLowLp2;
            const float wideSide = 0.20f * side + 1.45f * sideHp2;
            shaped[0] = mid + wideSide;
            shaped[1] = mid - wideSide;
        }

        // 3. Transient punch + parallel New York bus glue
        const float lvl = count == 2 ? std::max(std::abs(shaped[0]), std::abs(shaped[1])) : std::abs(shaped[0]);
        fastEnv += (lvl > fastEnv ? fastAtk : fastRel) * (lvl - fastEnv);
        slowEnv += (lvl > slowEnv ? slowAtk : slowRel) * (lvl - slowEnv);
        glueEnv += (lvl > glueEnv ? glueAtk : glueRel) * (lvl - glueEnv);

        const float transient = std::clamp((fastEnv - slowEnv) / (fastEnv + 0.025f), 0.f, 1.f);
        const float punchGain = 1.f + 0.28f * transient;
        const float glueGain  = 1.f / (1.f + 5.5f * std::max(0.f, glueEnv - 0.06f));
        const float busFactor = 0.20f + punchGain + 0.30f * glueGain;

        float glued[2] {}, energy = 0.f;
        for (int ch = 0; ch < count; ++ch)
        {
            glued[ch] = shaped[ch] * busFactor;
            energy += glued[ch] * glued[ch];
        }

        // 4. Set the level from the loudest recent mix, not the current one. When the drums drop out the
        // measured power falls, and following it would turn everything else up to fill the space.
        power += average * (energy * scale - power);
        fullPower += (power > fullPower ? learn : forget) * (power - fullPower);
        // Lifts go only half way to the target (in dB), so a sparse intro doesn't sink when the drums arrive.
        const float wanted = fullPower > 0.00005f ? 0.39f / std::sqrt(fullPower) : 1.f;
        const float target = std::clamp(wanted > 1.f ? std::sqrt(wanted) : wanted, 0.30f, 2.f);
        gain += (target < gain ? down : up) * (target - gain);

        // 5. Analog transformer warmth (DC-blocked 2nd harmonic) + transparent soft-knee ceiling
        mix = std::clamp(mix + (enabled ? fade : -fade), 0.f, 1.f);
        for (int ch = 0; ch < count; ++ch)
        {
            float x = glued[ch] * gain;
            const float sq = std::min(x * x, 2.f);
            evenDc[ch] += dcPole * (sq - evenDc[ch]);
            x += 0.09f * (sq - evenDc[ch]);

            const float ax = std::abs(x);
            float rounded = x;
            if (ax > 0.60f)
            {
                const float excess = ax - 0.60f;
                const float knee = 0.60f + 0.38f * std::tanh(excess / 0.38f);
                rounded = x >= 0.f ? knee : -knee;
            }
            input[ch] += mix * (rounded - input[ch]);
        }

        if (!enabled && mix == 0.f)
        {
            fastEnv = slowEnv = glueEnv = 0.f;
            bassPower = airPower = power = fullPower = 0.f;
            evenDc[0] = evenDc[1] = 0.f;
            gain = 1.f;
        }
    }
};
