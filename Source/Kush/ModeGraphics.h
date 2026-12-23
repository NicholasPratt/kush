#pragma once

#include "CouchVisuals.h"
#include <array>
#include <cmath>
#include <cstdint>

namespace Kush
{
    /**
        Handcrafted pixel-art mascots and tactile micro-animations for Goblin Mode and Wizard Mode:
        - Goblin Mode: animated pixel goblin playing hollow-log drums with leafy tree trunks,
          glossy toxic slime dripping off buttons, and acidic emerald window-border glints.
        - Wizard Mode: animated pixel bong wizard puffing cosmic clouds & stars,
          celestial twin-beam glinting window borders, and shimmering arcane potion drips & sparkles.
    */
    namespace ModeGraphics
    {
        using Area = juce::Rectangle<float>;

        //----------------------------------------------------------------------
        // Crisp integer-snapped pixel sprite renderer
        //----------------------------------------------------------------------
        struct PixelPaletteEntry
        {
            char key;
            juce::uint32 argb;
        };

        template <size_t N>
        inline juce::uint32 lookupPixel(char ch, const std::array<PixelPaletteEntry, N>& pal) noexcept
        {
            for (const auto& e : pal)
                if (e.key == ch) return e.argb;
            return 0;
        }

        template <size_t Rows, size_t PalSize>
        inline void drawPixelSprite(juce::Graphics& g,
                                    const std::array<const char*, Rows>& sprite,
                                    const std::array<PixelPaletteEntry, PalSize>& palette,
                                    float originX, float originY, float px,
                                    float alpha = 1.0f)
        {
            for (size_t row = 0; row < Rows; ++row)
            {
                const char* line = sprite[row];
                for (int col = 0; line[col] != '\0'; ++col)
                {
                    const char ch = line[col];
                    if (ch == '.' || ch == ' ') continue;
                    const auto argb = lookupPixel(ch, palette);
                    if (argb == 0) continue;
                    g.setColour(juce::Colour(argb).withMultipliedAlpha(alpha));
                    // Slight 0.04px overlap prevents hairline seams under non-integer window scaling
                    g.fillRect(originX + (float) col * px, originY + (float) row * px, px + 0.04f, px + 0.04f);
                }
            }
        }

        inline void drawPixel(juce::Graphics& g, float ox, float oy, float px, float gx, float gy, juce::Colour col)
        {
            g.setColour(col);
            g.fillRect(ox + std::floor(gx) * px, oy + std::floor(gy) * px, px + 0.04f, px + 0.04f);
        }

        inline void drawPixelSpark(juce::Graphics& g, float cx, float cy, float size, juce::Colour col)
        {
            // Crisp 4-point pixel diamond star
            const float p = juce::jmax(1.5f, size * 0.34f);
            g.setColour(col.withAlpha(col.getFloatAlpha() * 0.35f));
            g.fillRect(cx - p * 1.5f, cy - p * 1.5f, p * 3.0f, p * 3.0f);
            g.setColour(col);
            g.fillRect(cx - p * 0.5f, cy - size, p, size * 2.0f);
            g.fillRect(cx - size, cy - p * 0.5f, size * 2.0f, p);
            g.setColour(juce::Colours::white.withAlpha(col.getFloatAlpha()));
            g.fillRect(cx - p * 0.5f, cy - p * 0.5f, p, p);
        }

        //----------------------------------------------------------------------
        // GOBLIN MODE: Pixel Goblin Playing Drums with Leafy Tree Trunks (36 x 28)
        //----------------------------------------------------------------------
        inline constexpr std::array<PixelPaletteEntry, 18> kGoblinPalette {{
            { 'k', 0xff110c18 }, // crisp dark outline
            { 'g', 0xff49b035 }, // goblin skin mid moss green
            { 'G', 0xff82f04a }, // goblin skin bright highlight
            { 'd', 0xff266b1f }, // goblin skin deep shadow
            { 'e', 0xfffff247 }, // glowing fierce yellow eyes
            { 'r', 0xffff5436 }, // red tongue / mushroom cap
            { 'w', 0xfffaf6e6 }, // snaggletooth / spark core / mushroom spots
            { 'h', 0xff2b3820 }, // dark wild mossy hair tuft
            { 'b', 0xff854e27 }, // tree trunk bark mid brown
            { 'B', 0xffb87440 }, // tree trunk bark highlight
            { 'D', 0xff4c2913 }, // tree trunk bark shadow
            { 'l', 0xff36cf4d }, // tree-trunk leaf mid green
            { 'L', 0xffb8ff42 }, // bright leaf highlight / slime gleam
            { 't', 0xffe8cfa0 }, // parchment drumhead mid tan
            { 'T', 0xfffff2cf }, // drumhead bright highlight
            { 's', 0xffb08854 }, // drumhead rim shadow
            { 'v', 0xff5a3726 }, // ragged vest / drum vines
            { 'y', 0xffffd847 }, // gold ear-ring & impact star!
        }};

        // Frame 0: LEFT tree trunk SMASHES left log drum, RIGHT tree trunk raised high with leaves!
        inline constexpr std::array<const char*, 28> kGoblinFrame0 {{
            "............................kLlk....",
            "...........................klLLlk...",
            "..........................kllBblkk..",
            "...............kkhkk.......kkBbkLlk.",
            "..............khGGghk.......kBbkllk.",
            ".............kGGGGGGgk.....kBbk..kk.",
            "........kkk..kGekGekGk..kkkkBbk.....",
            ".......kGdgkkGGgGGgGGgkkgGGkBk......",
            ".......kGddggGkwkwkwGgkgddGkbk......",
            "........kkkykGGwrrrwGGkkdkkBbk......",
            "...........kkddgggggddkk..kBbk......",
            "..klLk......kdvvvvvvvdk..kGgbk......",
            ".klLLlk....kGdvvvvvvvGgkkgGGk.......",
            ".kllBblk..kGGdvvvvvvvgGGggdk........",
            "..kkBbbk.kGGgdvvvvvvvddgddk.........",
            "...kBbDkkGGg..kvvvvvvk..kk..........",
            "..ykBbDkggk...kvvvvvvk..............",
            ".ywykBbDk..kkkkvvvvvkkkk..kkkkkkkk..",
            "..kkwBbbkkTttttk...kttttkktTTTTTTtk.",
            ".kttTtttkkTttttk...kttttkktTttttTtk.",
            ".ksssssskksssssk...ksssskkssssssssk.",
            ".kbBbBbBkkbBbBbkkkkkbBbBkkbBbBbBbBk.",
            ".kbDvDbBkkbDvDbtTTTtbDvBkkbDvDbDvBk.",
            ".kbBbBbBkkbBbBbtTtttbBbBkkbBbBbBbBk.",
            ".kDDDDDDkkDDDDDsssssDDDDkkDDDDDDDDk.",
            "krrkllkk..kllkDbBbBbDkll..kllkkrrk..",
            "krwkllk...klLkDbDvDbDklL...kllkwrrk.",
            ".kkkkk.....kkkDDDDDDDkk.....kkkkkk.."
        }};

        // Frame 1: GROOVE BOUNCE — both leafy tree trunks mid-swing, head bobs!
        inline constexpr std::array<const char*, 28> kGoblinFrame1 {{
            "..kLlk........................kLlk..",
            ".klLLlk......................klLLlk.",
            ".kllBblk....................klbBllk.",
            "..kkBbkLlk.....kkhkk.....kLlkBbk.kk.",
            "...kBbkllk....khGGghk....kllkBbk....",
            "....kBbk.kk..kGGGGGGgk..kk.kBbk.....",
            ".....kBbk....kGekGekGk....kBbk......",
            "......kBk.kkkkGgGGgGGkkkk.kBk.......",
            "......kbkkGddgGkwkwkwGgddGkbk.......",
            "......kBbkkkyGGwrrrwGGkkdkBbk.......",
            "......kBbk..kkdgggggddkk.kBbk.......",
            ".......kBbk..kdvvvvvvdk.kBbk........",
            ".......kGgbkkGdvvvvvvGgkbgGk........",
            "........kGGggdvvvvvvvgGGggk.........",
            ".........kddgdvvvvvvvddgdk..........",
            "...........kk.kvvvvvvk.kk...........",
            "..............kvvvvvvk..............",
            "..kkkkkkkkkkkkkvvvvvkkkkkkkkkkkkkk..",
            ".ktTTTTTTtk.ktTTTTTTtk..ktTTTTTTtk..",
            ".ktTttttTtk.ktTttttTtk..ktTttttTtk..",
            ".kssssssssk.kssssssssk..kssssssssk..",
            ".kbBbBbBbBk.kbBbBbBbBk..kbBbBbBbBk..",
            ".kbDvDbDvBk.kbDvDbDvBk..kbDvDbDvBk..",
            ".kbBbBbBbBk.kbBbBbBbBk..kbBbBbBbBk..",
            ".kDDDDDDDDk.kDDDDDDDDk..kDDDDDDDDk..",
            "krrkllkk..kllkDbBbBbDkll..kllkkrrk..",
            "krwkllk...klLkDbDvDbDklL...kllkwrrk.",
            ".kkkkk.....kkkDDDDDDDkk.....kkkkkk.."
        }};

        // Frame 2: RIGHT tree trunk SMASHES right log drum, LEFT tree trunk raised high!
        inline constexpr std::array<const char*, 28> kGoblinFrame2 {{
            "....kLlk............................",
            "...klLLlk...........................",
            "..kklbBllk..........................",
            ".klLkBbk.......kkhkk................",
            ".kllkBbk......khGGghk...............",
            ".kk..kBbk....kGGGGGGgk..............",
            "......kBbk...kGekGekGk..kkk.........",
            ".......kBkGgkGGgGGgGGgkkdGgk........",
            ".......kbkGddgGkwkwkwGggddGk........",
            "......kBbkdkkGGwrrrwGGkykkk.........",
            "......kBbk..kkddgggggddkk...........",
            "......kbgGk..kdvvvvvvvdk......kLlk..",
            ".......kGGgkkGdvvvvvvvGgk....klLLlk.",
            "........kdgGGdvvvvvvvgGGgk..klbBllk.",
            ".........kddgddvvvvvvvgGGk.kbbBkk...",
            "..........kk..kvvvvvvk..gGGkkDbBk...",
            "..............kvvvvvvk...kggkDbBky..",
            "..kkkkkkkk..kkkkvvvvvkkkk..kDbBkywy.",
            ".ktTTTTTTtkkttttk...kttttkkbbBwkk...",
            ".ktTttttTtkkttttk...kttttkkttTtttk..",
            ".ksssssssskkssssk...ksssskkssssssk..",
            ".kbBbBbBbBkkbBbBkkkkkbBbBkkbBbBbBk..",
            ".kbDvDbDvBkkbDvbtTTTtbDvBkkbBvDbBk..",
            ".kbBbBbBbBkkbBbBbtTttbBbBkkbBbBbBk..",
            ".kDDDDDDDDkkDDDDsssssDDDDkkDDDDDDk..",
            "krrkllkk..kllkDbBbBbDkll..kllkkrrk..",
            "krwkllk...klLkDbDvDbDklL...kllkwrrk.",
            ".kkkkk.....kkkDDDDDDDkk.....kkkkkk.."
        }};

        // Frame 3: DOUBLE TREE-TRUNK MEGA SMASH (triggered on strong kick/downbeat!)
        inline constexpr std::array<const char*, 28> kGoblinFrame3 {{
            "...............kkhkk................",
            "..............khGGGhk...............",
            ".............kGGGGGGGk..............",
            "......kkk....kGekGekGk....kkk.......",
            ".....kGddgkkkGGgGGgGGgkkkgddGk......",
            "..kLlkGdddggGGkwkwkwkGGggdddGkkLlk..",
            ".klLLlkkkykkGGwrrrrrwGGkkdkkklLLlk..",
            ".kllBblk...kkddgggggddkk...klbBllk..",
            "..kkBbbk....kdvvvvvvvdk....kbbBkk...",
            "...kBbDkk..kGdvvvvvvvGgk..kkDbBk....",
            "...kBbDbk.kGGdvvvvvvvgGGk.kbDbBk....",
            "....kBbDkkGGgdvvvvvvvddGGkkDbBk.....",
            "....kBbDkkGGg.kvvvvvvk.gGGkDbBk.....",
            "...ykBbDkggk..kvvvvvvk..kggkDbBky...",
            "..ywykBbDk.y..kvvvvvvk..y.kDbBkywy..",
            "...kkwBbbkywy.kvvvvvvk.ywykbbBwkk...",
            "..kttTtttk.ykkkkkkkkkkkky.kttTtttk..",
            "..ksssssskkttttk....kttttkkssssssk..",
            "..kbBbBbBkkTtttk.ywyktttTkkbBbBbBk..",
            "..kbDvDbBkkssssk..y.ksssskkbDvDbBk..",
            "..kbBbBbBkkbBbBkkkkkkbBbBkkbBbBbBk..",
            "..kbBbBbBkkbDvDbtTTTtbDvBkkbBbBbBk..",
            "..kbDvDbBkkbBbBbtTtttbBbBkkbDvDbBk..",
            "..kbBbBbBkkDDDDDsssssDDDDkkbBbBbBk..",
            "..kDDDDDDkkDDDDDbBbBbDDDDkkDDDDDDk..",
            ".krrkllkk..kllkDbDvDbDkll..kllkkrrk.",
            ".krwkllk...klLkDbBbBbDklL...kllkwrrk",
            "..kkkkk.....kkkDDDDDDDkk.....kkkkkk."
        }};

