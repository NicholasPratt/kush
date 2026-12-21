#include "GrooveLibrary.h"
#include <string_view>

namespace Kush::Library
{
    namespace
    {
        // Stable order: preset numbers are saved in songs. The first bar is the
        // rhythmic anchor. Variations answer it without moving the backbeat.
        constexpr Style styles[] {
            // Cosmic & electronic
            { "Berlin School", 104,0,"08","","02468ace","","6e","02468ace","0","0123456789abcdef","02474204","0053" },
            { "Kosmische", 112,0,"048c","4c","02468ace","","37bf","02468ace","08","02579ce","00420464","0033" },
            { "Space disco", 118,0,"048c","4c","048c","26ae","37bf","02468ace","26ae","03689be","07074072","0564" },
            { "Early synthpop", 122,0,"048ac","4c","02468ace","e","3b","0268ace","29","024789ce","04072406","0534" },
            { "Ambient dub", 82,16,"08","8","26ae","","7d","06b","3b","06d","0042","0053" },
            { "Downtempo", 94,32,"079","4c","0268ace","","3ae","039e","6d","27b","0243","0523" },
            { "Trip hop", 78,39,"06a","4c","02467ace","","39f","07a","1b","268d","03064","0054" },
            { "IDM", 126,9,"059e","4bd","01368acf","7","25ade","0359bcf","29e","013579ae","02614357","0426" },
            // Disco & funk
            { "Disco", 120,10,"048c","4c","014589cd","26ae","37bf","0234678abcef","36be","267abe","07470727","0354" },
            { "Boogie", 111,28,"0368b","4c","024679ace","f","3ad","035689be","26b","369bd","00742407","0353" },
            { "Italo disco", 116,0,"048c","4c","048c","26ae","7f","02468ace","26ae","024689ce","07070707","0536" },
            { "Hi-NRG", 134,0,"048c","4c","014589cd","26ae","37bf","0234678abcef","26ae","024678acef","07040727","0564" },
            { "Electro funk", 112,22,"0368a","4c","02368abe","e","79d","03679ad","37ae","2369bd","0073426","0034" },
            { "P-Funk", 102,37,"038ab","4c","02468ace","","59d","03589be","36be","358bd","0740326","0034" },
            { "French touch", 126,14,"048c","4c","048c","26ae","57df","0368be","0368be","36be","070427","0253" },
            { "Balearic", 108,12,"048c","4c","02468ace","e","36bd","0278be","07b","2469e","024074","0343" },
            // Wave & industrial
            { "New wave", 138,0,"048ac","4c","02468ace","e","37bf","024679ace","06b","02478be","00407243","0534" },
            { "Post-punk", 147,0,"028ac","4c","02468ace","","367e","024678ace","49","02689d","00420653","0035" },
            { "Cold wave", 126,0,"048c","4c","02468ace","","7e","02468ace","08","0478bc","00047064","0503" },
            { "Minimal wave", 118,0,"08a","4c","026ae","","3b","02468ace","2a","02469ce","00420067","0066" },
            { "Darkwave", 119,4,"048ac","4c","02468ace","6e","3bf","02468ace","06c","0278ae","07040536","0564" },
            { "Industrial", 116,0,"0358ac","4bc","025689cd","","1369ef","0358ad","37c","025acf","001046","0016" },
            { "EBM", 128,0,"048c","4c","0268ace","6e","3bf","0123456789abcdef","4c","0278af","00070043","0006" },
            { "New beat", 107,8,"048c","4c","048c","26ae","3ad","0368be","07c","0368be","000461","0063" },
            // Hip hop & beats
            { "Hip hop", 96,28,"037a","4c","02468ace","","6f","037a","29","369e","0043","0034" },
            { "Boom bap", 91,44,"068b","4c","02468ace","","37af","068be","06b","36ae","00462","0053" },
            { "Miami bass", 130,8,"0368be","4c","02468ace","e","37bf","0368be","4c","36be","007040","0004" },
            { "G-funk", 94,32,"038a","4c","02468ace","e","6bf","0368ae","29c","0279be","074302","0034" },
            { "Instrumental beats", 86,54,"059b","4c","024579ce","","36a","039be","05b","037ad","02634","0352" },
            { "Trap", 142,0,"06be","8","024678acdef","6","3ad","06be","0b","03689e","0006","0056" },
            { "Drill", 144,12,"07ad","8e","0369cdef","","26b","07abd","08","037acf","00617","0016" },
            { "Memphis rap", 146,12,"036ae","8","02468acef","","0369ce","036ae","08","03689be","001046","0001" },
            // House
            { "House", 124,20,"048c","4c","048c","26ae","37bf","0368be","26ae","369be","004702","0354" },
            { "Chicago house", 122,18,"048c","4c","014589cd","26ae","37af","236abe","26ae","0267abe","004207","0034" },
            { "Acid house", 126,14,"048c","4c","048c","26ae","37bf","02356789bcef","2a","0379be","00720461","0003" },
            { "Deep house", 119,32,"048c","4c","048c","26ae","369bf","0369be","269d","369d","024063","0523" },
            { "Garage house", 123,42,"048c","4c","014589cd","26ae","37bf","03679be","36be","367abe","0047027","0354" },
            { "Ghetto house", 140,8,"048c","4c","0123456789abcdef","26ae","36be","0368abe","36be","36be","000704","0003" },
            { "Microhouse", 124,34,"048c","4c","0269de","","137ad","037ae","3b","27ad","00420","0035" },
            { "Speed garage", 134,37,"048c","4c","013589bd","26ae","7f","0369b","29","37ae","00640","0063" },
            // Techno
            { "Detroit techno", 130,10,"048c","4c","02468ace","ae","369bf","03689be","36ae","03679ace","0240706","0356" },
            { "Dub techno", 124,12,"048c","c","048c","26ae","7d","06a","3b","69e","004","0003" },
            { "Bleep techno", 122,18,"068c","4c","0268ae","","37bf","06b","2b","0369be","004","0006" },
            { "Minimal techno", 129,16,"048c","c","0268ace","e","37ad","036ae","3b","1369d","00024","0004" },
            { "Acid techno", 143,0,"048c","4c","014589cd","26ae","37bf","012356789abdef","2e","13679bde","00701460","0001" },
            { "Industrial techno", 132,4,"048c","4c","013589bd","26ae","0369ade","0268ac","3bc","035ace","001060","0016" },
            { "Hardgroove", 140,22,"048c","4c","0123456789abcdef","26ae","03679bde","236abe","36be","369be","004024","0034" },
            { "Schranz", 154,0,"048c","34bc","0123456789abcdef","26ae","13679bdf","1235679abdef","26ae","257ade","000106","0001" },
            // Trance & hardcore
            { "Goa trance", 145,0,"048c","4c","014589cd","26ae","37bf","1235679abdef","26ae","0123456789abcdef","00140476","0016" },
            { "Psytrance", 146,0,"048c","4c","048c","26ae","37bf","1235679abdef","2a","1369bcf","00000004","0001" },
            { "Uplifting trance", 138,0,"048c","4c","048c","26ae","37bf","26ae","26ae","02468ace","0070","0536" },
            { "Progressive trance", 132,0,"048c","4c","02468ace","6e","37af","2367abe","36be","02568abe","004207","0523" },
            { "Hardstyle", 150,0,"048c","4c","048c","26ae","7f","26ae","048c","02478ace","0007","0536" },
            { "Gabber", 180,0,"048c","4c","02468ace","26ae","37bf","048c","26ae","0368be","0001","0006" },
            { "Happy hardcore", 172,0,"048c","4c","014589cd","26ae","37bf","26ae","26ae","024678ace","0007","0345" },
            { "Makina", 170,0,"048c","4c","048c","26ae","37bf","26ae","26ae","02346789acef","0047","0564" },
            // Breaks & bass
            { "Electro", 128,8,"0368a","4c","02468ace","e","37bf","0368ab","37b","03679be","007402","0064" },
            { "Freestyle", 118,16,"0368bc","4c","02468ace","6e","369d","0368be","36be","23679ae","074207","0534" },
            { "Big beat", 126,20,"06ab","4c","02468ace","e","379e","06ab","37b","0269bd","00046","0036" },
            { "Nu skool breaks", 134,22,"069b","4c","023689ace","e","37ad","0369b","29e","0379be","04067","0003" },
            { "UK garage 2-step", 132,44,"06b","4c","023679abe","e","37df","369be","36be","367ad","00472","0353" },
            { "Dubstep", 140,18,"06b","8","0268ae","","37d","06b","3b","369e","000","0006" },
            { "Grime", 140,5,"03a","58d","02468ace","","36af","03a","08","03679ac","006","0016" },
            { "Breakbeat hardcore", 153,10,"068a","4c","024678acef","e","37bf","0368ae","036abe","02679bde","000704","0536" },
            // Jungle & DnB
            { "Jungle", 164,12,"02a","479cf","02689ade","e","36bd","0a","3b","037ace","04","0036" },
            { "Ragga jungle", 162,18,"069a","47acdf","024689ae","e","37bf","06a","26ae","367ad","004","0003" },
            { "Atmospheric jungle", 160,14,"069a","47bc","024678ace","","3df","09","3b","0369de","04","0523" },
            { "Liquid DnB", 174,5,"0a","4c","02468ace","e","37bf","06a","36be","267ad","024","0523" },
            { "Techstep", 172,0,"0a","4c","0268ae","","37bd","07a","3b","03ae","006","0001" },
            { "Neurofunk", 174,0,"0a","4c","02468acef","","37bde","0369ab","29","0359be","006104","0006" },
            { "Jump up", 176,0,"0a","4c","02468ace","e","7f","036a","26ae","036abe","0074","0036" },
            { "Breakcore", 192,6,"0259be","3478bcdf","01246789acdef","","136abf","059be","36be","01367abdf","01064","0164" },
            // Club connections
            { "Baltimore club", 130,12,"048be","4c","02468ace","","36be","048be","36be","368be","00074","0003" },
            { "Jersey club", 138,8,"048be","4c","0268ae","","36bf","048be","48be","348be","00007","0004" },
            { "Footwork", 160,62,"036ab","8","023689acde","","369bf","036ab","38b","0369b","00047","0006" },
            { "Gqom", 126,6,"069","c","26ae","","0369be","069","3b","369","000","0001" },
            { "Amapiano", 112,23,"048c","4c","0123456789abcdef","26ae","3679bde","3679bde","036b","369be","0047024","0352" },
            { "Kwaito", 104,19,"048c","4c","02468ace","26ae","36be","036abe","36ae","36abe","000427","0034" },
            { "UK funky", 130,26,"048c","36b","0268ae","e","1369bde","0369be","36be","3679bd","004207","0035" },
            { "Broken beat", 122,41,"039b","5ce","02689de","","367ad","0359be","369d","03579bd","024063","0523" }
        };
        static_assert(std::size(styles) == styleCount);
    }

