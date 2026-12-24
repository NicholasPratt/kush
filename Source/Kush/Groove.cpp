#include "Groove.h"
#include "GrooveLibrary.h"
#include <algorithm>
#include <utility>

namespace Kush
{
    namespace
    {
        bool before(const Note& a, const Note& b) { return a.step != b.step ? a.step < b.step : a.pitch < b.pitch; }

        int validSteps(int steps)
        {
            const int bounded = juce::jlimit(kStepsPerBar, kMaxSteps, steps);
            return ((bounded + kStepsPerBar - 1) / kStepsPerBar) * kStepsPerBar;
        }
    }

    const Note* Pattern::at(int step, int pitch) const
    {
        for (auto& n : notes)
            if (n.step == step && n.pitch == pitch)
                return &n;
        return nullptr;
    }

    const Note* Pattern::covering(int step, int pitch) const
    {
        for (auto& n : notes)
            if (n.pitch == pitch && n.step <= step && step < n.step + n.length)
                return &n;
        return nullptr;
    }

    void Pattern::add(Note note)
    {
        if (!juce::isPositiveAndBelow(note.step, steps) || !juce::isPositiveAndBelow(note.pitch, 128))
            return;
        preset = -1;
        note.length = juce::jlimit(1, steps - note.step, note.length);
        note.velocity = juce::jlimit(1, 127, note.velocity);
        const int end = note.step + note.length;
        std::erase_if(notes, [&](const Note& n) { return n.pitch == note.pitch && n.step >= note.step && n.step < end; });
        for (auto& n : notes)
            if (n.pitch == note.pitch && n.step < note.step)
                n.length = std::min(n.length, note.step - n.step);
        notes.insert(std::upper_bound(notes.begin(), notes.end(), note, before), note);
    }

    bool Pattern::remove(int step, int pitch)
    {
        const bool removed = std::erase_if(notes, [&](const Note& n) { return n.step == step && n.pitch == pitch; }) > 0;
        if (removed) preset = -1;
        return removed;
    }

    float Pattern::automated(const juce::String& control, double at) const
    {
        const auto lane = automation.find(control);
        if (lane == automation.end() || lane->second.empty()) return -1.f;
        const auto& v = lane->second;
        const int n = (int) v.size();
        const int here = juce::jlimit(0, n - 1, (int) std::floor(at));
        // Hold the last written value until the next one, then glide into it across one step.
        int back = here;
        while (v[(size_t) back] < 0 && (back = (back + n - 1) % n) != here) {}
        if (v[(size_t) back] < 0) return -1.f;
        const float next = v[(size_t) ((here + 1) % n)];
        if (next < 0) return v[(size_t) back];
        const float t = (float) juce::jlimit(0.0, 1.0, at - here);
        return v[(size_t) back] + (next - v[(size_t) back]) * t;
    }

    void Pattern::setSteps(int newSteps)
    {
        newSteps = validSteps(newSteps);
        if (newSteps != steps) preset = -1;
        const auto old = notes;
        const int oldSteps = steps;
        steps = newSteps;
        for (auto& [name, lane] : automation)
        {
            const auto was = lane;
            lane.assign((size_t) steps, -1.f);
            for (int i = 0; i < steps && !was.empty(); ++i) lane[(size_t) i] = was[(size_t) (i % (int) was.size())];
        }
        std::erase_if(notes, [&](const Note& n) { return n.step >= steps; });
        for (auto& n : notes)
            n.length = std::min(n.length, steps - n.step);
        for (int offset = oldSteps; offset < steps; offset += oldSteps)
            for (auto n : old)
            {
                n.step += offset;
                if (n.step >= steps) break;
                n.length = std::min(n.length, steps - n.step);
                notes.push_back(n);
            }
    }

