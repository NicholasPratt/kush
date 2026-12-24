#include "DrumSampler.h"
#include <FactoryDrumSamples.h>

namespace
{
    juce::String percentText(float v) { return juce::String(juce::roundToInt(v * 100.0f)) + "%"; }
    juce::String dbText(float v) { return juce::String(v, 1) + " dB"; }

    using Kit = DrumSampler::FactoryKit;
    const juce::Identifier factoryKitID { "factoryKit" };

    struct KitDefinition
    {
        const char* id;
        const char* name;
        std::array<const char*, DrumSampler::kPads> sounds;
    };

    constexpr KitDefinition kits[] {
        { "", "Empty Kit", {} },
        { "acoustic", "Acoustic", { "Kick", "Snare", "Closed Hat", "Open Hat", "Cross Stick", "Rimshot", "Floor Tom",
                                    "Muted Tom", "Rack Tom", "Crash", "Ride", "Pedal Hat", "Ride Bell", "Ghost Snare",
                                    "Alt Kick", "Hat Splash" } },
        { "electronic", "Electronic / Dance", { "Kick", "Snare", "Closed Hat", "Open Hat", "Rimshot", "Clap", "Low Tom",
                                                "Mid Tom", "High Tom", "Crash", "Ride", "Short Hat", "Cowbell", "Alt Snare",
                                                "Sub Kick", "Maracas" } },
        { "amenBreak",     "Amen Break",          { "Sl 1", "Sl 2", "Sl 3", "Sl 4", "Sl 5", "Sl 6", "Sl 7", "Sl 8",
                                                    "Sl 9", "Sl 10", "Sl 11", "Sl 12", "Sl 13", "Sl 14", "Sl 15", "Sl 16" } },
        { "thinkBreak",    "Think Break",         { "Sl 1", "Sl 2", "Sl 3", "Sl 4", "Sl 5", "Sl 6", "Sl 7", "Sl 8",
                                                    "Sl 9", "Sl 10", "Sl 11", "Sl 12", "Sl 13", "Sl 14", "Sl 15", "Sl 16" } },
        { "apacheBreak",   "Apache Break",        { "Sl 1", "Sl 2", "Sl 3", "Sl 4", "Sl 5", "Sl 6", "Sl 7", "Sl 8",
                                                    "Sl 9", "Sl 10", "Sl 11", "Sl 12", "Sl 13", "Sl 14", "Sl 15", "Sl 16" } },
        { "funkyBreak",    "Funky Drummer Break", { "Sl 1", "Sl 2", "Sl 3", "Sl 4", "Sl 5", "Sl 6", "Sl 7", "Sl 8",
                                                    "Sl 9", "Sl 10", "Sl 11", "Sl 12", "Sl 13", "Sl 14", "Sl 15", "Sl 16" } },
        { "techBreak",     "Tech Break",          { "Sl 1", "Sl 2", "Sl 3", "Sl 4", "Sl 5", "Sl 6", "Sl 7", "Sl 8",
                                                    "Sl 9", "Sl 10", "Sl 11", "Sl 12", "Sl 13", "Sl 14", "Sl 15", "Sl 16" } },
        { "hotPantsBreak", "Hot Pants Break",     { "Sl 1", "Sl 2", "Sl 3", "Sl 4", "Sl 5", "Sl 6", "Sl 7", "Sl 8",
                                                    "Sl 9", "Sl 10", "Sl 11", "Sl 12", "Sl 13", "Sl 14", "Sl 15", "Sl 16" } }
    };

