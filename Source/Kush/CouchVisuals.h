#pragma once

#include "Groove.h"
#include "../Audio/MasterAnalysis.h"
#include <juce_graphics/juce_graphics.h>
#include <array>
#include <cmath>
#include <vector>

namespace Kush
{
    /**
        Visual themes, real-time audio reactivity, subtle psychedelic eyecandy backdrops,
        and tasteful flourishes for Kush. Everything here stays calm and readable from a couch.
    */
    struct ThemeSpec
    {
        const char* name;
        const char* tagline;
        // Core 7-colour UI palette: back, panel, cell, text, dim, leaf (primary accent), record
        std::array<juce::uint32, 7> inks;
        // Secondary ambient glow colour for subtle psychedelic atmosphere
        juce::uint32 aura;
        // Tertiary accent for duotone/tri-tone subtle eyecandy
        juce::uint32 prism;
        bool light = false;
        // Optional curated 8-track colours; all-zero falls back to Kush's classic rotation
        std::array<juce::uint32, kTracks> tracks {};
    };

    inline constexpr std::array<ThemeSpec, 12> kThemeSpecs {{
        // 0-4: Original Kush themes (preserved faithfully, now with bespoke ambient backdrops)
        {
            "Kush", "Classic sofa haze",
            { 0xff0d0a14, 0xff1a1526, 0xff302742, 0xfff4effc, 0xffb4aaca, 0xff8be78b, 0xffff5d62 },
            0xff6a3ec4, 0xff5ce0a8, false, {}
        },
        {
            "Ice Station", "Sub-zero aurora",
            { 0xff041421, 0xff0a2639, 0xff18465b, 0xffedfaff, 0xffa1c6df, 0xff58f6ed, 0xffff6487 },
            0xff1f8ad6, 0xff94ffe8, false, {}
        },
        {
            "Solar Flare", "Molten ember glow",
            { 0xff180f0d, 0xff2b1b18, 0xff513227, 0xfffff4de, 0xffddba9c, 0xffffa642, 0xffff6868 },
            0xffd94b2b, 0xffffdb70, false, {}
        },
        {
            "After Hours", "Midnight neon pulse",
            { 0xff120822, 0xff28123d, 0xff462365, 0xfffff3ff, 0xffd5acec, 0xffff79d7, 0xffff6355 },
            0xff32e8ff, 0xffb44dff, false, {}
        },
        {
            "Astral", "Deep space drift",
            { 0xff090b20, 0xff191c3e, 0xff38386a, 0xfffff8df, 0xffb7b9e5, 0xffffce73, 0xffff709d },
            0xff6c78ff, 0xff6eeeff, false, {}
        },

        // 5-11: Extreme yet high-contrast, couch-readable psychedelic themes
        {
            "Acid Warp", "1992 DOS liquid plasma",
            { 0xff070312, 0xff140a29, 0xff29164f, 0xfff6ffeb, 0xffc0b0e6, 0xffccff00, 0xffff249c },
            0xffff249c, 0xff00f0ff, false,
            { 0xffccff00, 0xff00f5d4, 0xffff38b8, 0xffff9e2c, 0xffa875ff, 0xff3be8ff, 0xffff66c4, 0xff7dff6b }
        },
        {
            "Blacklight", "Velvet UV poster",
            { 0xff05030b, 0xff100b20, 0xff221840, 0xfff4f2ff, 0xffb3a9db, 0xff00f5d4, 0xffff2e88 },
            0xff9b2cff, 0xffff38b8, false,
            { 0xff00f5d4, 0xff4df0ff, 0xffff42b3, 0xffb8ff2c, 0xffb47cff, 0xffff8f3f, 0xffff5ea8, 0xff42ffa1 }
        },
        {
            "Mycelium", "Bioluminescent spores",
            { 0xff06110d, 0xff0f221b, 0xff1e3d32, 0xfff0ffea, 0xff9ec7b3, 0xff40ffba, 0xffff5364 },
            0xffff7a59, 0xff5ce6ff, false,
            { 0xff40ffba, 0xff5ee7ff, 0xffff9a62, 0xffff6384, 0xffc78cff, 0xff98ff59, 0xffffb85c, 0xff66ffd9 }
        },
        {
            "Vaporwave", "Mallsoft sunset 1995",
            { 0xff110822, 0xff21113d, 0xff3c2066, 0xfffff5ff, 0xffd7b4ee, 0xff47ffd9, 0xffff5498 },
            0xffff5eb8, 0xffffc266, false,
            { 0xff47ffd9, 0xff6ecbff, 0xffff6ec7, 0xffffb86c, 0xffbd93f9, 0xff50fa7b, 0xffff79c6, 0xfff1fa8c }
        },
        {
            "420 Haze", "Dub sound system smoke",
            { 0xff0e0c08, 0xff1d1810, 0xff362d1e, 0xfffff8e6, 0xffd1c19e, 0xff6ce858, 0xffff4d4d },
            0xfff5b82e, 0xffe04038, false,
            { 0xff6ce858, 0xfff5c23e, 0xffff6347, 0xff45d9a8, 0xffff9e44, 0xffb3e858, 0xffff758f, 0xfff2dc6b }
        },
        {
            "Phosphor", "CRT oscilloscope green",
            { 0xff030a05, 0xff08180d, 0xff13331d, 0xffe6ffec, 0xff84c295, 0xff39ff14, 0xffffa62b },
            0xff00e5a0, 0xffb8ff38, false,
            { 0xff39ff14, 0xff00f5b8, 0xffa6ff38, 0xffffcf40, 0xff47ffd1, 0xff7dff66, 0xffc8ff6e, 0xff29e68a }
        },
        {
            "Daytripper", "Risograph blotter cream",
            { 0xfff5eedc, 0xffe7ddc5, 0xffd2c5a6, 0xff1b112c, 0xff5a4973, 0xff6b21e8, 0xffd91e4a },
            0xffff6e40, 0xff00a896, true,
            { 0xff1d63dc, 0xff0b8a6b, 0xffc96d08, 0xffcc294b, 0xff6b21e8, 0xff0a7c9c, 0xffbd247e, 0xff478214 }
        }
    }};

    /** Real-time audio-reactive state computed cleanly at 60 Hz from track meters & MasterAnalysis. */
    struct AudioReactor
    {
        float bass = 0, mid = 0, high = 0, energy = 0, stereo = 0, kickPulse = 0;
        float scopeMix = 0, scopeHold = 0;
        float masterHold = 0, masterHoldTimer = 0;
        std::array<float, kTracks> trackHolds {};
        std::array<float, kTracks> trackHoldTimers {};
        std::array<float, 64> wave {};
        std::array<float, 16> bands {};
        double clock = 0;
        float phase = 0;
        float filterGlow = 0;
        float filterX = 0, filterY = 0;
        float hugeBurst = 0;
        bool lastHuge = false;

