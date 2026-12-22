#pragma once
#include "TitleLandscape.h"

namespace Kush
{
    // DOS-style indexed plasma. Only palette lookups and blends run per pixel
    // after the four mathematical fields have been built.
    class TitleScreen
    {
        static constexpr int w = 384, h = 216;
        juce::Image frame { juce::Image::ARGB, w, h, false };
        std::vector<std::array<juce::uint8, 4>> field;
        juce::Path logo;
        TitleLandscape landscape;
        std::array<juce::Colour, 256> nightPalette, dayPalette;

        static void sky(juce::Graphics& g, float t, float bob)
        {
            const auto gold = juce::Colour(0xffffdf92);
            constexpr float tau = juce::MathConstants<float>::twoPi;
            juce::Random rng(432);
            for (int i = 0; i < 118; ++i)
            {
                const float x = 1280 * rng.nextFloat(), y = 720 * rng.nextFloat();
                const float size = 1.5f + rng.nextFloat() * 3 + std::sin(t * tau / 4 + (float) i);
                g.setColour(gold.withAlpha(.68f));
                if (i % 7 == 0)
                {
                    juce::Path star;
                    star.addStar({ x, y }, 4, size * .55f, size * 3.3f);
                    g.fillPath(star);
                }
                else g.fillEllipse(x, y, size, size);
            }
            juce::Graphics::ScopedSaveState save(g);
            g.addTransform(juce::AffineTransform::translation(640, 153 + bob));
            g.setColour(gold.withAlpha(.7f));
            for (float r : { 107.f, 127.f })
                g.drawEllipse(-r, -r, 2 * r, 2 * r, 1.5f);
            for (int i = 0; i < 72; ++i)
            {
                const float a = tau * ((float) i / 72 + t / 48);
                const float x = std::cos(a), y = std::sin(a), radius = i % 6 ? 118.f : 133.f;
                g.drawLine(x * 111, y * 111, x * radius, y * radius, i % 6 ? 1.5f : 3.f);
            }
            for (float side : { -1.f, 1.f })
            {
                g.setColour(gold);
                g.drawLine(144 * side, 0, 252 * side, 0, 1.5f);
                juce::Path star;
                star.addStar({ 193 * side, 0 }, 4, 6, 21);
                g.fillPath(star);
                juce::Path moon;
                moon.startNewSubPath(0, -41);
                moon.cubicTo(65, -36, 65, 36, 0, 41);
                moon.cubicTo(34, 21, 34, -21, 0, -41);
                g.fillPath(moon, juce::AffineTransform::scale(side, 1).translated(275 * side, 0));
            }
        }

        void plasma(juce::Graphics& g, float t, float day, juce::Rectangle<float> bounds)
        {
            std::array<juce::Colour, 256> palette;
            for (size_t i = 0; i < palette.size(); ++i)
                palette[i] = nightPalette[i].interpolatedWith(dayPalette[i], day);
            const size_t scene = (size_t) (t / 12) % 4;
            float blend = juce::jlimit(0.f, 1.f, (std::fmod(t, 12.f) - 9) / 3);
            blend = blend * blend * (3 - 2 * blend);
            const int phase = (int) (t * 32);
            {
                juce::Image::BitmapData pixels(frame, juce::Image::BitmapData::writeOnly);
                for (int y = 0; y < h; ++y)
                {
                    auto* row = reinterpret_cast<juce::PixelARGB*>(pixels.getLinePointer(y));
                    for (int x = 0; x < w; ++x)
                    {
                        const auto& v = field[(size_t) (y * w + x)];
                        const auto a = palette[(v[scene] + phase) & 255];
                        const auto b = palette[(v[(scene + 1) % 4] + phase) & 255];
                        row[x] = (blend > 0 ? a.interpolatedWith(b, blend) : a).getPixelARGB();
                    }
                }
            }
            g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);
            g.drawImage(frame, bounds, juce::RectanglePlacement::fillDestination);
            g.setGradientFill(juce::ColourGradient(juce::Colour(0x11070017), 640, 320,
                                                   juce::Colour(0xb509001d), 1300, 680, true));
            g.fillRect(bounds);
            g.setColour(juce::Colour(0x26000000));
            for (float y = bounds.getY(); y < bounds.getBottom(); y += 4)
                g.fillRect(bounds.getX(), y, bounds.getWidth(), 1.f);
        }