        // Compact 16x16 pixel Goblin portrait (for header badge & menu glyph)
        inline constexpr std::array<const char*, 16> kGoblinMini {{
            "............kLlk",
            ".....kkhkk.klLbk",
            "....khGGghkkBbk.",
            "....kGGGGGGkBk..",
            ".kkkGekGekGkbk..",
            "kGdgGGgGGgGGgk..",
            "kGddgkwkwkwGgk..",
            ".kkkyGwrrwGGk...",
            "...kkdggggdk....",
            "....kdvvvvdk....",
            "...kGdvvvvGgk...",
            "..ktTTTTTTtk....",
            "..kssssssssk....",
            "..kbBbBbBbBk....",
            "..kbDvDbDvBk....",
            "..kDDDDDDDDk...."
        }};

        //----------------------------------------------------------------------
        // WIZARD MODE: Pixel Bong Wizard Ripping Cosmic Clouds (36 x 28)
        //----------------------------------------------------------------------
        inline constexpr std::array<PixelPaletteEntry, 21> kWizardPalette {{
            { 'k', 0xff0d0817 }, // crisp dark pixel outline
            { 'p', 0xff45258a }, // wizard hat & robe deep royal indigo
            { 'P', 0xff7c52e0 }, // wizard hat & robe bright violet highlight
            { 'm', 0xff261254 }, // deep robe shadow
            { 'y', 0xfff5b82e }, // gold trim & hat buckle
            { 'Y', 0xfffff38a }, // bright starlight gold
            { 'w', 0xfff6f8ff }, // beard white / glass highlight / star core
            { 'W', 0xffc6d0ed }, // beard silver mid
            { 'a', 0xff8390ba }, // beard cool shadow
            { 'c', 0xff4df5ff }, // glowing arcane cyan eyes & rune glow
            { 'C', 0xffc7ffff }, // bright eye / bubble highlight
            { 'q', 0xff36b7c9 }, // glass bong teal edge
            { 'Q', 0xff82f2fa }, // glass bong bright cyan sheen
            { 'n', 0xff194457 }, // glass bong dark interior
            { 'g', 0xff3ee07c }, // glowing cosmic green bong water
            { 'G', 0xffa6ff78 }, // bright glowing herb / water highlight
            { 'r', 0xffff4221 }, // bowl ember hot red-orange
            { 'o', 0xffffa029 }, // bowl ember bright amber
            { 'u', 0xffb297e6 }, // cosmic pixel smoke lavender mid
            { 'U', 0xffe8e0ff }, // cosmic pixel smoke bright puffy top
            { 's', 0xff161026 }, // shadowy face under hat brim
        }};

        // Frame 0: SPARKING THE BOWL — bright golden ember, bubbles starting, crisp wisp
        inline constexpr std::array<const char*, 28> kWizardFrame0 {{
            "............kkk.....................",
            "...........kPPpk....................",
            "..........kPPPppk.........U.........",
            ".........kPPYPPppk.......uUu........",
            ".........kPPYPPppk........u.........",
            "........kPPPPPppppk.................",
            "........kPpppppPPpk.................",
            ".......kPppppppppppk................",
            ".......kyyyyyyyyyyyk.....kkkk.......",
            "....kkkkppyyyyyppkkkk...kQQqQk......",
            "...kPPPPppppppppppPPPk..kqwnqk......",
            "...kkkkkssssssssskkkkk..kqwnqk......",
            ".......ksscsksscsk......kqwnqk......",
            ".......kssCskssCsk......kqwnqk......",
            "......kWwwWWwwwWwwk.....kqwnqk......",
            ".....kPwWWWWWWWWwwPk...kkqwnqk......",
            "....kPPpwWwwWWwwWwpPk.kPPqwnqk.kYyk.",
            "....kPPpWwwWWWWwwWpPkkPPkqwnqkkroYk.",
            "...kPPpppaWwwwwWapppPPkkkqwnqkkork..",
            "...kPpppppaWwwWappppppk.kqnnnqqk....",
            "..kPpppppPpaWWappPppppkkqnngGGnqk...",
            "..kPppppPPppaappPPppppkkqggCgGGgk...",
            "..kPpppmPPppppppPPmpppkkqgggGgggk...",
            "..kPppmmppppppppppmmppkkqqggggqqk...",
            "..kmmmmmyyyyyyyyyymmmmkkqqqqqqqqk...",
            "..kkkkkkkkkkkkkkkkkkkk..kkkkkkkkk...",
            ".kyk...kc....Y....ck........kyk.....",
            "..k..........................k......"
        }};

        // Frame 1: BUBBLING RIP — milky smoke fills glass, bubbles rise, ember blazes!
        inline constexpr std::array<const char*, 28> kWizardFrame1 {{
            "...........kkk......................",
            "..........kPPpk..........U..........",
            ".........kPPPppk........uUUu........",
            ".........kPwYPPpk......uUUuUu.......",
            ".........kPPYPPppk......uuu.........",
            "........kPPPPPppppk.................",
            "........kPpppppPPpk......u..........",
            ".......kPppppppppppk....uUu.........",
            ".......kyyyyyyyyyyyk.....kkkk.......",
            "....kkkkppyyyyyppkkkk...kQQqQk......",
            "...kPPPPppppppppppPPPk..kqwUqk......",
            "...kkkkkssssssssskkkkk..kqwuqk......",
            ".......kssCskssCsk......kqwUqk......",
            ".......ksscsksscsk......kqwuqk......",
            "......kWwwWWwwwWwwk.....kqwUqk......",
            ".....kPwWWWWWWWWwwPk...kkqwuqk..Y...",
            "....kPPpwWwwWWwwWwpPk.kPPqwUqk.kork.",
            "....kPPpWwwWWWWwwWpPkkPPkqwCqkkrYYk.",
            "...kPPpppaWwwwwWapppPPkkkqCngqkork..",
            "...kPpppppaWwwWappppppk.kqgCgGqk....",
            "..kPpppppPpaWWappPppppkkqggGGggqk...",
            "..kPppppPPppaappPPppppkkqggCgGggk...",
            "..kPpppmPPppppppPPmpppkkqgggggggk...",
            "..kPppmmppppppppppmmppkkqqggggqqk...",
            "..kmmmmmyyyyyyyyyymmmmkkqqqqqqqqk...",
            "..kkkkkkkkkkkkkkkkkkkk..kkkkkkkkk...",
            ".kYk...kC....y....Ck........kYk.....",
            "..k..........................k......"
        }};

        // Frame 2: COSMIC EXHALE — big chunky pixel smoke cloud billows upward with stars!
        inline constexpr std::array<const char*, 28> kWizardFrame2 {{
            "............kkk.....uUUUu..Y........",
            "...........kPPpk...uUUUUUUu.........",
            "..........kPPPppk.uUUUUUUUUu..c.....",
            ".........kPPYPPppk.uuUUUUUUuu.......",
            ".........kPPYPPppk...uuuuuUu........",
            "........kPPPPPppppk...uUUu..Y.......",
            "........kPpppppPPpk..uUUUu..........",
            ".......kPppppppppppk..uuu...........",
            ".......kyyyyyyyyyyyk.....kkkk.......",
            "....kkkkppyyyyyppkkkk...kQQqQk......",
            "...kPPPPppppppppppPPPk..kqwnqk......",
            "...kkkkkssssssssskkkkk..kqwuqk......",
            ".......kssYskssYsk......kqwnqk......",
            ".......kssCskssCsk......kqwuqk......",
            "......kWwwWWwwwWwwk.....kqwnqk......",
            ".....kPwWWWWWWWWwwPk...kkqwnqk......",
            "....kPPpwWwwWWwwWwpPk.kPPqwnqk.kYk..",
            "....kPPpWwwWWWWwwWpPkkPPkqwnqkkork..",
            "...kPPpppaWwwwwWapppPPkkkqwnqkkrrk..",
            "...kPpppppaWwwWappppppk.kqnnnqqk....",
            "..kPpppppPpaWWappPppppkkqnggGGnqk...",
            "..kPppppPPppaappPPppppkkqgggCgggk...",
            "..kPpppmPPppppppPPmpppkkqggGggggk...",
            "..kPppmmppppppppppmmppkkqqggggqqk...",
            "..kmmmmmyyyyyyyyyymmmmkkqqqqqqqqk...",
            "..kkkkkkkkkkkkkkkkkkkk..kkkkkkkkk...",
            ".kyk...kc....Y....ck........kyk.....",
            "..k..........................k......"
        }};

        // Frame 3: STARRY DRIFT — smoke breaks into twinkling cosmic stars & sparkles!
        inline constexpr std::array<const char*, 28> kWizardFrame3 {{
            ".............kkk....Y....c....Y.....",
            "............kPPpk..uUu.......uUu....",
            "...........kPPPppk..u...UUu...u.....",
            "..........kPwYPPppk....uUUu.........",
            ".........kPPYPPpppkk....uu....c.....",
            "........kPPPPPppppk.................",
            "........kPpppppPPpk.................",
            ".......kPppppppppppk.......Y........",
            ".......kyyyyyyyyyyyk.....kkkk.......",
            "....kkkkppyyyyyppkkkk...kQQqQk......",
            "...kPPPPppppppppppPPPk..kqwnqk......",
            "...kkkkkssssssssskkkkk..kqwnqk......",
            ".......ksscsksscsk......kqwnqk......",
            ".......kssCskssCsk......kqwnqk......",
            "......kWwwWWwwwWwwk.....kqwnqk......",
            ".....kPwWWWWWWWWwwPk...kkqwnqk......",
            "....kPPpwWwwWWwwWwpPk.kPPqwnqk......",
            "....kPPpWwwWWWWwwWpPkkPPkqwnqkkork..",
            "...kPPpppaWwwwwWapppPPkkkqwnqkkrrk..",
            "...kPpppppaWwwWappppppk.kqnnnqqk....",
            "..kPpppppPpaWWappPppppkkqnngGgnqk...",
            "..kPppppPPppaappPPppppkkqggGGgggk...",
            "..kPpppmPPppppppPPmpppkkqgggCgggk...",
            "..kPppmmppppppppppmmppkkqqggggqqk...",
            "..kmmmmmyyyyyyyyyymmmmkkqqqqqqqqk...",
            "..kkkkkkkkkkkkkkkkkkkk..kkkkkkkkk...",
            ".kYk...kC....w....Ck........kYk.....",
            "..k..........................k......"
        }};

        // Compact 16x16 pixel Bong Wizard portrait (for header badge & menu glyph)
        inline constexpr std::array<const char*, 16> kWizardMini {{
            "......kkk...uU..",
            ".....kPPpk.uUUu.",
            "....kPPYPPk.uu..",
            "....kPPPPPpk....",
            "...kPpppppppk...",
            "...kyyyyyyyyk...",
            ".kkkppyyyyppkkk.",
            ".kkksssssssskkk.",
            "...kscskscsk.kk.",
            "...ksCsksCskkQqk",
            "..kWwwWWwwwkqwqk",
            "..kPwWWWWwPkqwqk",
            "..kPpaWWapPknnqk",
            "..kPppmmppPkgggk",
            "..kmmmyymmmkqqqk",
            "..kkkkkkkkk.kkk."
        }};

        //----------------------------------------------------------------------
        // High-level Mascot Painters (Full Animated Scene + Compact Mini Badge)
        //----------------------------------------------------------------------
        inline int computeMascotFrame(bool wizard, const AudioReactor& audio, bool playing) noexcept
        {
            if (wizard)
            {
                const double speed = playing ? 2.4 : 1.15;
                return ((int) std::floor(audio.clock * speed)) & 3;
            }
            // Goblin drums faster when playing, and hits MEGA DOUBLE SMASH on strong kicks!
            if (audio.kickPulse > 0.56f && playing)
                return 3;
            const double speed = playing ? (5.2 + (double) audio.bass * 3.0) : 2.3;
            const int step = ((int) std::floor(audio.clock * speed)) & 3;
            return step;
        }

