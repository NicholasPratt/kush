#pragma once

#include "Effects.h"
#include <array>

/**
    Roland AIRA-inspired vocal transformer & 12-band channel vocoder.
    Real-time safe: fixed-size filter banks and stutter buffer, zero audio-thread allocations,
    zero CPU when mix is at 0%.
*/
class VocoderEffect : public EffectPlugin
{
public:
    enum Mode { Vocoder = 0, Robot, Choir, Megaphone, Scatter, SubBass };

    explicit VocoderEffect(te::PluginCreationInfo);
    ~VocoderEffect() override = default;

    static const char* getPluginName() { return "Vocoder"; }
    static const char* xmlTypeName;
    juce::String getName() const override { return getPluginName(); }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getSelectableDescription() override { return getPluginName(); }
    BusLayout getBusses() const override { return BusLayout::singleStereoInOut(); }
    int getNumOutputChannelsGivenInputs(int) override { return 2; }

    void initialise(const te::PluginInitialisationInfo&) override;
    void deinitialise() override {}
    void reset() override;
    void applyToBuffer(const te::PluginRenderContext&) override;

    static juce::StringArray modeNames()
    {
        return { "Vocoder", "Robot", "Choir", "Megaphone", "Scatter", "Sub Bass" };
    }

    te::AutomatableParameter *mode, *key, *minorScale, *tone, *character, *mix;

private:
    static constexpr int kBands = 12;
    static constexpr int kScatterMaxSamples = 48000; // preallocated 1s @ 48 kHz (clamped safely at higher rates)

    struct Biquad
    {
        float b0 = 0.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;

        void reset() noexcept { z1 = z2 = 0.0f; }
        void setBandPass(double sr, float freq, float q) noexcept;
        float process(float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };

    double sr = 44100.0;
    std::array<Biquad, kBands> modFilters {};
    std::array<Biquad, kBands> carFilters {};
    std::array<float, kBands> envelopes {};
    Biquad megaBp1, megaBp2;

    std::array<float, 4> oscPhase {};
    float envAtk = 0.08f, envRel = 0.008f;
    float smoothedMix = 0.0f;

    // Preallocated fixed ring buffer for Roland AIRA Scatter rhythmic stutter (zero audio-thread allocs)
    std::array<float, kScatterMaxSamples> scatterBufL {};
    std::array<float, kScatterMaxSamples> scatterBufR {};
    int scatterWrite = 0;
    double scatterPhase = 0.0;
};