    // Synthesizes 16 room-glued, bus-compressed vintage breakbeat slices from embedded CC0 factory samples.
    // Rendering two bars and slicing bar 2 preserves authentic ride/hat/room bleed across every chop!
    const std::array<Sample::Ptr, DrumSampler::kPads>& builtInBreakSlices(Kit kit)
    {
        static std::array<std::array<Sample::Ptr, DrumSampler::kPads>, 6> cache {};
        const int idx = juce::jlimit(0, 5, (int) kit - (int) Kit::amenBreak);
        auto& slices = cache[(size_t) idx];
        if (slices[0] != nullptr)
            return slices;

        const auto loadRes = [](const char* bank, int pad1) -> Sample::Ptr
        {
            juce::String err;
            const auto res = juce::String(bank) + "_" + juce::String(pad1).paddedLeft('0', 2) + "_flac";
            int size = 0;
            if (const auto* data = FactoryDrumSamples::getNamedResource(res.toRawUTF8(), size))
                return Sample::load(std::make_unique<juce::MemoryInputStream>(data, (size_t) size, false), res, err, 10.0);
            return {};
        };

        std::array<Sample::Ptr, 16> ac {};
        for (int i = 0; i < 16; ++i) ac[(size_t) i] = loadRes("acoustic", i + 1);
        Sample::Ptr shaker = loadRes("electronic", 16);
        Sample::Ptr elecKick = loadRes("electronic", 1);

        struct BreakHit { int step; int pad; float gain; float pitch; bool useShaker = false; bool useElecKick = false; };
        double bpm = DrumSampler::nativeBreakBpm(kit);
        float grit = 0.0f, roomAmt = 0.24f, drive = 1.65f, lpf = 0.0f;
        std::vector<BreakHit> hits;

        if (kit == Kit::amenBreak)
        {
            // Classic 136 BPM Funky-Winstons Amen feel: sizzling ride on every 8th, ghost snares on 7/9/15, double kick 10-11
            grit = 1.0f; roomAmt = 0.28f; drive = 1.95f;
            for (int i = 0; i < 16; i += 2) hits.push_back({ i, 10, i % 4 == 0 ? 0.56f : 0.42f, 1.08f }); // sizzling ride
            hits.push_back({ 0, 9, 0.34f, 1.05f }); // subtle crash wash on 1
            for (int s : { 0, 2, 10, 11 }) hits.push_back({ s, 0, s == 0 ? 1.0f : 0.88f, 1.06f });
            hits.push_back({ 4, 1, 0.98f, 1.12f }); hits.push_back({ 12, 1, 1.0f, 1.14f });
            for (int g : { 7, 9, 15 }) hits.push_back({ g, 13, g == 7 ? 0.58f : 0.50f, 1.18f });
            hits.push_back({ 6, 3, 0.32f, 1.08f }); hits.push_back({ 14, 2, 0.36f, 1.10f });
        }
        else if (kit == Kit::thinkBreak)
        {
            // 114 BPM rolling Think break: driving 16th tambourine/shaker wash + tight crisp funk snare + ghost rolls
            grit = 0.6f; roomAmt = 0.22f; drive = 1.75f;
            for (int i = 0; i < 16; ++i) hits.push_back({ i, 15, i % 2 == 0 ? 0.46f : 0.34f, 1.12f, true });
            for (int s : { 0, 2, 10 }) hits.push_back({ s, 0, 0.96f, 1.10f });
            hits.push_back({ 4, 1, 0.98f, 1.18f }); hits.push_back({ 12, 1, 1.0f, 1.20f });
            for (int g : { 7, 9, 15 }) hits.push_back({ g, 13, 0.54f, 1.22f });
            hits.push_back({ 6, 15, 0.35f, 1.05f }); hits.push_back({ 14, 2, 0.42f, 1.14f });
        }
        else if (kit == Kit::apacheBreak)
        {
            // 116 BPM Apache break: unmistakable rolling tom/bongo groove + big open kick & snappy snare
            grit = 0.5f; roomAmt = 0.26f; drive = 1.70f;
            for (int i = 0; i < 16; i += 2) hits.push_back({ i, 2, 0.44f, 1.0f });
            for (int s : { 0, 6, 10 }) hits.push_back({ s, 0, 0.98f, 0.96f });
            hits.push_back({ 4, 1, 0.96f, 1.04f }); hits.push_back({ 12, 1, 0.98f, 1.06f });
            hits.push_back({ 2, 8, 0.68f, 1.22f }); hits.push_back({ 3, 7, 0.62f, 1.14f });
            hits.push_back({ 7, 6, 0.65f, 1.08f }); hits.push_back({ 9, 8, 0.70f, 1.25f });
            hits.push_back({ 11, 7, 0.62f, 1.12f }); hits.push_back({ 14, 8, 0.66f, 1.20f }); hits.push_back({ 15, 6, 0.60f, 1.05f });
        }
        else if (kit == Kit::funkyBreak)
        {
            // 100 BPM Funky Drummer break: dusty SP-1200 pocket, tight 16th hats w/ open barks on 7 & 13, ghost snares
            grit = 1.0f; roomAmt = 0.22f; drive = 1.85f; lpf = 0.22f;
            for (int i = 0; i < 16; ++i)
            {
                if (i == 7 || i == 13) hits.push_back({ i, 3, 0.48f, 0.94f });
                else hits.push_back({ i, 2, i % 2 == 0 ? 0.46f : 0.28f, 0.95f });
            }
            for (int s : { 0, 2, 6, 10, 13 }) hits.push_back({ s, 0, s == 0 ? 1.0f : 0.82f, 0.92f });
            hits.push_back({ 4, 1, 0.96f, 0.96f }); hits.push_back({ 12, 1, 0.98f, 0.95f });
            for (int g : { 7, 9, 11, 15 }) hits.push_back({ g, 13, 0.48f, 0.98f });
        }
        else if (kit == Kit::techBreak)
        {
            // 144 BPM razor-tight Neuro/Techstep two-step break: punchy layered kick + snappy pitched snare + crisp hats
            grit = 0.35f; roomAmt = 0.14f; drive = 2.05f;
            for (int i = 0; i < 16; i += 2) hits.push_back({ i, 2, i % 4 == 0 ? 0.50f : 0.36f, 1.24f });
            hits.push_back({ 0, 0, 0.95f, 1.18f }); hits.push_back({ 0, 0, 0.55f, 1.05f, false, true });
            hits.push_back({ 10, 0, 0.92f, 1.16f }); hits.push_back({ 10, 0, 0.50f, 1.04f, false, true });
            hits.push_back({ 4, 1, 1.0f, 1.28f }); hits.push_back({ 12, 1, 1.0f, 1.30f });
            for (int g : { 7, 9, 15 }) hits.push_back({ g, 13, 0.52f, 1.32f });
            hits.push_back({ 2, 10, 0.36f, 1.22f }); hits.push_back({ 6, 10, 0.34f, 1.22f }); hits.push_back({ 14, 3, 0.38f, 1.20f });
        }
        else
        {
            // 120 BPM Hot Pants break: infectious shaker + hat groove, crisp rim/snare funk snap
            grit = 0.45f; roomAmt = 0.20f; drive = 1.65f;
            for (int i = 0; i < 16; ++i) hits.push_back({ i, 15, i % 4 == 2 ? 0.52f : 0.32f, 1.08f, true });
            for (int i = 0; i < 16; i += 2) hits.push_back({ i, i % 4 == 2 ? 3 : 2, 0.38f, 1.08f });
            for (int s : { 0, 6, 10 }) hits.push_back({ s, 0, 0.94f, 1.02f });
            hits.push_back({ 4, 1, 0.96f, 1.10f }); hits.push_back({ 12, 1, 0.96f, 1.12f });
            hits.push_back({ 7, 5, 0.54f, 1.12f }); hits.push_back({ 15, 13, 0.52f, 1.14f });
        }

        constexpr double sr = 44100.0;
        const int barSamples = juce::roundToInt(sr * (240.0 / bpm));
        const int totalSamples = barSamples * 2;
        juce::AudioBuffer<float> loop(2, totalSamples);
        loop.clear();

        for (int bar = 0; bar < 2; ++bar)
        {
            for (const auto& h : hits)
            {
                const Sample::Ptr src = h.useShaker ? shaker : h.useElecKick ? elecKick : ac[(size_t) juce::jlimit(0, 15, h.pad)];
                if (src == nullptr) continue;
                const int start = bar * barSamples + (h.step * barSamples) / 16;
                const double ratio = (src->rate / sr) * (double) h.pitch;
                const int len = juce::jmin(totalSamples - start, (int) ((double) src->audio.getNumSamples() / ratio));
                for (int n = 0; n < len; ++n)
                {
                    const double pos = (double) n * ratio;
                    const float l = src->read(0, pos) * h.gain;
                    const float r = src->read(src->audio.getNumChannels() > 1 ? 1 : 0, pos) * h.gain;
                    loop.addSample(0, start + n, l);
                    loop.addSample(1, start + n, r);
                }
            }
        }

        // Vintage room reflections + bus glue tape saturation + optional 12-bit S950/SP-1200 crunch
        constexpr int tap1 = 613, tap2 = 1237, tap3 = 1993;
        std::array<float, 2048> roomL {}, roomR {};
        int rw = 0;
        float lpL = 0, lpR = 0;
        for (int i = 0; i < totalSamples; ++i)
        {
            float l = loop.getSample(0, i), r = loop.getSample(1, i);
            const float rL = 0.45f * roomL[(size_t) ((rw - tap1 + 2048) & 2047)]
                           + 0.35f * roomR[(size_t) ((rw - tap2 + 2048) & 2047)]
                           - 0.25f * roomL[(size_t) ((rw - tap3 + 2048) & 2047)];
            const float rR = 0.45f * roomR[(size_t) ((rw - tap1 + 2048) & 2047)]
                           - 0.35f * roomL[(size_t) ((rw - tap2 + 2048) & 2047)]
                           + 0.25f * roomR[(size_t) ((rw - tap3 + 2048) & 2047)];
            roomL[(size_t) rw] = l + 0.24f * rL;
            roomR[(size_t) rw] = r + 0.24f * rR;
            rw = (rw + 1) & 2047;
            l = std::tanh((l + roomAmt * rL) * drive) * 0.88f;
            r = std::tanh((r + roomAmt * rR) * drive) * 0.88f;
            if (lpf > 0.f)
            {
                lpL += (1.f - lpf) * (l - lpL);
                lpR += (1.f - lpf) * (r - lpR);
                l = lpL; r = lpR;
            }
            if (grit > 0.f)
            {
                const float q = 2048.f;
                const float gl = std::round(l * q) / q, gr = std::round(r * q) / q;
                l += grit * (gl - l); r += grit * (gr - r);
            }
            loop.setSample(0, i, l);
            loop.setSample(1, i, r);
        }

        // Slice bar 2 into 16 clean choke-ready pads (each slice carries 1.5 steps of tail so fast chops stay smooth!)
        const int sliceStep = barSamples / 16;
        const int sliceLen = juce::jmin(barSamples, sliceStep + sliceStep / 2);
        const int fade = juce::jmin(sliceLen / 8, 44);
        for (int pad = 0; pad < DrumSampler::kPads; ++pad)
        {
            const int begin = barSamples + (pad * barSamples) / 16;
            const int avail = juce::jmin(sliceLen, totalSamples - begin);
            juce::AudioBuffer<float> buf(2, avail);
            for (int ch = 0; ch < 2; ++ch)
            {
                buf.copyFrom(ch, 0, loop, ch, begin, avail);
                buf.applyGainRamp(ch, 0, fade, 0.f, 1.f);
                buf.applyGainRamp(ch, avail - fade, fade, 1.f, 0.f);
            }
            slices[(size_t) pad] = Sample::fromBuffer(std::move(buf), sr,
                                                      juce::String(kits[(size_t) kit].name) + " " + juce::String(pad + 1));
        }
        return slices;
    }
}

