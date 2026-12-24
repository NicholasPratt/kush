#include "GrooveLibrary.h"
#include "Sounds.h"
#include <algorithm>
#include <cstring>
#include <string_view>

namespace Kush::Library
{
    namespace
    {
        using I = Idiom;

        // Curated genre sound & FX send palettes (all 8 tracks: Drums, Perc, Bass, Sub, Stab, Lead, Pad, Keys).
        // Every sound name matches an entry in Sounds.cpp verbatim.
        constexpr Kit kits[] {
            // 0: Roots & Steppers Dub (Sound System Dub Kit + Dub Sub + Skank Organ + King Tubby Dub Siren!)
            { { "Sound System Dub Kit", "Afro Perc Kit", "Dub Sub Pressure", "Concrete Sub",
                "Roots Skank Organ", "King Tubby Dub Siren", "Tubby Spring Wailer", "Reggae Bubble Organ" },
              { .28f, .35f, .05f, .00f, .52f, .62f, .60f, .48f },
              { .30f, .40f, .10f, .00f, .62f, .78f, .55f, .55f }, false },
            // 1: UK Dub & Jah Shaka Steppers
            { { "Sound System Dub Kit", "Warehouse Kit", "Dub Sub Pressure", "TX81Z Sub",
                "Dub Chord FM", "Jah Shaka Alarm", "Deep Warmth FM", "Reggae Bubble Organ" },
              { .26f, .30f, .04f, .00f, .56f, .68f, .58f, .44f },
              { .25f, .35f, .08f, .00f, .68f, .82f, .48f, .52f }, false },
            // 2: Digital Dancehall / Lickshot
            { { "Digital Dancehall Kit", "Afro Perc Kit", "Lately Bass", "808 Glide Sub",
                "Roots Skank Organ", "Lickshot Laser Siren", "Velvet DX Pad", "Steel Pan FM" },
              { .18f, .24f, .04f, .00f, .34f, .48f, .42f, .36f },
              { .18f, .28f, .06f, .00f, .46f, .72f, .28f, .42f }, false },
            // 3: Deep Medi Dubstep / Ambient Dub
            { { "Subterranean Kit", "Tight Kit", "Dub Sub Pressure", "Velvet Snap Wub",
                "Dub Techno Chord", "Space Echo Wailer", "Smoke Machine", "Dark Burial Vox" },
              { .30f, .38f, .06f, .00f, .58f, .68f, .66f, .58f },
              { .28f, .42f, .08f, .00f, .68f, .80f, .44f, .54f }, false },
            // 4: P-Funk & Boogie (Talkbox + Clavinet + Finger/FM Bass!)
            { { "Acoustic Kit", "Afro Perc Kit", "Funk Finger FM", "Phat Pulse Bass",
                "FM Clavinet", "Zapp Funk Talkbox", "Warm DX Strings", "DX7 E.Piano 1" },
              { .16f, .20f, .04f, .00f, .22f, .28f, .38f, .28f },
              { .06f, .12f, .00f, .00f, .18f, .24f, .12f, .16f }, false },
            // 5: Disco & Nu-Disco / Balearic
            { { "909 Club Kit", "Afro Perc Kit", "Finger Bass", "Solid Bass",
                "Disco String Stab", "Sparkly Tine EP", "Orchestral Strings", "Nylon Pluck" },
              { .18f, .22f, .04f, .00f, .32f, .30f, .48f, .32f },
              { .05f, .14f, .00f, .00f, .22f, .26f, .16f, .24f }, false },
            // 6: Italo Disco & Hi-NRG
            { { "Straight Electronic Kit", "909 Club Kit", "Phat Pulse Bass", "Saw Wall Bass",
                "House Pulse Stab", "Square Hero Lead", "Octave Ensemble", "Crystal Suitcase EP" },
              { .20f, .22f, .04f, .00f, .34f, .36f, .48f, .34f },
              { .06f, .12f, .00f, .00f, .26f, .36f, .18f, .24f }, false },
            // 7: French Touch (Hot Pants Break + French Robot Talkbox!)
            { { "Hot Pants Break", "909 Club Kit", "TX81Z Slap", "Concrete Sub",
                "Disco String Stab", "French Robot Talkbox", "Silk Machine", "DX7 E.Piano 1" },
              { .14f, .18f, .04f, .00f, .30f, .32f, .40f, .26f },
              { .08f, .14f, .00f, .00f, .24f, .28f, .14f, .18f }, true },
            // 8: Amapiano (Afro Perc + Authentic Amapiano Log Drum Pro + Lush Rhodes!)
            { { "Afro Perc Kit", "Tight Kit", "Amapiano Log Drum Pro", "Dub Sub Pressure",
                "Velvet DX Rhodes", "Singing FM Lead", "Deep Warmth FM", "Sparkly Tine EP" },
              { .14f, .22f, .06f, .00f, .38f, .36f, .52f, .42f },
              { .08f, .16f, .06f, .00f, .26f, .30f, .18f, .26f }, false },
            // 9: Afrobeat / Afrobeats / UK Funky
            { { "Afro Perc Kit", "Acoustic Kit", "Funk Finger FM", "TX81Z Sub",
                "Bamboo Marimba", "Poly FM Brass", "Warm DX Strings", "Gospel House Organ" },
              { .16f, .22f, .04f, .00f, .28f, .34f, .42f, .30f },
              { .08f, .16f, .00f, .00f, .26f, .22f, .14f, .20f }, false },
            // 10: Gqom / Kwaito / Baile Funk / Reggaeton
            { { "Afro Perc Kit", "Digital Dancehall Kit", "808 Distorted Knock", "808 Glide Sub",
                "Kwaito Organ", "Sound System Airhorn", "Smoke Machine", "Steel Pan FM" },
              { .18f, .24f, .04f, .00f, .34f, .42f, .44f, .32f },
              { .12f, .22f, .04f, .00f, .34f, .48f, .20f, .28f }, false },
            // 11: Berlin School / Kosmische / Synthwave / Outrun
            { { "Straight Electronic Kit", "Tight Kit", "Phat Pulse Bass", "Concrete Sub",
                "Pulse Sequence", "Anthem Lead", "Ensemble Strings", "DX7 E.Piano 1" },
              { .24f, .24f, .06f, .00f, .36f, .42f, .56f, .40f },
              { .12f, .18f, .10f, .00f, .42f, .46f, .26f, .32f }, false },
            // 12: Vaporwave & Chillwave (Dusty Funky Drummer Break + Vaporwave Tape EP!)
            { { "Funky Drummer Break", "Tight Kit", "Tunnel Bass", "Dub Sub Pressure",
                "Vaporwave Tape EP", "Dream Bell EP", "Cathedral Dream Choir", "Dusty Vinyl Rhodes" },
              { .32f, .36f, .10f, .00f, .58f, .56f, .72f, .60f },
              { .18f, .26f, .08f, .00f, .48f, .52f, .36f, .42f }, true },
            // 13: Chiptune / 8-Bit (NES Pulse Arp + Game Boy + SAM 8-Bit Speech!)
            { { "Chrome Insects", "Tight Kit", "8-Bit Square Bass", "Rubber Square Bass",
                "Game Boy 25% Lead", "NES Pulse Arp", "Machine Pad", "SAM 8-Bit Speech" },
              { .10f, .12f, .02f, .00f, .18f, .22f, .30f, .20f },
              { .06f, .10f, .00f, .00f, .22f, .28f, .14f, .24f }, false },
            // 14: Wave, Post-Punk & Darkwave
            { { "Warehouse Kit", "Tight Kit", "Solid Bass", "Concrete Sub",
                "Clockwork FM Seq", "Pulse Lead", "Frozen Ensemble", "Crystal Chimes" },
              { .28f, .28f, .06f, .00f, .40f, .44f, .60f, .44f },
              { .12f, .18f, .06f, .00f, .34f, .40f, .26f, .34f }, false },
            // 15: EBM, Industrial & New Beat (Acid 303 Chug + Kraftwerk Robot Vox!)
            { { "Warehouse Kit", "Chrome Insects", "New Beat Acid Chug", "Berlin FM Sub",
                "Metallic Tech Stab", "Kraftwerk Robot Vox", "Smoke Machine", "Acid Step FM" },
              { .22f, .24f, .04f, .00f, .36f, .42f, .48f, .30f },
              { .10f, .18f, .04f, .00f, .32f, .44f, .20f, .28f }, false },
            // 16: Boom Bap, Lo-Fi Hip Hop & Neo-Soul (Funky Drummer Break + Dusty Vinyl Rhodes!)
            { { "Funky Drummer Break", "Boom Bap Dusty Kit", "Finger Bass", "Dub Sub Pressure",
                "Dusty Vinyl Rhodes", "Lo-Fi Tape Keys", "Velvet DX Pad", "Upright Piano" },
              { .18f, .20f, .04f, .00f, .34f, .36f, .48f, .38f },
              { .06f, .12f, .00f, .00f, .24f, .30f, .16f, .22f }, true },
            // 17: G-Funk & Golden Era Hip Hop (Apache Break + Zapp Talkbox / Whistle!)
            { { "Apache Break", "808 Sub Kit", "Wide Pulse Bass", "Miami 808 Boom",
                "FM Clavinet", "Singing FM Lead", "Warm DX Strings", "Zapp Funk Talkbox" },
              { .16f, .18f, .04f, .00f, .26f, .34f, .44f, .28f },
              { .06f, .10f, .00f, .00f, .18f, .28f, .14f, .20f }, true },
            // 18: Trip Hop (Funky Drummer Break + Dark Burial Vox + Strings!)
            { { "Funky Drummer Break", "Subterranean Kit", "Dub Sub Pressure", "Concrete Sub",
                "Lo-Fi Tape Keys", "Dark Burial Vox", "Orchestral Strings", "Tubular Bells DX" },
              { .28f, .34f, .06f, .00f, .46f, .54f, .64f, .50f },
              { .16f, .24f, .04f, .00f, .42f, .52f, .28f, .38f }, true },
            // 19: Trap, UK/NY Drill & Rage (808 Sub Kit + 808 Glide Sub + Dark Choir/Bells!)
            { { "808 Sub Kit", "Tight Kit", "808 Glide Sub", "808 Distorted Knock",
                "Upright Piano", "Tubular Bells DX", "Cathedral Dream Choir", "Orchestral Strings" },
              { .14f, .18f, .02f, .00f, .38f, .42f, .56f, .44f },
              { .06f, .12f, .00f, .00f, .26f, .36f, .20f, .28f }, false },
            // 20: Drift Phonk / Memphis / Miami Bass (808 Cowbell + Distorted 808 Knock!)
            { { "808 Sub Kit", "Subterranean Kit", "808 Distorted Knock", "Miami 808 Boom",
                "Warehouse FM Chord", "Lately Lead", "Dark Burial Vox", "SAM 8-Bit Speech" },
              { .16f, .20f, .02f, .00f, .32f, .34f, .46f, .30f },
              { .08f, .14f, .00f, .00f, .24f, .30f, .18f, .28f }, false },
            // 21: Acid House & Acid Techno (909 Club Kit + Authentic TB-303 Squelch!)
            { { "909 Club Kit", "808 Sub Kit", "Acid 303 Squelch", "303 Sub Slide",
                "Rave Chord Stab", "TB-303 Hollow Square", "Smoke Machine", "M1 House Organ" },
              { .14f, .18f, .06f, .00f, .34f, .30f, .48f, .28f },
              { .08f, .14f, .18f, .00f, .32f, .36f, .20f, .24f }, false },
            // 22: Chicago, Deep, Garage & Soulful House (909 + Lately Bass + M1 Organ + Rhodes!)
            { { "909 Club Kit", "Afro Perc Kit", "Lately Bass", "TX81Z Sub",
                "M1 House Organ", "Gospel House Organ", "Velvet DX Pad", "DX7 E.Piano 1" },
              { .16f, .22f, .04f, .00f, .36f, .34f, .50f, .38f },
              { .08f, .16f, .04f, .00f, .30f, .28f, .18f, .26f }, false },
            // 23: Stutter House / Fred Again / Slap House (909 + Stutter Vocal Chops!)
            { { "909 Club Kit", "Tight Kit", "Solid Bass", "808 Glide Sub",
                "Upright Piano", "Stutter Vocal Chops", "Hyper Pad", "Sparkly Tine EP" },
              { .16f, .22f, .04f, .00f, .38f, .44f, .54f, .40f },
              { .08f, .16f, .04f, .00f, .28f, .44f, .20f, .26f }, false },
            // 24: Detroit Techno & Melodic Techno (909 + Detroit Chord + Cathedral Choir!)
            { { "909 Club Kit", "Warehouse Kit", "Berlin FM Sub", "Concrete Sub",
                "Detroit Chord FM", "Saw Pluck", "Cathedral Dream Choir", "Crystal Cloud Pad" },
              { .20f, .24f, .04f, .00f, .44f, .42f, .60f, .46f },
              { .10f, .18f, .06f, .00f, .44f, .48f, .28f, .36f }, false },
            // 25: Dub Techno (Basic Channel: Deep Sub + Echoing Dub Techno Chords!)
            { { "Subterranean Kit", "Tight Kit", "Dub Sub Pressure", "Concrete Sub",
                "Dub Techno Chord", "Dub Chord FM", "Deep Warmth FM", "Space Echo Wailer" },
              { .26f, .36f, .04f, .00f, .68f, .62f, .66f, .60f },
              { .18f, .38f, .08f, .00f, .82f, .76f, .42f, .72f }, false },
            // 26: Hard Techno / Neo-Rave / Industrial / Schranz (Acid Scream + Hoover!)
            { { "Gabber Overdrive Kit", "Warehouse Kit", "Acid Techno Scream", "Concrete Sub",
                "Rave Chord Stab", "Mentasm Hoover", "Smoke Machine", "Rave Klaxon Siren" },
              { .18f, .22f, .06f, .00f, .38f, .36f, .46f, .38f },
              { .08f, .14f, .14f, .00f, .34f, .32f, .20f, .42f }, false },
            // 27: Goa & Psytrance (Goa 303 Spiral + Psy Acid Zap!)
            { { "909 Club Kit", "Chrome Insects", "Psy Acid Zap", "Concrete Sub",
                "Clockwork FM Seq", "Goa 303 Spiral", "Aurora Saws", "Acid Step FM" },
              { .14f, .18f, .06f, .00f, .32f, .38f, .52f, .34f },
              { .06f, .14f, .10f, .00f, .36f, .52f, .24f, .38f }, false },
            // 28: Uplifting / Progressive Trance / Hardstyle / Happy Hardcore (Super Saw + Angelic Choir!)
            { { "Rave Kit", "909 Club Kit", "Saw Wall Bass", "TX81Z Sub",
                "Euphoric Chord", "Trance Lead", "Angelic Trance Choir", "Upright Piano" },
              { .18f, .20f, .04f, .00f, .42f, .44f, .62f, .38f },
              { .06f, .12f, .04f, .00f, .34f, .46f, .24f, .28f }, false },
            // 29: Breakbeat Hardcore & Gabber (Amen Break + Mentasm Hoover + Rave Chord Stab!)
            { { "Amen Break", "Gabber Overdrive Kit", "808 Distorted Knock", "Concrete Sub",
                "Rave Chord Stab", "Gabber Screaming Hoover", "Hyper Pad", "House Piano Stab" },
              { .16f, .18f, .04f, .00f, .34f, .32f, .46f, .30f },
              { .08f, .14f, .04f, .00f, .28f, .30f, .18f, .24f }, true },
            // 30: UK Garage 2-Step & Speed Garage (Think Break + Garage Rubber + UKG Pitched Vox!)
            { { "Think Break", "Tight Kit", "Garage Rubber", "Dub Sub Pressure",
                "UKG Chord Stab", "UKG Pitched Vox", "Velvet DX Pad", "Garage B3 Organ" },
              { .16f, .20f, .04f, .00f, .32f, .38f, .46f, .30f },
              { .08f, .14f, .04f, .00f, .28f, .36f, .18f, .22f }, true },
            // 31: Grime (Eski Grime Pluck + 808 Sub + Lickshot Siren!)
            { { "808 Sub Kit", "Digital Dancehall Kit", "808 Glide Sub", "TX81Z Sub",
                "Eski Grime Pluck", "Grime Ice Square", "Dark Burial Vox", "Lickshot Laser Siren" },
              { .14f, .18f, .02f, .00f, .28f, .28f, .42f, .36f },
              { .06f, .12f, .00f, .00f, .24f, .28f, .18f, .48f }, false },
            // 32: Heavy Dubstep / Bassline / Color Bass (Wub + Donk FM + Neuro Reese!)
            { { "Warehouse Kit", "Rave Kit", "Velvet Snap Wub", "808 Distorted Knock",
                "Rave Chord Stab", "Donk FM", "Hyper Pad", "UKG Pitched Vox" },
              { .16f, .20f, .04f, .00f, .34f, .32f, .48f, .34f },
              { .08f, .14f, .04f, .00f, .26f, .32f, .20f, .32f }, false },
            // 33: Jungle & Ragga Jungle (REAL AMEN BREAK + Jungle Reese + Dub Siren + Rave Stabs!)
            { { "Amen Break", "Jungle Break Kit", "Jungle Classic Reese", "Dub Sub Pressure",
                "Rave Chord Stab", "King Tubby Dub Siren", "Ensemble Strings", "Roots Skank Organ" },
              { .18f, .22f, .04f, .00f, .36f, .52f, .54f, .36f },
              { .10f, .18f, .04f, .00f, .36f, .68f, .24f, .42f }, true },
            // 34: Atmospheric Jungle & Liquid DnB (REAL THINK BREAK + Liquid Reese + UKG Vox + Rhodes!)
            { { "Think Break", "Jungle Break Kit", "Liquid Warm Reese", "Dub Sub Pressure",
                "Crystal Suitcase EP", "UKG Pitched Vox", "Silk Machine", "Sparkly Tine EP" },
              { .18f, .24f, .04f, .00f, .44f, .48f, .62f, .46f },
              { .08f, .18f, .04f, .00f, .34f, .46f, .26f, .34f }, true },
            // 35: Techstep, Neurofunk & Jump Up DnB (REAL TECH BREAK + Neuro Reese!)
            { { "Tech Break", "Jungle Break Kit", "Neuro Reese", "808 Distorted Knock",
                "Metallic Tech Stab", "Donk FM", "Smoke Machine", "Lickshot Laser Siren" },
              { .14f, .18f, .04f, .00f, .32f, .34f, .46f, .32f },
              { .06f, .12f, .04f, .00f, .28f, .34f, .18f, .38f }, true },
            // 36: Breakcore (REAL AMEN BREAK + Gabber Kit + Acid Scream + NES Arp!)
            { { "Amen Break", "Gabber Overdrive Kit", "Acid Techno Scream", "808 Distorted Knock",
                "Rave Chord Stab", "NES Pulse Arp", "Frozen Ensemble", "Rave Klaxon Siren" },
              { .14f, .18f, .04f, .00f, .28f, .32f, .44f, .30f },
              { .10f, .16f, .06f, .00f, .26f, .36f, .18f, .36f }, true },
            // 37: Electro 808 / Freestyle / Jersey / Baltimore / Footwork (808 + Jersey Vox Chop!)
            { { "808 Sub Kit", "Apache Break", "Electro 303 Funk", "Miami 808 Boom",
                "House Piano Stab", "Jersey Club Vox Chop", "PWM Pad", "Kraftwerk Robot Vox" },
              { .14f, .18f, .04f, .00f, .30f, .34f, .42f, .30f },
              { .06f, .12f, .00f, .00f, .24f, .30f, .16f, .26f }, false },
            // 38: Hyperpop / Digicore / Wave / Hardwave (Supersaws + Vocal Chops + 808!)
            { { "808 Sub Kit", "Chrome Insects", "808 Distorted Knock", "Saw Wall Bass",
                "Euphoric Chord", "Stutter Vocal Chops", "Aurora Saws", "Glass Bell Lead" },
              { .18f, .22f, .04f, .00f, .40f, .46f, .58f, .42f },
              { .08f, .14f, .04f, .00f, .30f, .42f, .22f, .32f }, false },
            // 39: Acid Jazz, Jazz House, Bossa, Organic & Broken Beat (Hot Pants Break + Nylon/Rhodes!)
            { { "Hot Pants Break", "Afro Perc Kit", "Finger Bass", "TX81Z Sub",
                "Velvet DX Rhodes", "Nylon Pluck", "Orchestral Strings", "Upright Piano" },
              { .18f, .22f, .04f, .00f, .36f, .38f, .52f, .40f },
              { .06f, .14f, .00f, .00f, .22f, .28f, .16f, .22f }, true },
            // 40: Big Beat & Nu Skool Breaks (REAL APACHE BREAK + Big Beat Acid Riff!)
            { { "Apache Break", "Rave Kit", "Big Beat Acid Riff", "Concrete Sub",
                "Rave Chord Stab", "Mentasm Hoover", "Smoke Machine", "FM Clavinet" },
              { .16f, .18f, .04f, .00f, .30f, .32f, .42f, .26f },
              { .08f, .14f, .08f, .00f, .26f, .32f, .16f, .22f }, true }
        };