        void update(double dt,
                    const std::array<float, kTracks>& meters,
                    float masterPeak,
                    float beatGlow,
                    const std::vector<MasterAnalysis::Point>& scope,
                    bool playing,
                    float stickRX, float stickRY,
                    bool hugeOn)
        {
            const float fdt = (float) dt;
            clock += dt;

            // Hold across short rests so the logo does not flash between drum hits.
            if (masterPeak > .004f) scopeHold = .18f;
            else scopeHold = std::max(0.f, scopeHold - fdt);
            scopeMix = std::clamp(scopeMix + fdt * (scopeHold > 0 ? 4.f : -2.f), 0.f, 1.f);

            // Track peak holds (silky classic console decay)
            for (int t = 0; t < kTracks; ++t)
            {
                if (meters[(size_t) t] >= trackHolds[(size_t) t])
                {
                    trackHolds[(size_t) t] = meters[(size_t) t];
                    trackHoldTimers[(size_t) t] = 0.55f;
                }
                else if (trackHoldTimers[(size_t) t] > 0)
                    trackHoldTimers[(size_t) t] -= fdt;
                else
                    trackHolds[(size_t) t] *= std::exp(-fdt * 3.8f);
            }
            if (masterPeak >= masterHold)
            {
                masterHold = masterPeak;
                masterHoldTimer = 0.65f;
            }
            else if (masterHoldTimer > 0)
                masterHoldTimer -= fdt;
            else
                masterHold *= std::exp(-fdt * 3.2f);

            // Detect Huge toggle burst
            if (hugeOn && !lastHuge)
                hugeBurst = 1.0f;
            lastHuge = hugeOn;
            hugeBurst = juce::jmax(0.0f, hugeBurst - fdt * 1.4f);

            // Track right-stick filter sweep activity
            const float stickMag = std::hypot(stickRX, stickRY);
            if (stickMag > 0.12f)
            {
                filterGlow = juce::jmin(1.0f, filterGlow + fdt * 5.0f);
                filterX = filterX + (stickRX - filterX) * juce::jmin(1.0f, fdt * 12.0f);
                filterY = filterY + (stickRY - filterY) * juce::jmin(1.0f, fdt * 12.0f);
            }
            else
            {
                filterGlow *= std::exp(-fdt * 4.5f);
            }

            // Extract raw bass/mid/high + waveform + 16-band spectrum from MasterAnalysis scope + track meters
            float rawBass = juce::jlimit(0.0f, 1.0f, (meters[0] * 0.65f + meters[2] * 0.55f + meters[3] * 0.65f) * 1.15f);
            float rawMid  = juce::jlimit(0.0f, 1.0f, (meters[1] * 0.45f + meters[4] * 0.55f + meters[6] * 0.55f + meters[7] * 0.55f) * 1.1f);
            float rawHigh = juce::jlimit(0.0f, 1.0f, (meters[1] * 0.6f + meters[5] * 0.7f + meters[4] * 0.35f) * 1.15f);
            float rawStereo = 0.0f;
            float scopeRms = 0.0f;

            const size_t nScope = scope.size();
            if (nScope >= 128)
            {
                const size_t window = std::min<size_t>(nScope, 256);
                const size_t offset = nScope - window;

                // Simple 1-pole split on ~12kHz scope stream for true audio-driven low/mid/high + stereo width
                float lp = 0.0f, lpMid = 0.0f;
                double sumLow = 0, sumMid = 0, sumHigh = 0, sumM = 0, sumS = 0;
                for (size_t i = 0; i < window; ++i)
                {
                    const auto& pt = scope[offset + i];
                    const float m = 0.5f * (pt.left + pt.right);
                    const float s = 0.5f * (pt.left - pt.right);
                    lp += 0.11f * (m - lp);          // ~220 Hz lowpass at 12 kHz
                    lpMid += 0.52f * (m - lpMid);    // ~1.8 kHz lowpass
                    const float lo = lp;
                    const float mi = lpMid - lp;
                    const float hi = m - lpMid;
                    sumLow += (double) (lo * lo);
                    sumMid += (double) (mi * mi);
                    sumHigh += (double) (hi * hi);
                    sumM += (double) (m * m);
                    sumS += (double) (s * s);
                }
                const float inv = 1.0f / (float) window;
                const float sLow  = std::sqrt((float) sumLow * inv) * 2.8f;
                const float sMid  = std::sqrt((float) sumMid * inv) * 3.4f;
                const float sHigh = std::sqrt((float) sumHigh * inv) * 4.5f;
                scopeRms = std::sqrt((float) sumM * inv) * 2.6f;
                if (sumM > 1e-6)
                    rawStereo = juce::jlimit(0.0f, 1.0f, (float) std::sqrt(sumS / (sumM + 1e-6)) * 1.4f);

                rawBass = juce::jlimit(0.0f, 1.0f, juce::jmax(rawBass, sLow));
                rawMid  = juce::jlimit(0.0f, 1.0f, juce::jmax(rawMid, sMid));
                rawHigh = juce::jlimit(0.0f, 1.0f, juce::jmax(rawHigh, sHigh));

                // Downsample latest 192 samples into 64-point smooth waveform ribbon
                const size_t waveLen = std::min<size_t>(nScope, 192);
                const size_t waveStart = nScope - waveLen;
                for (size_t i = 0; i < wave.size(); ++i)
                {
                    const size_t idx = waveStart + (i * waveLen) / wave.size();
                    const auto& pt = scope[idx];
                    const float sample = juce::jlimit(-1.0f, 1.0f, 0.5f * (pt.left + pt.right) * 1.6f);
                    wave[i] += (sample - wave[i]) * juce::jmin(1.0f, fdt * 24.0f);
                }

                // 16 lightweight Goertzel bins spanning ~70 Hz to ~5.2 kHz on the 12 kHz scope
                constexpr float kScopeRate = 12000.0f;
                constexpr int N = 128;
                const size_t gStart = nScope - N;
                for (int b = 0; b < 16; ++b)
                {
                    const float freq = 65.0f * std::pow(78.0f, (float) b / 15.0f);
                    const float omega = juce::MathConstants<float>::twoPi * freq / kScopeRate;
                    const float coeff = 2.0f * std::cos(omega);
                    float s1 = 0.0f, s2 = 0.0f;
                    for (int n = 0; n < N; ++n)
                    {
                        const auto& pt = scope[gStart + (size_t) n];
                        const float x = 0.5f * (pt.left + pt.right);
                        const float s0 = x + coeff * s1 - s2;
                        s2 = s1;
                        s1 = s0;
                    }
                    const float power = juce::jmax(0.0f, s1 * s1 + s2 * s2 - coeff * s1 * s2);
                    const float mag = juce::jlimit(0.0f, 1.0f, std::sqrt(power) / (float) N * (3.2f + (float) b * 0.28f));
                    const float atk = mag > bands[(size_t) b] ? 0.55f : juce::jmin(1.0f, fdt * 9.0f);
                    bands[(size_t) b] += (mag - bands[(size_t) b]) * atk;
                }
            }
            else
            {
                for (auto& w : wave) w *= std::exp(-fdt * 10.0f);
                for (int b = 0; b < 16; ++b)
                {
                    const float target = meters[(size_t) (b / 2)] * 0.85f;
                    bands[(size_t) b] += (target - bands[(size_t) b]) * juce::jmin(1.0f, fdt * 10.0f);
                }
            }

            const auto smooth = [fdt](float& state, float target, float atkRate, float relRate)
            {
                const float rate = target > state ? atkRate : relRate;
                state += (target - state) * juce::jlimit(0.0f, 1.0f, fdt * rate);
            };
            smooth(bass, rawBass, 26.0f, 6.0f);
            smooth(mid, rawMid, 22.0f, 7.0f);
            smooth(high, rawHigh, 28.0f, 9.0f);
            const float rawEnergy = juce::jlimit(0.0f, 1.0f, juce::jmax(masterPeak, scopeRms, (rawBass + rawMid + rawHigh) * 0.45f));
            smooth(energy, rawEnergy, 20.0f, 5.5f);
            smooth(stereo, rawStereo, 10.0f, 4.0f);

            const float kickTarget = juce::jlimit(0.0f, 1.0f, juce::jmax(meters[0] * 1.1f, playing ? beatGlow * (0.25f + 0.75f * rawBass) : 0.0f));
            smooth(kickPulse, kickTarget, 34.0f, 7.5f);

            // Gently groove-modulated phase: calmly drifts when idle, pulses faster on bass hits
            phase += fdt * (0.45f + bass * 0.95f + (playing ? 0.25f : 0.0f));
        }
    };

