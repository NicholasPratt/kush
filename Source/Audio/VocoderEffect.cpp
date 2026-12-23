#include "VocoderEffect.h"
#include <cmath>

const char* VocoderEffect::xmlTypeName = "hachiVocoder";

namespace
{
    juce::String percentText(float v) { return juce::String(juce::roundToInt(v * 100.0f)) + "%"; }

    float midiToHz(float midi) noexcept
    {
        return 440.0f * std::pow(2.0f, (midi - 69.0f) / 12.0f);
    }

    float polySaw(float& phase, float inc) noexcept
    {
        phase += inc;
        if (phase >= 1.0f) phase -= 1.0f;
        float y = 2.0f * phase - 1.0f;
        if (phase < inc)
        {
            const float t = phase / inc;
            y -= t + t - t * t - 1.0f;
        }
        else if (phase > 1.0f - inc)
        {
            const float t = (phase - 1.0f) / inc;
            y -= t * t + t + t + 1.0f;
        }
        return y;
    }
}

void VocoderEffect::Biquad::setBandPass(double sr, float freq, float q) noexcept
{
    const float fc = juce::jlimit(40.0f, (float) (sr * 0.44), freq);
    const float w0 = juce::MathConstants<float>::twoPi * fc / (float) sr;
    const float cw = std::cos(w0);
    const float sw = std::sin(w0);
    const float alpha = sw / (2.0f * juce::jmax(0.5f, q));
    const float invA0 = 1.0f / (1.0f + alpha);
    b0 = alpha * invA0;
    b1 = 0.0f;
    b2 = -alpha * invA0;
    a1 = (-2.0f * cw) * invA0;
    a2 = (1.0f - alpha) * invA0;
}