        // Scale indices (Scales::all): 0=Major, 1=Minor, 2=HarmMinor, 5=MinPent, 6=Blues, 7=Dorian, 8=Phrygian, 10=Mixolydian
        constexpr Style styles[] {
            // === 0: Dub & Sound System ===
            { "Roots Dub",           "SIREN",  74, 18,  9, 1, I::Dub,       0, "8","8","02468ace","6e","3b","068be","26ae","0","004305","0053" },
            { "Steppers Dub",        "SIREN", 138,  8,  7, 1, I::Dub,       0, "048c","8","02468ace","26ae","37bf","0368be","26ae","0","004053","0035" },
            { "UK Dub",              "SIREN", 134, 10,  2, 1, I::Dub,       1, "048c","8","0268ae","6e","137bf","068a","3b","0","00403","0053" },
            { "Digital Dancehall",   "LASER",  96, 12,  5, 1, I::Dub,       2, "068e","4c","02468ace","e","37bf","0368be","26ae","8","004372","0034" },
            { "Modern Dancehall",    "RIDDIM",102, 14,  0, 1, I::Dub,       2, "036a","6e","02468ace","e","36be","036ae","26ae","0","00426","0534" },
            { "Rockers Dub",         "ORGAN",  78, 20,  4, 1, I::Dub,       0, "028a","8","02468ace","6e","37b","0268ace","26ae","8","024305","0034" },
            { "Ambient Dub",         "ECHO",   84, 16,  9, 7, I::Dub,       3, "08","8","26ae","","7d","06b","3b","0","0042","0053" },
            { "Deep Medi Dubstep",   "SUB",   140, 18,  5, 8, I::Dub,       3, "06b","8","0268ae","","37d","06b","3b","0","00104","0016" },

            // === 1: Funk, Disco & Boogie ===
            { "P-Funk",              "TALK",  102, 37,  4, 7, I::FunkDisco, 4, "038ab","4c","02468ace","","59d","03589be","36be","358bd","0740326","0034" },
            { "Disco",               "STR",   120, 10,  9, 7, I::FunkDisco, 5, "048c","4c","014589cd","26ae","37bf","0234678abcef","36be","267abe","07470727","0354" },
            { "Boogie",              "FM",    111, 28,  5, 7, I::FunkDisco, 4, "0368b","4c","024679ace","f","3ad","035689be","26b","369bd","00742407","0353" },
            { "Italo Disco",         "80S",   118,  0,  9, 1, I::FunkDisco, 6, "048c","4c","048c","26ae","7f","02468ace","26ae","024689ce","07070707","0536" },
            { "Hi-NRG",              "PUMP",  134,  0,  0, 1, I::FunkDisco, 6, "048c","4c","014589cd","26ae","37bf","0234678abcef","26ae","024678acef","07040727","0564" },
            { "Electro Funk",        "808",   114, 22,  2, 7, I::FunkDisco, 4, "0368a","4c","02368abe","e","79d","03679ad","37ae","2369bd","0073426","0034" },
            { "French Touch",        "BREAK", 124, 14,  7, 7, I::FunkDisco, 7, "048c","4c","048c","26ae","57df","0368be","0368be","36be","070427","0253" },
            { "Nu-Disco / Balearic", "PLUCK", 112, 12,  0, 0, I::FunkDisco, 5, "048c","4c","02468ace","e","36bd","0278be","07b","2469e","024074","0343" },

            // === 2: Afro, Latin & Global ===
            { "Afrobeat",            "PERC",  114, 24,  2, 7, I::FunkDisco, 9, "036a","4c","02468ace","e","1369bde","0368be","269e","269bd","004274","0034" },
            { "Afrobeats",           "LOG",   104, 18,  0, 0, I::Amapiano,  9, "036a","6e","02468ace","","369be","036ae","036b","269e","024574","0534" },
            { "Amapiano",            "LOG",   113, 24,  5, 7, I::Amapiano,  8, "048c","4c","0123456789abcdef","26ae","3679bde","0369bde","036b","369be","0047024","0352" },
            { "Gqom",                "DARK",  126,  6,  4, 8, I::TechnoClub,10,"069","c","26ae","","0369be","069","3b","369","0010","0001" },
            { "Kwaito",              "ORGAN", 105, 19,  7, 1, I::Amapiano, 10, "048c","4c","02468ace","26ae","36be","036abe","36ae","36abe","000427","0034" },
            { "Reggaeton / Dembow",  "DEMBOW", 96,  6,  9, 1, I::TrapDrill,10, "048c","36be","02468ace","","36be","036ae","26ae","269be","00436","0534" },
            { "Baile Funk",          "808",   130,  8,  4, 8, I::TechnoClub,10,"036a","36be","02468ace","","0369be","036a","3b","36be","00104","0001" },
            { "UK Funky",            "PERC",  129, 26,  9, 7, I::Amapiano,  9, "048c","36b","0268ae","e","1369bde","0369be","36be","3679bd","004207","0035" },

            // === 3: Cosmic, Synth & Retro ===
            { "Berlin School",       "SEQ",   106,  0,  9, 1, I::TranceRave,11,"08","","02468ace","","6e","02468ace","0","0123456789abcdef","02474204","0053" },
            { "Kosmische / Motorik", "PULSE", 116,  0,  2,10, I::TranceRave,11,"048c","4c","02468ace","","37bf","02468ace","08","02579ce","00420464","0033" },
            { "Synthwave",           "80S",   108,  0,  9, 1, I::TranceRave,11,"048c","4c","02468ace","6e","3bf","02468ace","08","02479ce","00475420","0534" },
            { "Outrun",              "SAW",   122,  0,  2, 1, I::TranceRave,11,"048c","4c","0123456789abcdef","26ae","7f","02468ace","26ae","024689ce","07074757","0564" },
            { "Synthpop",            "FM",    122,  0,  0, 0, I::FunkDisco,11, "048ac","4c","02468ace","e","3b","0268ace","29","024789ce","04072406","0534" },
            { "Vaporwave",           "LOFI",   84, 34,  5, 0, I::JazzSoul, 12, "06a","4c","02468ace","","3ae","06a","08","269d","024642","0523" },
            { "Chiptune / 8-Bit",    "CHIP",  136,  0,  0, 0, I::Chiptune, 13, "048ac","4c","02468ace","e","37bf","02468ace","26ae","0124678ace","02474205","0345" },
            { "Chillwave / Downtempo","LOFI",  92, 32,  7, 7, I::JazzSoul, 12, "079","4c","0268ace","","3ae","039e","6d","27b","0243","0523" },

            // === 4: Wave & Industrial ===
            { "Post-Punk",           "BASS",  146,  0,  4, 1, I::TechnoClub,14,"028ac","4c","02468ace","","367e","024678ace","49","02689d","00420653","0035" },
            { "New Wave",            "SYNTH", 136,  0,  9, 1, I::FunkDisco,14, "048ac","4c","02468ace","e","37bf","024679ace","06b","02478be","00407243","0534" },
            { "Cold Wave",           "ICE",   126,  0,  2, 1, I::TechnoClub,14,"048c","4c","02468ace","","7e","02468ace","08","0478bc","00047064","0503" },
            { "Minimal Wave",        "MONO",  118,  0,  9, 1, I::TechnoClub,14,"08a","4c","026ae","","3b","02468ace","2a","02469ce","00420067","0066" },
            { "Darkwave",            "STR",   120,  4,  4, 2, I::TechnoClub,14,"048ac","4c","02468ace","6e","3bf","02468ace","06c","0278ae","07040536","0564" },
            { "EBM",                 "ROBOT", 128,  0,  2, 8, I::TechnoClub,15,"048c","4c","0268ace","6e","3bf","0123456789abcdef","4c","0278af","00070043","0006" },
            { "Industrial",          "CLANG", 116,  0,  4, 8, I::TechnoClub,15,"0358ac","4bc","025689cd","","1369ef","0358ad","37c","025acf","001046","0016" },
            { "New Beat",            "303",   108,  8,  9, 8, I::Acid,     15, "048c","4c","048c","26ae","3ad","0368be","07c","0368be","000461","0063" },

            // === 5: Hip Hop, Boom Bap & Lo-Fi ===
            { "Boom Bap",            "BREAK",  90, 46,  9, 7, I::JazzSoul, 16, "068b","4c","02468ace","","37af","068be","06b","36ae","00462","0053" },
            { "Lo-Fi Hip Hop",       "LOFI",   82, 52,  5, 7, I::JazzSoul, 16, "059b","4c","02468ace","","36a","059b","06b","269d","02464","0352" },
            { "G-Funk",              "TALK",   94, 32,  7, 1, I::FunkDisco,17, "038a","4c","02468ace","e","6bf","0368ae","29c","0279be","074302","0034" },
            { "Trip Hop",            "BREAK",  78, 39,  4, 1, I::JazzSoul, 18, "06a","4c","02467ace","","39f","07a","1b","268d","03064","0054" },
            { "Golden Era Hip Hop",  "BREAK",  96, 28,  2, 1, I::JazzSoul, 17, "037a","4c","02468ace","","6f","037a","29","369e","0043","0034" },
            { "Miami Bass",          "808",   130,  8,  0, 1, I::TrapDrill,20, "0368be","4c","02468ace","e","37bf","0368be","4c","36be","007040","0004" },
            { "Neo-Soul / J Dilla",  "SWING",  86, 56,  5, 7, I::JazzSoul, 16, "059b","4c","024579ce","","36a","039be","05b","037ad","02634","0352" },
            { "Drift Phonk",         "COWBL", 142,  6,  4, 8, I::Chiptune, 20, "06ae","8","024678acdef","6","0369ce","06ae","08","03689be","001046","0001" },

            // === 6: Trap, Drill & Modern Rap ===
            { "Atlanta Trap",        "808",   138,  0,  9, 1, I::TrapDrill,19, "06be","8","024678acdef","6","3ad","06be","0b","03689e","0006","0056" },
            { "UK Drill",            "808",   142, 12,  4, 8, I::TrapDrill,19, "07ad","8e","0369cdef","","26b","07abd","08","037acf","00617","0016" },
            { "NY Drill",            "808",   144, 10,  2, 8, I::TrapDrill,19, "06ad","8e","0369bcdef","","26b","06abd","08","0369cf","00176","0016" },
            { "Rage / Opium",        "SAW",   148,  0,  7, 1, I::TrapDrill,38, "046ae","8","0124678acdef","6","3ad","046ae","06a","0368ae","00467","0564" },
            { "Cloud Rap",           "CHOIR", 128,  8,  5, 1, I::TrapDrill,19, "06a","8","02468ace","","7d","06a","08","26ae","02462","0534" },
            { "Memphis Phonk",       "808",   146, 12,  9, 8, I::Chiptune, 20, "036ae","8","02468acef","","0369ce","036ae","08","03689be","001046","0001" },
            { "Southern Crunk",      "808",    86, 10,  0, 1, I::TrapDrill,20, "0368a","4c","02468ace","","37bf","0368a","048c","02468a","00043","0001" },
            { "IDM / Glitch",        "GLITCH",126,  9,  2, 1, I::Chiptune, 13, "059e","4bd","01368acf","7","25ade","0359bcf","29e","013579ae","02614357","0426" },

            // === 7: House & Modern Club ===
            { "Chicago House",       "909",   122, 18,  9, 7, I::FunkDisco,22, "048c","4c","014589cd","26ae","37af","236abe","26ae","0267abe","004207","0034" },
            { "Acid House",          "303",   126, 14,  9, 1, I::Acid,     21, "048c","4c","048c","26ae","37bf","02356789bcef","2a","0379be","00720461","0003" },
            { "Deep House",          "RHODES",120, 32,  5, 7, I::JazzSoul, 22, "048c","4c","048c","26ae","369bf","0369be","269d","369d","024063","0523" },
            { "Garage House",        "ORGAN", 124, 42,  7, 7, I::JazzSoul, 22, "048c","4c","014589cd","26ae","37bf","03679be","36be","367abe","0047027","0354" },
            { "Stutter House",       "VOX",   128, 16,  0, 0, I::JazzSoul, 23, "048c","4c","048c","26ae","37bf","0368be","02368abe","02368abe","024754","0534" },
            { "Afro House",          "PERC",  122, 22,  2, 7, I::Amapiano,  9, "048c","4c","0123456789abcdef","26ae","1369bde","0369be","269d","369be","00426","0035" },
            { "Tech House",          "909",   126, 20,  9, 1, I::TechnoClub,22,"048c","4c","048c","26ae","37bf","0368be","2a","369be","004702","0034" },
            { "Bass / Slap House",   "SLAP",  126, 12,  5, 1, I::TechnoClub,23,"048c","4c","048c","26ae","37bf","0368be","26ae","269be","00436","0564" },

            // === 8: Detroit & Modern Techno ===
            { "Detroit Techno",      "909",   130, 10,  9, 7, I::TechnoClub,24,"048c","4c","02468ace","ae","369bf","03689be","36ae","03679ace","0240706","0356" },
            { "Dub Techno",          "ECHO",  122, 12,  5, 1, I::Dub,      25, "048c","c","048c","26ae","7d","06a","3b","69e","004","0003" },
            { "Melodic Techno",      "CHOIR", 126,  6,  2, 1, I::TranceRave,24,"048c","4c","02468ace","26ae","37bf","0368be","06b","02468ace","0246542","0564" },
            { "Acid Techno",         "303",   142,  0,  4, 8, I::Acid,     21, "048c","4c","014589cd","26ae","37bf","012356789abdef","2e","13679bde","00701460","0001" },
            { "Berlin Hypnotic",     "909",   134,  8,  9, 1, I::TechnoClub,24,"048c","c","0268ace","26ae","37ad","0369ce","3b","0369cf","00024","0004" },
            { "Hardgroove",          "TRIBAL",142, 22,  2, 7, I::TechnoClub,24,"048c","4c","0123456789abcdef","26ae","03679bde","236abe","36be","369be","004024","0034" },
            { "Hard Techno / Neo-Rave","HOOVER",148,0,  4, 8, I::TranceRave,26,"048c","4c","014589cd","26ae","37bf","26ae","26ae","0368be","00107","0016" },
            { "Industrial / Schranz","OVERDRV",152, 0,  4, 8, I::TechnoClub,26,"048c","34bc","0123456789abcdef","26ae","13679bdf","1235679abdef","26ae","257ade","000106","0001" },

            // === 9: Trance, Rave & Hardcore ===
            { "Goa Trance",          "303",   144,  0,  4, 8, I::Acid,     27, "048c","4c","014589cd","26ae","37bf","1235679abdef","26ae","0123456789abcdef","00140476","0016" },
            { "Psytrance",           "GALLOP",145,  0,  5, 8, I::TranceRave,27,"048c","4c","048c","26ae","37bf","1235679abdef","2a","1369bcf","00000004","0001" },
            { "Uplifting Trance",    "SAW",   138,  0,  9, 1, I::TranceRave,28,"048c","4c","048c","26ae","37bf","26ae","26ae","02468ace","0070","0536" },
            { "Progressive Trance",  "PLUCK", 132,  0,  2, 1, I::TranceRave,28,"048c","4c","02468ace","6e","37af","2367abe","36be","02568abe","004207","0523" },
            { "Breakbeat Hardcore",  "BREAK", 152, 10,  9, 1, I::Jungle,   29, "068a","4c","024678acef","e","37bf","0368ae","036abe","02679bde","000704","0536" },
            { "Happy Hardcore",      "PIANO", 172,  0,  0, 0, I::TranceRave,28,"048c","4c","014589cd","26ae","37bf","26ae","26ae","024678ace","0007","0345" },
            { "Hardstyle",           "SAW",   150,  0,  5, 1, I::TranceRave,26,"048c","4c","048c","26ae","7f","26ae","048c","02478ace","0007","0536" },
            { "Gabber / Makina",     "HOOVER",178,  0,  4, 8, I::TranceRave,29,"048c","4c","02468ace","26ae","37bf","048c","26ae","0368be","0001","0006" },

            // === 10: UK Sound System & Bass ===
            { "UK Garage 2-Step",    "VOX",   132, 44,  9, 7, I::JazzSoul, 30, "06b","4c","023679abe","e","37df","369be","36be","367ad","00472","0353" },
            { "Speed Garage",        "BREAK", 134, 37,  5, 1, I::JazzSoul, 30, "048c","4c","013589bd","26ae","7f","0369b","29","37ae","00640","0063" },
            { "Grime",               "ESKI",  140,  5,  4, 8, I::Chiptune, 31, "03a","58d","02468ace","","36af","03a","08","03679ac","006","0016" },
            { "Heavy Dubstep",       "WUB",   140,  8,  5, 8, I::TrapDrill,32, "06a","8","02468ace","26ae","37bf","0369be","08","0369b","00104","0016" },
            { "Bassline / 4x4",      "DONK",  136, 18,  9, 1, I::TechnoClub,32,"048c","4c","013589bd","26ae","37bf","0368be","26ae","369be","00472","0036" },
            { "Future Garage",       "VOX",   130, 38,  2, 1, I::JazzSoul,  3, "06b","4c","02689be","","37d","06b","29","369d","0243","0523" },
            { "Color Bass / Riddim", "WUB",   146,  4,  7, 0, I::TranceRave,32,"048c","8","02468ace","26ae","37bf","0268ae","048c","0369be","02475","0534" },
            { "Broken Beat",         "BREAK", 124, 41,  5, 7, I::JazzSoul, 39, "039b","5ce","02689de","","367ad","0359be","369d","03579bd","024063","0523" },

            // === 11: Jungle & Drum and Bass ===
            { "Jungle",              "AMEN",  164, 12,  9, 1, I::Jungle,   33, "02a","479cf","02689ade","e","36bd","0a","3b","0","04","0036" },
            { "Ragga Jungle",        "SIREN", 162, 18,  7, 1, I::Jungle,   33, "069a","47acdf","024689ae","e","37bf","06a","26ae","8","004","0003" },
            { "Atmospheric Jungle",  "THINK", 160, 14,  5, 7, I::Jungle,   34, "069a","47bc","024678ace","","3df","09","3b","0369de","04","0523" },
            { "Liquid DnB",          "VOX",   174,  5,  0, 7, I::Jungle,   34, "0a","4c","02468ace","e","37bf","06a","36be","267ad","024","0523" },
            { "Techstep",            "TECH",  172,  0,  4, 8, I::Jungle,   35, "0a","4c","0268ae","","37bd","07a","3b","03ae","006","0001" },
            { "Neurofunk",           "REESE", 174,  0,  2, 8, I::Jungle,   35, "0a","4c","02468acef","","37bde","0369ab","29","0359be","006104","0006" },
            { "Jump Up DnB",         "DONK",  176,  0,  9, 1, I::Jungle,   35, "0a","4c","02468ace","e","7f","036a","26ae","036abe","0074","0036" },
            { "Breakcore",           "AMEN",  190,  6,  4, 8, I::Jungle,   36, "0259be","3478bcdf","01246789acdef","","136abf","059be","36be","01367abdf","01064","0164" },

            // === 12: US Club & Pop-Electro ===
            { "Electro (808)",       "ROBOT", 128,  8,  9, 1, I::FunkDisco,37, "0368a","4c","02468ace","e","37bf","0368ab","37b","03679be","007402","0064" },
            { "Freestyle",           "808",   118, 16,  2, 1, I::FunkDisco,37, "0368bc","4c","02468ace","6e","369d","0368be","36be","23679ae","074207","0534" },
            { "Ghetto House",        "909",   140,  8,  9, 1, I::TechnoClub,21,"048c","4c","0123456789abcdef","26ae","36be","0368abe","36be","36be","000704","0003" },
            { "Baltimore Club",      "VOX",   130, 12,  5, 1, I::TechnoClub,37,"048be","4c","02468ace","","36be","048be","36be","368be","00074","0003" },
            { "Jersey Club",         "VOX",   138,  8,  7, 1, I::TechnoClub,37,"048be","4c","0268ae","","36bf","048be","48be","348be","00007","0004" },
            { "Chicago Footwork",    "808",   160, 62,  9, 1, I::TechnoClub,37,"036ab","8","023689acde","","369bf","036ab","38b","0369b","00047","0006" },
            { "Hyperpop / Digicore", "VOX",   154,  4,  0, 0, I::TranceRave,38,"036ae","4c","0124678acdef","e","37bf","036ae","036a","02468ace","024754","0534" },
            { "Wave / Hardwave",     "REESE", 142,  0,  4, 1, I::TranceRave,38,"06a","8","02468ace","e","37bf","06a","08","02468ace","046520","0564" },

            // === 13: Jazz, Soul & Organic ===
            { "Acid Jazz",           "BREAK", 106, 36,  2, 7, I::JazzSoul, 39, "036a","4c","02468ace","e","369be","0368be","269d","269be","024674","0352" },
            { "Jazz House",          "PIANO", 122, 34,  5, 7, I::JazzSoul, 39, "048c","4c","02468ace","26ae","369be","0369be","269d","369be","02463","0523" },
            { "Bossa Electronica",   "NYLON", 118, 16,  0, 0, I::JazzSoul, 39, "036a","36ac","02468ace","","036ac","036ae","036ac","269d","024652","0523" },
            { "Samba / Latin House", "PERC",  124, 18,  7, 0, I::FunkDisco, 9, "048c","36be","0123456789abcdef","26ae","0369bde","0369be","269e","269be","024574","0345" },
            { "Neo-Classical Electro","PIANO",112,  0,  9, 1, I::JazzSoul, 39, "08","8","02468ace","","6e","08","048c","02468ace","02476420","0534" },
            { "Organic House",       "WOOD",  118, 22,  2, 7, I::Amapiano,  9, "048c","4c","02468ace","e","1369bde","069e","26b","269e","02464","0035" },
            { "Big Beat / Breaks",   "APACH", 126, 20,  9, 1, I::Jungle,   40, "06ab","4c","02468ace","e","379e","06ab","37b","0269bd","00046","0036" },
            { "Nu Skool Breaks",     "BREAK", 134, 22,  4, 1, I::Jungle,   40, "069b","4c","023689ace","e","37ad","0369b","29e","0379be","04067","0003" }
        };
        static_assert(std::size(styles) == styleCount);