    /** Lightweight tasteful particles & jam pad ripples. */
    struct VisualEffects
    {
        struct Ripple { juce::Point<float> pos; juce::Colour colour; float age = 0, maxAge = 0.65f, maxRadius = 128.0f; };
        struct Mote   { juce::Point<float> pos, vel; juce::Colour colour; float size = 5.0f, age = 0, maxAge = 1.4f; };

        std::vector<Ripple> ripples;
        std::vector<Mote> motes;
        juce::Random rng { 420 };
        int vibeIndex = 0;

        static const char* nextVibeCheck(int& index, int concertA, int bpm, bool hugeOn)
        {
            if (concertA == 432 && (index % 5 == 0))
            {
                ++index;
                return "432 Hz locked in   /   chakras aligned";
            }
            if (bpm == 140 && (index % 4 == 1))
            {
                ++index;
                return "140 BPM   /   sub weight certified";
            }
            if (hugeOn && (index % 4 == 2))
            {
                ++index;
                return "HUGE engaged   /   couch cushions vibrating";
            }
            static constexpr const char* kVibes[] {
                "Hydrate check   /   sip some water, wizard",
                "Certified sofa classic in progress",
                "Needs 3% more Duck (trust the process)",
                "One more bar and then snacks",
                "Wait... did we just invent a genre?",
                "Your neighbours are vibing (probably)",
                "Right stick = instant cosmic filter",
                "Warm analog haze   /   zero stress",
                "Keep rolling   /   the groove knows the way",
                "Peak couch ergonomics achieved"
            };
            const char* line = kVibes[(size_t) (index % (int) std::size(kVibes))];
            ++index;
            return line;
        }

        void spawnRipple(juce::Point<float> pos, juce::Colour colour, float maxRadius = 135.0f, float duration = 0.65f)
        {
            if (ripples.size() >= 24) ripples.erase(ripples.begin());
            ripples.push_back({ pos, colour, 0.0f, duration, maxRadius });
        }

        void spawnPuff(juce::Point<float> origin, juce::Colour a, juce::Colour b, int count = 10, float spread = 68.0f)
        {
            for (int i = 0; i < count; ++i)
            {
                if (motes.size() >= 64) motes.erase(motes.begin());
                const float angle = rng.nextFloat() * juce::MathConstants<float>::twoPi;
                const float speed = (0.35f + rng.nextFloat() * 0.85f) * spread;
                const float vx = std::cos(angle) * speed;
                const float vy = std::sin(angle) * speed - 22.0f; // gentle upward smoke drift
                const auto col = a.interpolatedWith(b, rng.nextFloat());
                motes.push_back({ origin, { vx, vy }, col, 3.0f + rng.nextFloat() * 6.0f, 0.0f, 0.75f + rng.nextFloat() * 0.75f });
            }
        }

        void tick(double dt)
        {
            const float fdt = (float) dt;
            for (auto it = ripples.begin(); it != ripples.end();)
            {
                it->age += fdt;
                if (it->age >= it->maxAge) it = ripples.erase(it);
                else ++it;
            }
            for (auto it = motes.begin(); it != motes.end();)
            {
                it->age += fdt;
                if (it->age >= it->maxAge) { it = motes.erase(it); continue; }
                it->pos += it->vel * fdt;
                it->vel.x *= std::exp(-fdt * 2.2f);
                it->vel.y = it->vel.y * std::exp(-fdt * 1.8f) - 10.0f * fdt; // airy rise
                ++it;
            }
        }

        void paintMotes(juce::Graphics& g, float intensity) const
        {
            if (intensity <= 0.01f || motes.empty()) return;
            for (const auto& m : motes)
            {
                const float u = m.age / m.maxAge;
                const float alpha = (1.0f - u) * (1.0f - u) * 0.55f * juce::jmin(1.2f, intensity);
                const float r = m.size * (0.7f + u * 1.6f);
                g.setColour(m.colour.withAlpha(alpha * 0.38f));
                g.fillEllipse(m.pos.x - r * 1.5f, m.pos.y - r * 1.5f, r * 3.0f, r * 3.0f);
                g.setColour(m.colour.withAlpha(alpha));
                g.fillEllipse(m.pos.x - r * 0.55f, m.pos.y - r * 0.55f, r * 1.1f, r * 1.1f);
            }
        }

        void paintRipples(juce::Graphics& g, float intensity) const
        {
            if (intensity <= 0.01f || ripples.empty()) return;
            for (const auto& r : ripples)
            {
                const float u = r.age / r.maxAge;
                const float ease = 1.0f - (1.0f - u) * (1.0f - u);
                const float rad = 38.0f + ease * r.maxRadius;
                const float alpha = (1.0f - u) * (1.0f - u) * 0.55f * juce::jmin(1.25f, intensity);
                g.setColour(r.colour.withAlpha(alpha));
                g.drawEllipse(r.pos.x - rad, r.pos.y - rad, rad * 2.0f, rad * 2.0f, 3.0f * (1.0f - 0.5f * u));
                g.setColour(r.colour.withAlpha(alpha * 0.35f));
                const float inner = rad * 0.82f;
                g.drawEllipse(r.pos.x - inner, r.pos.y - inner, inner * 2.0f, inner * 2.0f, 1.5f);
            }
        }
    };