    void Groove::switchModule(int track, Module next)
    {
        auto& settings = tracks[(size_t) track];
        const auto old = settings.module();
        if (old == next) return;
        settings.savedSounds[(size_t) old] = settings.sound;
        settings.sound = settings.savedSounds[(size_t) next];
        if (settings.sound.isEmpty())
        {
            constexpr const char* defaults[] { "Acid Drip", "Warehouse Kit", "Break empty", "Looper" };
            settings.sound = defaults[(size_t) next];
        }
        settings.drums = next == Module::Drums || next == Module::Slicer;
        for (auto& scene : scenes)
        {
            auto& pattern = scene.patterns[(size_t) track];
            auto& octave = scene.octaves[(size_t) track];
            scene.parked[track + kTracks * (int) old] = { std::move(pattern), octave };
            auto saved = scene.parked.extract(track + kTracks * (int) next);
            pattern = saved.empty() ? Pattern{} : std::move(saved.mapped().first);
            octave = saved.empty() ? 0 : saved.mapped().second;
            // Parked loops stay in the song but do not contribute to scene length or playback.
            if (old == Module::Looper && scene.loops.count(track))
                scene.loops[track + kTracks] = std::move(scene.loops.extract(track).mapped());
            if (next == Module::Looper && scene.loops.count(track + kTracks))
                scene.loops[track] = std::move(scene.loops.extract(track + kTracks).mapped());
        }
    }

    int Groove::adoptSceneAudio()
    {
        if (std::none_of(scenes.begin(), scenes.end(), [](const Scene& s) { return s.layers() > 0; }))
            return -1;
        int slot = kTracks - 1;
        for (int t = kTracks; --t >= 0;)
            if (tracks[(size_t) t].module() == Module::Looper) { slot = t; break; }
        // Switching parks the slot's sound and notes, so choosing its old module brings them back.
        switchModule(slot, Module::Looper);
        for (auto& scene : scenes)
        {
            // A scene where the track already has its own loop keeps the audio row's on the old lane, which still plays.
            if (!scene.layers() || scene.loop(slot).layers()) continue;
            scene.loops[slot] = static_cast<const Loop&>(scene);
            static_cast<Loop&>(scene) = {};
        }
        return slot;
    }

    int Scene::steps() const
    {
        int longest = (audioFile.isEmpty() ? 1 : loopBars > 0 ? loopBars : audioBars) * kStepsPerBar;
        for (auto& [lane, layer] : loops)
            if (lane < kTracks && layer.layers())
                longest = std::max(longest, (layer.loopBars ? layer.loopBars : layer.audioBars) * kStepsPerBar);
        for (auto& p : patterns)
            longest = std::max(longest, p.steps);
        return longest;
    }

    bool Scene::isEmpty() const
    {
        for (auto& [lane, layer] : loops)
            if (lane < kTracks && layer.layers()) return false;
        return audioFile.isEmpty() && std::all_of(patterns.begin(), patterns.end(), [](const Pattern& p) { return p.notes.empty(); });
    }

    juce::Result Groove::joinScenes(int first, int count)
    {
        if (first < 0 || first >= kScenes || count < 2 || count > kScenes - first)
            return juce::Result::fail("Choose at least two consecutive slots");

        int total = 0;
        for (int i = first; i < first + count; ++i)
        {
            const auto& source = scenes[(size_t) i];
            if (source.layers() || std::any_of(source.loops.begin(), source.loops.end(),
                [](const auto& entry) { return entry.second.layers() > 0; }))
                return juce::Result::fail("Cannot join slots containing audio loops");
            if (source.isEmpty()) return juce::Result::fail("Slot " + juce::String(i + 1) + " is empty");
            total += source.steps() * source.repeats;
            if (total > kMaxSteps) return juce::Result::fail("Joined slot would exceed 64 bars");
        }

        Scene joined;
        joined.section = scenes[(size_t) first].section;
        joined.key = scenes[(size_t) first].key;
        int start = 0;
        for (int i = first; i < first + count; ++i)
        {
            const auto& source = scenes[(size_t) i];
            const int length = source.steps(), duration = length * source.repeats;
            const auto append = [&](Pattern& out, const Pattern& part, int octave)
            {
                out.steps = total;
                out.fixedLength = true;
                if (out.notes.empty()) out.feel = part.feel;
                // Match the renderer: short patterns cycle through repeats, notes stop at scene boundaries.
                for (int base = 0; base < duration; base += part.steps)
                    for (auto note : part.notes)
                    {
                        const int local = base + note.step;
                        if (local >= duration) break;
                        note.step = start + local;
                        note.length = std::min(note.length, length - local % length);
                        const int shifted = note.pitch + 12 * octave;
                        note.pitch = shifted < 0 ? note.pitch % 12 : shifted > 127 ? 127 - (127 - note.pitch) % 12 : shifted;
                        out.notes.push_back(note);
                    }
                for (const auto& [control, values] : part.automation)
                {
                    if (values.empty()) continue;
                    auto& lane = out.automation[control];
                    lane.resize((size_t) total, -1.f);
                    for (int n = 0; n < duration; ++n)
                        lane[(size_t) (start + n)] = values[(size_t) (n % length) % values.size()];
                    lane[(size_t) start] = part.automated(control, 0);
                }
            };
            for (size_t t = 0; t < joined.patterns.size(); ++t)
                append(joined.patterns[t], source.patterns[t], source.octaves[t]);
            for (const auto& [bank, value] : source.parked)
            {
                if (value.first.steps > length)
                    return juce::Result::fail("A hidden module pattern is longer than its scene");
                append(joined.parked[bank].first, value.first, value.second);
            }
            start += duration;
        }
        scenes[(size_t) first] = std::move(joined);
        for (int i = first + 1; i < first + count; ++i) scenes[(size_t) i] = Scene{};
        return juce::Result::ok();
    }