        // Culturally evocative 8x8 preset names per lineage family
        constexpr const char* lineageAdj[familyCount][8] {
            { "King's",   "Yard",     "Zion",     "Channel",  "Tubby's",  "Tape",     "Spring",   "Pressure" }, // 0 Dub
            { "Velvet",   "Mirror",   "Boogie",   "Golden",   "Cosmic",   "Slap",     "Roller",   "Solar" },    // 1 Funk/Disco
            { "Soweto",   "Lagos",    "Durban",   "Jozi",     "Rio",      "Havana",   "Accra",    "Afro" },     // 2 Afro/Latin
            { "Neon",     "Analog",   "VHS",      "Arcade",   "Lunar",    "Chrome",   "Sunset",   "Starlight" },// 3 Cosmic/Retro
            { "Concrete", "Iron",     "Frost",    "Shadow",   "Factory",  "Berlin",   "Cold",     "Obsidian" }, // 4 Wave/Ind
            { "Dusty",    "Crate",    "MPC",      "Compton",  "Bristol",  "Cassette", "Smoked",   "Vinyl" },    // 5 Hip Hop/LoFi
            { "Midnight", "Phantom",  "Brixton",  "Brooklyn", "Opium",    "Ghost",    "Memphis",  "808" },      // 6 Trap/Drill
            { "Chicago",  "Paradise", "Warehouse","Velour",   "Stutter",  "Acid",     "Deep",     "Sunday" },   // 7 House
            { "Bellevue", "Tresor",   "Maurizio", "Subway",   "Afterlife","Kinetic",  "Hypnotic", "Motor" },    // 8 Techno
            { "Goa",      "Astral",   "Euphoric", "Mentasm",  "Rave",     "Hyper",    "Temple",   "Laser" },    // 9 Trance/Rave
            { "Pirate",   "Croydon",  "Bow",      "Niche",    "Burial",   "Bruk",     "Sub",      "Eski" },     // 10 UK Bass
            { "Amen",     "Renegade", "Camden",   "Liquid",   "Neuro",    "Ragga",    "Good",     "Razor" },    // 11 Jungle/DnB
            { "B-More",   "Newark",   "Juke",     "Drexciya", "Glitch",   "Hyper",    "Bubble",   "Electric" }, // 12 US Club
            { "Blue",     "Ipanema",  "Soho",     "Acoustic", "Amber",    "Organic",  "Midnight", "Broken" }    // 13 Jazz/Organic
        };
        constexpr const char* lineageNoun[familyCount][8] {
            { "Plate",    "Version",  "Steppers", "Siren",    "Echo",     "Skank",    "Riddim",   "Tower" },    // 0 Dub
            { "Pocket",   "Ball",     "Strut",    "Filter",   "Glide",    "Funk",     "Bounce",   "Disco" },    // 1 Funk/Disco
            { "Log",      "Pulse",    "Riddim",   "Shaker",   "Tambor",   "Groove",   "Dembow",   "Heat" },     // 2 Afro/Latin
            { "Drive",    "Orbit",    "Signal",   "Wave",     "Horizon",  "Quest",    "Tape",     "Dream" },    // 3 Cosmic/Retro
            { "Machine",  "March",    "Vault",    "Pulse",    "Wire",     "Static",   "Circuit",  "Riot" },     // 4 Wave/Ind
            { "Swing",    "Loop",     "Tape",     "Cipher",   "Smoke",    "Bounce",   "Breaks",   "Soul" },     // 5 Hip Hop/LoFi
            { "Slide",    "Roll",     "Knock",    "Drift",    "Vortex",   "Chant",    "Bells",    "Pressure" }, // 6 Trap/Drill
            { "Session",  "Jack",     "Chops",    "Organ",    "Squelch",  "Groove",   "Floor",    "Afters" },   // 7 House
            { "Chord",    "Tunnel",   "Grid",     "Rumble",   "Pulse",    "Drive",    "Loop",     "Strobe" },   // 8 Techno
            { "Spiral",   "Anthem",   "Hoover",   "Gallop",   "Drop",     "Lift",     "Rush",     "Beam" },     // 9 Trance/Rave
            { "Rinse",    "Step",     "Wobble",   "Pressure", "Dial",     "Garage",   "Weight",   "Signal" },   // 10 UK Bass
            { "Chop",     "Roller",   "Break",    "Reese",    "Pressure", "Rinse",    "Tide",     "Cut" },      // 11 Jungle/DnB
            { "Bounce",   "Squeak",   "Stomp",    "Footwork", "Pop",      "Club",     "Wave",     "Cut" },      // 12 US Club
            { "Note",     "Bossa",    "Lounge",   "Quartet",  "Samba",    "Garden",   "Break",    "Bloom" }     // 13 Jazz/Organic
        };
    }

