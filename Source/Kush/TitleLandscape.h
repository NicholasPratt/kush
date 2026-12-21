#pragma once
#include <juce_graphics/juce_graphics.h>

namespace Kush
{
    // Cache the intricate silhouettes at design resolution. Moving lights and
    // ground contours are drawn separately, in the same 48-second cycle as the sky.
    class TitleLandscape
    {
        using Colour = juce::Colour;
        using Graphics = juce::Graphics;
        static constexpr float tau = juce::MathConstants<float>::twoPi;
        juce::Image desert, city;

        static void planet(Graphics& g, float x, float y, float radius)
        {
            Graphics::ScopedSaveState save(g);
            g.addTransform(juce::AffineTransform::scale(radius / 72).rotated(-.36f).translated(x, y));
            g.setColour(Colour(0x99fff5ad));
            g.drawEllipse(-121, -17, 242, 34, 4);
            g.setGradientFill(juce::ColourGradient(Colour(0xfffff3a0), -34, -55, Colour(0xffea3978), 38, 67, false));
            g.fillEllipse(-72, -72, 144, 144);
            g.setColour(Colour(0x50ff5835));
            for (float v : { -35.f, -29.f, -15.f, 38.f, 52.f })
            {
                const float half = std::sqrt(68 * 68 - v * v);
                g.drawLine(-half, v, half, v, 4);
            }
            g.setColour(Colour(0xfffff4bd));
            juce::Path ring;
            ring.startNewSubPath(-121, 0);
            ring.cubicTo(-121, 23, 121, 23, 121, 0);
            g.strokePath(ring, juce::PathStrokeType(5));
        }

        static void alien(Graphics& g)
        {
            planet(g, 162, 154, 72);
            planet(g, 1142, 100, 29);
            juce::Random rng(781);
            for (int layer = 0; layer < 3; ++layer)
            {
                const float floor = 535 + 46 * (float) layer;
                juce::Path ridge;
                ridge.startNewSubPath(0, 720);
                for (float x = -10; x < 1350; x += 6)
                {
                    const float edge = std::abs(x - 640) / 640;
                    float height = 12 * std::sin(x * .022f + (float) layer) + 7 * std::sin(x * .063f);
                    if (layer < 2)
                        height += edge * (45 + (180 - 55 * (float) layer) * std::pow(.5f + .5f * std::sin(.037f * x + 3 * (float) layer), 4.f));
                    else height += 36 * std::sin(.009f * x);
                    ridge.lineTo(x, floor - height);
                }
                ridge.lineTo(1350, 720);
                ridge.closeSubPath();
                g.setColour(Colour(0xffffad69));
                g.strokePath(ridge, juce::PathStrokeType(5));
                const juce::uint32 rock[] { 0xff953778, 0xff4e226b, 0xff190c3b };
                g.setGradientFill(juce::ColourGradient(Colour(rock[layer]), 0, floor - 90, Colour(0xff190831), 0, 720, false));
                g.fillPath(ridge);
            }
            // Luminous mushroom forests frame the clearing.
            for (int side = 0; side < 2; ++side)
            {
                Graphics::ScopedSaveState save(g);
                if (side) g.addTransform(juce::AffineTransform::scale(-1, 1).translated(1280, 0));
                for (int i = 0; i < 8; ++i)
                {
                    const float x = 45 + 45 * (float) i + rng.nextFloat() * 25;
                    const float size = i == 0 ? (side ? 1.2f : .91f) : i == 2 ? .65f : .14f + rng.nextFloat() * .29f;
                    Graphics::ScopedSaveState plant(g);
                    g.addTransform(juce::AffineTransform::scale(size).translated(x, 676 - 42 * rng.nextFloat()));
                    juce::Path stem;
                    stem.restoreFromString("m -42 65 c 55 -70 -75 -122 18 -242 l 43 -240 c -49 -117 100 -66 31 65 z");
                    g.setGradientFill(juce::ColourGradient(Colour(0xff6dffeb), 0, -234, Colour(0xff1a0a38), 0, 2, false));
                    g.fillPath(stem);
                    g.setColour(Colour(0xff52ffdb));
                    g.fillEllipse(-72, -256, 210, 41);
                    juce::Path cap;
                    cap.startNewSubPath(-72, -235);
                    cap.cubicTo(-21, -298, 38, -390, 138, -235);
                    cap.quadraticTo(25, -262, -72, -235);
                    g.setGradientFill(juce::ColourGradient(Colour(0xffff9e65), 20, -314, Colour(0xffe91a91), 20, -235, false));
                    g.fillPath(cap);
                    g.setColour(Colour(0xffffed9d));
                    for (int k = 0; k < 5; ++k)
                        g.fillEllipse(-23 + 25 * (float) k, -267 - 23 * std::sin((float) k * tau / 8), 13, 8);
                }
            }
        }