        /** Paints the full 36x28 animated pixel Goblin Drummer or Bong Wizard centred in `box`,
            plus crisp pixel-snapped audio-reactive smoke puffs, stars, or drum-impact particles! */
        inline void paintMascotScene(juce::Graphics& g,
                                     Area box,
                                     bool wizard,
                                     const AudioReactor& audio,
                                     bool playing,
                                     juce::Colour accent,
                                     float intensity = 1.0f,
                                     float pixelScaleOverride = 0.0f)
        {
            const float px = pixelScaleOverride > 0.0f
                                 ? pixelScaleOverride
                                 : juce::jmax(1.5f, std::floor(juce::jmin(box.getWidth() / 36.0f, box.getHeight() / 28.0f) * 2.0f) * 0.5f);
            const float sw = 36.0f * px, sh = 28.0f * px;
            const float ox = std::floor(box.getCentreX() - sw * 0.5f);
            const float oy = std::floor(box.getCentreY() - sh * 0.5f);

            const float t = (float) audio.clock;
            const float pulse = audio.kickPulse;
            const int frame = computeMascotFrame(wizard, audio, playing);

            // Soft thematic backlight aura behind the character
            if (intensity > 0.01f)
            {
                const juce::Colour glowCol = wizard ? juce::Colour(0xff8c5cff) : juce::Colour(0xff6dff38);
                const float r = juce::jmax(sw, sh) * (0.56f + 0.08f * pulse);
                g.setGradientFill(juce::ColourGradient(glowCol.withAlpha(juce::jmin(0.28f, (0.14f + 0.12f * pulse) * intensity)),
                                                       box.getCentreX(), box.getCentreY() + sh * 0.05f,
                                                       glowCol.withAlpha(0.0f),
                                                       box.getCentreX() + r, box.getCentreY() + sh * 0.05f, true));
                g.fillEllipse(box.getCentreX() - r, box.getCentreY() - r * 0.85f, r * 2.0f, r * 1.7f);
            }

            // Tiny groove bounce (snapped to pixel grid for authentic 16-bit feel)
            const float bounceY = (!wizard && (frame == 0 || frame == 2 || frame == 3))
                                      ? (pulse > 0.4f ? px * 0.5f : 0.0f)
                                      : (wizard ? std::round(std::sin(t * 2.2f) * 0.5f) * px * 0.5f : 0.0f);

            if (wizard)
            {
                const auto& spr = frame == 0 ? kWizardFrame0
                                : frame == 1 ? kWizardFrame1
                                : frame == 2 ? kWizardFrame2
                                             : kWizardFrame3;
                drawPixelSprite(g, spr, kWizardPalette, ox, oy + bounceY, px);

                // Animated rising pixel smoke puffs & twinkling arcane stars above the bong
                if (intensity > 0.01f)
                {
                    for (int i = 0; i < 4; ++i)
                    {
                        const float cycle = std::fmod(t * (0.45f + 0.18f * audio.bass) + (float) i * 0.25f, 1.0f);
                        const float sx = 24.0f + (float) ((i & 1) ? 3 : -1) + std::sin(cycle * 5.2f + (float) i * 1.7f) * 3.0f;
                        const float sy = 9.0f - cycle * 10.5f;
                        const float fade = std::sin(cycle * juce::MathConstants<float>::pi);
                        if (sy > -2.0f)
                        {
                            const auto smokeCol = (i % 2 == 0 ? juce::Colour(0xffe8e0ff) : juce::Colour(0xff9cf5ff))
                                                      .withAlpha(fade * 0.72f * juce::jmin(1.2f, intensity));
                            drawPixel(g, ox, oy, px, sx, sy, smokeCol);
                            if (cycle > 0.25f && cycle < 0.78f)
                                drawPixel(g, ox, oy, px, sx + 1.0f, sy, smokeCol.withMultipliedAlpha(0.75f));
                        }
                    }
                    // Twinkling arcane pixel stars flanking the hat
                    for (int s = 0; s < 3; ++s)
                    {
                        const float tw = 0.5f + 0.5f * std::sin(t * (3.1f + (float) s * 1.1f) + (float) s * 2.3f);
                        if (tw > 0.35f)
                        {
                            const float sx = ox + (s == 0 ? 3.5f : s == 1 ? 33.5f : 19.5f) * px;
                            const float sy = oy + (s == 0 ? 5.5f : s == 1 ? 6.5f : 1.5f) * px;
                            const auto col = (s == 1 ? juce::Colour(0xff5cf5ff) : juce::Colour(0xfffff28a))
                                                 .withAlpha((tw - 0.25f) * 0.95f);
                            drawPixelSpark(g, sx, sy, px * (0.9f + 0.45f * tw + 0.35f * pulse), col);
                        }
                    }
                }
            }
            else
            {
                const auto& spr = frame == 0 ? kGoblinFrame0
                                : frame == 1 ? kGoblinFrame1
                                : frame == 2 ? kGoblinFrame2
                                             : kGoblinFrame3;
                drawPixelSprite(g, spr, kGoblinPalette, ox, oy + bounceY, px);

                // Animated pixel drum-hit sparks, bouncing leaves & slime specks!
                if (intensity > 0.01f)
                {
                    const bool leftHit = (frame == 0 || frame == 3);
                    const bool rightHit = (frame == 2 || frame == 3);
                    const float burst = 0.55f + 0.45f * pulse;
                    if (leftHit)
                    {
                        drawPixelSpark(g, ox + 5.5f * px, oy + 16.5f * px, px * (1.05f + 0.35f * pulse),
                                       juce::Colour(0xffffe959).withAlpha(0.9f * burst));
                        drawPixel(g, ox, oy, px, 2.0f, 14.0f - pulse * 2.0f, juce::Colour(0xff9eff3b).withAlpha(0.85f));
                    }
                    if (rightHit)
                    {
                        drawPixelSpark(g, ox + 30.5f * px, oy + 16.5f * px, px * (1.05f + 0.35f * pulse),
                                       juce::Colour(0xffffe959).withAlpha(0.9f * burst));
                        drawPixel(g, ox, oy, px, 33.0f, 14.0f - pulse * 2.0f, juce::Colour(0xff9eff3b).withAlpha(0.85f));
                    }
                    // Tiny floating swamp spores / bouncing drum energy notes
                    for (int i = 0; i < 3; ++i)
                    {
                        const float cycle = std::fmod(t * (0.65f + 0.2f * audio.bass) + (float) i * 0.33f, 1.0f);
                        const float fade = std::sin(cycle * juce::MathConstants<float>::pi);
                        const float gx = (i == 0 ? 4.0f : i == 1 ? 31.0f : 18.0f) + std::sin(cycle * 4.5f + (float) i) * 1.5f;
                        const float gy = 23.0f - cycle * 12.0f;
                        drawPixel(g, ox, oy, px, gx, gy,
                                  (i == 2 ? accent : juce::Colour(0xff99ff38)).withAlpha(fade * 0.7f * juce::jmin(1.2f, intensity)));
                    }
                }
            }
        }

        //----------------------------------------------------------------------
        // SYNTH PANEL MASCOTS: Mad Synth Tinkerer Goblin & Arcane Synth Wizard (36 x 28)
        //----------------------------------------------------------------------
        inline constexpr std::array<PixelPaletteEntry, 22> kSynthGoblinPalette {{
            { 'k', 0xff100b18 }, // crisp dark outline
            { 'g', 0xff49b837 }, // goblin skin mid moss green
            { 'G', 0xff89ff4a }, // goblin skin bright highlight
            { 'd', 0xff24661d }, // goblin skin shadow
            { 'h', 0xff2c3a22 }, // wild hair tuft
            { 'y', 0xffe8a923 }, // brass goggles / dial ring
            { 'Y', 0xfffff275 }, // bright electric spark / brass gleam
            { 'e', 0xff4cf7ff }, // glowing cyan goggle lenses!
            { 'E', 0xffd1ffff }, // goggle lens bright shine
            { 'w', 0xfffaf6e6 }, // snaggletooth / bright white core
            { 'r', 0xffff4d36 }, // red LED / overdrive glow / tongue
            { 'o', 0xffff9b26 }, // amber LED / warm spark
            { 'm', 0xff3b374d }, // synth chassis mid gunmetal
            { 'M', 0xff625c7d }, // synth chassis bevel highlight
            { 's', 0xff1f1c2e }, // synth chassis dark shadow / screen bg
            { 'c', 0xff36e89b }, // glowing green CRT trace / slime
            { 'L', 0xffb8ff3b }, // electric lime ooze / spark
            { 'v', 0xff5e3a28 }, // ragged mechanic vest
            { 'p', 0xff9f5cff }, // purple plasma coil core
            { 'P', 0xffdbb8ff }, // plasma gleam
            { 'b', 0xff7a4d2b }, // wooden side cheek mid
            { 'B', 0xffab7244 }, // wooden side cheek highlight
        }};

        // Frame 0: Cranking left filter dial, left Tesla coil crackling!
        inline constexpr std::array<const char*, 28> kSynthGoblinFrame0 {{
            "....Y...........................k...",
            "...YLY.........................kpk..",
            "....k............kkhkk.........kPk..",
            "...kpk..........khGGGhk........ksk..",
            "...kPk.........kGGGGGGGk.......ksk..",
            "...ksk....kkk.kkyyyyyyykk..kkk.ksk..",
            "...ksk...kGdgkyEeEkyEeEykgGGgk.ksk..",
            "...ksk...kGddkyeeekyeeekgddGGk.ksk..",
            "...ksk....kkkykGGkwkwkGGkdkkk..ksk..",
            "...ksk.......kkGGwrrrwGGkk.....ksk..",
            "...ksk........kkdgggggddk......ksk..",
            "...ksk.......kGdvvvvvvvdk......ksk..",
            "...ksk......kGGdvvvvvvvGgk.....ksk..",
            "...ksk.....kGGgdvvvvvvvgGGk....ksk..",
            "..kMMMkkkkkGGg.kdvvvvvdk.gGGkkkMMMk.",
            ".kBMMMMMMMMgGk..kkkkkkk..kGMMMMMMBk.",
            ".kBmmssssssMMmmmmmmmmmmmmMMssmmMMBk.",
            ".kBmsscLccsmmMkkMMkkMMkkMmmrsmmMMBk.",
            ".kBmscLscLsmmkYykkyykkyykmmosmmMMBk.",
            ".kBmssccccsmmkyykkYykkyykmmsLmmMMBk.",
            ".kBmmssssssmmMkkMMkkMMkkMmmssmmMMBk.",
            ".kBmmmmmmmmmmmmmmmmmmmmmmmmmmmmMMBk.",
            ".kBmmMkkkkMmmmMkkMMkkMMkkMmmMkkMMBk.",
            ".kBmmkGLLGkmMmkyykkyykkyykMmkppMMBk.",
            ".kBmmMkkkkMmmmMkkMMkkMMkkMmmMkkMMBk.",
            ".kBssssssssssssssssssssssssssssssBk.",
            "..kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk..",
            "...................................."
        }};

        // Frame 1: Bouncing with wild grin, twisting both dials!
        inline constexpr std::array<const char*, 28> kSynthGoblinFrame1 {{
            "....................................",
            "....k............kkhkk..........k...",
            "...kpk..........khGGGhk........kpk..",
            "...kPk.........kGGGGGGGk.......kPk..",
            "...ksk....kkk.kkyyyyyyykk..kkk.ksk..",
            "...ksk...kGdgkyEeEkyEeEykgGGgk.ksk..",
            "...ksk...kGddkyeeekyeeekgddGGk.ksk..",
            "...ksk....kkkykGGkwkwkGGkdkkk..ksk..",
            "...ksk.......kkGGwrrrwGGkk.....ksk..",
            "...ksk........kkdgggggddk......ksk..",
            "...ksk........kdvvvvvvvdk......ksk..",
            "...ksk.......kGdvvvvvvvGgk.....ksk..",
            "...ksk......kGGdvvvvvvvgGGk....ksk..",
            "...ksk......kGGgdvvvvvddGGk....ksk..",
            "..kMMMkkkkkkkGGgkdvvvdkgGGkkkkkMMMk.",
            ".kBMMMMMMMMMMgGk.kkkkk.kGgMMMMMMMBk.",
            ".kBmmssssssMMmmmmmmmmmmmmMMssmmMMBk.",
            ".kBmsscLccsmmMkkMMkkMMkkMmmosmmMMBk.",
            ".kBmssccLssmmkyykkYykkyykmmrsmmMMBk.",
            ".kBmsLcccssmmkYykkyykkYykmmssmmMMBk.",
            ".kBmmssssssmmMkkMMkkMMkkMmmsLmmMMBk.",
            ".kBmmmmmmmmmmmmmmmmmmmmmmmmmmmmMMBk.",
            ".kBmmMkkkkMmmmMkkMMkkMMkkMmmMkkMMBk.",
            ".kBmmkccLckmMmkyykkyykkyykMmkPpMMBk.",
            ".kBmmMkkkkMmmmMkkMMkkMMkkMmmMkkMMBk.",
            ".kBssssssssssssssssssssssssssssssBk.",
            "..kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk..",
            "...................................."
        }};