    const Style& style(int preset) { return styles[juce::jlimit(0, size - 1, preset) / variations]; }

    const Kit& kit(int preset)
    {
        const auto& s = style(preset);
        return kits[juce::jlimit(0, (int) std::size(kits) - 1, s.kitIndex)];
    }

    int findStyle(const char* target)
    {
        for (int i = 0; i < styleCount; ++i)
            if (std::strcmp(styles[i].name, target) == 0)
                return i;
        return -1;
    }

    juce::String name(int preset)
    {
        const int p = juce::jlimit(0, size - 1, preset);
        const int family = juce::jlimit(0, familyCount - 1, p / (variations * perFamily));
        return juce::String(lineageAdj[family][p / 8 % 8]) + " " + lineageNoun[family][p % 8];
    }

    Pattern pattern(int preset, int track, const Scales::Key& key, Section section, int bars, bool fixedLength)
    {
        const auto& s = style(preset);
        const auto& k = kit(preset);
        const int styleIdx = juce::jlimit(0, size - 1, preset) / variations;
        const int family = styleIdx / perFamily;
        const int rhythm = preset % 8, harmony = preset / 8 % 8;
        constexpr int pickup[] { 15, 7, 11, 3, 14, 5, 9, 13 };
        constexpr int answer[] { 0, 4, 2, 5, 3, 6, 1, 7 };
        constexpr int turns[]  { 0, 2, 4, 6, 1, 3, 5, 7 };
        const bool build = section == Section::Build, breakdown = section == Section::Breakdown;
        const bool drop = section == Section::Drop, bridge = section == Section::Bridge;
        const bool intro = section == Section::Intro, outro = section == Section::Outro;
        const auto pulse = [](std::string_view mask, int i)
        {
            return mask.find("0123456789abcdef"[i]) != std::string_view::npos;
        };
        const auto pitch = [&](int base, int degree)
        {
            const int deg = std::max(0, degree);
            return juce::jlimit(24, 108, noteInKey(key, base, deg % 7) + 12 * (deg / 7));
        };
        const auto addSafe = [](Pattern& pat, int at, int len, int midi, int vel)
        {
            const int clampedLen = juce::jlimit(1, std::max(1, pat.steps - at), len);
            if (at >= 0 && at < pat.steps)
                pat.add({ at, clampedLen, midi, juce::jlimit(20, 127, vel) });
        };

        Pattern p;
        p.steps = juce::jlimit(1, kMaxSteps / 16, bars) * 16;
        p.feel = s.shuffle;

        for (int bar = 0; bar < p.steps / 16; ++bar)
        {
            const int offset = bar * 16;
            const bool last = offset + 16 == p.steps, second = bar % 2 != 0;
            const int slot = (bar + (bridge ? 2 : 0)) % 4;
            const int root = (s.chords[slot] - '0' + (slot == 2 ? answer[harmony] : 0)) % 7;
            const int chord = slot == 2 && harmony == 7 ? root + 7 : root;
            const auto hit = [&](int pad, int i, int velocity)
            {
                p.add({ offset + i, 1, kFirstDrumNote + juce::jlimit(0, kDrumRows - 1, pad), juce::jlimit(20, 127, velocity) });
            };
            int bassNote = 0, leadNote = 0;

            // --- TRACK 0: SLICED BREAKBEAT CHOPPER (for Jungle, DnB, Breakcore, Boom Bap, Big Beat, UKG, French Touch!) ---
            if (track == 0 && k.usesBreak)
            {
                if (breakdown || (bridge && !second)) continue;
                // 8 authentic chopped-break patterns (slice index 0..15) for bar-2 & variation chops!
                static constexpr int chops[8][16] {
                    { 0, 1, 2, 3,  4, 5, 6, 7,   8, 9,10,11, 12,13,14,15 }, // Straight roll
                    { 0, 1, 2, 3,  4, 5, 6, 4,   7, 9,10,11, 12,13, 4,15 }, // Classic Amen snare turnaround
                    { 0, 1, 2, 0,  4, 5, 7, 4,  10,11, 4, 7, 12,12, 4,15 }, // Jungle Rinse chop
                    { 0, 1,10,11,  4, 5, 6, 7,   0, 2,10,11, 12, 7,14,12 }, // Ragga double-kick chop
                    { 0, 1, 2, 3,  4, 4, 7, 9,  10,11,12, 7,  4,13,14,15 }, // Snare-roll stutter
                    { 0, 2, 0, 3,  4, 5, 6, 7,   8,10, 0,11, 12,13, 7, 4 }, // Funky kick-sync chop
                    { 0, 1, 2, 3,  4, 7, 4, 7,  10, 0,10,11, 12, 4,12,15 }, // Hardcore / Breakcore chop
                    { 0, 1, 2, 3,  4, 5, 7, 9,   0, 1,10,11, 12,14, 4, 7 }  // Liquid rolling chop
                };
                for (int i = 0; i < 16; ++i)
                {
                    if (build && last && i == 15) continue;
                    const int at = offset + i;
                    const int lift = (int) (50.f * (float) at / (float) p.steps);
                    if (build)
                    {
                        // Authentic breakbeat build: repeat snare slice 4 at 4 -> 2 -> 1 step acceleration!
                        const int rate = last ? 1 : at >= p.steps / 2 ? 2 : 4;
                        if (i % rate == 0)
                            hit(i == 0 && !last ? 0 : 4, i, 64 + lift);
                        else if (!last && i % 2 == 0)
                            hit(i, i, 78);
                        continue;
                    }
                    if (intro && i % 2 != 0) continue; // Half-density intro break tease
                    const bool isBreakcore = s.bpm >= 184;
                    int slice = i;
                    if (second || drop || isBreakcore)
                    {
                        const int chopBank = (rhythm + (second ? 1 : 0) + (isBreakcore ? 6 : 0)) % 8;
                        slice = chops[chopBank][i];
                        if (last && i >= 12)
                            slice = (i == 12 || i == 14) ? 4 : (harmony % 2 ? 12 : 7);
                        if (i == pickup[rhythm] && rhythm)
                            slice = (slice + rhythm) % 16;
                        if (second && i == pickup[harmony] && harmony)
                            slice = (slice + harmony) % 16;
                    }
                    else if (i == pickup[rhythm] && rhythm)
                        slice = (4 + rhythm) % 16;
                    const int vel = (i == 0 || i == 4 || i == 12) ? (drop ? 124 : 114)
                                  : (i % 2 == 0 ? 98 : 84);
                    hit(slice, i, vel);
                    if (drop && at == 0 && slice != 9)
                        hit(9, i, 108);
                }
                continue;
            }

            for (int i = 0; i < 16; ++i)
            {
                const int at = offset + i;
                const int strength = i % 4 == 0 ? 112 : i % 2 == 0 ? 94 : 76;
                const int lift = (int) (55.f * (float) at / (float) p.steps);
                const int response = i == pickup[rhythm] ? answer[harmony] : 0;
                if (build && last && i == 15) continue;

                if (track == 0)
                {
                    if (breakdown || (bridge && i < 8)) continue;
                    if (pulse(s.kick, i) && !(build && last && i >= 8))
                        hit(0, i, drop ? 127 : i % 4 ? 108 : 122);
                    if (pulse(s.snare, i) && !intro)
                    {
                        // Authentic drum voicing per idiom: Dub rimshot/snare, House/Disco clap, Trap/Techno snare+clap
                        const int snPad = s.idiom == I::Dub ? (i == 8 ? 1 : 4)
                                        : (family == 1 || family == 7 || family == 9) ? 5 : 1;
                        hit(snPad, i, 112);
                        if (s.idiom == I::Dub && i == 8) hit(4, i, 96); // Dub rimshot + spring snare layer!
                    }
                    if (pulse(s.open, i)) hit(3, i, drop ? 106 : 88);
                    else if (pulse(s.hat, i))
                    {
                        const bool shakerGenre = s.idiom == I::Amapiano || family == 2;
                        hit(shakerGenre ? 15 : 2, i, strength - 16);
                    }
                    // Trap / Drill rapid hi-hat rolls on turnaround steps!
                    if (s.idiom == I::TrapDrill && !intro && (i == 13 || i == 14 || i == 15) && (second || drop))
                        hit(11, i, 66 + (i - 12) * 14);
                    if (i == pickup[rhythm] && rhythm && !intro) hit(11, i, 56);
                    if (second && i == pickup[harmony] && harmony) hit(13, i, 50);
                    if (drop && at == 0) hit(9, i, 110);
                    if (build && i % (last ? 1 : at >= p.steps / 2 ? 2 : 4) == 0)
                        hit(1, i, 55 + lift + i / 2);
                }
                else if (track == 1)
                {
                    if (breakdown && !second) continue;
                    // Genre-specific percussion pad: Phonk/Memphis/808 Cowbell (12), Afro/Latin Tom/Shaker (7/15), Dub Rim (4), Tech Tom (6)
                    const int colour = (s.idiom == I::Chiptune && family <= 6) ? 12
                                     : s.idiom == I::Amapiano ? (i % 2 == 0 ? 15 : 7)
                                     : s.idiom == I::Dub ? 4
                                     : (family == 4 || family == 8) ? 6
                                     : family == 11 ? 13 : 4;
                    if (pulse(s.perc, i)) hit(colour, i, strength - 6);
                    if (i == pickup[rhythm] && !outro) hit(15, i, 72);
                    if (second && i == pickup[harmony]) hit(8, i, 82);
                    if (build && last && i >= 8) hit(6 + i % 3, i, 48 + i * 4);
                }
                else if (track == 2)
                {
                    if (breakdown || intro || (outro && last) || (build && last)) continue;
                    if (!pulse(s.bass, i) && !(second && rhythm && i == pickup[rhythm])) continue;
                    const auto phrase = std::string_view(s.degrees);
                    const int degree = phrase[(size_t) bassNote++ % phrase.size()] - '0';
                    int deg = root + (response ? response : degree);
                    int len = 1;
                    int vel = strength + (drop ? 12 : 0);

                    if (s.idiom == I::Acid)
                    {
                        // TB-303 signature: accented high-vel peaks (127 -> diode-ladder scream) + overlapping slides!
                        const bool accented = (i == 0 || i == 6 || i == 11 || i == pickup[rhythm]);
                        const bool slide = (i == 2 || i == 7 || i == 10 || i == 14);
                        len = slide ? 2 : 1;
                        vel = accented ? 127 : 86;
                        if (slide && second) deg += 7; // classic 303 octave jump slide!
                    }
                    else if (s.idiom == I::Dub || s.idiom == I::Jungle)
                    {
                        len = 3; // deep sustained sub / Reese pressure
                        vel = i == 0 ? 122 : 104;
                    }
                    else if (s.idiom == I::TrapDrill)
                    {
                        len = 4; // long booming 808 glides
                        if (second && i >= 10) deg += 7; // signature UK/NY Drill octave 808 slide!
                        vel = i == 0 ? 126 : 108;
                    }
                    else if (s.idiom == I::Amapiano)
                    {
                        // South African Log Drum syncopation: tight percussive knocks + bar-2 octave roll!
                        len = (i >= 12 && second) ? 1 : 2;
                        if (second && i == 14) deg += 7;
                        vel = (i % 4 == 3 || i == 0) ? 126 : 106;
                    }
                    else if (s.idiom == I::FunkDisco)
                    {
                        len = 1;
                        if (i % 4 == 2) deg += 7; // classic disco/funk octave bounce!
                    }
                    addSafe(p, at, len, pitch(33, deg), vel);
                }
                else if (track == 3)
                {
                    if (intro || breakdown || outro || build || bridge) continue;
                    if (pulse(s.kick, i) && (i == 0 || i >= 8 || s.idiom == I::TrapDrill || s.idiom == I::Dub))
                    {
                        const int subLen = (s.idiom == I::TrapDrill || s.idiom == I::Jungle || s.idiom == I::Dub) ? 5 : 2;
                        addSafe(p, at, subLen, pitch(24, root), 88);
                    }
                }
                else if (track == 4 || track == 7)
                {
                    if (intro || outro || (track == 4 && breakdown) || (track == 7 && p.steps > 16 && !second && !bridge)) continue;
                    const int shift = track == 7 ? 2 : 0;
                    if (!pulse(s.stabs, (i + 16 - shift) % 16)) continue;

                    // Single-note chord engine stabs (Rave Chord Stab / Dub Techno Chord already synthesize a full min7/min9 chord!)
                    const bool chordEngine = track == 4
                        && (std::strcmp(k.sounds[4], "Rave Chord Stab") == 0
                         || std::strcmp(k.sounds[4], "Dub Techno Chord") == 0
                         || std::strcmp(k.sounds[4], "UKG Chord Stab") == 0);
                    if (chordEngine)
                    {
                        addSafe(p, at, s.idiom == I::Dub ? 2 : 1, pitch(48, chord), 104);
                    }
                    else if (s.idiom == I::JazzSoul || s.idiom == I::Amapiano)
                    {
                        // Rich 7th & 9th jazz/deep-house/Amapiano/Lo-Fi/UKG chord voicings!
                        for (int interval : { 0, 2, 4, 6, 8 })
                        {
                            if (interval == 8 && track == 4 && harmony % 2 == 0) continue;
                            const int voice = interval + (interval < (harmony % 3) * 2 ? 7 : 0);
                            addSafe(p, at, track == 4 ? 2 : 4, pitch(track == 4 ? 48 : 50, chord + voice),
                                    track == 4 ? 86 : 68);
                        }
                    }
                    else if (s.idiom == I::Dub)
                    {
                        // Crisp Jamaican offbeat skank chord (short staccato 1-step chop!)
                        for (int interval : { 0, 2, 4 })
                            addSafe(p, at, 1, pitch(52, chord + interval), 98);
                    }
                    else
                    {
                        for (int interval : { 0, 2, 4 })
                        {
                            const int voice = interval + (interval < (harmony % 3) * 2 ? 7 : 0);
                            addSafe(p, at, track == 4 ? 1 : 3, pitch(track == 4 ? 45 : 48, chord + voice),
                                    track == 4 ? 94 : 68);
                        }
                    }
                }
                else if (track == 5)
                {
                    if (intro || outro || section == Section::Verse || (breakdown && !second)) continue;
                    // Dub Siren / Airhorn / Lickshot tracks fire SPARINGLY so the analog sweep & tape echoes breathe!
                    const bool isSiren = std::strstr(k.sounds[5], "Siren") != nullptr
                                      || std::strstr(k.sounds[5], "Alarm") != nullptr
                                      || std::strstr(k.sounds[5], "Wailer") != nullptr
                                      || std::strstr(k.sounds[5], "Airhorn") != nullptr;
                    if (isSiren)
                    {
                        const int fireStep = (s.lead[0] ? (s.lead[0] >= 'a' ? 10 + s.lead[0] - 'a' : s.lead[0] - '0') : 0);
                        const int targetStep = (fireStep + rhythm * 2) % 16;
                        if ((bar % 2 == 0 || drop) && i == targetStep)
                            addSafe(p, at, 4, pitch(60, root + answer[harmony] % 5), drop ? 116 : 98);
                        continue;
                    }
                    if (!pulse(s.lead, i)) continue;
                    const auto phrase = std::string_view(s.degrees);
                    const auto index = (size_t) (leadNote++ + rhythm + (second ? 2 : 0)) % phrase.size();
                    int degree = phrase[index] - '0';
                    if (second && i >= 8) degree = answer[harmony];
                    if (bar % 4 == 3) degree = turns[(leadNote + rhythm) % 8];
                    if (bar % 8 >= 4) degree += 2;
                    if (build) degree = lift / 5;
                    const int baseOct = s.idiom == I::Chiptune ? 64 : 57;
                    addSafe(p, at, breakdown ? 4 : 2, pitch(baseOct, root + degree), build ? 48 + lift : strength - 8);
                }
                else if (track == 6 && i == 0 && !(outro && last))
                {
                    const bool extended = s.idiom == I::JazzSoul || s.idiom == I::Amapiano;
                    for (int interval : { 0, 2, 4, 6 })
                    {
                        if (interval == 6 && !extended) continue;
                        addSafe(p, at, 16, pitch(45, chord + interval), breakdown ? 90 : 62);
                    }
                }
            }
        }
        p.fixedLength = fixedLength;
        p.preset = preset;
        return p;
    }