const char* DrumSampler::xmlTypeName = "hachiDrumSampler";

DrumSampler::DrumSampler(te::PluginCreationInfo info) : EffectPlugin(info)
{
    juce::NormalisableRange<float> sendRange(-80.0f, 0.0f, 0.1f);
    sendRange.setSkewForCentre(-12.0f);
    for (int i = 0; i < kPads; ++i)
    {
        const auto row = rowFor(i);
        const auto id = "pad" + juce::String(i + 1);
        const auto name = juce::String(i + 1) + " ";
        auto& p = pads[(size_t) i];
        // Keep the Tune ID for existing projects and automation.
        p.tune   = addKnob(id + "Tune", name + "Pitch", { -24.0f, 24.0f, 0.1f }, 0.0f,
                           [](float v) { return signedText(v, 1, " st"); }, row);
        p.bend = addKnob(id + "Bend", name + "Sweep", { 0.f, 1.f, .01f }, .25f, percentText, row);
        p.metal = addKnob(id + "Metal", name + "FM", { 0.f, 1.f, .01f }, .2f, percentText, row);
        p.attack = addKnob(id + "Attack", name + "Attack", { 0.0f, 200.0f, 0.1f, 0.4f }, 0.0f,
                           [](float v) { return juce::String(v, 1) + " ms"; }, row);
        p.decay  = addKnob(id + "Decay", name + "Decay", { 0.02f, 1.0f, 0.01f }, 1.0f,
                           [](float v) { return v >= 0.995f ? juce::String("Full") : percentText(v); }, row);
        p.tone   = addKnob(id + "Tone", name + "Tone", { -1.0f, 1.0f, 0.01f }, 0.0f,
                           [](float v) { return v < -0.005f ? "Dark " + percentText(-v) : v > 0.005f ? "Bright " + percentText(v) : juce::String("Flat"); }, row);
        p.level  = addKnob(id + "Level", name + "Level", { -48.0f, 6.0f, 0.1f }, 0.0f, dbText, row);
        p.pan    = addKnob(id + "Pan", name + "Pan", { -1.0f, 1.0f, 0.01f }, 0.0f,
                           [](float v) { return std::abs(v) < 0.005f ? juce::String("C") : (v < 0 ? "L" : "R") + juce::String(juce::roundToInt(std::abs(v) * 100.0f)); }, row);
        p.distortion = addKnob(id + "Distortion", name + "Distortion", { 0.f, 1.f, .01f }, 0.f, percentText, row);
        setLabel(p.distortion, "Distortion");
        p.choke  = addChoice(id + "Choke", name + "Choke", { "None", "A", "B", "C", "D" }, 0, row);
        for (auto [param, label] : { std::pair { p.tune, "Pitch" }, { p.attack, "Attack" }, { p.decay, "Decay" },
                                     { p.tone, "Tone" }, { p.level, "Level" }, { p.pan, "Pan" }, { p.choke, "Choke" } })
            setLabel(param, label);
        for (int bus = 0; bus < kSendCount; ++bus)
        {
            const auto label = "Bus " + juce::String(bus + 1);
            auto* send = addKnob(id + "Send" + juce::String(bus + 1), name + label + " Send", sendRange, -80.0f,
                                 [](float v) { return v <= -80.0f ? juce::String("Off") : dbText(v); }, row);
            p.sends[(size_t) bus] = send;
            setLabel(send, label + " Send");
        }
    }
    synthesis = addToggle("synthesis", "Synth drums", false, "Kit");
    velocity = addKnob("velocity", "Velocity", { 0.0f, 1.0f, 0.01f }, 0.7f, percentText, "Kit");
    volume   = addKnob("volume", "Volume", { -36.0f, 6.0f, 0.1f }, 0.0f, dbText, "Kit");
    for (int i = 0; i < kPads; ++i)
        reloadPad(i);
}