        // Frame 2: Yanking right overdrive lever, right Tesla coil zapping!
        inline constexpr std::array<const char*, 28> kSynthGoblinFrame2 {{
            "...............................Y....",
            "....k.........................YLY...",
            "...kpk............kkhkk........k....",
            "...kPk...........khGGGhk......kpk...",
            "...ksk..........kGGGGGGGk.....kPk...",
            "...ksk.....kkk.kkyyyyyyykk.kkkksk...",
            "...ksk....kGdgkyEeEkyEeEykgGGgksk...",
            "...ksk....kGddkyeeekyeeekgddGGksk...",
            "...ksk.....kkkykGGkwkwkGGkdkkkksk...",
            "...ksk........kkGGwrrrwGGkk...ksk...",
            "...ksk.........kkdgggggddk....ksk...",
            "...ksk........kdvvvvvvvGgk....ksk...",
            "...ksk.......kGdvvvvvvvgGGk...ksk...",
            "...ksk......kGGdvvvvvvvddGGk..ksk...",
            "..kMMMkkkkkkGGg.kdvvvvdk.gGGkkMMMk..",
            ".kBMMMMMMMMgGk..kkkkkkk..kGgMMMMBk..",
            ".kBmmssssssMMmmmmmmmmmmmmMMssmmMMBk.",
            ".kBmssccLssmmMkkMMkkMMkkMmmrsmmMMBk.",
            ".kBmsLscLscmmkyykkyykkYykmmrsmmMMBk.",
            ".kBmsscLccsmmkYykkyykkyykmmosmmMMBk.",
            ".kBmmssssssmmMkkMMkkMMkkMmmsLmmMMBk.",
            ".kBmmmmmmmmmmmmmmmmmmmmmmmmmmmmMMBk.",
            ".kBmmMkkkkMmmmMkkMMkkMMkkMmmMkkMMBk.",
            ".kBmmkLccLkmMmkyykkyykkyykMmkPPmmBk.",
            ".kBmmMkkkkMmmmMkkMMkkMMkkMmmMkkMMBk.",
            ".kBssssssssssssssssssssssssssssssBk.",
            "..kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk..",
            "...................................."
        }};

        // Frame 3: OVERDRIVE SURGE — twin Tesla bolts, glowing goggles & full VU blast!
        inline constexpr std::array<const char*, 28> kSynthGoblinFrame3 {{
            "...Y.Y........................Y.Y...",
            "..YLwLY.........kkhkk........YLwLY..",
            "...YkY.........khGGGhk........YkY...",
            "...kPk........kGGGGGGGk.......kPk...",
            "...ksk...kkk.kkyyyyyyykk..kkk.ksk...",
            "...ksk..kGdgkyEEekyEEekykgGGgksk....",
            "...ksk..kGddkyEeekyEeekygddGGksk....",
            "...ksk...kkkykGGkwkwkwGGkdkkkksk....",
            "...ksk......kkGGwrrrrrwGGkk...ksk...",
            "...ksk.......kkdgggggggddk....ksk...",
            "...ksk......kGdvvvvvvvvvGgk...ksk...",
            "...ksk.....kGGdvvvvvvvvvgGGk..ksk...",
            "...ksk....kGGgdvvvvvvvvvddGGk.ksk...",
            "...ksk....kGGg.kdvvvvvdk.gGGk.ksk...",
            "..kMMMkkkkkGg...kkkkkkk...gGkkMMMk..",
            ".kBMMMMMMMMk...............kMMMMMBk.",
            ".kBmmssssssMMmmmmmmmmmmmmMMssmmMMBk.",
            ".kBmsLccLscmmMkkMMkkMMkkMmmrsmmMMBk.",
            ".kBmscLscLsmmkYykYykYykYymmorsmMMBk.",
            ".kBmsLccLscmmkYykYykYykYymmosLmMMBk.",
            ".kBmmssssssmmMkkMMkkMMkkMmmsLmmMMBk.",
            ".kBmmmmmmmmmmmmmmmmmmmmmmmmmmmmMMBk.",
            ".kBmmMkkkkMmmmMkkMMkkMMkkMmmMkkMMBk.",
            ".kBmmkGLLGkmMmkyykkyykkyykMmkPPmmBk.",
            ".kBmmMkkkkMmmmMkkMMkkMMkkMmmMkkMMBk.",
            ".kBssssssssssssssssssssssssssssssBk.",
            "..kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk..",
            "...................................."
        }};

        //----------------------------------------------------------------------
        // WIZARD MODE SYNTH: Arcane Crystal Synth Alchemist (36 x 28)
        //----------------------------------------------------------------------
        inline constexpr std::array<PixelPaletteEntry, 21> kSynthWizardPalette {{
            { 'k', 0xff0d0818 }, // crisp dark outline
            { 'p', 0xff45258a }, // royal indigo hat & robe
            { 'P', 0xff8157eb }, // bright violet highlight
            { 'm', 0xff251152 }, // deep robe shadow
            { 'y', 0xfff5b82e }, // gold trim & runes
            { 'Y', 0xfffff48f }, // starlight gold gleam
            { 'w', 0xfff6f9ff }, // beard white / crystal core
            { 'W', 0xffc6d1f0 }, // beard silver mid
            { 'a', 0xff8290ba }, // beard cool shadow
            { 'c', 0xff45f2ff }, // arcane cyan orb / eyes / synth wave
            { 'C', 0xffc7ffff }, // brilliant ice-cyan highlight
            { 'q', 0xff2574a8 }, // crystal pedestal deep blue
            { 'Q', 0xff5ac7f2 }, // crystal pedestal mid sheen
            { 'n', 0xff161028 }, // shadowed face under brim
            { 'v', 0xffc24dff }, // cosmic magenta-violet aura
            { 'V', 0xfff2b0ff }, // bright orchid spark
            { 'g', 0xff52f29c }, // emerald rune accent
            { 's', 0xff1c1438 }, // altar / synth deck dark stone
            { 'S', 0xff3b2c6b }, // altar stone highlight
            { 'o', 0xffff9f45 }, // warm amber note rune
            { 'u', 0xffb297e6 }, // astral mist
        }};

        // Frame 0: Weaving left harmonic wave around hovering crystal orb
        inline constexpr std::array<const char*, 28> kSynthWizardFrame0 {{
            "............kkk.....................",
            "...........kPPpk..........Y.........",
            "..........kPPPppk........cCc........",
            ".........kPPYPPppk........c.........",
            ".........kPPYPPppk..................",
            "........kPPPPPppppk.................",
            "........kPpppppPPpk......V..........",
            ".......kPppppppppppk....vVv.........",
            ".......kyyyyyyyyyyyk.....v..........",
            "....kkkkppyyyyyppkkkk...............",
            "...kPPPPppppppppppPPPk....kkk.......",
            "...kkkkknnnnnnnnnkkkkk...kcCCk......",
            ".......knncknnckn.......kcCwwCk.....",
            ".......knnCknnCkn......kcCwwwwCk....",
            "......kWwwWWwwwWwwk....kcCcCCcCk....",
            ".....kPwWWWWWWWWwwPk...kqcCccCqk....",
            "....kPPpwWwwWWwwWwpPk...kqqccqk.....",
            "...kPPpWwwWWWWwwWpPPPk...kkkkk......",
            "..kPPpppaWwwwwWapppPPk...kYYk.......",
            "..kPpppppaWwwWappppppkk..kSsk.......",
            ".kPpppppPpaWWappPpppppPkkSSSSk......",
            ".kPppppPPppaappPPpppppPPkSssSk......",
            ".kPpppmPPppppppPPmpppppkSsccSSk.....",
            ".kPppmmppppppppppmmpppkSscvvcsSk....",
            ".kmmmmmyyyyyyyyyymmmmmkSssssssSk....",
            ".kkkkkkkkkkkkkkkkkkkkkkSSSSSSSSk....",
            "..kY......kc....Y....ckkkkkkkkk.....",
            "...................................."
        }};

        // Frame 1: Orb flares bright, both hands channeling rising cosmic notes
        inline constexpr std::array<const char*, 28> kSynthWizardFrame1 {{
            "...........kkk...........V..........",
            "..........kPPpk.........vVv....Y....",
            ".........kPPPppk.........v....cCc...",
            ".........kPwYPPpk..............c....",
            "........kPPYPPpppk..................",
            "........kPPPPPppppk.....Y...........",
            ".......kPppppppPPpk....yYy..........",
            ".......kPppppppppppk....y...........",
            ".......kyyyyyyyyyyyk.....kkk........",
            "....kkkkppyyyyyppkkkk...kVCVk.......",
            "...kPPPPppppppppppPPPk.kVCwwCk......",
            "...kkkkknnnnnnnnnkkkkkkVCwwwwCk.....",
            ".......knnCknnCkn.....kvcCwwCvk.....",
            ".......knncknnckn......kvccccvk.....",
            "......kWwwWWwwwWwwk.....kqvvqk......",
            ".....kPwWWWWWWWWwwPk.....kkkk.......",
            "....kPPpwWwwWWwwWwpPk..kPPkkPPk.....",
            "...kPPpWwwWWWWwwWpPPk.kPPkYYkPPk....",
            "..kPPpppaWwwwwWapppPPkkPkSssSkPk....",
            "..kPpppppaWwwWappppppkk.kSSSSk......",
            ".kPpppppPpaWWappPppppk..kSssSk......",
            ".kPppppPPppaappPPppppk.kSsgccSk.....",
            ".kPpppmPPppppppPPmpppk.kSsccgSk.....",
            ".kPppmmppppppppppmmppk.kSssssSk.....",
            ".kmmmmmyyyyyyyyyymmmmk.kSSSSSSk.....",
            ".kkkkkkkkkkkkkkkkkkkkk..kkkkkk......",
            "...kc....Y....w....ck.....kY........",
            "...................................."
        }};

        // Frame 2: Conducting swirling constellation wave across the synth altar
        inline constexpr std::array<const char*, 28> kSynthWizardFrame2 {{
            "............kkk......Y........V.....",
            "...........kPPpk....yYy......vVv....",
            "..........kPPPppk....y...cCc..v.....",
            ".........kPPYPPppk........c.........",
            ".........kPPYPPppk..................",
            "........kPPPPPppppk..........Y......",
            "........kPpppppPPpk.........cCc.....",
            ".......kPppppppppppk.........c......",
            ".......kyyyyyyyyyyyk................",
            "....kkkkppyyyyyppkkkk....kkk........",
            "...kPPPPppppppppppPPPk..kcCCk.......",
            "...kkkkknnnnnnnnnkkkkk.kcCwwCk......",
            ".......knnYknnYkn.....kcCwwwwCk.....",
            ".......knnCknnCkn.....kcCcVVcCk.....",
            "......kWwwWWwwwWwwk....kqcVVcqk.....",
            ".....kPwWWWWWWWWwwPk....kqqqqk......",
            "....kPPpwWwwWWwwWwpPk....kkkk.......",
            "....kPPpWwwWWWWwwWpPPk...kYYk.......",
            "...kPPpppaWwwwwWapppPPk.kSSSSk......",
            "...kPpppppaWwwWappppppkkSssssSk.....",
            "..kPpppppPpaWWappPppppPkSscvcsSk....",
            "..kPppppPPppaappPPpppppKSscvcsSk....",
            "..kPpppmPPppppppPPmpppkSsgccgsSk....",
            "..kPppmmppppppppppmmppkSssssssSk....",
            "..kmmmmmyyyyyyyyyymmmmkSSSSSSSSk....",
            "..kkkkkkkkkkkkkkkkkkkk.kkkkkkkk.....",
            ".kY.....kc....Y....ck......kY.......",
            "...................................."
        }};