    /** Draws subtle, theme-matched psychedelic ambient eyecandy behind the main UI.
        Strictly low-opacity and peripheral so text and controls remain crystal clear. */
    inline void paintThemeBackdrop(juce::Graphics& g,
                                   int themeIndex,
                                   const ThemeSpec& spec,
                                   juce::Colour kBack,
                                   juce::Colour kText,
                                   juce::Colour kLeaf,
                                   const AudioReactor& audio,
                                   float intensity,
                                   float width = 1280.0f,
                                   float height = 720.0f)
    {
        constexpr float tau = juce::MathConstants<float>::twoPi;
        const juce::Colour aura(spec.aura);
        const juce::Colour prism(spec.prism);
        const float bass = audio.bass;
        const float mid = audio.mid;
        const float high = audio.high;
        const float energy = audio.energy;
        const float pulse = audio.kickPulse;
        const float t = audio.phase;

        // Soft top-left & bottom-right audio-breathing radial gradients (always tasteful & readable)
        const float baseMix = (spec.light ? 0.09f : 0.12f) + 0.06f * bass * intensity;
        g.setGradientFill(juce::ColourGradient(kBack.interpolatedWith(kLeaf, juce::jmin(0.26f, baseMix)),
                                               120.0f + 40.0f * std::sin(t * 0.35f), 40.0f,
                                               kBack, 760.0f, 440.0f, true));
        g.fillRect(0.0f, 0.0f, width, height);

        if (intensity <= 0.01f)
        {
            // Keep classic Astral stars even if user switches Eyecandy to Off
            if (themeIndex == 4)
            {
                juce::Random stars(432);
                for (int i = 0; i < 320; ++i)
                {
                    const float x = stars.nextFloat() * width, y = stars.nextFloat() * height;
                    const float radius = 0.6f + stars.nextFloat() * 1.9f;
                    g.setColour((i % 3 == 0 ? kLeaf : kText).withAlpha(0.21f + radius * 0.12f));
                    g.fillEllipse(x, y, radius, radius);
                }
            }
            return;
        }

        // Secondary corner breath using the theme's aura colour
        const float auraAlpha = (spec.light ? 0.11f : 0.13f) * intensity * (0.7f + 0.55f * (bass + mid * 0.5f));
        g.setGradientFill(juce::ColourGradient(aura.withAlpha(juce::jmin(0.28f, auraAlpha)),
                                               width - 140.0f, height - 80.0f,
                                               aura.withAlpha(0.0f), width * 0.32f, height * 0.32f, true));
        g.fillRect(0.0f, 0.0f, width, height);

        switch (themeIndex)
        {
            case 0: // Kush: silky rising incense/terpene wisps
            {
                for (int w = 0; w < 4; ++w)
                {
                    juce::Path ribbon;
                    const float baseX = 140.0f + (float) w * 330.0f;
                    for (int step = 0; step <= 24; ++step)
                    {
                        const float u = (float) step / 24.0f;
                        const float y = height - u * height;
                        const float sway = (28.0f + 18.0f * bass) * std::sin(u * 4.5f - t * (0.8f + (float) w * 0.15f) + (float) w * 1.7f);
                        const float x = baseX + sway;
                        if (step == 0) ribbon.startNewSubPath(x, y);
                        else ribbon.lineTo(x, y);
                    }
                    const auto col = (w % 2 == 0 ? kLeaf : aura).withAlpha(juce::jmin(0.14f, (0.045f + 0.045f * bass) * intensity));
                    g.setColour(col);
                    g.strokePath(ribbon, juce::PathStrokeType(16.0f + 10.0f * bass, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                }
                break;
            }
            case 1: // Ice Station: quiet arctic aurora curtains along the upper sky
            {
                for (int i = 0; i < 3; ++i)
                {
                    juce::Path curtain;
                    curtain.startNewSubPath(0.0f, 0.0f);
                    for (int s = 0; s <= 32; ++s)
                    {
                        const float u = (float) s / 32.0f;
                        const float y = 55.0f + (float) i * 32.0f
                                      + (26.0f + 22.0f * high) * std::sin(u * tau * (1.2f + (float) i * 0.35f) + t * (0.5f + (float) i * 0.15f));
                        curtain.lineTo(u * width, y);
                    }
                    curtain.lineTo(width, 0.0f);
                    curtain.closeSubPath();
                    const auto col = (i == 1 ? prism : kLeaf).withAlpha(juce::jmin(0.15f, (0.04f + 0.045f * (high + mid * 0.5f)) * intensity));
                    g.setColour(col);
                    g.fillPath(curtain);
                }
                break;
            }
            case 2: // Solar Flare: rising ember motes & warm solar halo
            {
                juce::Random rng(777);
                for (int i = 0; i < 42; ++i)
                {
                    const float phaseOff = rng.nextFloat();
                    const float f = std::fmod(phaseOff + t * (0.055f + rng.nextFloat() * 0.04f), 1.0f);
                    const float x = rng.nextFloat() * width + 18.0f * std::sin(f * tau * 2.0f + (float) i);
                    const float y = height - f * (height + 40.0f);
                    const float sz = 1.8f + rng.nextFloat() * 3.0f + pulse * 1.4f;
                    const float fade = std::sin(f * juce::MathConstants<float>::pi);
                    g.setColour((i % 3 == 0 ? prism : kLeaf).withAlpha(fade * (0.14f + 0.18f * bass) * intensity));
                    g.fillEllipse(x, y, sz, sz);
                }
                break;
            }
            case 3: // After Hours: synthwave horizon sheen along the bottom
            {
                const float horizon = height - 92.0f;
                const float lineAlpha = juce::jmin(0.20f, (0.07f + 0.08f * pulse) * intensity);
                g.setColour(kLeaf.withAlpha(lineAlpha));
                for (int i = -10; i <= 10; ++i)
                    g.drawLine(width * 0.5f + (float) i * 48.0f, horizon, width * 0.5f + (float) i * 165.0f, height, 1.2f);
                for (int r = 0; r < 5; ++r)
                {
                    const float d = std::fmod((float) r / 5.0f + t * 0.14f, 1.0f);
                    const float y = horizon + d * d * (height - horizon);
                    g.setColour(aura.withAlpha(lineAlpha * (0.3f + 0.7f * d)));
                    g.fillRect(0.0f, y, width, 1.2f);
                }
                break;
            }
            case 4: // Astral: living twinkling starfield + subtle nebula veil
            {
                juce::Random stars(432);
                for (int i = 0; i < 320; ++i)
                {
                    const float x = stars.nextFloat() * width;
                    const float y = stars.nextFloat() * height;
                    const float radius = 0.6f + stars.nextFloat() * 1.9f;
                    const float twinkle = 0.68f + 0.32f * std::sin(t * (1.2f + (float) (i % 5) * 0.4f) + (float) i);
                    const float audioBoost = (i % 5 == 0) ? 0.22f * high * intensity : 0.0f;
                    const float alpha = juce::jlimit(0.05f, 0.75f, (0.20f + radius * 0.12f) * twinkle + audioBoost);
                    g.setColour((i % 3 == 0 ? kLeaf : i % 11 == 0 ? prism : kText).withAlpha(alpha));
                    const float r = radius * (1.0f + (i % 7 == 0 ? 0.25f * pulse : 0.0f));
                    g.fillEllipse(x, y, r, r);
                }
                break;
            }
            case 5: // Acid Warp: hypnotic low-contrast liquid interference contour rings
            {
                const juce::Point<float> c1(width * 0.22f + 55.0f * std::sin(t * 0.32f), height * 0.30f + 35.0f * std::cos(t * 0.27f));
                const juce::Point<float> c2(width * 0.80f + 50.0f * std::cos(t * 0.29f), height * 0.72f + 40.0f * std::sin(t * 0.37f));
                for (int ring = 0; ring < 9; ++ring)
                {
                    const float phaseR = std::fmod((float) ring / 9.0f + t * 0.08f, 1.0f);
                    const float rad = 60.0f + phaseR * 520.0f + bass * 22.0f;
                    const float fade = std::sin(phaseR * juce::MathConstants<float>::pi);
                    const float alpha = fade * (0.065f + 0.065f * bass) * intensity;
                    const auto col = (ring % 3 == 0 ? kLeaf : ring % 3 == 1 ? aura : prism).withAlpha(juce::jmin(0.18f, alpha));
                    g.setColour(col);
                    const auto& centre = (ring & 1) ? c1 : c2;
                    juce::Path wavy;
                    constexpr int segs = 48;
                    for (int k = 0; k <= segs; ++k)
                    {
                        const float a = tau * (float) k / (float) segs;
                        const float warp = (14.0f + 16.0f * mid) * std::sin(5.0f * a + t * 1.1f + (float) ring)
                                         + (6.0f + 8.0f * high) * std::cos(9.0f * a - t * 0.8f);
                        const float px = centre.x + (rad + warp) * std::cos(a);
                        const float py = centre.y + (rad + warp) * std::sin(a);
                        if (k == 0) wavy.startNewSubPath(px, py);
                        else wavy.lineTo(px, py);
                    }
                    wavy.closeSubPath();
                    g.strokePath(wavy, juce::PathStrokeType(2.2f + bass * 1.8f));
                }
                break;
            }
            case 6: // Blacklight: UV sacred geometry mandala rings + glowing cosmic dust
            {
                const auto drawMandala = [&](juce::Point<float> c, float scale, float dir)
                {
                    juce::Graphics::ScopedSaveState save(g);
                    g.addTransform(juce::AffineTransform::rotation(t * 0.08f * dir).translated(c.x, c.y));
                    const float rBase = scale * (1.0f + 0.07f * bass * intensity);
                    const float alpha = juce::jmin(0.18f, (0.065f + 0.07f * (bass + pulse * 0.5f)) * intensity);
                    g.setColour(aura.withAlpha(alpha));
                    g.drawEllipse(-rBase, -rBase, rBase * 2.0f, rBase * 2.0f, 1.5f);
                    g.setColour(kLeaf.withAlpha(alpha * 0.9f));
                    for (int i = 0; i < 6; ++i)
                    {
                        const float a = tau * (float) i / 6.0f;
                        const float pr = rBase * 0.52f;
                        g.drawEllipse(std::cos(a) * pr - pr, std::sin(a) * pr - pr, pr * 2.0f, pr * 2.0f, 1.25f);
                    }
                    g.setColour(prism.withAlpha(alpha * 0.8f));
                    juce::Path star;
                    star.addStar({ 0, 0 }, 12, rBase * 0.62f, rBase * 0.96f);
                    g.strokePath(star, juce::PathStrokeType(1.1f));
                };
                drawMandala({ 110.0f, 610.0f }, 195.0f, 1.0f);
                drawMandala({ 1170.0f, 120.0f }, 175.0f, -1.0f);

                juce::Random uv(912);
                for (int i = 0; i < 55; ++i)
                {
                    const float x = uv.nextFloat() * width;
                    const float y = uv.nextFloat() * height;
                    const float blink = 0.55f + 0.45f * std::sin(t * 1.4f + (float) i * 0.9f);
                    const float sz = 1.4f + uv.nextFloat() * 2.4f;
                    g.setColour((i % 2 == 0 ? kLeaf : prism).withAlpha(blink * (0.14f + 0.14f * high) * intensity));
                    g.fillEllipse(x, y, sz, sz);
                }
                break;
            }
            case 7: // Mycelium: bioluminescent drifting spores & soft corner spore glows
            {
                juce::Random sp(415);
                for (int i = 0; i < 64; ++i)
                {
                    const float f = std::fmod(sp.nextFloat() + t * (0.032f + sp.nextFloat() * 0.025f), 1.0f);
                    const float x = sp.nextFloat() * width + 24.0f * std::sin(f * tau + (float) i);
                    const float y = height - f * height;
                    const float fade = std::sin(f * juce::MathConstants<float>::pi);
                    const float r = 1.6f + sp.nextFloat() * 2.6f + 1.2f * mid;
                    const auto col = (i % 4 == 0 ? aura : i % 3 == 0 ? prism : kLeaf);
                    g.setColour(col.withAlpha(fade * (0.09f + 0.10f * energy) * intensity));
                    g.fillEllipse(x - r * 2.2f, y - r * 2.2f, r * 4.4f, r * 4.4f);
                    g.setColour(col.withAlpha(fade * (0.26f + 0.20f * high) * intensity));
                    g.fillEllipse(x - r * 0.5f, y - r * 0.5f, r, r);
                }
                break;
            }
            case 8: // Vaporwave: pastel sunset bands + subtle CRT scanlines + peripheral wireframe diamonds
            {
                g.setGradientFill(juce::ColourGradient(prism.withAlpha(0.08f * intensity), width * 0.5f, height,
                                                       aura.withAlpha(0.0f), width * 0.5f, height * 0.42f, false));
                g.fillRect(0.0f, height * 0.42f, width, height * 0.58f);

                // Floating peripheral wireframe diamonds
                for (int i = 0; i < 4; ++i)
                {
                    const float cx = i < 2 ? 75.0f + (float) i * 65.0f : width - 75.0f - (float) (i - 2) * 65.0f;
                    const float cy = 170.0f + (float) (i % 2) * 340.0f + 12.0f * std::sin(t * 0.7f + (float) i * 1.5f);
                    const float sz = 22.0f + 10.0f * bass;
                    juce::Path dia;
                    dia.startNewSubPath(cx, cy - sz);
                    dia.lineTo(cx + sz * 0.72f, cy);
                    dia.lineTo(cx, cy + sz);
                    dia.lineTo(cx - sz * 0.72f, cy);
                    dia.closeSubPath();
                    g.setColour((i % 2 == 0 ? kLeaf : aura).withAlpha(juce::jmin(0.22f, (0.08f + 0.09f * mid) * intensity)));
                    g.strokePath(dia, juce::PathStrokeType(1.4f));
                }
                // Feather-light CRT scanlines (4px pitch, very faint so text stays razor sharp)
                g.setColour(juce::Colour(0x0d000000));
                for (float y = 0.0f; y < height; y += 4.0f)
                    g.fillRect(0.0f, y, width, 1.0f);
                break;
            }
            case 9: // 420 Haze: tri-colour dub sound-system horizon + slow billowing bass smoke
            {
                const float dubAlpha = juce::jmin(0.16f, (0.065f + 0.06f * bass) * intensity);
                juce::ColourGradient dub(kLeaf.withAlpha(dubAlpha), 0.0f, height,
                                         prism.withAlpha(dubAlpha), width, height, false);
                dub.addColour(0.5, aura.withAlpha(dubAlpha));
                g.setGradientFill(dub);
                g.fillRect(0.0f, height - 180.0f, width, 180.0f);

                // Smooth horizontal rolling haze clouds reacting to low-end sub
                for (int c = 0; c < 3; ++c)
                {
                    juce::Path cloud;
                    const float baseY = height - 95.0f - (float) c * 75.0f;
                    cloud.startNewSubPath(0.0f, height);
                    for (int s = 0; s <= 28; ++s)
                    {
                        const float u = (float) s / 28.0f;
                        const float lift = (22.0f + 26.0f * bass) * std::sin(u * tau * (1.0f + 0.4f * (float) c) + t * (0.45f + 0.15f * (float) c) + (float) c * 2.1f);
                        cloud.lineTo(u * width, baseY - lift);
                    }
                    cloud.lineTo(width, height);
                    cloud.closeSubPath();
                    const auto col = (c == 0 ? kLeaf : c == 1 ? aura : prism).withAlpha(juce::jmin(0.09f, (0.032f + 0.032f * bass) * intensity));
                    g.setColour(col);
                    g.fillPath(cloud);
                }
                break;
            }
            case 10: // Phosphor: CRT scope grid + faint live full-width oscilloscope trace
            {
                g.setColour(kLeaf.withAlpha(0.045f * intensity));
                for (float x = 0.0f; x < width; x += 64.0f) g.fillRect(x, 0.0f, 1.0f, height);
                for (float y = 0.0f; y < height; y += 64.0f) g.fillRect(0.0f, y, width, 1.0f);

                // Subtle CRT background oscilloscope wave
                juce::Path trace;
                const float midY = height * 0.5f;
                const float amp = 42.0f + 95.0f * energy;
                for (size_t i = 0; i < audio.wave.size(); ++i)
                {
                    const float x = (float) i / (float) (audio.wave.size() - 1) * width;
                    const float idle = 4.0f * std::sin((float) i * 0.22f + t * 1.8f);
                    const float y = midY + audio.wave[i] * amp + idle;
                    if (i == 0) trace.startNewSubPath(x, y);
                    else trace.lineTo(x, y);
                }
                g.setColour(kLeaf.withAlpha(juce::jmin(0.22f, (0.07f + 0.10f * energy) * intensity)));
                g.strokePath(trace, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.setColour(juce::Colour(0x10000000));
                for (float y = 0.0f; y < height; y += 3.0f) g.fillRect(0.0f, y, width, 1.0f);
                break;
            }
            case 11: // Daytripper: soft risograph tie-dye blooms + delicate warm halftone dots
            {
                const float bloom = juce::jmin(0.18f, (0.075f + 0.06f * pulse) * intensity);
                g.setGradientFill(juce::ColourGradient(aura.withAlpha(bloom), 120.0f, height - 100.0f,
                                                       aura.withAlpha(0.0f), 560.0f, height * 0.35f, true));
                g.fillRect(0.0f, 0.0f, width, height);
                g.setGradientFill(juce::ColourGradient(prism.withAlpha(bloom), width - 110.0f, 110.0f,
                                                       prism.withAlpha(0.0f), width * 0.52f, height * 0.55f, true));
                g.fillRect(0.0f, 0.0f, width, height);

                // Ultra-light editorial risograph dots along outer margins
                g.setColour(kText.withAlpha(0.035f * intensity));
                for (float y = 18.0f; y < height; y += 24.0f)
                    for (float x = 18.0f; x < width; x += 24.0f)
                        if (x < 70.0f || x > width - 70.0f || y < 90.0f || y > height - 70.0f)
                            g.fillEllipse(x, y, 2.2f, 2.2f);
                break;
            }
            default: break;
        }
    }

    /** Draws a subtle, hypnotic stereo Lissajous / psychedelic mandala behind the Jam centre rail. */
    inline void paintJamMandala(juce::Graphics& g,
                                juce::Point<float> centre,
                                juce::Colour trackColour,
                                juce::Colour leafColour,
                                const AudioReactor& audio,
                                const std::vector<MasterAnalysis::Point>& scope,
                                float intensity)
    {
        if (intensity <= 0.01f) return;
        constexpr float tau = juce::MathConstants<float>::twoPi;
        const float bass = audio.bass;
        const float energy = audio.energy;
        const float t = audio.phase;

        // Breathing outer cosmic geometry rings
        const float outerR = 96.0f + 16.0f * bass * intensity;
        const float ringAlpha = juce::jmin(0.32f, (0.10f + 0.16f * energy) * intensity);
        g.setColour(trackColour.withAlpha(ringAlpha * 0.65f));
        g.drawEllipse(centre.x - outerR, centre.y - outerR, outerR * 2.0f, outerR * 2.0f, 1.4f);

        // 16-band radial lotus petals (subtle, hypnotic, never hides text)
        juce::Path petals;
        constexpr int count = 32;
        for (int i = 0; i <= count; ++i)
        {
            const int idx = i % count;
            const float a = tau * (float) idx / (float) count + t * 0.22f;
            const float band = audio.bands[(size_t) (idx % 16)];
            const float r = 64.0f + band * 44.0f * intensity + 5.0f * std::sin(a * 4.0f - t * 1.4f);
            const float px = centre.x + r * std::cos(a);
            const float py = centre.y + r * std::sin(a);
            if (i == 0) petals.startNewSubPath(px, py);
            else petals.lineTo(px, py);
        }
        petals.closeSubPath();
        g.setColour(leafColour.withAlpha(juce::jmin(0.24f, (0.06f + 0.14f * energy) * intensity)));
        g.strokePath(petals, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Live stereo Lissajous vectorscope trace when audio is flowing
        if (scope.size() >= 96 && energy > 0.02f)
        {
            const size_t n = std::min<size_t>(scope.size(), 180);
            const size_t start = scope.size() - n;
            juce::Path lissajous;
            const float scale = 88.0f * (0.75f + 0.35f * intensity);
            for (size_t i = 0; i < n; i += 2)
            {
                const auto& pt = scope[start + i];
                // Rotate 45 deg so mono is vertical, stereo widens horizontally
                const float mx = (pt.left - pt.right) * 0.707f * scale;
                const float my = -(pt.left + pt.right) * 0.707f * scale;
                const float px = centre.x + juce::jlimit(-95.0f, 95.0f, mx);
                const float py = centre.y + juce::jlimit(-95.0f, 95.0f, my);
                if (i == 0) lissajous.startNewSubPath(px, py);
                else lissajous.lineTo(px, py);
            }
            g.setColour(trackColour.withAlpha(juce::jmin(0.42f, (0.14f + 0.25f * energy) * intensity)));
            g.strokePath(lissajous, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }

    /** Tiny celestial crescent + 4-point star glyph for the 432 Hz cosmic tuning Easter egg. */
    inline void paintCosmicTuningGlyph(juce::Graphics& g, float x, float centreY, juce::Colour colour, float phase, float energy)
    {
        const float glow = 0.65f + 0.35f * std::sin(phase * 2.1f) + 0.2f * energy;
        g.setColour(colour.withAlpha(juce::jmin(1.0f, 0.22f * glow)));
        g.fillEllipse(x - 4.0f, centreY - 10.0f, 20.0f, 20.0f);
        g.setColour(colour.withAlpha(juce::jmin(1.0f, 0.85f * glow)));
        juce::Path star;
        star.addStar({ x + 6.0f, centreY }, 4, 2.2f, 7.2f + 1.2f * energy);
        g.fillPath(star);
    }

    /** Crisp, couch-readable vector icons used in place of ASCII symbols and repetitive labels. */
    namespace Icons
    {
        using Area = juce::Rectangle<float>;

        inline void chevron(juce::Graphics& g, Area box, bool right, juce::Colour colour, float stroke = 2.6f)
        {
            const auto c = box.getCentre();
            const float dx = juce::jmin(box.getWidth(), box.getHeight()) * 0.22f * (right ? 1.0f : -1.0f);
            const float dy = std::abs(dx) * 1.45f;
            juce::Path p;
            p.startNewSubPath(c.x - dx * 0.6f, c.y - dy);
            p.lineTo(c.x + dx * 0.85f, c.y);
            p.lineTo(c.x - dx * 0.6f, c.y + dy);
            g.setColour(colour);
            g.strokePath(p, juce::PathStrokeType(stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        inline void transportState(juce::Graphics& g, Area box, bool playing, bool recording, juce::Colour colour)
        {
            const auto c = box.getCentre();
            const float r = juce::jmin(box.getWidth(), box.getHeight()) * 0.42f;
            g.setColour(colour);
            if (recording)
            {
                g.setColour(colour.withAlpha(0.28f));
                g.fillEllipse(c.x - r * 1.35f, c.y - r * 1.35f, r * 2.7f, r * 2.7f);
                g.setColour(colour);
                g.fillEllipse(c.x - r * 0.85f, c.y - r * 0.85f, r * 1.7f, r * 1.7f);
            }
            else if (playing)
            {
                juce::Path tri;
                tri.startNewSubPath(c.x - r * 0.65f, c.y - r * 0.88f);
                tri.lineTo(c.x + r * 0.95f, c.y);
                tri.lineTo(c.x - r * 0.65f, c.y + r * 0.88f);
                tri.closeSubPath();
                g.fillPath(tri);
            }
            else
            {
                g.fillRoundedRectangle(c.x - r * 0.72f, c.y - r * 0.72f, r * 1.44f, r * 1.44f, 2.2f);
            }
        }

        inline void muteSpeaker(juce::Graphics& g, Area box, juce::Colour colour)
        {
            const auto c = box.getCentre();
            const float s = juce::jmin(box.getWidth(), box.getHeight()) * 0.44f;
            juce::Path spk;
            spk.startNewSubPath(c.x - s * 0.85f, c.y - s * 0.38f);
            spk.lineTo(c.x - s * 0.35f, c.y - s * 0.38f);
            spk.lineTo(c.x + s * 0.22f, c.y - s * 0.82f);
            spk.lineTo(c.x + s * 0.22f, c.y + s * 0.82f);
            spk.lineTo(c.x - s * 0.35f, c.y + s * 0.38f);
            spk.lineTo(c.x - s * 0.85f, c.y + s * 0.38f);
            spk.closeSubPath();
            g.setColour(colour);
            g.fillPath(spk);
            g.drawLine(c.x + s * 0.45f, c.y - s * 0.45f, c.x + s * 1.0f, c.y + s * 0.45f, 2.0f);
            g.drawLine(c.x + s * 1.0f, c.y - s * 0.45f, c.x + s * 0.45f, c.y + s * 0.45f, 2.0f);
        }

        inline void soloHeadphones(juce::Graphics& g, Area box, juce::Colour colour)
        {
            const auto c = box.getCentre();
            const float r = juce::jmin(box.getWidth(), box.getHeight()) * 0.40f;
            juce::Path arc;
            arc.addCentredArc(c.x, c.y + r * 0.1f, r, r, 0.0f, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true);
            g.setColour(colour);
            g.strokePath(arc, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.fillRoundedRectangle(c.x - r - 1.5f, c.y - r * 0.05f, 4.0f, r * 0.95f, 2.0f);
            g.fillRoundedRectangle(c.x + r - 2.5f, c.y - r * 0.05f, 4.0f, r * 0.95f, 2.0f);
        }

        inline void plusIcon(juce::Graphics& g, Area box, juce::Colour colour)
        {
            const auto c = box.getCentre();
            const float r = juce::jmin(box.getWidth(), box.getHeight()) * 0.34f;
            g.setColour(colour);
            g.fillRoundedRectangle(c.x - r, c.y - 1.3f, r * 2.0f, 2.6f, 1.3f);
            g.fillRoundedRectangle(c.x - 1.3f, c.y - r, 2.6f, r * 2.0f, 1.3f);
        }

        inline void waveformBadge(juce::Graphics& g, Area box, juce::Colour colour)
        {
            static constexpr float h[5] { 0.35f, 0.85f, 0.55f, 1.0f, 0.42f };
            const float barW = 2.4f, gap = 2.2f;
            const float totalW = 5.0f * barW + 4.0f * gap;
            float x = box.getCentreX() - totalW * 0.5f;
            const float maxH = box.getHeight() * 0.72f;
            g.setColour(colour);
            for (int i = 0; i < 5; ++i)
            {
                const float bh = maxH * h[i];
                g.fillRoundedRectangle(x, box.getCentreY() - bh * 0.5f, barW, bh, 1.2f);
                x += barW + gap;
            }
        }

        inline void thumbstick(juce::Graphics& g, Area box, bool vertical, juce::Colour colour, juce::Colour accent)
        {
            const auto c = box.getCentre();
            const float r = juce::jmin(box.getWidth(), box.getHeight()) * 0.28f;
            g.setColour(colour.withAlpha(0.7f));
            g.drawEllipse(c.x - r * 1.45f, c.y - r * 1.45f, r * 2.9f, r * 2.9f, 1.4f);
            g.setColour(accent);
            g.fillEllipse(c.x - r * 0.78f, c.y - r * 0.78f, r * 1.56f, r * 1.56f);
            // Directional micro-chevrons
            const float off = r * 2.05f;
            if (vertical)
            {
                juce::Path up, dn;
                up.startNewSubPath(c.x - 3.5f, c.y - off + 2.5f); up.lineTo(c.x, c.y - off - 1.5f); up.lineTo(c.x + 3.5f, c.y - off + 2.5f);
                dn.startNewSubPath(c.x - 3.5f, c.y + off - 2.5f); dn.lineTo(c.x, c.y + off + 1.5f); dn.lineTo(c.x + 3.5f, c.y + off - 2.5f);
                g.strokePath(up, juce::PathStrokeType(1.6f));
                g.strokePath(dn, juce::PathStrokeType(1.6f));
            }
            else
            {
                juce::Path lt, rt;
                lt.startNewSubPath(c.x - off + 2.5f, c.y - 3.5f); lt.lineTo(c.x - off - 1.5f, c.y); lt.lineTo(c.x - off + 2.5f, c.y + 3.5f);
                rt.startNewSubPath(c.x + off - 2.5f, c.y - 3.5f); rt.lineTo(c.x + off + 1.5f, c.y); rt.lineTo(c.x + off - 2.5f, c.y + 3.5f);
                g.strokePath(lt, juce::PathStrokeType(1.6f));
                g.strokePath(rt, juce::PathStrokeType(1.6f));
            }
        }

        inline void hugeEmblem(juce::Graphics& g, Area box, bool active, juce::Colour colour, float pulse)
        {
            const auto c = box.getCentre();
            const float r = juce::jmin(box.getWidth(), box.getHeight()) * 0.42f;
            if (active)
            {
                g.setColour(colour.withAlpha(0.24f + 0.22f * pulse));
                g.fillEllipse(c.x - r * 1.25f, c.y - r * 1.25f, r * 2.5f, r * 2.5f);
            }
            // Stylized bass-wave / double-diamond energy badge
            g.setColour(colour);
            juce::Path bolt;
            bolt.startNewSubPath(c.x + r * 0.15f, c.y - r * 0.95f);
            bolt.lineTo(c.x - r * 0.65f, c.y + r * 0.08f);
            bolt.lineTo(c.x - r * 0.02f, c.y + r * 0.08f);
            bolt.lineTo(c.x - r * 0.22f, c.y + r * 0.95f);
            bolt.lineTo(c.x + r * 0.68f, c.y - r * 0.12f);
            bolt.lineTo(c.x + r * 0.05f, c.y - r * 0.12f);
            bolt.closeSubPath();
            g.fillPath(bolt);
        }

        inline void trackRole(juce::Graphics& g, Area box, int track, juce::Colour colour, LooperRig rig = LooperRig::Clean)
        {
            const auto c = box.getCentre();
            const float r = juce::jmin(box.getWidth(), box.getHeight()) * 0.42f;
            g.setColour(colour);
            if (rig == LooperRig::Guitar || rig == LooperRig::Bass)
            {
                // Tilted electric guitar / bass silhouette (body + neck + headstock)
                g.fillEllipse(c.x - r * 0.92f, c.y - r * 0.02f, r * 1.15f, r * 1.0f);
                g.drawLine(c.x - r * 0.2f, c.y + r * 0.2f, c.x + r * 0.85f, c.y - r * 0.82f, rig == LooperRig::Bass ? 2.5f : 2.0f);
                g.fillRoundedRectangle(c.x + r * 0.62f, c.y - r * 0.98f, r * 0.42f, r * 0.28f, 1.2f);
                return;
            }
            if (rig == LooperRig::Vocal)
            {
                // Studio vocal microphone capsule + stand cradle
                g.fillRoundedRectangle(c.x - r * 0.44f, c.y - r * 0.95f, r * 0.88f, r * 1.18f, r * 0.42f);
                juce::Path cradle;
                cradle.addCentredArc(c.x, c.y - r * 0.14f, r * 0.72f, r * 0.68f, 0.0f,
                                     juce::MathConstants<float>::halfPi, juce::MathConstants<float>::pi * 1.5f, true);
                g.strokePath(cradle, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.drawLine(c.x, c.y + r * 0.54f, c.x, c.y + r * 0.95f, 1.8f);
                g.drawLine(c.x - r * 0.48f, c.y + r * 0.95f, c.x + r * 0.48f, c.y + r * 0.95f, 1.8f);
                return;
            }
            switch (track)
            {
                case 0: // Drums: 2x2 pad grid
                {
                    const float p = r * 0.78f, gap = 2.0f;
                    for (int dy = 0; dy < 2; ++dy)
                        for (int dx = 0; dx < 2; ++dx)
                            g.fillRoundedRectangle(c.x - p + (float) dx * (p + gap * 0.5f),
                                                   c.y - p + (float) dy * (p + gap * 0.5f),
                                                   p - gap * 0.5f, p - gap * 0.5f, 1.8f);
                    break;
                }
                case 1: // Perc: hi-hat / diamond pair
                {
                    g.fillRoundedRectangle(c.x - r, c.y - 2.6f, r * 2.0f, 2.2f, 1.0f);
                    g.fillRoundedRectangle(c.x - r * 0.78f, c.y + 1.0f, r * 1.56f, 2.2f, 1.0f);
                    g.fillRect(c.x - 1.0f, c.y - r * 0.85f, 2.0f, r * 1.7f);
                    break;
                }
                case 2: // Bass: bold saw/sine pulse wave
                {
                    juce::Path w;
                    w.startNewSubPath(c.x - r, c.y + r * 0.2f);
                    w.cubicTo(c.x - r * 0.4f, c.y - r * 1.15f, c.x + r * 0.1f, c.y + r * 1.15f, c.x + r, c.y - r * 0.2f);
                    g.strokePath(w, juce::PathStrokeType(2.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    break;
                }
                case 3: // Sub: speaker cone / concentric sub rings
                {
                    g.drawEllipse(c.x - r * 0.88f, c.y - r * 0.88f, r * 1.76f, r * 1.76f, 2.0f);
                    g.fillEllipse(c.x - r * 0.34f, c.y - r * 0.34f, r * 0.68f, r * 0.68f);
                    break;
                }
                case 4: // Stab: stacked chord bars
                {
                    for (int i = -1; i <= 1; ++i)
                        g.fillRoundedRectangle(c.x - r * 0.85f, c.y + (float) i * (r * 0.58f) - 1.4f, r * 1.7f, 2.8f, 1.4f);
                    break;
                }
                case 5: // Lead: rising synth melody spark
                {
                    juce::Path p;
                    p.startNewSubPath(c.x - r * 0.9f, c.y + r * 0.55f);
                    p.lineTo(c.x - r * 0.2f, c.y - r * 0.55f);
                    p.lineTo(c.x + r * 0.25f, c.y + r * 0.18f);
                    p.lineTo(c.x + r * 0.92f, c.y - r * 0.72f);
                    g.strokePath(p, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    break;
                }
                case 6: // Pad: soft layered cosmic cloud waves
                {
                    for (int i = 0; i < 2; ++i)
                    {
                        const float yo = (i == 0 ? -r * 0.32f : r * 0.36f);
                        juce::Path w;
                        w.startNewSubPath(c.x - r * 0.95f, c.y + yo);
                        w.quadraticTo(c.x, c.y + yo - r * 0.55f, c.x + r * 0.95f, c.y + yo);
                        g.strokePath(w, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    }
                    break;
                }
                default: // Keys: mini keyboard
                {
                    g.drawRoundedRectangle(c.x - r * 0.95f, c.y - r * 0.68f, r * 1.9f, r * 1.36f, 2.0f, 1.7f);
                    g.fillRect(c.x - r * 0.42f, c.y - r * 0.68f, r * 0.32f, r * 0.82f);
                    g.fillRect(c.x + r * 0.14f, c.y - r * 0.68f, r * 0.32f, r * 0.82f);
                    break;
                }
            }
        }

        inline void menuGlyph(juce::Graphics& g, Area box, const juce::String& name, juce::Colour colour)
        {
            const auto c = box.getCentre();
            const float r = juce::jmin(box.getWidth(), box.getHeight()) * 0.36f;
            g.setColour(colour);
            if (name == "Tempo")
            {
                // Metronome triangle + pendulum
                juce::Path m;
                m.startNewSubPath(c.x - r * 0.85f, c.y + r * 0.85f);
                m.lineTo(c.x, c.y - r * 0.9f);
                m.lineTo(c.x + r * 0.85f, c.y + r * 0.85f);
                m.closeSubPath();
                g.strokePath(m, juce::PathStrokeType(1.7f));
                g.drawLine(c.x, c.y + r * 0.5f, c.x + r * 0.55f, c.y - r * 0.55f, 1.7f);
            }
            else if (name == "Theme")
            {
                // 3-dot palette cluster
                g.fillEllipse(c.x - r * 0.7f, c.y - r * 0.25f, r * 0.75f, r * 0.75f);
                g.fillEllipse(c.x + r * 0.05f, c.y - r * 0.75f, r * 0.75f, r * 0.75f);
                g.fillEllipse(c.x + r * 0.1f, c.y + r * 0.12f, r * 0.75f, r * 0.75f);
            }
            else if (name == "Eyecandy")
            {
                // Psychedelic star/eye
                juce::Path star;
                star.addStar(c, 4, r * 0.35f, r * 0.95f);
                g.fillPath(star);
            }
            else if (name == "Tuning")
            {
                // Crescent moon / harmonic fork
                g.drawEllipse(c.x - r * 0.72f, c.y - r * 0.72f, r * 1.44f, r * 1.44f, 1.6f);
                g.fillEllipse(c.x - r * 0.26f, c.y - r * 0.26f, r * 0.52f, r * 0.52f);
            }
            else if (name == "Groove library" || name == "Groove")
            {
                waveformBadge(g, box.reduced(1.0f), colour);
            }
            else if (name == "Key" || name == "Scale" || name.endsWith("octave"))
            {
                // Eighth note
                g.fillEllipse(c.x - r * 0.7f, c.y + r * 0.15f, r * 0.75f, r * 0.58f);
                g.fillRect(c.x - r * 0.05f, c.y - r * 0.85f, 1.8f, r * 1.25f);
                g.fillRect(c.x - r * 0.05f, c.y - r * 0.85f, r * 0.7f, 2.2f);
            }
            else if (name == "Feel the kick")
            {
                g.drawEllipse(c.x - r * 0.85f, c.y - r * 0.85f, r * 1.7f, r * 1.7f, 1.5f);
                g.drawEllipse(c.x - r * 0.42f, c.y - r * 0.42f, r * 0.84f, r * 0.84f, 1.5f);
            }
            else if (name == "Play")
            {
                transportState(g, box, true, false, colour);
            }
            else if (name == "Full screen")
            {
                const float d = r * 0.8f, len = r * 0.5f;
                g.drawLine(c.x - d, c.y - d, c.x - d + len, c.y - d, 1.7f);
                g.drawLine(c.x - d, c.y - d, c.x - d, c.y - d + len, 1.7f);
                g.drawLine(c.x + d, c.y + d, c.x + d - len, c.y + d, 1.7f);
                g.drawLine(c.x + d, c.y + d, c.x + d, c.y + d - len, 1.7f);
            }
            else if (name == "Quit")
            {
                juce::Path arc;
                arc.addCentredArc(c.x, c.y, r * 0.75f, r * 0.75f, 0.0f, 0.55f, juce::MathConstants<float>::twoPi - 0.55f, true);
                g.strokePath(arc, juce::PathStrokeType(1.7f));
                g.drawLine(c.x, c.y - r * 0.95f, c.x, c.y - r * 0.1f, 1.7f);
            }
            else
            {
                // Subtle clean dot for other items
                g.fillEllipse(c.x - 2.3f, c.y - 2.3f, 4.6f, 4.6f);
            }
        }
    }
}