DrumSampler::~DrumSampler() { notifyListenersOfDeletion(); }

DrumSampler::BusLayout DrumSampler::getBusses() const
{
    auto layout = BusLayout::singleStereoInOut();
    for (int i = 0; i < kSendCount; ++i)
        layout.outputs.push_back(te::ChannelConfiguration::stereo());
    return layout;
}

std::optional<DrumSampler::AuxOutputRoute> DrumSampler::getAuxOutputRoute(int outputBus) const
{
    if (!juce::isPositiveAndBelow(outputBus - 1, kSendCount))
        return {};
    return AuxOutputRoute { outputBus - 1, isEnabled() };
}

void DrumSampler::initialise(const te::PluginInitialisationInfo&) { reset(); }

void DrumSampler::reset()
{
    nextPreviewStep = 0;
    nextPreviewSample = 0.0;
    playingStep.store(-1, std::memory_order_relaxed);
    for (auto& v : voices)
    {
        v.active = false;
        v.sample = nullptr;   // the slots (or the graveyard) still hold it: nothing is freed here
    }
}

juce::File DrumSampler::getPadFile(int pad) const { return getFileProperty(padProperty(pad)); }

const juce::Identifier& DrumSampler::padProperty(int pad)
{
    static const auto properties = []
    {
        std::array<juce::Identifier, kPads> result;
        for (int i = 0; i < kPads; ++i)
            result[(size_t) i] = "pad" + juce::String(i + 1);
        return result;
    }();
    return properties[(size_t) pad];
}