    std::vector<int> Groove::songOrder() const
    {
        std::vector<int> order;
        for (int s = 0; s < kScenes; ++s)
            if (!scenes[(size_t) s].isEmpty())
                order.push_back(s);
        return order;
    }

    //==============================================================================
    juce::ValueTree Groove::toTree() const
    {
        juce::ValueTree tree(treeType);
        tree.setProperty("version", 1, nullptr);
        tree.setProperty("keyRoot", key.root, nullptr);
        tree.setProperty("keyScale", key.scale, nullptr);
        tree.setProperty("concertA", concertA, nullptr);
        tree.setProperty("swing", swing, nullptr);
        for (auto& t : tracks)
        {
            juce::ValueTree sound("TRACKSOUND", { { "sound", t.sound }, { "drums", t.drums } });
            for (int i = 0; i < 4; ++i)
                sound.setProperty("module" + juce::String(i), t.savedSounds[(size_t) i], nullptr);
            tree.appendChild(sound, nullptr);
        }
        for (auto& s : scenes)
        {
            juce::ValueTree scene("KUSHSCENE", { { "audioFile", s.audioFile }, { "loopBars", s.loopBars }, { "audioBars", s.audioBars }, { "repeats", s.repeats }, { "section", (int) s.section } });
            if (s.key)
            {
                scene.setProperty("keyRoot", s.key->root, nullptr);
                scene.setProperty("keyScale", s.key->scale, nullptr);
            }
            auto storeLoop = [&](int lane, const Loop& loop)
            {
                juce::ValueTree data("LOOP", { { "lane", lane }, { "file", loop.audioFile }, { "bars", loop.audioBars }, { "repeat", loop.loopBars } });
                for (int i = 0; i < 4; ++i)
                {
                    if (i) data.setProperty("take" + juce::String(i), loop.overdubs[(size_t) i - 1], nullptr);
                    data.setProperty("mute" + juce::String(i), loop.muted[(size_t) i], nullptr);
                }
                scene.appendChild(data, nullptr);
            };
            if (s.layers()) storeLoop(-1, s);
            for (auto& [lane, loop] : s.loops) storeLoop(lane, loop);
            auto storePattern = [&](int t, const Pattern& p, int octave, int bank)
            {
                if (bank < 0 && p == Pattern() && !octave) return;
                juce::StringArray notes;
                for (auto& n : p.notes)
                    notes.add(juce::String(n.step) + ":" + juce::String(n.length) + ":" + juce::String(n.pitch) + ":" + juce::String(n.velocity));
                juce::ValueTree data("PATTERN", { { "track", t }, { "octaves", octave }, { "bank", bank }, { "steps", p.steps }, { "fixedLength", p.fixedLength }, { "preset", p.preset }, { "feel", p.feel }, { "notes", notes.joinIntoString(" ") } });
                for (auto& [name, lane] : p.automation)
                {
                    juce::StringArray values;
                    for (float v : lane) values.add(v < 0 ? juce::String("-") : juce::String(v, 3));
                    data.appendChild(juce::ValueTree("AUTOMATION", { { "control", name }, { "values", values.joinIntoString(" ") } }), nullptr);
                }
                scene.appendChild(data, nullptr);
            };
            for (int t = 0; t < kTracks; ++t)
                storePattern(t, s.patterns[(size_t) t], s.octaves[(size_t) t], -1);
            for (auto& [slot, value] : s.parked)
                storePattern(slot % kTracks, value.first, value.second, slot);
            tree.appendChild(scene, nullptr);
        }
        return tree;
    }

