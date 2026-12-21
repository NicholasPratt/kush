#pragma once

#include <algorithm>
#include <cmath>

// Stereo-linked dynamic shelves and a gated, slow RMS level rider. The limiter
// downstream catches transients, so the level rider needn't follow every kick.
struct HugeMaster
{
    float low[2] {}, body[2] {};
    float bassPower = 0, airPower = 0, power = 0, gain = 1, mix = 0;
    float bassPole, airPole, detector, average, down, up, fade;

    void prepare(float rate)
    {
        *this = {};
        bassPole = 1 - std::exp(-6.283185f * 140 / rate);
        airPole = 1 - std::exp(-6.283185f * 4800 / rate);
        detector = 1 - std::exp(-25 / rate);
        average = 1 - std::exp(-4 / rate);
        down = 1 - std::exp(-14 / rate);
        up = 1 - std::exp(-1.4f / rate);
        fade = 1 / (.035f * rate);
    }

    void process(float* input, int channels, bool enabled)
    {
        float bass = 0, air = 0;
        for (int ch = 0; ch < channels; ++ch)
        {
            low[ch] += bassPole * (input[ch] - low[ch]);
            body[ch] += airPole * (input[ch] - body[ch]);
            const float high = input[ch] - body[ch];
            bass += low[ch] * low[ch];
            air += high * high;
        }
        const float scale = channels == 2 ? .5f : 1.f;
        bassPower += detector * (bass * scale - bassPower);
        airPower += detector * (air * scale - airPower);
        // Lift light bass and dull tops, then back off when either dominates.
        const float bottom = .92f / (1 + 55 * bassPower) - .32f;
        const float sparkle = .68f / (1 + 260 * airPower) - .26f;
        float shaped[2] {}, energy = 0;
        for (int ch = 0; ch < channels; ++ch)
        {
            shaped[ch] = input[ch] + bottom * low[ch] + sparkle * (input[ch] - body[ch]);
            energy += shaped[ch] * shaped[ch];
        }
        power += average * (energy * scale - power);
        // Don't chase silence or inflate reverb tails. Limit lift to about 10 dB.
        const float target = power > .0001f ? std::clamp(.2f / std::sqrt(power), .25f, 3.16f) : 1.f;
        gain += (target < gain ? down : up) * (target - gain);
        mix = std::clamp(mix + (enabled ? fade : -fade), 0.f, 1.f);
        for (int ch = 0; ch < channels; ++ch)
        {
            const float x = shaped[ch] * gain;
            const float rounded = x / std::sqrt(1 + .55f * x * x);
            input[ch] += mix * (rounded - input[ch]);
        }
    }
};