const char* DrumSampler::kitName(FactoryKit kit) { return kits[(size_t) kit].name; }

double DrumSampler::nativeBreakBpm(FactoryKit kit)
{
    switch (kit)
    {
        case Kit::amenBreak:     return 136.0;
        case Kit::thinkBreak:    return 114.0;
        case Kit::apacheBreak:   return 116.0;
        case Kit::funkyBreak:    return 100.0;
        case Kit::techBreak:     return 144.0;
        case Kit::hotPantsBreak: return 120.0;
        default:                 return 120.0;
    }
}

DrumSampler::FactoryKit DrumSampler::getFactoryKit() const
{
    const auto id = state[factoryKitID].toString();
    for (int i = 1; i < (int) std::size(kits); ++i)
        if (id == kits[(size_t) i].id)
            return static_cast<Kit>(i);
    return Kit::empty;
}

void DrumSampler::loadFactoryKit(FactoryKit kit)
{
    auto* undo = state.isAChildOf(edit.state) ? getUndoManager() : nullptr;
    if (undo != nullptr)
        undo->beginNewTransaction("Load " + juce::String(kitName(kit)) + " kit");
    state.setProperty(factoryKitID, kits[(size_t) kit].id, undo);
    for (int i = 0; i < kPads; ++i)
        state.removeProperty(padProperty(i), undo);
    if (undo != nullptr)
        undo->beginNewTransaction();
}

void DrumSampler::reloadPad(int pad)
{
    Sample::Ptr sample;
    juce::String error;
    // A saved pad property overrides the factory slot. An empty value explicitly clears it.
    if (state.hasProperty(padProperty(pad)))
    {
        if (const auto file = getPadFile(pad); file.existsAsFile())
            sample = Sample::load(file, error, 30.0);
    }
    else if (const auto kit = getFactoryKit(); kit != Kit::empty)
    {
        if (isBuiltInBreak(kit))
            sample = builtInBreakSlices(kit)[(size_t) pad];
        else
        {
            const auto& preset = kits[(size_t) kit];
            const auto resource = juce::String(preset.id) + "_" + juce::String(pad + 1).paddedLeft('0', 2) + "_flac";
            int size = 0;
            if (const auto* data = FactoryDrumSamples::getNamedResource(resource.toRawUTF8(), size))
                sample = Sample::load(std::make_unique<juce::MemoryInputStream>(data, (size_t) size, false),
                                      preset.sounds[(size_t) pad], error, 30.0);
        }
        jassert(sample != nullptr);
    }
    slots[(size_t) pad].set(std::move(sample));
}

void DrumSampler::valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& property)
{
    EffectPlugin::valueTreePropertyChanged(tree, property);
    if (tree != state || suppressPadReload)
        return;
    for (int i = 0; i < kPads; ++i)
        if (property == padProperty(i) || (property == factoryKitID && !state.hasProperty(padProperty(i))))
            reloadPad(i);
}