    Groove Groove::fromTree(const juce::ValueTree& tree)
    {
        Groove g;
        if (!tree.hasType(treeType))
            return g;
        g.key.root = juce::jlimit(0, 11, (int) tree["keyRoot"]);
        g.key.scale = juce::jlimit(0, (int) Scales::all.size() - 1, (int) tree["keyScale"]);
        const int hz = tree.getProperty("concertA", 440);
        if (std::find(tunings.begin(), tunings.end(), hz) != tunings.end()) g.concertA = hz;
        g.swing = juce::jlimit(0, 66, (int) tree["swing"]);
        size_t track = 0, scene = 0;
        for (const auto child : tree)
        {
            if (child.hasType("TRACKSOUND") && track < g.tracks.size())
            {
                auto& settings = g.tracks[track++];
                settings = { child["sound"].toString(), (bool) child["drums"] };
                for (int i = 0; i < 4; ++i)
                    settings.savedSounds[(size_t) i] = child["module" + juce::String(i)].toString();
            }
            else if (child.hasType("KUSHSCENE") && scene < g.scenes.size())
            {
                auto& s = g.scenes[scene++];
                s.audioFile = child["audioFile"].toString();
                s.audioBars = juce::jlimit(1, kMaxSteps / kStepsPerBar, (int) child["audioBars"]);
                s.loopBars = juce::jlimit(0, kMaxSteps / kStepsPerBar, (int) child["loopBars"]);
                s.section = (Section) juce::jlimit(0, kSections - 1, (int) child["section"]);
                s.repeats = juce::jlimit(1, 16, (int) child["repeats"]);
                if (child.hasProperty("keyRoot") && child.hasProperty("keyScale"))
                    s.key = Scales::Key { juce::jlimit(0, 11, (int) child["keyRoot"]),
                                          juce::jlimit(0, (int) Scales::all.size() - 1, (int) child["keyScale"]) };
                for (const auto saved : child)
                {
                    if (saved.hasType("LOOP"))
                    {
                        const int lane = saved["lane"];
                        if (lane < -1 || lane >= 2 * kTracks) continue;
                        auto& loop = s.loop(lane);
                        loop.audioFile = saved["file"].toString();
                        loop.audioBars = juce::jlimit(1, 64, (int) saved["bars"]);
                        loop.loopBars = juce::jlimit(0, 64, (int) saved["repeat"]);
                        for (int i = 0; i < 4; ++i)
                        {
                            if (i) loop.overdubs[(size_t) i - 1] = saved["take" + juce::String(i)].toString();
                            loop.muted[(size_t) i] = (bool) saved["mute" + juce::String(i)];
                        }
                        continue;
                    }
                    if (!saved.hasType("PATTERN")) continue;
                    const int t = saved["track"];
                    if (!juce::isPositiveAndBelow(t, kTracks))
                        continue;
                    const int bank = saved.getProperty("bank", -1);
                    if (bank >= 4 * kTracks) continue;
                    auto& p = bank < 0 ? s.patterns[(size_t) t] : s.parked[bank].first;
                    auto& octave = bank < 0 ? s.octaves[(size_t) t] : s.parked[bank].second;
                    if (bank >= 0 || !g.tracks[(size_t) t].drums)
                        octave = juce::jlimit(-kMaxPartOctave, kMaxPartOctave, (int) saved["octaves"]);
                    p.steps = validSteps(saved["steps"]);
                    for (auto& text : juce::StringArray::fromTokens(saved["notes"].toString(), " ", ""))
                        if (const auto v = juce::StringArray::fromTokens(text, ":", ""); v.size() == 4)
                            p.add({ v[0].getIntValue(), v[1].getIntValue(), v[2].getIntValue(), v[3].getIntValue() });
                    p.fixedLength = saved.getProperty("fixedLength", false);
                    p.preset = saved.getProperty("preset", -1);
                    p.feel = juce::jlimit(0, 66, (int) saved["feel"]);
                    for (const auto& lane : saved)
                        if (lane.hasType("AUTOMATION") && lane["control"].toString().isNotEmpty())
                        {
                            auto& values = p.automation[lane["control"].toString()];
                            values.assign((size_t) p.steps, -1.f);
                            const auto words = juce::StringArray::fromTokens(lane["values"].toString(), " ", "");
                            for (int i = 0; i < juce::jmin(p.steps, words.size()); ++i)
                                if (words[i] != "-") values[(size_t) i] = juce::jlimit(0.f, 1.f, words[i].getFloatValue());
                        }
                }
            }
        }
        return g;
    }