        // Frame 3: FULL ARCANE RESONANCE SURGE — golden-cyan aura burst!
        inline constexpr std::array<const char*, 28> kSynthWizardFrame3 {{
            ".............kkk....cCc..Y..vVv.....",
            "............kPPpk....c..yYy..v......",
            "...........kPPPppk.......y....Y.....",
            "..........kPwYPPppk..........cCc....",
            ".........kPPYPPpppkk..........c.....",
            "........kPPPPPppppk....V............",
            "........kPpppppPPpk...vVv...........",
            ".......kPppppppppppk...v.kkk........",
            ".......kyyyyyyyyyyyk....kYCYk.......",
            "....kkkkppyyyyyppkkkk..kYCwwCYk.....",
            "...kPPPPppppppppppPPPk.kCCwwCCk.....",
            "...kkkkknnnnnnnnnkkkkkkcCwwwwCck....",
            ".......knnCknnCkn.....kvcCCCCcvk....",
            ".......knnYknnYkn......kqcVVcqk.....",
            "......kWwwWWwwwWwwk.....kqqqqk......",
            ".....kPwWWWWWWWWwwPk.....kkkk.......",
            "....kPPpwWwwWWwwWwpPk...kYssYk......",
            "...kPPpWwwWWWWwwWpPPk..kSSSSSSk.....",
            "..kPPpppaWwwwwWapppPPkkSscggcsSk....",
            "..kPpppppaWwwWappppppkkSscvvcsSk....",
            ".kPpppppPpaWWappPppppk.kSscccsSk....",
            ".kPppppPPppaappPPppppk.kSssssssSk...",
            ".kPpppmPPppppppPPmpppk.kSSSSSSSSk...",
            ".kPppmmppppppppppmmppk..kkkkkkkk....",
            ".kmmmmmyyyyyyyyyymmmmk..............",
            ".kkkkkkkkkkkkkkkkkkkkk...kY..kC.....",
            "..kY...kC....Y....Ck................",
            "...................................."
        }};

        inline void paintGlintingBorder(juce::Graphics& g,
                                        Area rect,
                                        float cornerRadius,
                                        bool wizard,
                                        juce::Colour accent,
                                        juce::Colour secondary,
                                        double clock,
                                        float intensity,
                                        float kickPulse = 0.0f,
                                        float strokeWidth = 2.0f,
                                        float phaseSeed = 0.0f);

        /** Paints the Synth-Panel Goblin Tinkerer or Arcane Synth Wizard in a lush mini diorama,
            reacting live to synth parameters (brightness, bite/dirt, motion/wobble, space/reverb) & audio! */
        inline void paintSynthMascotScene(juce::Graphics& g,
                                          Area box,
                                          bool wizard,
                                          const AudioReactor& audio,
                                          bool playing,
                                          juce::Colour accent,
                                          float brightness,
                                          float bite,
                                          float motion,
                                          float space,
                                          float intensity = 1.0f)
        {
            const float t = (float) audio.clock;
            const float pulse = audio.kickPulse;
            const float energy = juce::jmax(audio.energy, motion * 0.45f);

            // Frame selection responds to playback, audio kicks, and synth excitement (bite/motion)
            int frame = 0;
            if (wizard)
            {
                const double speed = (playing ? 2.5 : 1.35) + (double) motion * 2.2 + (double) bite * 1.1;
                frame = ((int) std::floor(audio.clock * speed)) & 3;
                if (pulse > 0.62f && playing) frame = 3;
            }
            else
            {
                if ((pulse > 0.54f && playing) || bite > 0.82f)
                    frame = 3;
                else
                {
                    const double speed = (playing ? 4.8 : 2.4) + (double) motion * 3.0 + (double) audio.bass * 2.5;
                    frame = ((int) std::floor(audio.clock * speed)) & 3;
                }
            }

            // Crisp retro pixel-diorama stage backdrop
            const juce::Colour bgTop = wizard ? juce::Colour(0xff140c29) : juce::Colour(0xff0d1911);
            const juce::Colour bgBot = wizard ? juce::Colour(0xff241347) : juce::Colour(0xff1a2b17);
            g.setGradientFill(juce::ColourGradient(bgTop, box.getX(), box.getY(), bgBot, box.getX(), box.getBottom(), false));
            g.fillRoundedRectangle(box, 12.0f);

            {
                juce::Graphics::ScopedSaveState save(g);
                juce::Path clip;
                clip.addRoundedRectangle(box, 12.0f);
                g.reduceClipRegion(clip);

                const float px = juce::jmax(1.5f, std::floor(juce::jmin((box.getWidth() - 8.0f) / 36.0f,
                                                                         (box.getHeight() - 6.0f) / 28.0f) * 2.0f) * 0.5f);
                const float sw = 36.0f * px, sh = 28.0f * px;
                const float ox = std::floor(box.getCentreX() - sw * 0.5f);
                const float oy = std::floor(box.getBottom() - sh - 2.0f);

                // Ambient glowing energy halo driven by Brightness & audio energy
                if (intensity > 0.01f)
                {
                    const juce::Colour glowCol = wizard
                        ? juce::Colour(0xff52f2ff).interpolatedWith(juce::Colour(0xffb56bff), 0.45f + 0.35f * bite)
                        : juce::Colour(0xff7dff38).interpolatedWith(juce::Colour(0xffffd847), 0.25f + 0.55f * bite);
                    const float glowR = juce::jmax(sw, sh) * (0.45f + 0.28f * brightness + 0.12f * pulse);
                    const float glowAlpha = juce::jmin(0.42f, (0.12f + 0.18f * brightness + 0.12f * energy) * intensity);
                    g.setGradientFill(juce::ColourGradient(glowCol.withAlpha(glowAlpha),
                                                           box.getCentreX() + (wizard ? sw * 0.16f : 0.0f),
                                                           box.getCentreY(),
                                                           glowCol.withAlpha(0.0f),
                                                           box.getCentreX() + glowR, box.getCentreY(), true));
                    g.fillEllipse(box.getCentreX() - glowR, box.getCentreY() - glowR * 0.8f, glowR * 2.0f, glowR * 1.6f);
                }

                // Subtle starry sky (Wizard) or swamp laboratory grid (Goblin)
                if (wizard)
                {
                    for (int i = 0; i < 12; ++i)
                    {
                        const float sx = box.getX() + 6.0f + std::fmod((float) i * 31.7f, box.getWidth() - 12.0f);
                        const float sy = box.getY() + 5.0f + std::fmod((float) i * 17.3f, box.getHeight() * 0.55f);
                        const float tw = 0.4f + 0.6f * std::sin(t * (2.2f + (float) (i % 4) * 0.6f) + (float) i);
                        g.setColour((i % 2 == 0 ? juce::Colour(0xfffff29c) : juce::Colour(0xff5cf5ff))
                                        .withAlpha(tw * (0.35f + 0.45f * brightness)));
                        g.fillRect(std::floor(sx), std::floor(sy), 2.0f, 2.0f);
                    }
                    // Expanding cosmic space rings behind the orb when Echo/Reverb > 0
                    if (space > 0.05f && intensity > 0.01f)
                    {
                        const float orbX = ox + 26.5f * px, orbY = oy + 12.5f * px;
                        for (int r = 0; r < 2; ++r)
                        {
                            const float cyc = std::fmod(t * (0.55f + 0.4f * motion) + (float) r * 0.5f, 1.0f);
                            const float rad = (4.0f + cyc * 14.0f) * px;
                            const float fade = (1.0f - cyc) * space * 0.65f * juce::jmin(1.1f, intensity);
                            g.setColour(juce::Colour(0xff72f5ff).withAlpha(fade));
                            g.drawEllipse(orbX - rad, orbY - rad, rad * 2.0f, rad * 2.0f, 1.2f);
                        }
                    }
                }
                else
                {
                    // Subtle green lab oscilloscope gridlines
                    g.setColour(juce::Colour(0xff59ff38).withAlpha(0.08f));
                    for (float gx = box.getX() + 12.0f; gx < box.getRight(); gx += 16.0f)
                        g.fillRect(gx, box.getY(), 1.0f, box.getHeight());
                    for (float gy = box.getY() + 12.0f; gy < box.getBottom(); gy += 16.0f)
                        g.fillRect(box.getX(), gy, box.getWidth(), 1.0f);
                }

                // Pixel-snapped groove bounce
                const float bounceY = wizard
                    ? std::round(std::sin(t * (2.4f + motion * 2.5f)) * 0.5f) * px * 0.5f
                    : ((frame == 1 || frame == 3) ? -px * 0.5f : 0.0f);

                if (wizard)
                {
                    const auto& spr = frame == 0 ? kSynthWizardFrame0
                                    : frame == 1 ? kSynthWizardFrame1
                                    : frame == 2 ? kSynthWizardFrame2
                                                 : kSynthWizardFrame3;
                    drawPixelSprite(g, spr, kSynthWizardPalette, ox, oy + bounceY, px);

                    if (intensity > 0.01f)
                    {
                        // Floating arcane rune sparks & drifting musical starlight
                        const int sparks = 2 + (int) std::round((brightness + space) * 2.0f);
                        for (int i = 0; i < sparks; ++i)
                        {
                            const float cyc = std::fmod(t * (0.48f + 0.35f * motion) + (float) i * 0.27f, 1.0f);
                            const float sx = ox + (21.0f + (float) ((i * 5) % 13) + std::sin(cyc * 5.0f + (float) i) * 2.0f) * px;
                            const float sy = oy + (13.0f - cyc * 11.0f) * px;
                            const float fade = std::sin(cyc * juce::MathConstants<float>::pi);
                            const auto col = (i % 2 == 0 ? juce::Colour(0xfffff28a) : juce::Colour(0xff5cf5ff))
                                                 .withAlpha(fade * (0.65f + 0.3f * brightness));
                            drawPixelSpark(g, sx, sy, px * (0.7f + 0.45f * brightness), col);
                        }
                    }
                }
                else
                {
                    const auto& spr = frame == 0 ? kSynthGoblinFrame0
                                    : frame == 1 ? kSynthGoblinFrame1
                                    : frame == 2 ? kSynthGoblinFrame2
                                                 : kSynthGoblinFrame3;
                    drawPixelSprite(g, spr, kSynthGoblinPalette, ox, oy + bounceY, px);

                    if (intensity > 0.01f)
                    {
                        // Crackling electric Tesla sparks between the twin antennae when Bite/Dirt or audio pulses!
                        const float sparkLevel = juce::jmax(bite, pulse * 0.85f);
                        if (sparkLevel > 0.18f)
                        {
                            const float leftX = ox + 4.0f * px, rightX = ox + 32.0f * px;
                            const float tipY = oy + 3.0f * px;
                            if (frame == 0 || frame == 3)
                                drawPixelSpark(g, leftX, tipY, px * (0.85f + 0.65f * sparkLevel),
                                               juce::Colour(0xfffff059).withAlpha(0.92f));
                            if (frame == 2 || frame == 3)
                                drawPixelSpark(g, rightX, tipY, px * (0.85f + 0.65f * sparkLevel),
                                               juce::Colour(0xffb4ff38).withAlpha(0.92f));
                            // Jagged lightning arc across top when overdrive/bite is hot!
                            if (sparkLevel > 0.55f)
                            {
                                juce::Path bolt;
                                bolt.startNewSubPath(leftX, tipY);
                                for (int s = 1; s < 6; ++s)
                                {
                                    const float u = (float) s / 6.0f;
                                    const float jx = leftX + (rightX - leftX) * u;
                                    const float jy = tipY + std::sin(t * 28.0f + (float) s * 2.7f) * px * 2.2f;
                                    bolt.lineTo(jx, jy);
                                }
                                bolt.lineTo(rightX, tipY);
                                g.setColour(juce::Colour(0xffc8ff4a).withAlpha(juce::jmin(0.85f, (sparkLevel - 0.45f) * 1.6f)));
                                g.strokePath(bolt, juce::PathStrokeType(1.4f));
                            }
                        }
                        // Rising toxic green synth steam puffs when Echo/Reverb/Motion is active
                        for (int i = 0; i < 3; ++i)
                        {
                            const float cyc = std::fmod(t * (0.55f + 0.35f * motion) + (float) i * 0.33f, 1.0f);
                            const float fade = std::sin(cyc * juce::MathConstants<float>::pi);
                            const float gx = 9.0f + (float) i * 8.5f + std::sin(cyc * 4.0f + (float) i) * 1.4f;
                            const float gy = 16.0f - cyc * 11.0f;
                            drawPixel(g, ox, oy, px, gx, gy,
                                      (i == 1 ? accent : juce::Colour(0xff9eff3b)).withAlpha(fade * (0.45f + 0.35f * space)));
                        }
                    }
                }
            }

            // Crisp glowing border + corner mode tag
            const juce::Colour modeCol = wizard ? juce::Colour(0xff9f78ff) : juce::Colour(0xff7cff3b);
            const juce::Colour modeSec = wizard ? juce::Colour(0xff52f2ff) : juce::Colour(0xffffd847);
            paintGlintingBorder(g, box, 12.0f, wizard, modeCol, modeSec,
                                audio.clock, juce::jmax(0.75f, intensity), pulse, 1.7f, wizard ? 0.29f : 0.73f);

            // Subtle compact corner pill showing current mode (click swaps mode!)
            const Area tag { box.getX() + 5.0f, box.getY() + 4.0f, 46.0f, 14.0f };
            g.setColour(juce::Colour(0xd8100a1c));
            g.fillRoundedRectangle(tag, 4.5f);
            g.setColour(modeCol);
            g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
            g.drawFittedText(wizard ? "WIZARD" : "GOBLIN", tag.toNearestInt(), juce::Justification::centred, 1);
        }