std::vector<juce::Identifier> DrumSampler::getPresetProperties() const { return { factoryKitID }; }

bool DrumSampler::loadPad(int pad, const juce::File& file, juce::String& error)
{
    if (!juce::isPositiveAndBelow(pad, kPads))
        return false;
    Sample::Ptr sample;
    if (file != juce::File())
    {
        sample = Sample::load(file, error, 30.0);
        if (sample == nullptr)
            return false;
    }
    auto& undo = edit.getUndoManager();
    undo.beginNewTransaction(file == juce::File() ? "Clear pad " + juce::String(pad + 1)
                                                 : "Load " + file.getFileName() + " on pad " + juce::String(pad + 1));
    const juce::ScopedValueSetter<bool> suppress(suppressPadReload, true);
    setFileProperty(padProperty(pad), file == juce::File() ? file : adoptFile(file));
    slots[(size_t) pad].set(std::move(sample));
    undo.beginNewTransaction();
    return true;
}

void DrumSampler::getFileReferences(std::vector<FileReference>& refs)
{
    for (int i = 0; i < kPads; ++i)
        refs.push_back({ state, padProperty(i) });
}

void DrumSampler::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    EffectPlugin::restorePluginStateFromValueTree(v);
    const juce::ScopedValueSetter<bool> suppress(suppressPadReload, true);
    state.setProperty(factoryKitID, v[factoryKitID].toString(), nullptr);
    for (int i = 0; i < kPads; ++i)
    {
        const auto& property = padProperty(i);
        if (v.hasProperty(property))
            state.setProperty(property, v[property], nullptr);
        else
            state.removeProperty(property, nullptr);
        reloadPad(i);
    }
}

void DrumSampler::audition(int pad, int vel)
{
    pendingVelocity = vel;
    pendingAudition = pad;
}

void DrumSampler::previewPattern(const DrumPattern& pattern, bool restart)
{
    const juce::SpinLock::ScopedLockType lock(previewLock);
    pendingPreview = PreviewRequest { pattern, restart || (pendingPreview && pendingPreview->restart) };
}

void DrumSampler::stopPatternPreview()
{
    const juce::SpinLock::ScopedLockType lock(previewLock);
    pendingPreview = PreviewRequest {};
}

void DrumSampler::applyPreviewRequest(bool transportPlaying)
{
    std::optional<PreviewRequest> request;
    {
        const juce::SpinLock::ScopedTryLockType lock(previewLock);
        if (lock.isLocked())
            request = std::exchange(pendingPreview, {});
    }
    if (transportPlaying || (request && !request->pattern))
    {
        if (activePreview)
            for (auto& voice : voices)
                if (voice.active && voice.preview)
                    voice.env.noteOff();
        activePreview.reset();
        previewNoteCount = 0;
        playingStep.store(-1, std::memory_order_relaxed);
    }
    else if (request)
    {
        if (request->restart || !activePreview)
        {
            nextPreviewStep = 0;
            nextPreviewSample = 0.0;
            previewNoteCount = 0;
            for (auto& voice : voices)
                if (voice.active && voice.preview)
                    voice.env.noteOff();
        }
        activePreview = *request->pattern;
        if (nextPreviewStep >= activePreview->steps)
            nextPreviewStep = 0;
    }
}