    //==============================================================================
    Role roleOf(int track)
    {
        constexpr Role roles[kTracks] { Role::Drums, Role::Percussion, Role::Bass, Role::Bass,
                                        Role::Stab, Role::Lead, Role::Pad, Role::Stab };
        return roles[(size_t) juce::jlimit(0, kTracks - 1, track)];
    }

    int noteInKey(const Scales::Key& key, int from, int degree)
    {
        int note = from + ((key.root - from) % 12 + 12) % 12;
        for (; degree > 0; --degree)
            note = std::max(note, key.step(note, 1));
        for (; degree < 0; ++degree)
            if (const int below = key.step(note, -1); below >= 0)
                note = below;
        return note;
    }

    void changeKey(Groove& g, Scales::Key key)
    {
        for (int i = 0; i < kScenes; ++i)
            if (!g.scenes[(size_t) i].key)
                g.setSceneKey(i, key);
        g.key = key;
        for (auto& scene : g.scenes)
            if (scene.key == key)
                scene.key.reset();
    }

    void Groove::setSceneKey(int index, std::optional<Scales::Key> overrideKey)
    {
        const auto old = sceneKey(index);
        auto& scene = scenes[(size_t) index];
        scene.key = overrideKey;
        const auto next = sceneKey(index);
        if (old == next) return;
        const int by = next.root - old.root;
        for (int t = 0; t < kTracks; ++t)
            if (!tracks[(size_t) t].drums)
            {
                auto& pattern = scene.patterns[(size_t) t];
                if (juce::isPositiveAndBelow(pattern.preset, Library::size))
                {
                    pattern = Library::pattern(pattern.preset, t, next, scene.section,
                                               pattern.steps / kStepsPerBar, pattern.fixedLength);
                    continue;
                }
                for (auto& n : std::exchange(pattern.notes, {}))
                {
                    n.pitch = juce::jlimit(0, 127, n.pitch + by);
                    if (!next.contains(n.pitch))
                        n.pitch = std::max(0, next.step(n.pitch, n.pitch > 6 ? -1 : 1));
                    pattern.add(n);
                }
            }
    }