VocoderEffect::VocoderEffect(te::PluginCreationInfo info) : EffectPlugin(info)
{
    mode       = addChoice("mode", "Mode", modeNames(), Vocoder, "Transform", 2);
    key        = addChoice("key", "Key", { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 9, "Transform");
    minorScale = addToggle("minorScale", "Minor", true, "Transform");
    tone       = addKnob("tone", "Tone", { 0.0f, 1.0f, 0.01f }, 0.65f, percentText, "Shape");
    character  = addKnob("character", "Character", { 0.0f, 1.0f, 0.01f }, 0.55f, percentText, "Shape");
    mix        = addKnob("mix", "Mix", { 0.0f, 1.0f, 0.01f }, 0.75f, percentText, "Output");
}

void VocoderEffect::initialise(const te::PluginInitialisationInfo& info)
{
    sr = juce::jmax(8000.0, info.sampleRate);
    // 12 log-spaced formant bands covering vocal intelligibility from 145 Hz to 6.2 kHz
    constexpr float minHz = 145.0f, maxHz = 6200.0f;
    const float ratio = std::pow(maxHz / minHz, 1.0f / (float) (kBands - 1));
    float f = minHz;
    for (int b = 0; b < kBands; ++b)
    {
        modFilters[(size_t) b].setBandPass(sr, f, 4.6f);
        carFilters[(size_t) b].setBandPass(sr, f, 4.6f);
        f *= ratio;
    }
    megaBp1.setBandPass(sr, 1350.0f, 1.4f);
    megaBp2.setBandPass(sr, 2100.0f, 1.8f);
    envAtk = 1.0f - std::exp(-1.0f / (float) (sr * 0.005));
    envRel = 1.0f - std::exp(-1.0f / (float) (sr * 0.032));
    reset();
}

void VocoderEffect::reset()
{
    for (auto& f : modFilters) f.reset();
    for (auto& f : carFilters) f.reset();
    envelopes.fill(0.0f);
    megaBp1.reset();
    megaBp2.reset();
    oscPhase.fill(0.0f);
    scatterBufL.fill(0.0f);
    scatterBufR.fill(0.0f);
    scatterWrite = 0;
    scatterPhase = 0.0;
    smoothedMix = mix != nullptr ? mix->getCurrentValue() : 0.0f;
}

void VocoderEffect::applyToBuffer(const te::PluginRenderContext& fc)
{
    if (fc.destBuffer == nullptr || !pedalOn())
        return;

    juce::ScopedNoDenormals noDenormals;
    const float targetMix = juce::jlimit(0.0f, 1.0f, mix->getCurrentValue());
    if (restingAtZeroMix(targetMix))
        return;

    auto& buf = *fc.destBuffer;
    const int numSamples = fc.bufferNumSamples;
    const int numCh = buf.getNumChannels();
    if (numCh <= 0 || numSamples <= 0)
        return;

    const int start = fc.bufferStartSample;
    float* chL = buf.getWritePointer(0, start);
    float* chR = numCh > 1 ? buf.getWritePointer(1, start) : chL;

    const int currentMode = juce::jlimit(0, (int) SubBass, choiceOf(*mode));
    const int rootMidi = 36 + juce::jlimit(0, 11, choiceOf(*key)); // C2..B2 rich carrier octave
    const bool isMinor = isOn(*minorScale);
    const float toneVal = juce::jlimit(0.0f, 1.0f, tone->getCurrentValue());
    const float charVal = juce::jlimit(0.0f, 1.0f, character->getCurrentValue());
    const float mixAlpha = 1.0f - std::exp(-1.0f / (float) (sr * 0.015));

    // Precompute carrier increments once per block
    const float invSr = 1.0f / (float) sr;
    const float fRoot  = midiToHz((float) (currentMode == SubBass ? rootMidi - 12 : rootMidi)) * invSr;
    const float fThird = midiToHz((float) (rootMidi + (isMinor ? 3 : 4) + 12)) * invSr;
    const float fFifth = midiToHz((float) (rootMidi + 7 + 12)) * invSr;
    const float fOct   = midiToHz((float) (rootMidi + 12)) * invSr;

    // Scatter step rate synced to Kush's BPM (1/8 or 1/16 beat slices)
    const double bpm = getTempo();
    const double slicesPerSec = (bpm / 60.0) * (charVal > 0.55f ? 4.0 : 2.0);
    const double scatterInc = slicesPerSec / sr;
    const int sliceSamples = juce::jlimit(64, kScatterMaxSamples / 2, (int) (sr / juce::jmax(1.0, slicesPerSec * 2.0)));

    for (int i = 0; i < numSamples; ++i)
    {
        smoothedMix += (targetMix - smoothedMix) * mixAlpha;
        const float dryL = std::isfinite(chL[i]) ? chL[i] : 0.0f;
        const float dryR = std::isfinite(chR[i]) ? chR[i] : 0.0f;
        const float mono = 0.5f * (dryL + dryR);

        float wetL = 0.0f, wetR = 0.0f;

        if (currentMode == Megaphone)
        {
            // Classic AIRA Megaphone: punchy nasal bandpass + gritty transistor clip
            const float driven = std::tanh(mono * (3.0f + charVal * 14.0f));
            const float bp = megaBp1.process(driven) * 1.45f + megaBp2.process(driven) * (0.4f + 0.9f * toneVal);
            const float out = std::tanh(bp * 2.1f) * 0.72f;
            wetL = wetR = out;
        }
        else if (currentMode == Scatter)
        {
            // Iconic AIRA Scatter: tempo-synced stutter repeat + choppy gate
            scatterBufL[(size_t) scatterWrite] = dryL;
            scatterBufR[(size_t) scatterWrite] = dryR;
            scatterPhase += scatterInc;
            if (scatterPhase >= 1.0) scatterPhase -= 1.0;

            const bool stutter = scatterPhase >= (0.55 - 0.35 * charVal);
            if (stutter)
            {
                const int offset = (int) (std::fmod(scatterPhase * 4.0, 1.0) * (double) sliceSamples);
                const int readIdx = (scatterWrite - sliceSamples + offset + kScatterMaxSamples) % kScatterMaxSamples;
                const float gate = (std::fmod(scatterPhase * 8.0, 1.0) < (0.55 + 0.35 * toneVal)) ? 1.0f : 0.12f;
                wetL = scatterBufL[(size_t) readIdx] * gate;
                wetR = scatterBufR[(size_t) readIdx] * gate;
            }
            else
            {
                wetL = dryL;
                wetR = dryR;
            }
            scatterWrite = (scatterWrite + 1) % kScatterMaxSamples;
        }
        else
        {
            // 12-band real-time channel Vocoder (Vocoder / Robot / Choir / Sub Bass)
            float carrier = 0.0f;
            if (currentMode == Robot)
            {
                const float saw1 = polySaw(oscPhase[0], fOct);
                const float sq   = oscPhase[0] < (0.5f - 0.2f * charVal) ? 0.65f : -0.65f;
                carrier = saw1 * 0.6f + sq * 0.55f;
            }
            else if (currentMode == Choir)
            {
                const float c0 = polySaw(oscPhase[0], fRoot);
                const float c1 = polySaw(oscPhase[1], fThird);
                const float c2 = polySaw(oscPhase[2], fFifth);
                const float c3 = polySaw(oscPhase[3], fOct * (1.0f + 0.004f * charVal));
                carrier = (c0 * 0.45f + c1 * 0.35f + c2 * 0.35f + c3 * 0.4f);
            }
            else if (currentMode == SubBass)
            {
                const float sub = polySaw(oscPhase[0], fRoot);
                const float fifth = polySaw(oscPhase[1], fRoot * 1.5f);
                carrier = sub * 0.85f + fifth * (0.25f + 0.35f * charVal);
            }
            else // Classic Vocoder
            {
                const float s0 = polySaw(oscPhase[0], fRoot);
                const float s1 = polySaw(oscPhase[1], fOct);
                const float s2 = polySaw(oscPhase[2], fFifth * (1.0f + 0.003f * charVal));
                carrier = s0 * 0.55f + s1 * 0.45f + s2 * (0.2f + 0.4f * charVal);
            }

            float sumL = 0.0f, sumR = 0.0f;
            for (int b = 0; b < kBands; ++b)
            {
                const float mBand = modFilters[(size_t) b].process(mono);
                const float mag = std::abs(mBand);
                float& env = envelopes[(size_t) b];
                env += (mag - env) * (mag > env ? envAtk : envRel);

                const float cBand = carFilters[(size_t) b].process(carrier);
                // Tone tilts upper vocal formants for extra clarity
                const float tilt = 0.55f + ((float) b / (float) (kBands - 1)) * (0.2f + 1.25f * toneVal);
                const float bandOut = cBand * env * 6.8f * tilt;
                if ((b & 1) == 0)
                {
                    sumL += bandOut;
                    sumR += bandOut * (1.0f - 0.35f * charVal);
                }
                else
                {
                    sumL += bandOut * (1.0f - 0.35f * charVal);
                    sumR += bandOut;
                }
            }
            // Soft-limit vocoder output for bulletproof couch headroom
            wetL = std::tanh(sumL * 1.35f);
            wetR = std::tanh(sumR * 1.35f);
        }

        const auto [dryGain, wetGain] = mixGains(smoothedMix);
        chL[i] = dryL * dryGain + wetL * wetGain;
        if (numCh > 1)
            chR[i] = dryR * dryGain + wetR * wetGain;
    }
}
