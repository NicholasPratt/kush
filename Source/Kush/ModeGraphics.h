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
                                        float kickPulse = 0.0f,
                                        float strokeWidth = 2.0f,
                                        float phaseSeed = 0.0f)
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

                    const Area pill = tile.withTrimmedLeft(144.0f).reduced(10.0f, 0.0f).withSizeKeepingCentre(134.0f, 36.0f);
                    g.setColour(selected ? modeAccent : modeAccent.withAlpha(0.28f));
                    g.fillRoundedRectangle(pill, 10.0f);
                    if (selected)
                        paintButtonSlime(g, pill, isWiz, modeAccent, audio.clock, juce::jmax(0.85f, intensity), audio.kickPulse, 11.0f, 3);
                    g.setColour(selected ? juce::Colour(0xff110b1c) : juce::Colour(0xffeae4f7));
                    g.setFont(juce::Font(juce::FontOptions(19.0f, juce::Font::bold)));
                    g.drawFittedText(isWiz ? "WIZARD" : "GOBLIN", pill.toNearestInt(), juce::Justification::centred, 1);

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
    }
}