    const Style& style(int preset) { return styles[juce::jlimit(0, size - 1, preset) / variations]; }

    juce::String name(int preset)
    {
        constexpr const char* colours[] { "Silver", "Solar", "Hidden", "Lunar", "Deep", "Glass", "Velvet", "Electric" };
        constexpr const char* places[] { "Orbit", "Tunnel", "Coast", "Temple", "Garden", "Station", "Sky", "Signal" };
        return juce::String(colours[preset / 8 % 8]) + " " + places[preset % 8];
    }

    Pattern pattern(int preset, int track, const Scales::Key& key, Section section, int bars, bool fixedLength)
    {
        const auto& s = style(preset);
        const int family = preset / (variations * perFamily);
        const int rhythm = preset % 8, harmony = preset / 8 % 8;
        constexpr int pickup[] { 15, 7, 11, 3, 14, 5, 9, 13 };
        constexpr int answer[] { 0, 4, 2, 5, 3, 6, 1, 7 };
        constexpr int turns[] { 0, 2, 4, 6, 1, 3, 5, 7 };
        const bool build = section == Section::Build, breakdown = section == Section::Breakdown;
        const bool drop = section == Section::Drop, bridge = section == Section::Bridge;
        const bool intro = section == Section::Intro, outro = section == Section::Outro;
        const auto pulse = [](std::string_view mask, int i)
        {
            return mask.find("0123456789abcdef"[i]) != std::string_view::npos;
        };
        const auto pitch = [&](int base, int degree)
        {
            return noteInKey(key, base, degree % 7) + 12 * (degree / 7);
        };
        Pattern p;
        p.steps = juce::jlimit(1, kMaxSteps / 16, bars) * 16;
        p.feel = s.shuffle;
        // The chord clock is shared across voices, even when the drum loop is shorter.
        // A repeated final octave means the same pitch class in a higher register.
        for (int bar = 0; bar < p.steps / 16; ++bar)
        {
            const int offset = bar * 16;
            const bool last = offset + 16 == p.steps, second = bar % 2 != 0;
            const int slot = (bar + (bridge ? 2 : 0)) % 4;
            const int root = (s.chords[slot] - '0' + (slot == 2 ? answer[harmony] : 0)) % 7;
            const int chord = slot == 2 && harmony == 7 ? root + 7 : root;
            const auto hit = [&](int pad, int i, int velocity) { p.add({ offset + i, 1, kFirstDrumNote + pad, velocity }); };
            int bassNote = 0, leadNote = 0;
            for (int i = 0; i < 16; ++i)
            {
                const int at = offset + i;
                const int strength = i % 4 == 0 ? 110 : i % 2 == 0 ? 93 : 74;
                const int lift = (int) (55.f * (float) at / (float) p.steps);
                const int response = i == pickup[rhythm] ? answer[harmony] : 0;
                if (build && last && i == 15) continue;
                if (track == 0)
                {
                    if (breakdown || (bridge && i < 8)) continue;
                    if (pulse(s.kick, i) && !(build && last && i >= 8))
                        hit(0, i, drop ? 127 : i % 4 ? 108 : 120);
                    if (pulse(s.snare, i) && !intro)
                        hit(family == 4 || family == 6 || family == 1 ? 5 : 1, i, 109);
                    if (pulse(s.open, i)) hit(3, i, drop ? 105 : 86);
                    else if (pulse(s.hat, i)) hit(family == 9 && preset / variations % 8 == 4 ? 15 : 2, i, strength - 17);
                    if (i == pickup[rhythm] && rhythm && !intro) hit(11, i, 52);
                    if (second && i == pickup[harmony] && harmony) hit(13, i, 47);
                    if (drop && at == 0) hit(9, i, 108);
                    if (build && i % (last ? 1 : at >= p.steps / 2 ? 2 : 4) == 0)
                        hit(1, i, 55 + lift + i / 2);
                }
                else if (track == 1)
                {
                    if (breakdown && !second) continue;
                    const int colour = family == 2 || family == 5 ? 6 : family == 3 ? 12 : family == 9 ? 7 : 4;
                    if (pulse(s.perc, i)) hit(colour, i, strength - 8);
                    if (i == pickup[rhythm] && !outro) hit(15, i, 71);
                    if (second && i == pickup[harmony]) hit(8, i, 82);
                    if (build && last && i >= 8) hit(6 + i % 3, i, 48 + i * 4);
                }
                else if (track == 2)
                {
                    if (breakdown || intro || (outro && last) || (build && last)) continue;
                    if (!pulse(s.bass, i) && !(second && rhythm && i == pickup[rhythm])) continue;
                    const auto phrase = std::string_view(s.degrees);
                    const int degree = phrase[(size_t) bassNote++ % phrase.size()] - '0';
                    const int length = family == 8 || family == 3 || family == 7 ? 3 : 1;
                    p.add({ at, length, pitch(33, root + (response ? response : degree)), strength + (drop ? 12 : 0) });
                }
                else if (track == 3)
                {
                    if (intro || breakdown || outro || build || bridge) continue;
                    if (pulse(s.kick, i) && (i == 0 || i >= 8 || family == 3))
                        p.add({ at, family == 3 || family == 8 ? 5 : 2, pitch(24, root), 82 });
                }
                else if (track == 4 || track == 7)
                {
                    if (intro || outro || (track == 4 && breakdown) || (track == 7 && p.steps > 16 && !second && !bridge)) continue;
                    const int shift = track == 7 ? 2 : 0;
                    if (!pulse(s.stabs, (i + 16 - shift) % 16)) continue;
                    for (int interval : { 0, 2, 4 })
                    {
                        const int voice = interval + (interval < (harmony % 3) * 2 ? 7 : 0);
                        p.add({ at, track == 4 ? 1 : 3, pitch(track == 4 ? 45 : 48, chord + voice), track == 4 ? 94 : 65 });
                    }
                }
                else if (track == 5)
                {
                    if (intro || outro || section == Section::Verse || (breakdown && !second)) continue;
                    if (!pulse(s.lead, i)) continue;
                    const auto phrase = std::string_view(s.degrees);
                    const auto index = (size_t) (leadNote++ + rhythm + (second ? 2 : 0)) % phrase.size();
                    int degree = phrase[index] - '0';
                    if (second && i >= 8) degree = answer[harmony];
                    if (bar % 4 == 3) degree = turns[(leadNote + rhythm) % 8];
                    if (bar % 8 >= 4) degree += 2;
                    if (build) degree = lift / 5;
                    p.add({ at, breakdown ? 4 : 2, pitch(57, root + degree), build ? 48 + lift : strength - 10 });
                }
                else if (track == 6 && i == 0 && !(outro && last))
                {
                    for (int interval : { 0, 2, 4 })
                        p.add({ at, 16, pitch(45, chord + interval), breakdown ? 92 : 62 });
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