    Pattern rollOne(Role role, const Scales::Key& key, int steps, juce::Random& random)
    {
        Pattern p;
        p.steps = validSteps(steps);
        const auto chance = [&](float odds) { return random.nextFloat() < odds; };
        const auto pick = [&](std::initializer_list<int> from) { return *(from.begin() + random.nextInt((int) from.size())); };
        const auto hit = [&](int pad, int step, int velocity) { p.add({ step, 1, kFirstDrumNote + pad, velocity }); };

        // One bar is written, then repeated, so it grooves; the last bar gets a small change.
        constexpr int bar = kStepsPerBar;
        switch (role)
        {
            case Role::Drums:
            {
                const bool clap = chance(0.8f), busyHats = chance(0.5f);
                const int extraKick = pick({ -1, -1, 7, 10, 14 });
                for (int s = 0; s < p.steps; ++s)
                {
                    const int b = s % bar;
                    if (b % 4 == 0 || b == extraKick)
                        hit(0, s, b % 4 == 0 ? kAccent : kGhost + 20);
                    if (b % 4 == 2)
                        hit(3, s, kNormal);
                    else if (busyHats)
                        hit(2, s, b % 2 == 0 ? kNormal - 15 : kGhost);
                    if (clap && b % 8 == 4)
                        hit(5, s, kNormal);
                }
                if (chance(0.5f))
                    for (int s = p.steps - 3; s < p.steps; ++s)
                        hit(1, s, kGhost + 20 * (s - p.steps + 3));
                break;
            }
            case Role::Percussion:
            {
                const int pads[] { pick({ 4, 12 }), pick({ 6, 7, 8 }), pick({ 11, 15 }) };
                for (const int pad : pads)
                {
                    const int pulses = 2 + random.nextInt(5), turn = random.nextInt(bar);   // a Euclidean rhythm
                    for (int s = 0; s < p.steps; ++s)
                        if (((s + turn) % bar) * pulses % bar < pulses)
                            hit(pad, s, chance(0.3f) ? kGhost : kNormal);
                }
                break;
            }
            case Role::Bass:
            case Role::Lead:
            {
                const bool bass = role == Role::Bass;
                const int base = bass ? 33 : 57;
                std::array<Note, bar> line {};
                std::array<bool, bar> on {};
                for (int s = 0; s < bar; ++s)
                {
                    on[(size_t) s] = bass ? (s % 4 != 0 ? chance(0.7f) : chance(0.35f)) : chance(0.45f);
                    int pitch = noteInKey(key, base, chance(0.55f) ? 0 : random.nextInt(bass ? 5 : 8));
                    if (chance(0.2f))
                        pitch += 12;
                    line[(size_t) s] = { s, chance(0.2f) ? 2 : 1, pitch, chance(0.25f) ? kAccent : kNormal - 10 };
                }
                on[2] = true;   // never silent
                for (int s = 0; s < p.steps; ++s)
                    if (on[(size_t) (s % bar)])
                    {
                        auto n = line[(size_t) (s % bar)];
                        n.step = s;
                        if (s >= p.steps - 4 && p.steps > bar && chance(0.5f))
                            n.pitch = noteInKey(key, base, random.nextInt(6));
                        p.add(n);
                    }
                break;
            }
            case Role::Stab:
            {
                const int at[] { pick({ 2, 3, 6 }), pick({ 10, 11, 14 }) };
                const int degree = pick({ 0, 0, 2, 4 });
                for (int s = 0; s < p.steps; ++s)
                    if (s % bar == at[0] || s % bar == at[1])
                        for (const int third : { 0, 2, 4 })
                            p.add({ s, 1, noteInKey(key, 48, degree + third), s % bar == at[0] ? kAccent : kNormal - 15 });
                break;
            }
            case Role::Pad:
                for (int s = 0; s < p.steps; s += bar)
                {
                    const int degree = s == 0 ? 0 : pick({ 0, 2, 3, 5 });
                    for (const int third : { 0, 2, 4 })
                        p.add({ s, bar, noteInKey(key, 45, degree + third), kNormal - 20 });
                }
                break;
        }
        return p;
    }

    //==============================================================================
    Groove starterGroove()
    {
        Groove g;
        const std::array<TrackSettings, kTracks> tracks {{
            { "Warehouse Kit", true }, { "Tight Kit", true }, { "Acid Drip", false }, { "Concrete Sub", false },
            { "Dub Stab", false }, { "Laser Tag", false }, { "Smoke Machine", false }, { "FM Electric Piano", false } }};
        g.tracks = tracks;
        auto& scene = g.scenes[0];
        for (int s = 0; s < 16; s += 4)
        {
            scene.patterns[0].add({ s, 1, kFirstDrumNote, kAccent });
            scene.patterns[0].add({ s + 2, 1, kFirstDrumNote + 3, kNormal });
        }
        scene.patterns[0].add({ 4, 1, kFirstDrumNote + 5, kNormal });
        scene.patterns[0].add({ 12, 1, kFirstDrumNote + 5, kNormal });
        for (const auto [step, degree] : std::initializer_list<std::pair<int, int>> { { 2, 0 }, { 3, 0 }, { 6, 2 }, { 7, 0 }, { 10, 0 }, { 11, 4 }, { 14, 3 }, { 15, 0 } })
            scene.patterns[2].add({ step, 1, noteInKey(g.key, 33, degree), degree == 0 ? kNormal : kAccent });
        return g;
    }

    juce::String songName(juce::Random& random)
    {
        static const juce::StringArray first { "Velvet", "Purple", "Midnight", "Hazy", "Concrete", "Neon", "Slow", "Deep", "Frosty",
                                               "Lunar", "Sticky", "Golden", "Foggy", "Electric", "Sleepy", "Cosmic", "Amber", "Humid" };
        static const juce::StringArray second { "Basement", "Couch", "Warehouse", "Tunnel", "Lounge", "Bassline", "Garden", "Cloud", "Signal",
                                                "Snacks", "Horizon", "Machine", "Sofa", "Orbit", "Kebab", "Reactor", "Blanket", "Afterparty" };
        return first[random.nextInt(first.size())] + " " + second[random.nextInt(second.size())];
    }
}