        static void skyline(Graphics& g)
        {
            juce::Random rng(909);
            for (int layer = 0; layer < 3; ++layer)
            {
                const juce::uint32 walls[] { 0xff52228a, 0xff241650, 0xff0d0929 };
                for (float x = -16; x < 1280;)
                {
                    const float width = 26 + 16 * (float) layer + rng.nextFloat() * 48;
                    const float edge = std::pow(std::abs(x + width / 2 - 640) / 640, 2.f);
                    const float roof = 469 + (float) layer * 44 - edge * (160 + rng.nextFloat() * 245) - 52 * rng.nextFloat();
                    const Colour neon(rng.nextBool() ? 0xff3dffff : 0xffff30ac);
                    g.setColour(Colour(walls[layer]));
                    g.fillRect(x, roof, width + 1, 630 - roof);
                    g.fillRect(x + 8, roof - 16, width * .52f, 17.f);
                    g.drawLine(x + 14, roof, x + 14, roof - 47, 3);
                    g.setColour(neon);
                    g.fillEllipse(x + 12, roof - 49, 4, 4);
                    g.fillRect(x, roof, width, 2.f);
                    g.setColour(neon.withAlpha(.45f));
                    for (float y = roof + 9; y < 584; y += 13)
                        for (float u = x + 6; u < x + width - 9; u += 11)
                            if (rng.nextFloat() > .55f) g.fillRect(u, y, 6.f, 4.f);
                    if (layer == 2 && edge > .32f)
                    {
                        g.setColour(neon.withAlpha(.3f));
                        g.fillRect(x + width - 14, roof + 6, 12.f, 573 - roof);
                        g.setColour(neon);
                        g.fillRect(x + width - 10, roof + 6, 3.f, 573 - roof);
                        g.setColour(Colour(0xff130d2d));
                        g.fillRect(x + 4, roof + 25, 27.f, 98.f);
                        g.setColour(neon);
                        g.drawRect(x + 4, roof + 25, 27.f, 98.f, 2.f);
                        for (float y = roof + 43; y < roof + 119; y += 30)
                        {
                            g.drawEllipse(x + 10, y - 7, 14, 14, 2);
                            g.drawLine(x + 9, y + 8, x + 26, y - 8, 2);
                        }
                    }
                    x += width;
                }
            }
            g.setGradientFill(juce::ColourGradient(Colour(0xff481558), 0, 573, Colour(0xff080521), 0, 720, false));
            g.fillRect(0, 573, 1280, 147);
            g.setColour(Colour(0xffff33b8));
            g.fillRect(0, 572, 1280, 3);
            g.setColour(Colour(0x884e80ff));
            for (int i = -15; i <= 15; ++i)
                g.drawLine(640 + (float) i * 43, 575, 640 + (float) i * 178, 720, 1.6f);
        }

    public:
        static float daylight(double hour)
        {
            const float u = (float) juce::jlimit(0., 1., (6.5 - std::abs(hour - 12.5)) / 2);
            return u * u * (3 - 2 * u);
        }

        void paint(Graphics& g, float t, float day, juce::Rectangle<float> bounds)
        {
            Graphics::ScopedSaveState save(g);
            g.addTransform(juce::AffineTransform::scale(bounds.getWidth() / 1280, bounds.getHeight() / 720)
                               .translated(bounds.getX(), bounds.getY()));
            auto layer = [&](juce::Image& image, float alpha, auto draw)
            {
                if (alpha == 0) return;
                if (image.isNull())
                {
                    image = juce::Image(juce::Image::ARGB, 1280, 720, true);
                    Graphics cache(image);
                    draw(cache);
                }
                g.setOpacity(alpha);
                g.drawImageAt(image, 0, 0);
            };
            layer(desert, day, alien);
            layer(city, 1 - day, skyline);
            if (day < 1)
            {
                for (int i = 0; i < 9; ++i)
                {
                    const float d = std::fmod((float) i + t * 1.5f, 9.f) / 9;
                    g.setColour(Colour(0xfffa36db).withAlpha((1 - day) * (.2f + .6f * d)));
                    g.fillRect(0.f, 575 + 146 * d * d, 1280.f, 1 + d);
                }
                for (int i = 0; i < 7; ++i)
                {
                    const float x = std::fmod(t * 1392 / (i % 2 ? 8 : 12) + 357 * (float) i, 1392.f) - 56;
                    const float y = 151 + 49 * (float) i + 14 * std::sin(t * tau / 6 + (float) i);
                    const Colour neon(i % 2 ? 0xfff856d2 : 0xff59ffff);
                    g.setGradientFill(juce::ColourGradient(neon.withAlpha(0.f), x - 53, y, neon.withAlpha(1 - day), x, y, false));
                    g.fillRect(x - 53, y, 54.f, 2.f);
                    g.fillEllipse(x - 8, y - 2, 13, 5);
                }
            }
            if (day > 0)
            {
                juce::Random rng(415);
                for (int i = 0; i < 75; ++i)
                {
                    const float f = std::fmod(rng.nextFloat() + t / 12, 1.f);
                    const float x = rng.nextFloat() * 1280 + 21 * std::sin(f * tau);
                    g.setColour(Colour(0xffd4ff68).withAlpha(day * std::sin(f * tau / 2)));
                    g.fillEllipse(x, 719 - f * 320, 4, 4);
                }
            }
        }
    };
}