        /** Paints the compact 16x16 pixel Goblin or Bong Wizard mini portrait (header badge / menu glyph). */
        inline void paintMascotMini(juce::Graphics& g,
                                    Area box,
                                    bool wizard,
                                    const AudioReactor& audio,
                                    bool playing)
        {
            const float px = juce::jmax(1.0f, std::floor(juce::jmin(box.getWidth(), box.getHeight()) / 16.0f));
            const float sw = 16.0f * px, sh = 16.0f * px;
            const float bob = playing ? std::round(std::sin((float) audio.clock * (wizard ? 3.5f : 7.0f)) * 0.6f) * px * 0.5f : 0.0f;
            const float ox = std::floor(box.getCentreX() - sw * 0.5f);
            const float oy = std::floor(box.getCentreY() - sh * 0.5f + bob);
            if (wizard)
            {
                drawPixelSprite(g, kWizardMini, kWizardPalette, ox, oy, px);
                // Twinkling pixel smoke/star dot at top right
                const float tw = 0.5f + 0.5f * std::sin((float) audio.clock * 4.2f);
                drawPixel(g, ox, oy, px, 14.0f, 0.0f, juce::Colour(0xfffff28a).withAlpha(0.55f + 0.45f * tw));
            }
            else
            {
                drawPixelSprite(g, kGoblinMini, kGoblinPalette, ox, oy, px);
                // Little drum spark on beat
                if (audio.kickPulse > 0.25f || ((int) std::floor(audio.clock * 3.0) & 1))
                    drawPixel(g, ox, oy, px, 1.0f, 10.0f, juce::Colour(0xffffe84a).withAlpha(0.85f));
            }
        }

        //----------------------------------------------------------------------
        // ANIMATED GLINTING WINDOW BORDERS
        //----------------------------------------------------------------------
        /** Samples a point at normalized clockwise perimeter position u in [0, 1) along a rounded rect. */
        inline juce::Point<float> pointOnRoundedRect(Area r, float radius, float u) noexcept
        {
            u = u - std::floor(u);
            const float rad = juce::jlimit(0.0f, juce::jmin(r.getWidth(), r.getHeight()) * 0.5f, radius);
            const float straightW = juce::jmax(0.0f, r.getWidth() - 2.0f * rad);
            const float straightH = juce::jmax(0.0f, r.getHeight() - 2.0f * rad);
            const float arcLen = juce::MathConstants<float>::halfPi * rad;
            const float perim = 2.0f * (straightW + straightH) + 4.0f * arcLen;
            if (perim <= 1e-4f) return r.getCentre();

            float d = u * perim;
            if (d < straightW)
                return { r.getX() + rad + d, r.getY() };
            d -= straightW;

            if (d < arcLen)
            {
                const float a = -juce::MathConstants<float>::halfPi + (arcLen > 0 ? (d / arcLen) * juce::MathConstants<float>::halfPi : 0.0f);
                return { r.getRight() - rad + std::cos(a) * rad, r.getY() + rad + std::sin(a) * rad };
            }
            d -= arcLen;

            if (d < straightH)
                return { r.getRight(), r.getY() + rad + d };
            d -= straightH;

            if (d < arcLen)
            {
                const float a = (arcLen > 0 ? (d / arcLen) * juce::MathConstants<float>::halfPi : 0.0f);
                return { r.getRight() - rad + std::cos(a) * rad, r.getBottom() - rad + std::sin(a) * rad };
            }
            d -= arcLen;

            if (d < straightW)
                return { r.getRight() - rad - d, r.getBottom() };
            d -= straightW;

            if (d < arcLen)
            {
                const float a = juce::MathConstants<float>::halfPi + (arcLen > 0 ? (d / arcLen) * juce::MathConstants<float>::halfPi : 0.0f);
                return { r.getX() + rad + std::cos(a) * rad, r.getBottom() - rad + std::sin(a) * rad };
            }
            d -= arcLen;

            if (d < straightH)
                return { r.getX(), r.getBottom() - rad - d };
            d -= straightH;

            const float a = juce::MathConstants<float>::pi + (arcLen > 0 ? (d / arcLen) * juce::MathConstants<float>::halfPi : 0.0f);
            return { r.getX() + rad + std::cos(a) * rad, r.getY() + rad + std::sin(a) * rad };
        }

        /** Draws a sleek animated specular glint traveling around a window/panel border,
            complete with crisp 4-point pixel diamond sparkles flashing as the glint hits corners! */
        inline void paintGlintingBorder(juce::Graphics& g,
                                        Area rect,
                                        float cornerRadius,
                                        bool wizard,
                                        juce::Colour accent,
                                        juce::Colour secondary,
                                        double clock,
                                        float intensity,
                                        float kickPulse,
                                        float strokeWidth,
                                        float phaseSeed)
        {
            if (intensity <= 0.01f) return;
            const float gain = juce::jmin(1.35f, intensity);
            const juce::Colour glintTint = wizard
                                               ? accent.interpolatedWith(juce::Colour(0xff9cf5ff), 0.55f)
                                               : accent.interpolatedWith(juce::Colour(0xffb8ff38), 0.55f);
            const juce::Colour starCol = wizard ? juce::Colour(0xfffff5a8) : juce::Colour(0xffd8ff66);

            // Subtle crisp base rim
            g.setColour(glintTint.withAlpha(0.22f * gain));
            g.drawRoundedRectangle(rect, cornerRadius, strokeWidth * 0.7f);

            const float speed = wizard ? 0.145f : 0.125f;
            const float head = std::fmod((float) clock * speed + phaseSeed, 1.0f);
            const int beams = wizard ? 2 : 1; // Wizard gets an arcane twin-glint!

            for (int b = 0; b < beams; ++b)
            {
                const float centre = std::fmod(head + (float) b * 0.5f, 1.0f);
                const float span = wizard ? 0.135f : 0.115f;
                const float beamScale = b == 0 ? 1.0f : 0.72f;
                constexpr int segs = 18;
                for (int i = 0; i < segs; ++i)
                {
                    const float f0 = (float) i / (float) segs;
                    const float f1 = (float) (i + 1) / (float) segs;
                    const float fm = 0.5f * (f0 + f1);
                    const float env = std::sin(fm * juce::MathConstants<float>::pi);
                    const float env2 = env * env;
                    const auto p0 = pointOnRoundedRect(rect, cornerRadius, centre - span * 0.5f + f0 * span);
                    const auto p1 = pointOnRoundedRect(rect, cornerRadius, centre - span * 0.5f + f1 * span);

                    // Outer colored sheen glow
                    g.setColour((b == 0 ? glintTint : secondary).withAlpha(juce::jmin(0.62f, env2 * 0.45f * gain * beamScale)));
                    g.drawLine(p0.x, p0.y, p1.x, p1.y, strokeWidth * 2.5f);

                    // Razor-bright white-gold core
                    const auto coreCol = glintTint.interpolatedWith(juce::Colours::white, 0.45f + 0.55f * env2);
                    g.setColour(coreCol.withAlpha(juce::jmin(0.95f, env2 * (0.78f + 0.18f * kickPulse) * gain * beamScale)));
                    g.drawLine(p0.x, p0.y, p1.x, p1.y, strokeWidth);
                }

                // Leading highlight diamond glint right at the specular peak
                const auto peakPt = pointOnRoundedRect(rect, cornerRadius, centre);
                drawPixelSpark(g, peakPt.x, peakPt.y,
                               (wizard ? 5.6f : 4.6f) * (0.85f + 0.25f * kickPulse) * beamScale,
                               starCol.withAlpha(juce::jmin(0.95f, 0.85f * gain * beamScale)));
            }

            // Periodic twinkling pixel corner glints
            const std::array<juce::Point<float>, 4> corners {{
                { rect.getX() + cornerRadius * 0.35f, rect.getY() + cornerRadius * 0.35f },
                { rect.getRight() - cornerRadius * 0.35f, rect.getY() + cornerRadius * 0.35f },
                { rect.getRight() - cornerRadius * 0.35f, rect.getBottom() - cornerRadius * 0.35f },
                { rect.getX() + cornerRadius * 0.35f, rect.getBottom() - cornerRadius * 0.35f }
            }};
            for (int c = 0; c < 4; ++c)
            {
                const float wave = std::sin((float) clock * (wizard ? 2.6f : 2.1f) + (float) c * 1.67f + phaseSeed * 6.28f);
                const float flash = juce::jmax(0.0f, (wave - 0.58f) / 0.42f);
                if (flash > 0.02f)
                {
                    const float sz = (wizard ? 6.5f : 5.0f) * flash * (0.9f + 0.25f * kickPulse);
                    drawPixelSpark(g, corners[(size_t) c].x, corners[(size_t) c].y, sz,
                                   starCol.withAlpha(flash * 0.92f * juce::jmin(1.1f, gain)));
                }
            }
        }

        //----------------------------------------------------------------------
        // ANIMATED SLIME DRIPPING OFF BUTTONS (Goblin swamp ooze + Wizard potion ooze & sparkles)
        //----------------------------------------------------------------------
        inline float buttonHash(float x, float y) noexcept
        {
            const float h = std::sin(x * 12.9898f + y * 78.233f) * 43758.5453f;
            return h - std::floor(h);
        }