void DrumSampler::start(int pad, int vel, bool preview)
{
    auto sample = slots[(size_t) pad].get();
    activity[(size_t) pad] = 1.0f;
    const bool synthetic = synthesis->getCurrentValue() > .5f;
    if (!synthetic && sample == nullptr)
        return;
    const auto& p = pads[(size_t) pad];
    const int group = choiceOf(*p.choke);

    // The pad cuts off its last hit, and its choke group cuts the others.
    for (auto& v : voices)
        if (v.active && (v.pad == pad || (group > 0 && choiceOf(*pads[(size_t) v.pad].choke) == group)))
            v.env.noteOff();

    // A free voice, or the oldest
    Voice* voice = nullptr;
    for (auto& v : voices)
        if (!v.active) { voice = &v; break; }
    if (voice == nullptr)
    {
        voice = &voices[0];
        for (auto& v : voices)
            if (v.started < voice->started)
                voice = &v;
    }
    auto& v = *voice;
    v.synthetic = synthetic;
    v.sample = sample;
    v.pad = pad;
    v.preview = preview;
    v.pos = 0;
    setVoicePitch(v, p.tune->getCurrentValue());
    const float sens = velocity->getCurrentValue();
    v.gain = juce::Decibels::decibelsToGain(p.level->getCurrentValue()) * (1.0f - sens + sens * (float) vel / 127.0f);
    const float pan = p.pan->getCurrentValue();
    v.panL = std::cos((pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f) * juce::MathConstants<float>::sqrt2;
    v.panR = std::sin((pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f) * juce::MathConstants<float>::sqrt2;
    v.panL = juce::jmin(1.0f, v.panL);
    v.panR = juce::jmin(1.0f, v.panR);

    // Decay: Full plays the whole sound; less fades it out over that share of it.
    if (synthetic)
        v.drum.start(pad, (float) sampleRate, p.decay->getCurrentValue(), p.bend->getCurrentValue(), p.metal->getCurrentValue());
    const float decay = synthetic ? 1.f : p.decay->getCurrentValue();
    const double playSeconds = synthetic ? 0.0 : sample->lengthSeconds() / (v.step * sampleRate / sample->rate);
    juce::ADSR::Parameters env;
    env.attack = p.attack->getCurrentValue() / 1000.0f;
    env.decay = decay >= 0.995f ? 0.0f : (float) (decay * playSeconds);
    env.sustain = decay >= 0.995f ? 1.0f : 0.0f;
    env.release = 0.005f;   // when cut off
    v.env.setSampleRate(sampleRate);
    v.env.setParameters(env);
    v.env.reset();
    v.env.noteOn();
    for (auto& t : v.tilt)
    {
        t.low = 0;
        t.set(sampleRate, p.tone->getCurrentValue());
    }
    v.active = true;
    v.started = ++counter;
}

void DrumSampler::setVoicePitch(Voice& voice, float semitones)
{
    voice.pitch = semitones;
    voice.step = (voice.synthetic ? 1.0 : voice.sample->rate / sampleRate) * std::exp2(semitones / 12.0);
}

void DrumSampler::render(Voice& v, const Outputs& out, int n)
{
    const auto& pad = pads[(size_t) v.pad];
    if (const float pitch = pad.tune->getCurrentValue(); pitch != v.pitch)
        setVoicePitch(v, pitch);
    std::array<float, kSendCount> sendGains {};
    for (int bus = 0; bus < kSendCount; ++bus)
        if (out[(size_t) (3 + 2 * bus)] != nullptr)
            sendGains[(size_t) bus] = juce::Decibels::decibelsToGain(pad.sends[(size_t) bus]->getCurrentValue(), -80.0f);
    const float drive = pad.distortion->getCurrentValue();
    const auto distort = [drive](float x)
    {
        if (drive <= 0.f) return x;
        const float saturated = std::tanh(x * (1.f + 24.f * drive * drive));
        return x + drive * (saturated * .65f - x);
    };
    const int length = v.synthetic ? 0 : v.sample->audio.getNumSamples();
    const bool stereo = !v.synthetic && v.sample->audio.getNumChannels() > 1;
    for (int i = 0; i < n; ++i)
    {
        if ((v.synthetic ? v.drum.amp < .0001f : v.pos >= length) || !v.env.isActive())
        {
            v.active = false;
            v.sample = nullptr;   // the slot or the graveyard still holds it
            return;
        }
        const float e = v.env.getNextSample() * v.gain;
        const float a = v.synthetic ? v.drum.tick((float) v.step) : v.sample->read(0, v.pos);
        const float b = stereo ? v.sample->read(1, v.pos) : a;
        const float left = distort(v.tilt[0].process(a)) * e * v.panL;
        const float right = distort(v.tilt[1].process(b)) * e * v.panR;
        out[0][i] += left;
        out[1][i] += right;
        for (int bus = 0; bus < kSendCount; ++bus)
            if (const auto send = sendGains[(size_t) bus]; send > 0.0f)
            {
                out[(size_t) (2 + 2 * bus)][i] += left * send;
                out[(size_t) (3 + 2 * bus)][i] += right * send;
            }
        v.pos += v.step;
    }
}

void DrumSampler::applyToBuffer(const te::PluginRenderContext& fc)
{
    applyPanic(fc);
    if (fc.destBuffer == nullptr || fc.bufferNumSamples == 0)
        return;
    juce::ScopedNoDenormals noDenormals;
    auto& b = *fc.destBuffer;
    const int channels = juce::jmin(kOutputChannels, b.getNumChannels());
    if (channels == 0)
        return;
    const bool stereo = channels > 1;
    Outputs out {};
    for (int ch = 0; ch < channels; ++ch)
    {
        out[(size_t) ch] = b.getWritePointer(ch, fc.bufferStartSample);
        juce::FloatVectorOperations::clear(out[(size_t) ch], fc.bufferNumSamples);
    }

    // Mono track: mix both sides into a scratch, then fold down.
    float right[512];

    if (const int pad = pendingAudition.exchange(-1); pad >= 0 && pad < kPads)
        start(pad, pendingVelocity.load());
    applyPreviewRequest(fc.isPlaying);
    const double previewStepSamples = activePreview ? sampleRate * 60.0 / getTempo() * activePreview->stepBeats() : 0.0;

    auto* midi = fc.bufferForMidiMessages;
    if (midi != nullptr && midi->isAllNotesOff)
        for (auto& v : voices)
            if (v.active)
                v.env.noteOff();
    if (midi != nullptr)
        midi->sortByTimestamp();
    const int numEvents = midi != nullptr ? midi->size() : 0;
    int next = 0, done = 0;
    while (done < fc.bufferNumSamples)
    {
        if (activePreview && nextPreviewSample <= done)
        {
            // Queue the step's notes: a flam's grace and a roll's hits land inside the step
            for (int pad = 0; pad < kPads; ++pad)
                activePreview->forEachNote(pad, nextPreviewStep, [&](double offset, double, int vel)
                {
                    if (previewNoteCount < (int) previewNotes.size())
                        previewNotes[(size_t) previewNoteCount++] = { nextPreviewSample + offset * previewStepSamples, pad, vel };
                });
            playingStep.store(nextPreviewStep, std::memory_order_relaxed);
            nextPreviewStep = (nextPreviewStep + 1) % activePreview->steps;
            nextPreviewSample += previewStepSamples;
        }
        for (int i = 0; i < previewNoteCount;)
        {
            if (previewNotes[(size_t) i].at <= done)
            {
                start(previewNotes[(size_t) i].pad, previewNotes[(size_t) i].velocity, true);
                previewNotes[(size_t) i] = previewNotes[(size_t) --previewNoteCount];
            }
            else
                ++i;
        }
        while (next < numEvents)
        {
            const auto& m = (*midi)[next];
            const int at = juce::jlimit(0, fc.bufferNumSamples - 1, (int) std::floor((m.getTimeStamp() + fc.midiBufferOffset) * sampleRate));
            if (at > done)
                break;
            if (m.isNoteOn() && juce::isPositiveAndBelow(m.getNoteNumber() - kFirstNote, kPads))
                start(m.getNoteNumber() - kFirstNote, m.getVelocity());
            ++next;   // note-offs don't stop drums: they play out (or are choked)
        }
        int until = fc.bufferNumSamples;
        if (next < numEvents)
            until = juce::jlimit(done + 1, fc.bufferNumSamples,
                                 (int) std::floor(((*midi)[next].getTimeStamp() + fc.midiBufferOffset) * sampleRate));
        if (activePreview)
            until = juce::jmin(until, (int) std::ceil(nextPreviewSample));
        for (int i = 0; i < previewNoteCount; ++i)
            until = juce::jmin(until, juce::jmax(done + 1, (int) std::ceil(previewNotes[(size_t) i].at)));
        if (!stereo)
            until = juce::jmin(until, done + 512);
        if (!stereo)
            juce::FloatVectorOperations::clear(right, until - done);
        Outputs section {};
        for (int ch = 0; ch < channels; ++ch)
            section[(size_t) ch] = out[(size_t) ch] + done;
        if (!stereo)
            section[1] = right;
        for (auto& v : voices)
            if (v.active)
                render(v, section, until - done);
        if (!stereo)
            for (int i = 0; i < until - done; ++i)
                out[0][done + i] = 0.5f * (out[0][done + i] + right[i]);
        done = until;
    }
    if (activePreview)
        nextPreviewSample -= fc.bufferNumSamples;
    for (int i = 0; i < previewNoteCount; ++i)
        previewNotes[(size_t) i].at -= fc.bufferNumSamples;

    // Audition the selection through this track, its effects and the master.
    // Preview audio never reaches an offline export.
    if (!fc.isRendering)
    {
        if (auto selection = breakPreview.get(); selection != listening)
        {
            listening = selection;
            listenPosition = 0;
        }
        if (listening)
        {
            const double increment = listening->rate / sampleRate;
            const double end = listening->audio.getNumSamples();
            for (int i = 0; i < fc.bufferNumSamples && listenPosition < end; ++i)
            {
                const float ramp = (float) juce::jmin(1., juce::jmin(listenPosition, end - listenPosition) / (.003 * listening->rate));
                for (int ch = 0; ch < juce::jmin(2, channels); ++ch)
                    out[(size_t) ch][i] += .65f * ramp * listening->read(ch, listenPosition);
                listenPosition += increment;
            }
        }
    }
    const float gain = juce::Decibels::decibelsToGain(volume->getCurrentValue());
    for (int ch = 0; ch < channels; ++ch)
        juce::FloatVectorOperations::multiply(out[(size_t) ch], gain, fc.bufferNumSamples);

    const float fade = (float) std::exp(-fc.bufferNumSamples / (0.15 * sampleRate));
    for (auto& a : activity)
        a = a.load() * fade;
}
