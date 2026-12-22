#pragma once
#include "PocketFM.h"

#include "Effects.h"
#include "EqDeEsser.h"
#include <memory>

/**
    A Juno-style polysynth that can also play SH-101-style mono leads and basses: one DCO
    per voice (saw, pulse with PWM, sub, noise), the high-pass switch, a resonant 24 dB
    filter, one envelope, the LFO, and the bucket-brigade chorus. In Mono, six voices play
    the one note (unison, with drift) and Glide slides between notes.

    The voice engine is Ultramaster KR-106 (GPL3), a circuit-level emulation of the
    Juno-6, 60 and 106; ThirdParty/kr106 has its licence and source.
*/
class AnalogSynth : public EffectPlugin
{
public:
    explicit AnalogSynth(te::PluginCreationInfo);
    ~AnalogSynth() override;

    static const char* getPluginName() { return "Analog Synth"; }
    static const char* xmlTypeName;
    juce::String getName() const override { return getPluginName(); }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getSelectableDescription() override { return getPluginName(); }
    Kind getKind() const override { return Kind::Instrument; }
    BusLayout getBusses() const override { return BusLayout::singleStereoInOut(); }
    int getNumOutputChannelsGivenInputs(int) override { return 2; }
    double getTailLength() const override { return 4.0; }

    void initialise(const te::PluginInitialisationInfo&) override;
    void deinitialise() override {}
    void reset() override;
    void applyToBuffer(const te::PluginRenderContext&) override;
    bool isControlActive(const te::AutomatableParameter&) const override;

    float cutoffHz() const { return cutoffHz(cutoff->getCurrentValue()); }
    float cutoffHz(float position) const;
    std::array<float, 3> envelopeTimesMs() const;
    SpectrumTap scope;
    std::atomic<float> displayCutoff { 0.0f }, displayRate { 48000.0f }, displayLfo { 0.0f }, displayEnvelope { 0.0f };

    enum VoiceMode { Mono, PolyI, PolyII };
    static juce::StringArray voiceModeNames() { return { "Mono", "Poly I", "Poly II" }; }

    // Oscillator
    te::AutomatableParameter* concertA;
    te::AutomatableParameter *saw, *pulse, *pwm, *pwmSource, *sub, *noise, *range;
    // Filter
    te::AutomatableParameter *hpf, *cutoff, *resonance, *envAmount, *envInvert, *lfoAmount, *keyFollow;
    // Envelope
    te::AutomatableParameter *attack, *decay, *sustain, *release, *vcaMode, *envModel;
    // LFO
    te::AutomatableParameter *lfoRate, *lfoDelay, *lfoPitch, *lfoShape, *lfoWave;
    // Voice
    te::AutomatableParameter *voiceMode, *glide, *chorus, *analog, *volume;

    te::AutomatableParameter *pocketMode, *fmRatio, *character;
    // Pump: the volume dips on every beat and swells back, as if keyed from a kick. No routing.
    te::AutomatableParameter *pump, *pumpRate;
    static juce::StringArray pumpRateNames() { return { "1 beat", "1/2 beat", "2 beats" }; }
    /** The gain `beats` (in pump cycles) into the song: 1 between dips. */
    static float pumpGain(double beats, float depth);
private:
    void applyPump(const te::PluginRenderContext&, float* const* out, int channels);
    double freeBeat = 0;   // the pump's clock while the transport is stopped
    PocketFM::Synth fm;
    int pocketEngine = 0;
    struct Dsp;
    std::unique_ptr<Dsp> dsp;
    void applySettings(bool force);
    int maxBlock = 512;
};