    Scene arrange(const Groove& g, int scene, int preset, int onlyTrack)
    {
        auto result = g.scenes[(size_t) scene];
        for (int t = 0; t < kTracks; ++t)
        {
            if (onlyTrack >= 0 && t != onlyTrack) continue;
            auto& part = result.patterns[(size_t) t];
            const int bars = part.steps / 16;
            const int suggested = result.section == Section::Build ? 4 : t < 2 ? 2 : t == 5 ? 8 : 4;
            part = pattern(preset, t, g.sceneKey(scene), result.section,
                           part.fixedLength || bars > 1 || onlyTrack >= 0 ? bars : suggested, part.fixedLength);
        }
        return result;
    }

    void applyGenrePalette(Groove& g, int preset, bool applyKey)
    {
        const auto& s = style(preset);
        const auto& k = kit(preset);
        if (applyKey)
        {
            g.key = { s.root, s.scale };
            g.swing = s.shuffle;
        }
        for (int t = 0; t < kTracks; ++t)
        {
            // Never overwrite a user's live Looper track
            if (g.tracks[(size_t) t].module() == Module::Looper)
                continue;
            const char* wanted = k.sounds[(size_t) t];
            if (const auto* sound = findSound(wanted))
            {
                g.switchModule(t, sound->drums ? Module::Drums : Module::Instrument);
                g.tracks[(size_t) t].sound = sound->name;
            }
        }
    }