        /** Draws animated gooey slime dripping cleanly off the bottom edge of a button or pill.
            In Goblin Mode: thick glossy toxic-lime swamp slime drips with pinching droplets & highlights.
            In Wizard Mode: shimmering arcane potion ooze drips + rising pixel starlight sparkles! */
        inline void paintButtonSlime(juce::Graphics& g,
                                     Area box,
                                     bool wizard,
                                     juce::Colour baseSlime,
                                     double clock,
                                     float intensity,
                                     float kickPulse = 0.0f,
                                     float maxDropLength = 13.0f,
                                     int dripCount = 3)
        {
            if (intensity <= 0.01f || box.getWidth() < 16.0f) return;
            const float gain = juce::jmin(1.25f, intensity);
            const float seed = buttonHash(std::round(box.getX() * 0.25f), std::round(box.getY() * 0.25f));

            // Pick lush, unmistakable slime palette per mode
            const juce::Colour ooze = wizard
                                          ? baseSlime.interpolatedWith(juce::Colour(0xff9b6dff), 0.55f)
                                          : baseSlime.interpolatedWith(juce::Colour(0xff72ff2e), 0.62f);
            const juce::Colour oozeDark = ooze.darker(0.55f);
            const juce::Colour oozeShine = wizard ? juce::Colour(0xffe5f9ff) : juce::Colour(0xfff0ff99);

            const float inset = juce::jmin(box.getWidth() * 0.22f, juce::jmax(5.0f, box.getHeight() * 0.24f));
            const float usableW = juce::jmax(4.0f, box.getWidth() - inset * 2.0f);
            const float rimY = box.getBottom() - 1.5f;

            // 1. Clinging glossy ooze rim hugging the lower curve of the button
            const float rimAlpha = (wizard ? 0.72f : 0.90f) * juce::jmin(1.0f, gain);
            g.setColour(ooze.withAlpha(rimAlpha));
            g.fillRoundedRectangle(box.getX() + inset * 0.75f, rimY - 1.2f,
                                   box.getWidth() - inset * 1.5f, wizard ? 2.4f : 3.2f, 1.5f);

            // 2. Individual organic animated drips
            const int count = juce::jlimit(1, 5, dripCount);
            const float scaleFactor = wizard ? 0.76f : 1.0f;
            for (int i = 0; i < count; ++i)
            {
                const float fi = (float) i;
                const float h = buttonHash(seed * 97.0f + fi * 13.7f, box.getWidth() + fi * 5.3f);
                const float frac = count == 1 ? 0.5f : (0.14f + 0.72f * (fi / (float) (count - 1)) + (h - 0.5f) * 0.14f);
                const float dx = box.getX() + inset + juce::jlimit(0.05f, 0.95f, frac) * usableW;

                const float period = (wizard ? 4.4f : 3.5f) + h * 2.4f;
                const float cycle = std::fmod((float) clock / period + seed * 3.7f + fi * 0.37f + h, 1.0f);
                const float dropMax = maxDropLength * scaleFactor * (0.68f + 0.48f * h) * (1.0f + 0.16f * kickPulse);
                const float radius = juce::jlimit(2.0f, 4.4f, dropMax * 0.26f);

                if (cycle < 0.68f)
                {
                    // Growing & stretching viscous tendril with bulbous glossy tip
                    const float u = cycle / 0.68f;
                    const float ease = u * u * (3.0f - 2.0f * u);
                    const float len = 2.2f + ease * dropMax;
                    const float neckW = juce::jmax(1.2f, radius * (1.15f - 0.62f * u));
                    const float bulbR = radius * (0.72f + 0.42f * ease);
                    const float tipY = rimY + len;

                    juce::Path drip;
                    drip.startNewSubPath(dx - radius * 1.25f, rimY);
                    drip.quadraticTo(dx - neckW * 0.65f, rimY + len * 0.45f, dx - bulbR * 0.82f, tipY - bulbR * 0.35f);
                    drip.quadraticTo(dx - bulbR, tipY + bulbR * 0.85f, dx, tipY + bulbR);
                    drip.quadraticTo(dx + bulbR, tipY + bulbR * 0.85f, dx + bulbR * 0.82f, tipY - bulbR * 0.35f);
                    drip.quadraticTo(dx + neckW * 0.65f, rimY + len * 0.45f, dx + radius * 1.25f, rimY);
                    drip.closeSubPath();

                    g.setColour(oozeDark.withAlpha(0.55f * rimAlpha));
                    g.strokePath(drip, juce::PathStrokeType(1.3f));
                    g.setColour(ooze.withAlpha(0.94f * rimAlpha));
                    g.fillPath(drip);

                    // Crisp wet specular highlight dot on the bulb's left cheek
                    const float specR = juce::jmax(1.0f, bulbR * 0.36f);
                    g.setColour(oozeShine.withAlpha(0.92f * rimAlpha));
                    g.fillEllipse(dx - bulbR * 0.45f - specR * 0.4f, tipY - bulbR * 0.1f, specR, specR * 1.25f);
                }
                else if (cycle < 0.90f)
                {
                    // Pinched-off droplet falls with gravity while a bouncy stub remains on the button!
                    const float u = (cycle - 0.68f) / 0.22f;
                    const float stubLen = 2.5f + 2.8f * (1.0f - u) * (1.0f - u);
                    g.setColour(ooze.withAlpha(0.88f * rimAlpha));
                    g.fillEllipse(dx - radius * 0.9f, rimY - 1.0f, radius * 1.8f, stubLen + 2.0f);

                    const float fallY = rimY + dropMax + u * u * (14.0f * scaleFactor);
                    const float dropAlpha = (1.0f - u * u) * 0.92f * rimAlpha;
                    const float dr = radius * (1.05f - 0.38f * u);
                    g.setColour(oozeDark.withAlpha(dropAlpha * 0.55f));
                    g.drawEllipse(dx - dr, fallY - dr, dr * 2.0f, dr * 2.3f, 1.1f);
                    g.setColour(ooze.withAlpha(dropAlpha));
                    g.fillEllipse(dx - dr, fallY - dr, dr * 2.0f, dr * 2.3f);
                    g.setColour(oozeShine.withAlpha(dropAlpha * 0.95f));
                    g.fillEllipse(dx - dr * 0.45f, fallY - dr * 0.45f, dr * 0.55f, dr * 0.7f);

                    // Tiny pixel splash specks as the droplet fades
                    if (u > 0.76f)
                    {
                        const float sp = (u - 0.76f) / 0.24f;
                        const float sa = (1.0f - sp) * 0.85f * rimAlpha;
                        g.setColour(oozeShine.withAlpha(sa));
                        g.fillRect(dx - 3.5f - sp * 4.0f, fallY - sp * 2.0f, 2.0f, 2.0f);
                        g.fillRect(dx + 2.0f + sp * 4.0f, fallY - sp * 2.5f, 2.0f, 2.0f);
                    }
                }
                else
                {
                    // Fresh tiny bead forming on the rim
                    const float u = (cycle - 0.90f) / 0.10f;
                    const float r = radius * (0.45f + 0.45f * u);
                    g.setColour(ooze.withAlpha(0.85f * rimAlpha));
                    g.fillEllipse(dx - r, rimY - 0.8f, r * 2.0f, r * 1.5f);
                }
            }

            // 3. In Wizard Mode, also lift tiny twinkling pixel sparkles off the top of active buttons!
            if (wizard && box.getWidth() >= 48.0f)
            {
                const float spCycle = std::fmod((float) clock * 0.55f + seed * 2.1f, 1.0f);
                const float fade = std::sin(spCycle * juce::MathConstants<float>::pi);
                const float sx = box.getX() + inset + seed * usableW;
                const float sy = box.getY() - 2.0f - spCycle * 10.0f;
                if (fade > 0.1f)
                    drawPixelSpark(g, sx, sy, 3.2f * fade, juce::Colour(0xfffff29c).withAlpha(fade * 0.9f));
            }
        }

        //----------------------------------------------------------------------
        // OPTIONS MENU VISUAL MODE PICKER (Side-by-side Goblin & Wizard cards, zero exposition)
        //----------------------------------------------------------------------
        inline void paintModeShowcaseCard(juce::Graphics& g,
                                          Area card,
                                          bool wizard,
                                          const AudioReactor& audio,
                                          bool playing,
                                          juce::Colour kBack,
                                          juce::Colour kPanel,
                                          juce::Colour kText,
                                          juce::Colour kDim,
                                          juce::Colour kLeaf,
                                          juce::Colour aura,
                                          float intensity)
        {
            const float gap = 12.0f;
            const float halfW = (card.getWidth() - gap) * 0.5f;
            const std::array<Area, 2> halves {{
                card.withWidth(halfW),
                card.withTrimmedLeft(halfW + gap)
            }};

            const float t = (float) audio.clock;
            for (int m = 0; m < 2; ++m)
            {
                const bool isWiz = (m == 1);
                const bool selected = (isWiz == wizard);
                const Area tile = halves[(size_t) m];
                const juce::Colour modeAccent = isWiz ? juce::Colour(0xff9f78ff) : juce::Colour(0xff7cff3b);
                const juce::Colour modeSecond = isWiz ? juce::Colour(0xff52f2ff) : juce::Colour(0xffffd847);

                // Dark retro diorama backdrop so pixel glow, smoke & stars pop on every theme
                const juce::Colour baseBg = isWiz ? juce::Colour(0xff130c26) : juce::Colour(0xff0d1a11);
                g.setColour(selected ? baseBg : baseBg.interpolatedWith(kBack, 0.45f));
                g.fillRoundedRectangle(tile, 14.0f);

                {
                    juce::Graphics::ScopedSaveState save(g);
                    juce::Path clip;
                    clip.addRoundedRectangle(tile, 14.0f);
                    g.reduceClipRegion(clip);
                    if (!selected)
                        g.beginTransparencyLayer(0.42f);

                    if (isWiz)
                    {
                        g.setColour(juce::Colour(0xff23144a).withAlpha(0.75f));
                        g.fillRect(tile.withTop(tile.getBottom() - 18.0f));
                        g.setColour(juce::Colour(0xff6b42c4).withAlpha(0.65f));
                        g.fillRect(tile.getX(), tile.getBottom() - 18.0f, tile.getWidth(), 2.0f);
                        for (int i = 0; i < 16; ++i)
                        {
                            const float sx = tile.getX() + 10.0f + std::fmod((float) i * 47.3f, tile.getWidth() - 20.0f);
                            const float sy = tile.getY() + 8.0f + std::fmod((float) i * 23.7f, tile.getHeight() - 34.0f);
                            const float tw = 0.45f + 0.55f * std::sin(t * 2.6f + (float) i * 1.4f);
                            g.setColour((i % 3 == 0 ? modeSecond : juce::Colour(0xfffff29c)).withAlpha(tw * 0.78f));
                            g.fillRect(std::floor(sx), std::floor(sy), 2.0f, 2.0f);
                        }
                    }
                    else
                    {
                        g.setColour(juce::Colour(0xff1e3318).withAlpha(0.85f));
                        g.fillRect(tile.withTop(tile.getBottom() - 18.0f));
                        g.setColour(juce::Colour(0xff4da832).withAlpha(0.75f));
                        g.fillRect(tile.getX(), tile.getBottom() - 18.0f, tile.getWidth(), 2.0f);
                        for (int i = 0; i < 12; ++i)
                        {
                            const float fx = tile.getX() + 10.0f + std::fmod((float) i * 51.1f + std::sin(t + (float) i) * 6.0f, tile.getWidth() - 20.0f);
                            const float fy = tile.getY() + 10.0f + std::fmod((float) i * 19.3f, tile.getHeight() - 34.0f);
                            const float glow = 0.45f + 0.55f * std::sin(t * 3.1f + (float) i * 1.9f);
                            g.setColour(juce::Colour(0xffb4ff42).withAlpha(glow * 0.72f));
                            g.fillRect(std::floor(fx), std::floor(fy), 2.0f, 2.0f);
                        }
                    }

                    const Area spriteArea = tile.withWidth(148.0f).reduced(8.0f, 6.0f);
                    paintMascotScene(g, spriteArea, isWiz, audio, selected && playing, kLeaf,
                                     selected ? juce::jmax(0.85f, intensity) : 0.35f, 3.0f);

                    const Area pill = tile.withTrimmedLeft(144.0f).reduced(10.0f, 0.0f).withSizeKeepingCentre(134.0f, 34.0f).translated(0.0f, -10.0f);
                    g.setColour(selected ? modeAccent : modeAccent.withAlpha(0.28f));
                    g.fillRoundedRectangle(pill, 10.0f);
                    if (selected)
                        paintButtonSlime(g, pill, isWiz, modeAccent, audio.clock, juce::jmax(0.85f, intensity), audio.kickPulse, 11.0f, 3);
                    g.setColour(selected ? juce::Colour(0xff110b1c) : juce::Colour(0xffeae4f7));
                    g.setFont(juce::Font(juce::FontOptions(19.0f, juce::Font::bold)));
                    g.drawFittedText(isWiz ? "WIZARD" : "GOBLIN", pill.toNearestInt(), juce::Justification::centred, 1);

                    const Area sub { pill.getX() - 8.0f, pill.getBottom() + 7.0f, pill.getWidth() + 16.0f, 20.0f };
                    g.setColour(selected ? juce::Colour(0xffeae4f7) : juce::Colour(0xffa99fc4));
                    g.setFont(juce::Font(juce::FontOptions(13.5f, juce::Font::plain)));
                    g.drawFittedText(isWiz ? "Deep pro studio" : "Couch fun & easy", sub.toNearestInt(), juce::Justification::centred, 1);

                    if (!selected)
                        g.endTransparencyLayer();
                }

                if (selected)
                {
                    paintGlintingBorder(g, tile, 14.0f, isWiz, modeAccent, modeSecond,
                                        audio.clock, juce::jmax(0.85f, intensity), audio.kickPulse, 2.2f, isWiz ? 0.41f : 0.17f);
                }
                else
                {
                    g.setColour(kText.withAlpha(0.14f));
                    g.drawRoundedRectangle(tile, 14.0f, 1.2f);
                }
            }
            juce::ignoreUnused(kPanel, kDim, aura);
        }

        //----------------------------------------------------------------------
        // COMPACT SCENE / HEADER / STEPS MODE BADGE
        //----------------------------------------------------------------------
        inline void paintModeBadgePill(juce::Graphics& g,
                                       Area box,
                                       bool wizard,
                                       const AudioReactor& audio,
                                       bool playing,
                                       juce::Colour kPanel,
                                       juce::Colour kText,
                                       juce::Colour kLeaf,
                                       float intensity,
                                       bool showLabel)
        {
            const juce::Colour modeAccent = wizard ? juce::Colour(0xff9f78ff) : juce::Colour(0xff7cff3b);
            const juce::Colour modeSecond = wizard ? juce::Colour(0xff52f2ff) : juce::Colour(0xffffd847);

            g.setColour(kPanel.interpolatedWith(modeAccent, 0.18f));
            g.fillRoundedRectangle(box, 10.0f);

            if (showLabel)
            {
                const Area spriteBox = box.withWidth(juce::jmin(72.0f, box.getHeight() * 1.32f)).reduced(3.0f, 2.0f);
                paintMascotScene(g, spriteBox, wizard, audio, playing, kLeaf, intensity, 1.5f);
                const Area textBox = box.withTrimmedLeft(spriteBox.getWidth() + 2.0f).reduced(2.0f, 4.0f);
                g.setColour(modeAccent.interpolatedWith(kText, 0.35f));
                g.setFont(juce::Font(juce::FontOptions(17.0f, juce::Font::bold)));
                g.drawFittedText(wizard ? "WIZARD" : "GOBLIN", textBox.toNearestInt(),
                                 juce::Justification::centredLeft, 1, 0.8f);
            }
            else
            {
                paintMascotMini(g, box.reduced(4.0f), wizard, audio, playing);
            }

            paintButtonSlime(g, box, wizard, modeAccent, audio.clock, intensity, audio.kickPulse, showLabel ? 9.5f : 7.0f, showLabel ? 3 : 2);
            paintGlintingBorder(g, box, 10.0f, wizard, modeAccent, modeSecond, audio.clock, intensity, audio.kickPulse, 1.5f, 0.61f);
        }