    public:
        TitleScreen()
        {
            const juce::uint32 stops[] { 0xff110324, 0xff4d00a6, 0xffcc219d, 0xff6e26bd,
                                        0xff45016f, 0xff10145b, 0xff008aaa, 0xff4331bb, 0xff110324 };
            const juce::uint32 sun[] { 0xff1e589e, 0xff10d7ca, 0xffc0ffa4, 0xffffbd6e,
                                      0xfff75c88, 0xffb34ae5, 0xff6944de, 0xff179bff, 0xff1e589e };
            for (size_t i = 0; i < 256; ++i)
            {
                const float u = (float) (i % 32) / 32;
                nightPalette[i] = juce::Colour(stops[i / 32]).interpolatedWith(juce::Colour(stops[i / 32 + 1]), u);
                dayPalette[i] = juce::Colour(sun[i / 32]).interpolatedWith(juce::Colour(sun[i / 32 + 1]), u);
            }
            field.reserve(w * h);
            for (int j = 0; j < h; ++j)
                for (int i = 0; i < w; ++i)
                {
                    const float x = ((float) i + .5f - w / 2) / (h / 2);
                    const float y = ((float) j + .5f - h / 2) / (h / 2);
                    const float r = std::hypot(x, y), a = std::atan2(y, x);
                    const auto index = [](float f) { return (juce::uint8) (int) (256 * f); };
                    field.push_back({ index(2.6f * r + .49f * std::sin(7 * a + 4 * r) + .18f * std::cos(14 * a - r)),
                                      index(1.8f * std::sin(3 * x + std::cos(4 * y)) + 1.3f * std::cos(4 * y - x)),
                                      index(4 * std::log(.2f + r) + .95f * std::sin(5 * a - r * 3)),
                                      index(1.6f * std::cos(5 * x) * std::cos(5 * y) + r * 1.7f) });
                }
            // Draw the word as a single slanted, chunky arcade stencil.
            logo.restoreFromString(
                "m 0 0 l 56 0 56 70 110 0 176 0 104 88 173 180 104 180 56 111 56 180 0 180 z "
                "m 188 0 l 244 0 244 132 302 132 302 0 358 0 358 148 326 180 220 180 188 148 z "
                "m 379 32 l 411 0 548 0 548 46 435 46 435 66 518 66 548 96 548 148 516 180 379 180 379 134 492 134 492 114 409 114 379 84 z "
                "m 569 0 l 625 0 625 66 685 66 685 0 741 0 741 180 685 180 685 114 625 114 625 180 569 180 z");
            logo.applyTransform(juce::AffineTransform(1.12f, -.18f, 247, 0, 1, 290));
        }

        /** How visible the button prompts are, `seconds` into the title: in from 10 s, out from 30 s, one second each. */
        static float promptAlpha(double seconds)
        {
            return (float) juce::jlimit(0., 1., juce::jmin(seconds - 10, 31 - seconds));
        }

        void paint(juce::Graphics& g, double seconds, double hour, juce::Rectangle<float> bounds)
        {
            const float t = (float) std::fmod(seconds, 48.);
            const float day = TitleLandscape::daylight(hour);
            plasma(g, t, day, bounds);
            const juce::Colour ink(0xff130625), lime(0xffd5ff02);
            const float bob = 8 * std::sin(t * juce::MathConstants<float>::pi * .5f);
            sky(g, t, bob);
            landscape.paint(g, t, day, bounds);
            {
                juce::Graphics::ScopedSaveState save(g);
                g.addTransform(juce::AffineTransform::rotation(.12f * std::sin(t * juce::MathConstants<float>::pi / 3))
                                   .translated(640, 153 + bob));
                g.setColour(ink);
                g.fillEllipse(-95, -95, 190, 190);
                g.setColour(juce::Colour(0xffff24ae));
                g.fillEllipse(-85, -84, 174, 174);
                g.setColour(lime);
                g.fillEllipse(-88, -88, 172, 172);
                for (int i = -1; i <= 1; ++i)
                    g.fillRoundedRectangle((float) i * 41 - 10, 52, 20, (i == 0 ? 57.f : 36.f) + bob * .4f, 10);
                g.setColour(ink);
                for (float x : { -29.f, 10.f }) g.fillEllipse(x, -55, 19, 52);
                juce::Path wave;
                for (int i = 0; i <= 120; ++i)
                {
                    const float x = (float) i - 60;
                    const float y = 34 - .004f * x * x - 11 * std::cos(x * juce::MathConstants<float>::pi / 20);
                    if (i == 0) wave.startNewSubPath(x, y);
                    else wave.lineTo(x, y);
                }
                g.strokePath(wave, juce::PathStrokeType(12, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            for (int i = 7; i >= 0; --i)
            {
                const auto shift = juce::AffineTransform::translation((float) -i * 2, (float) i * 5);
                g.setColour(ink);
                if (i == 7 || i == 0) g.strokePath(logo, juce::PathStrokeType(19, juce::PathStrokeType::curved), shift);
                if (i == 0)
                {
                    juce::ColourGradient chrome(juce::Colour(0xffffffef), 640, 288, lime, 640, 466, false);
                    chrome.addColour(.52, juce::Colour(0xfff0ff8d));
                    chrome.addColour(.54, juce::Colour(0xffa8ed00));
                    g.setGradientFill(chrome);
                }
                else g.setColour(juce::Colour(0xffff2bae));
                g.fillPath(logo, shift);
            }
            const float prompt = promptAlpha(seconds);
            if (prompt <= 0) return;
            g.beginTransparencyLayer(prompt);
            const juce::Rectangle<float> pill(445, 594 + bob * .35f, 390, 62);
            g.setColour(ink);
            g.fillRoundedRectangle(pill, 31);
            g.setColour(lime);
            g.drawRoundedRectangle(pill, 31, 2);
            g.setFont(juce::Font(juce::FontOptions(26, juce::Font::bold)));
            g.drawText("PRESS A TO ENTER", pill, juce::Justification::centred);
            g.endTransparencyLayer();
        }
    };
}