    void arrangeFullSong(Groove& g, int preset)
    {
        applyGenrePalette(g, preset, true);
        const int genreBase = (juce::jlimit(0, size - 1, preset) / variations) * variations;
        const int v1 = preset % variations;
        const int v2 = (v1 + 9) % variations; // complementary variation for Peak Drop 2!

        struct Plan { Section section; int repeats; int presetId; bool sweepUp; bool introOpen; };
        const Plan plan[kScenes] {
            { Section::Intro,     2, genreBase + v1, false, true  },
            { Section::Verse,     4, genreBase + v1, false, false },
            { Section::Build,     2, genreBase + v1, true,  false },
            { Section::Drop,      4, genreBase + v1, false, false },
            { Section::Breakdown, 2, genreBase + v2, false, false },
            { Section::Build,     2, genreBase + v2, true,  false },
            { Section::Drop,      4, genreBase + v2, false, false },
            { Section::Outro,     2, genreBase + v1, false, false }
        };

        for (int sc = 0; sc < kScenes; ++sc)
        {
            auto& target = g.scenes[(size_t) sc];
            target.section = plan[sc].section;
            target.repeats = plan[sc].repeats;
            target.key.reset();
            for (int t = 0; t < kTracks; ++t)
            {
                const int bars = plan[sc].section == Section::Build ? 4 : t < 2 ? 2 : t == 5 ? 8 : 4;
                auto pat = pattern(plan[sc].presetId, t, g.key, plan[sc].section, bars, false);
                // Write expressive Brightness filter-sweep automation on Intro & Build Up scenes
                // so users immediately hear pro transitions AND can inspect them on the Auto page!
                if (plan[sc].sweepUp && (t == 2 || t == 4 || t == 5 || t == 6))
                {
                    std::vector<float> lane((size_t) pat.steps);
                    for (int step = 0; step < pat.steps; ++step)
                        lane[(size_t) step] = 0.22f + 0.70f * ((float) step / (float) std::max(1, pat.steps - 1));
                    pat.automation["Brightness"] = std::move(lane);
                }
                else if (plan[sc].introOpen && (t == 4 || t == 6))
                {
                    std::vector<float> lane((size_t) pat.steps);
                    for (int step = 0; step < pat.steps; ++step)
                        lane[(size_t) step] = 0.24f + 0.42f * ((float) step / (float) std::max(1, pat.steps - 1));
                    pat.automation["Brightness"] = std::move(lane);
                }
                target.patterns[(size_t) t] = std::move(pat);
            }
        }
    }

    void setSection(Groove& g, int scene, Section section)
    {
        auto& target = g.scenes[(size_t) scene];
        target.section = section;
        for (int t = 0; t < kTracks; ++t)
        {
            auto& part = target.patterns[(size_t) t];
            if (juce::isPositiveAndBelow(part.preset, size))
                part = pattern(part.preset, t, g.sceneKey(scene), section, part.steps / 16, part.fixedLength);
        }
    }
}