        //----------------------------------------------------------------------
        // GAMIFIED INTERACTIVE ONBOARDING BANNER ("GOBLIN QUEST")
        //----------------------------------------------------------------------
        inline void paintGoblinQuestBanner(juce::Graphics& g,
                                           Area bar,
                                           int step,
                                           int totalSteps,
                                           bool finished,
                                           const juce::String& title,
                                           const juce::String& prompt,
                                           float stepFlash,
                                           const AudioReactor& audio,
                                           bool playing,
                                           juce::Colour kBack,
                                           juce::Colour kPanel,
                                           juce::Colour kText,
                                           juce::Colour kLeaf,
                                           float intensity,
                                           Area& outSkipBounds)
        {
            const juce::Colour goblinLime(0xff7cff3b);
            const juce::Colour goblinGold(0xffffdf59);
            const juce::Colour bg = finished ? juce::Colour(0xff1a2b17) : juce::Colour(0xff121c15);

            // Soft celebration glow behind banner
            if (intensity > 0.01f)
            {
                const float glowA = juce::jmin(0.45f, (0.16f + 0.25f * stepFlash) * intensity);
                g.setColour((finished ? goblinGold : goblinLime).withAlpha(glowA));
                g.fillRoundedRectangle(bar.expanded(4.0f, 3.0f), 17.0f);
            }
            g.setColour(bg.withAlpha(0.95f));
            g.fillRoundedRectangle(bar, 14.0f);

            // Left: Animated pixel Goblin Coach!
            const Area coachBox { bar.getX() + 10.0f, bar.getY() + 6.0f, 54.0f, bar.getHeight() - 12.0f };
            paintMascotMini(g, coachBox, false, audio, playing || stepFlash > 0.1f);

            // Right: Big obvious Skip / Done pill
            outSkipBounds = { bar.getRight() - 96.0f, bar.getCentreY() - 17.0f, 84.0f, 34.0f };
            g.setColour(finished ? goblinGold : kPanel.brighter(0.18f));
            g.fillRoundedRectangle(outSkipBounds, 9.0f);
            g.setColour(finished ? juce::Colour(0xff110b1c) : kText.withAlpha(0.88f));
            g.setFont(juce::Font(juce::FontOptions(15.5f, juce::Font::bold)));
            g.drawFittedText(finished ? "Nice!" : "Skip", outSkipBounds.toNearestInt(), juce::Justification::centred, 1);

            // Middle: Quest Badge + 6 Star Progress Gems + Prompt
            const Area mid { bar.getX() + 72.0f, bar.getY() + 6.0f, outSkipBounds.getX() - (bar.getX() + 84.0f), bar.getHeight() - 12.0f };
            const Area topRow = mid.withHeight(24.0f);

            const Area tag = topRow.withWidth(finished ? 185.0f : 124.0f);
            g.setColour((finished ? goblinGold : goblinLime).withAlpha(0.22f));
            g.fillRoundedRectangle(tag, 6.0f);
            g.setColour(finished ? goblinGold : goblinLime);
            g.setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
            g.drawFittedText(finished ? "COUCH GOBLIN MASTER!" : ("GOBLIN QUEST  " + juce::String(step + 1) + "/" + juce::String(totalSteps)),
                             tag.toNearestInt(), juce::Justification::centred, 1);

            // 6 Star Progress Gems
            const float starsX = tag.getRight() + 10.0f;
            for (int i = 0; i < totalSteps; ++i)
            {
                const bool done = finished || i < step;
                const bool current = !finished && i == step;
                const float sx = starsX + (float) i * 18.0f + 7.0f;
                const float sy = topRow.getCentreY();
                if (done)
                    drawPixelSpark(g, sx, sy, 6.0f, goblinGold);
                else if (current)
                {
                    const float pulse = 0.7f + 0.3f * std::sin((float) audio.clock * 6.0f);
                    drawPixelSpark(g, sx, sy, 5.2f * pulse, goblinLime);
                }
                else
                {
                    g.setColour(kText.withAlpha(0.22f));
                    g.fillEllipse(sx - 3.0f, sy - 3.0f, 6.0f, 6.0f);
                }
            }

            const float titleX = starsX + (float) totalSteps * 18.0f + 10.0f;
            g.setColour(kText);
            g.setFont(juce::Font(juce::FontOptions(17.5f, juce::Font::bold)));
            g.drawFittedText(finished ? "You unlocked the whole groovebox!" : title,
                             Area(titleX, topRow.getY(), juce::jmax(60.0f, topRow.getRight() - titleX), topRow.getHeight()).toNearestInt(),
                             juce::Justification::centredLeft, 1, 0.85f);

            const Area botRow = mid.withTrimmedTop(25.0f);
            g.setColour(kText.withAlpha(0.88f));
            g.setFont(juce::Font(juce::FontOptions(16.0f, juce::Font::plain)));
            g.drawFittedText(finished ? "Replay anytime in Back -> Options -> Intro quest, or open the Online manual!" : prompt,
                             botRow.toNearestInt(), juce::Justification::centredLeft, 1, 0.85f);

            paintGlintingBorder(g, bar, 14.0f, false, finished ? goblinGold : goblinLime, goblinGold,
                                audio.clock, juce::jmax(0.85f, intensity), audio.kickPulse + stepFlash * 0.5f, 2.0f, 0.21f);
            juce::ignoreUnused(kBack, kLeaf);
        }

        //----------------------------------------------------------------------
        // RIGHT-STICK VIRTUAL POINTERS: Distinct Goblin Claw & Wizard Star-Wand!
        // Hotspot is anchored right at `tip` (top-left pixel 0,0) for exact clicks.
        //----------------------------------------------------------------------
        inline void paintModePointer(juce::Graphics& g,
                                     juce::Point<float> tip,
                                     bool wizard,
                                     bool hovered,
                                     bool pressed,
                                     const AudioReactor& audio,
                                     juce::Colour leaf,
                                     juce::Colour prism,
                                     juce::Colour kBack,
                                     float intensity)
        {
            const float x = tip.x, y = tip.y;
            const float t = (float) audio.clock;
            const float px = pressed ? 1.85f : 2.0f;

            if (wizard)
            {
                const juce::Colour arcaneViolet(0xff9f78ff);
                const juce::Colour arcaneCyan(0xff52f2ff);
                const juce::Colour arcaneGold(0xffffdf59);

                // Arcane halo & orbiting sparkles around the wand crystal tip
                const float ringR = pressed ? 15.0f : hovered ? 12.0f : 8.0f;
                g.setColour((pressed ? arcaneCyan : arcaneViolet).withAlpha(pressed ? 0.50f : hovered ? 0.34f : 0.16f));
                g.drawEllipse(x - ringR, y - ringR, ringR * 2.0f, ringR * 2.0f, pressed ? 2.4f : 1.6f);
                if (intensity > 0.01f)
                {
                    g.setColour(arcaneCyan.withAlpha(juce::jmin(0.32f, (hovered ? 0.26f : 0.14f) * intensity)));
                    g.fillEllipse(x - 7.0f, y - 7.0f, 14.0f, 14.0f);
                }

                static constexpr std::array<PixelPaletteEntry, 9> kWizPtrPal {{
                    { 'k', 0xff110c18 },
                    { 'w', 0xffffffff },
                    { 'c', 0xff52f2ff },
                    { 'C', 0xff2bb8e8 },
                    { 'p', 0xff9f78ff },
                    { 'P', 0xffcbb2ff },
                    { 'v', 0xff4f2b91 },
                    { 'y', 0xffffdf59 },
                    { 'Y', 0xffb8861e },
                }};
                static constexpr std::array<const char*, 17> kWizPtr {{
                    "kk................",
                    "kwkk..............",
                    "kcwckk............",
                    "kCwwcckk..........",
                    "kCCwwwcckk........",
                    ".kCCcwwccPk.......",
                    "..kCccyyPPk.......",
                    "...kkcyYpyk.......",
                    ".....kykPyPk......",
                    "......k.kPpvk.....",
                    ".........kPpvk....",
                    "..........kPpvk...",
                    "...........kPpvk..",
                    "............kypvk.",
                    ".............kyyvk",
                    "..............kYvk",
                    "...............kk.",
                }};
                drawPixelSprite(g, kWizPtr, kWizPtrPal, x, y, px, 1.0f);

                // Twinkling enchanted star sparks around the crystal tip
                if (intensity > 0.01f || hovered || pressed)
                {
                    const float orbit = t * (hovered ? 4.4f : 2.6f);
                    const float s1 = (pressed ? 6.5f : hovered ? 5.2f : 3.8f) * (0.75f + 0.25f * std::sin(t * 7.0f));
                    drawPixelSpark(g, x + std::cos(orbit) * 10.5f, y + std::sin(orbit) * 10.5f, s1, arcaneCyan);
                    if (hovered || pressed)
                        drawPixelSpark(g, x + 22.0f + std::sin(t * 5.0f) * 3.0f, y + 7.0f + std::cos(t * 4.5f) * 3.0f,
                                       4.2f, arcaneGold);
                }
            }
            else
            {
                const juce::Colour goblinLime(0xff7cff3b);
                const juce::Colour goblinGold(0xffffd847);

                // Toxic slime pulse ring around the claw tip
                const float ringR = pressed ? 14.5f : hovered ? 11.5f : 7.5f;
                g.setColour((pressed ? goblinGold : goblinLime).withAlpha(pressed ? 0.52f : hovered ? 0.34f : 0.16f));
                g.drawEllipse(x - ringR, y - ringR, ringR * 2.0f, ringR * 2.0f, pressed ? 2.5f : 1.7f);

                static constexpr std::array<PixelPaletteEntry, 7> kGobPtrPal {{
                    { 'k', 0xff110c18 },
                    { 'G', 0xff82f04a },
                    { 'g', 0xff49b035 },
                    { 'd', 0xff266b1f },
                    { 'L', 0xffc8ff4d },
                    { 'w', 0xfffaf6e6 },
                    { 'y', 0xffffd847 },
                }};
                static constexpr std::array<const char*, 18> kGobPtr {{
                    "kk..............",
                    "kwkk............",
                    "kLwGkk..........",
                    "kGLwGGkk........",
                    "kGGLGGGGkk......",
                    "kGGGLGGGGGkk....",
                    "kGgGGGLGGGGGkk..",
                    "kGgGGGGGGGGgGkk.",
                    "kGggGGGGGGggLgk.",
                    "kGggGGgGGGggk...",
                    "kdgGGGkGgygk....",
                    "kddGGk.kgygk....",
                    "kddkk..kGgdk....",
                    "kkk.....kGgdk...",
                    "........kGddk...",
                    ".........kLgk...",
                    ".........kddk...",
                    "..........kk....",
                }};
                drawPixelSprite(g, kGobPtr, kGobPtrPal, x, y, px, 1.0f);

                // Animated dripping slime droplet hanging off the goblin claw barb
                if (intensity > 0.01f || hovered || pressed)
                {
                    const float drip = std::fmod(t * (hovered ? 1.4f : 0.85f), 1.0f);
                    const float dy = y + 34.0f + drip * 9.0f;
                    const float alpha = 1.0f - drip * 0.75f;
                    g.setColour(kBack.withAlpha(alpha * 0.85f));
                    g.fillEllipse(x + 18.0f, dy - 1.0f, 6.0f, 7.0f);
                    g.setColour(goblinLime.withAlpha(alpha));
                    g.fillEllipse(x + 19.0f, dy, 4.0f, 5.0f);
                    if (pressed)
                        drawPixelSpark(g, x, y, 6.0f, goblinGold);
                }
            }
            juce::ignoreUnused(leaf, prism);
        }
    }
}
