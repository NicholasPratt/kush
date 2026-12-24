#pragma once

#include "CouchVisuals.h"
#include "Session.h"
#include <juce_graphics/juce_graphics.h>
#include <array>
#include <cmath>
#include <vector>

namespace Kush
{
    /**
        Graphical, non-synthesist-friendly visuals for Kush's Synthesizer Sound page and Mixer FX/Sends:
        - Live sculpted OLED synth display (filter curve, animated engine waveform, ADSR silhouette, FX glow).
        - Purpose-built mini visual widgets per synth control (filter slopes, resonance fangs, highlighted ADSR
          segments, animated waveforms, rhythm dip curves, fiery overdrive waves, echo trails, reverb halos).
        - Plain-English beginner-friendly captions for every parameter so non-synthesists immediately grasp
          what each control does without jargon.
        - Compact graphical send dials and FX stompbox badges for the Mixer.
    */
    namespace SynthVisuals
    {
        using Area = juce::Rectangle<float>;

        enum class ControlKind
        {
            FilterCutoff,
            FilterResonance,
            FilterHighPass,
            EnvAttack,
            EnvDecay,
            EnvSustain,
            EnvRelease,
            WaveSaw,
            WavePulse,
            WaveMulti,
            WaveWobble,
            WaveFM,
            WaveGlide,
            WaveNoise,
            WaveSub,
            RhythmPump,
            Overdrive,
            EchoTrails,
            ReverbHalos,
            PanArc,
            PitchArc,
            DiscreteChoice,
            LevelMeter
        };

        enum class ControlGroup
        {
            Tone,   // Filter / brightness / pitch
            Voice,  // Oscillator / engine character
            Shape,  // Envelope (fade in / down / hold / out)
            Groove, // Pump / duck / LFO / wub speed
            Space   // Dirt / echo / reverb / pan / volume
        };

        struct ControlMeta
        {
            ControlKind kind = ControlKind::LevelMeter;
            ControlGroup group = ControlGroup::Tone;
            const char* hint = "Adjust this sound parameter";
            const char* shortGroup = "TONE";
        };

        inline ControlMeta describeControl(const juce::String& name, float step)
        {
            if (name == "Brightness" || name == "Tone" || name == "AIRA tone")
                return { ControlKind::FilterCutoff, ControlGroup::Tone, "Dark & warm  <-->  Bright & sparkling", "TONE" };
            if (name == "Wah")
                return { ControlKind::FilterCutoff, ControlGroup::Voice, "Funky touch-sensitive auto-wah sweep", "PEDAL" };
            if (name == "Comp")
                return { ControlKind::RhythmPump, ControlGroup::Shape, "Evens out picking & adds singing sustain", "PEDAL" };
            if (name == "Drive")
                return { ControlKind::Overdrive, ControlGroup::Space, "Clean chime  <-->  Warm tube crunch & fuzz", "AMP" };
            if (name == "Mod")
                return { ControlKind::WaveMulti, ControlGroup::Voice, "Vintage chorus, flanger, phaser & tremolo", "PEDAL" };
            if (name == "Delay" || name == "Delay fb")
                return { ControlKind::EchoTrails, ControlGroup::Space, "Slapback & atmospheric echo repeats", "PEDAL" };
            if (name == "Amp verb")
                return { ControlKind::ReverbHalos, ControlGroup::Space, "Lush studio hall & spring amp ambience", "PEDAL" };
            if (name == "Limit")
                return { ControlKind::LevelMeter, ControlGroup::Space, "Tightens low-end bass peaks cleanly", "PEDAL" };
            if (name == "Noise gate")
                return { ControlKind::FilterHighPass, ControlGroup::Shape, "Silences hum & room noise between notes", "GATE" };
            if (name == "Auto-Correct")
                return { ControlKind::PitchArc, ControlGroup::Tone, "Snaps vocals smoothly into Kush's song key", "TUNE" };
            if (name == "Snap speed")
                return { ControlKind::WaveGlide, ControlGroup::Tone, "Instant hard auto-tune  <-->  Natural glide", "TUNE" };
            if (name == "AIRA mode")
                return { ControlKind::DiscreteChoice, ControlGroup::Voice, "Vocoder / Robot / Choir / Megaphone / Scatter / Sub", "AIRA" };
            if (name == "AIRA mix")
                return { ControlKind::WaveFM, ControlGroup::Voice, "Blends dry voice with Roland AIRA vocal synth", "AIRA" };
            if (name == "AIRA grit")
                return { ControlKind::Overdrive, ControlGroup::Groove, "Harmonic bite, scatter intensity & stereo spread", "AIRA" };
            if (name == "Formant")
                return { ControlKind::WaveMulti, ControlGroup::Voice, "Deep monster voice  <-->  Bright airy timbre", "VOICE" };
            if (name == "Doubler" || name == "Wide voice")
                return { ControlKind::WaveMulti, ControlGroup::Space, "Stacks wide stereo double-tracked harmonies", "SPACE" };
            if (name == "Pitch mix")
                return { ControlKind::LevelMeter, ControlGroup::Voice, "Blends pitched & formant-shifted voice", "VOICE" };
            if (name == "Cabinet" || name == "Amp model" || name == "Mod type")
                return { ControlKind::DiscreteChoice, ControlGroup::Voice, "Cycles modelled Hachi amp, pedal & speaker cabs", "RIG" };
            if (name == "Bite")
                return { ControlKind::FilterResonance, ControlGroup::Tone, "Smooth edge  <-->  Sharp resonant acid peak", "TONE" };
            if (name == "Low cut")
                return { ControlKind::FilterHighPass, ControlGroup::Tone, "Full bass  <-->  Trims muddy low end", "TONE" };
            if (name == "Fade in" || name == "Attack")
                return { ControlKind::EnvAttack, ControlGroup::Shape, "Instant punch  <-->  Slow rising swell", "SHAPE" };
            if (name == "Fade down" || name == "Decay" || name == "Length")
                return { ControlKind::EnvDecay, ControlGroup::Shape, "Snappy & short  <-->  Long drifting decay", "SHAPE" };
            if (name == "Hold level" || name == "Sustain")
                return { ControlKind::EnvSustain, ControlGroup::Shape, "Plucky drop  <-->  Full sustained hold", "SHAPE" };
            if (name == "Fade out" || name == "Release")
                return { ControlKind::EnvRelease, ControlGroup::Shape, "Stops tight  <-->  Lingering tail after note", "SHAPE" };
            if (name == "Punch")
                return { ControlKind::FilterCutoff, ControlGroup::Voice, "Soft mellow hit  <-->  Snappy filter zap", "VOICE" };
            if (name == "Growl" || name == "Colour" || name == "Clang")
                return { ControlKind::WaveFM, ControlGroup::Voice, "Pure smooth tone  <-->  Metallic FM grit", "VOICE" };
            if (name == "Wobble")
                return { ControlKind::WaveWobble, ControlGroup::Groove, "Steady bass  <-->  Deep pulsing wub wave", "GROOVE" };
            if (name == "Wub speed" || name == "Pump rate" || name == "LFO rate" || name == "LFO delay")
                return { ControlKind::RhythmPump, ControlGroup::Groove, "Slow hypnotic sway  <-->  Fast beat-synced pulse", "GROOVE" };
            if (name == "Pump")
                return { ControlKind::RhythmPump, ControlGroup::Groove, "Steady level  <-->  Dancefloor beat-synced swell", "GROOVE" };
            if (name == "Duck")
                return { ControlKind::RhythmPump, ControlGroup::Groove, "No pump  <-->  Dips cleanly out of the kick's way", "GROOVE" };
            if (name == "Detune" || name == "Width" || name == "Fullness" || name == "Ensemble" || name == "Chorus" || name == "Octaves")
                return { ControlKind::WaveMulti, ControlGroup::Voice, "Focused solo voice  <-->  Huge lush stacked chorus", "VOICE" };
            if (name == "Shimmer" || name == "Ring" || name == "Pick")
                return { ControlKind::WaveFM, ControlGroup::Voice, "Soft & mellow  <-->  Sparkling harmonic overtones", "VOICE" };
            if (name == "Motion" || name == "Pulse width" || name == "Pulse")
                return { ControlKind::WavePulse, ControlGroup::Voice, "Classic hollow square  <-->  Thin swirling pulse", "VOICE" };
            if (name == "Saw")
                return { ControlKind::WaveSaw, ControlGroup::Voice, "Adds rich buzzy analog sawtooth wave", "VOICE" };
            if (name == "Sub")
                return { ControlKind::WaveSub, ControlGroup::Voice, "Adds deep floor-shaking sub-octave weight", "VOICE" };
            if (name == "Noise" || name == "Hiss & hum")
                return { ControlKind::WaveNoise, ControlGroup::Voice, "Adds airy analog breath, hiss & vintage grit", "VOICE" };
            if (name == "Slide" || name == "Bounce" || name == "Vibrato")
                return { ControlKind::WaveGlide, ControlGroup::Voice, "Crisp steps  <-->  Smooth gliding pitch bend", "VOICE" };
            if (name == "Filter LFO")
                return { ControlKind::WaveWobble, ControlGroup::Groove, "Sweeps tone brightness up & down automatically", "GROOVE" };
            if (name == "Dirt" || name == "Distortion")
                return { ControlKind::Overdrive, ControlGroup::Space, "Clean tone  <-->  Warm fiery tube crunch", "FX" };
            if (name == "Echo" || name == "Echo send")
                return { ControlKind::EchoTrails, ControlGroup::Space, "Dry & close  <-->  Bouncing rhythmic stereo echo", "SPACE" };
            if (name == "Reverb" || name == "Reverb send")
                return { ControlKind::ReverbHalos, ControlGroup::Space, "Tight studio  <-->  Huge dreamy hall space", "SPACE" };
            if (name == "Pan")
                return { ControlKind::PanArc, ControlGroup::Space, "Places the sound left, centre, or right", "SPACE" };
            if (name == "Pitch" || name == "Fine tune")
                return { ControlKind::PitchArc, ControlGroup::Tone, "Tunes the sound deeper or higher", "TONE" };
            if (step > 0.08f)
                return { ControlKind::DiscreteChoice, ControlGroup::Voice, "Left / Right flips between voice modes", "MODE" };
            return { ControlKind::LevelMeter, ControlGroup::Space, "Controls output strength & touch sensitivity", "LEVEL" };
        }

        inline juce::Colour groupColour(ControlGroup g, juce::Colour trackCol, juce::Colour leaf, juce::Colour aura, juce::Colour prism)
        {
            switch (g)
            {
                case ControlGroup::Tone:   return trackCol;
                case ControlGroup::Voice:  return trackCol.interpolatedWith(prism, 0.55f);
                case ControlGroup::Shape:  return leaf;
                case ControlGroup::Groove: return aura.interpolatedWith(trackCol, 0.35f);
                case ControlGroup::Space:  return prism.interpolatedWith(leaf, 0.40f);
            }
            return trackCol;
        }

        /** Snapshot of key synth values extracted from the track's live macros for the Hero Scope. */
        struct SynthSnapshot
        {
            float brightness = 0.65f;
            float bite = 0.2f;
            float depth = 0.35f;
            float character = 0.3f;
            float attack = 0.05f;
            float decay = 0.35f;
            float sustain = 0.6f;
            float release = 0.25f;
            float pump = 0.0f;
            float dirt = 0.0f;
            float duck = 0.0f;
            float echo = 0.0f;
            float reverb = 0.0f;
            float saw = 0.8f;
            float pulse = 0.0f;
            float sub = 0.2f;
            float noise = 0.0f;
            bool isDrums = false;
            juce::String engineName;
        };

        inline SynthSnapshot readSnapshot(const std::vector<Session::Macro>& macros,
                                          const juce::String& engineName,
                                          bool isDrums)
        {
            SynthSnapshot s;
            s.isDrums = isDrums;
            s.engineName = engineName;
            for (const auto& m : macros)
            {
                const float v = juce::jlimit(0.0f, 1.0f, m.get());
                if (m.name == "Brightness" || m.name == "Tone") s.brightness = v;
                else if (m.name == "Bite" || m.name == "Clang") s.bite = v;
                else if (m.name == "Punch" || m.name == "Growl" || m.name == "Fullness" || m.name == "Wobble"
                         || m.name == "Detune" || m.name == "Motion" || m.name == "Octaves" || m.name == "Ring" || m.name == "Bounce")
                    s.depth = v;
                else if (m.name == "Width" || m.name == "Shimmer" || m.name == "Colour" || m.name == "Ensemble"
                         || m.name == "Pick" || m.name == "Slide" || m.name == "Wub speed")
                    s.character = v;
                else if (m.name == "Fade in" || m.name == "Attack") s.attack = v;
                else if (m.name == "Fade down" || m.name == "Decay" || m.name == "Length") s.decay = v;
                else if (m.name == "Hold level" || m.name == "Sustain") s.sustain = v;
                else if (m.name == "Fade out" || m.name == "Release") s.release = v;
                else if (m.name == "Pump") s.pump = v;
                else if (m.name == "Dirt" || m.name == "Distortion" || m.name == "Drive" || m.name == "AIRA grit") s.dirt = v;
                else if (m.name == "Duck" || m.name == "Comp") s.duck = v;
                else if (m.name == "Echo" || m.name == "Echo send" || m.name == "Delay") s.echo = v;
                else if (m.name == "Reverb" || m.name == "Reverb send" || m.name == "Amp verb") s.reverb = v;
                else if (m.name == "AIRA mix" || m.name == "Auto-Correct" || m.name == "Wah") s.depth = juce::jmax(s.depth, v);
                else if (m.name == "Mod" || m.name == "Doubler" || m.name == "Formant") s.character = juce::jmax(s.character, v);
                else if (m.name == "Saw") s.saw = v;
                else if (m.name == "Pulse") s.pulse = v;
                else if (m.name == "Sub") s.sub = v;
                else if (m.name == "Noise") s.noise = v;
            }
            return s;
        }

        //----------------------------------------------------------------------
        // HERO LIVE GRAPHICAL SYNTH VISUALIZER (Filter + Engine Waveform + ADSR + Pattern Strip)
        //----------------------------------------------------------------------
        inline void paintSynthScope(juce::Graphics& g,
                                    Area box,
                                    const SynthSnapshot& s,
                                    const Pattern& pattern,
                                    int playStep,
                                    int firstStep,
                                    bool isDrums,
                                    int cursorPitch,
                                    const AudioReactor& audio,
                                    juce::Colour kBack,
                                    juce::Colour kCell,
                                    juce::Colour kText,
                                    juce::Colour kDim,
                                    juce::Colour kLeaf,
                                    juce::Colour trackCol,
                                    float intensity)
        {
            const float t = (float) audio.clock;
            const float energy = audio.energy;
            const float pulse = audio.kickPulse;

            // OLED dark glass canvas
            g.setColour(kBack.darker(0.25f));
            g.fillRoundedRectangle(box, 12.0f);

            {
                juce::Graphics::ScopedSaveState save(g);
                juce::Path clip;
                clip.addRoundedRectangle(box, 12.0f);
                g.reduceClipRegion(clip);

                const Area scope = box.withTrimmedBottom(15.0f).reduced(6.0f, 5.0f);
                const float w = scope.getWidth();
                const float h = scope.getHeight();
                const float x0 = scope.getX();
                const float y0 = scope.getY();
                const float midY = scope.getCentreY();

                // Subtle technical-yet-warm oscilloscope grid
                g.setColour(kCell.withAlpha(0.38f));
                for (int i = 1; i < 4; ++i)
                    g.fillRect(x0 + w * (float) i / 4.0f, y0, 1.0f, h);
                g.fillRect(x0, midY, w, 1.0f);

                // 1. Space aura (Reverb + Echo atmospheric glow)
                const float spaceAmt = juce::jlimit(0.0f, 1.0f, s.reverb * 0.7f + s.echo * 0.55f);
                if (spaceAmt > 0.03f)
                {
                    g.setGradientFill(juce::ColourGradient(kLeaf.withAlpha(0.22f * spaceAmt),
                                                           scope.getCentreX(), scope.getBottom(),
                                                           kLeaf.withAlpha(0.0f),
                                                           scope.getCentreX(), scope.getY(), false));
                    g.fillRect(scope);
                }

                // Special Vocal 12-band AIRA Vocoder spectrum backdrop when on Vocal rig!
                if (s.engineName == "Vocal")
                {
                    constexpr int kVocBands = 12;
                    const float bw = (w - 12.0f) / (float) kVocBands;
                    for (int b = 0; b < kVocBands; ++b)
                    {
                        const float env = 0.22f + 0.68f * (0.5f + 0.5f * std::sin(t * (2.4f + (float) (b % 4) * 0.7f) + (float) b * 0.85f))
                                          * (0.35f + 0.65f * juce::jmax(s.depth, energy));
                        const float bh = env * (h - 6.0f);
                        const auto bCol = trackCol.interpolatedWith(kLeaf, (float) b / (float) (kVocBands - 1));
                        g.setColour(bCol.withAlpha(0.28f + 0.28f * s.depth));
                        g.fillRoundedRectangle(x0 + 6.0f + (float) b * bw + 2.0f, scope.getBottom() - bh,
                                               juce::jmax(3.0f, bw - 4.0f), bh, 3.0f);
                    }
                }
                // 2. Sculpted Filter Response Curve (shows Brightness cutoff + Bite resonant peak!)
                else if (!isDrums)
                {
                    const float cutNorm = juce::jlimit(0.12f, 0.94f, 0.14f + s.brightness * 0.78f);
                    const float wobShift = (s.engineName == "Wub" ? std::sin(t * (2.5f + s.character * 9.0f)) * s.depth * 0.22f : 0.0f);
                    const float fc = juce::jlimit(0.10f, 0.95f, cutNorm + wobShift);
                    const float qPeak = s.bite * 0.58f;

                    juce::Path fillCurve, strokeCurve;
                    constexpr int pts = 44;
                    for (int i = 0; i <= pts; ++i)
                    {
                        const float u = (float) i / (float) pts;
                        // Smooth low-pass shelf + Gaussian resonance peak at cutoff
                        const float ratio = u / juce::jmax(0.05f, fc);
                        const float lp = 1.0f / std::sqrt(1.0f + std::pow(ratio, 6.0f));
                        const float dist = (u - fc) / 0.075f;
                        const float res = qPeak * std::exp(-dist * dist);
                        const float mag = juce::jlimit(0.04f, 1.0f, lp * 0.62f + res);
                        const float px = x0 + u * w;
                        const float py = scope.getBottom() - mag * (h - 4.0f);
                        if (i == 0)
                        {
                            fillCurve.startNewSubPath(px, scope.getBottom());
                            fillCurve.lineTo(px, py);
                            strokeCurve.startNewSubPath(px, py);
                        }
                        else
                        {
                            fillCurve.lineTo(px, py);
                            strokeCurve.lineTo(px, py);
                        }
                    }
                    fillCurve.lineTo(scope.getRight(), scope.getBottom());
                    fillCurve.closeSubPath();

                    const juce::Colour filterCol = trackCol.interpolatedWith(juce::Colour(0xffff7842), s.dirt * 0.6f);
                    g.setGradientFill(juce::ColourGradient(filterCol.withAlpha(0.32f), x0, y0,
                                                           filterCol.withAlpha(0.04f), x0, scope.getBottom(), false));
                    g.fillPath(fillCurve);
                    g.setColour(filterCol.withAlpha(0.72f));
                    g.strokePath(strokeCurve, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                }

                // 3. Live Animated Sculpted Engine Waveform!
                const float pumpWave = (s.pump > 0.03f || s.duck > 0.03f)
                    ? (1.0f - juce::jmax(s.pump, s.duck) * 0.45f * std::pow(1.0f - std::fmod(t * 2.0f, 1.0f), 2.5f))
                    : 1.0f;
                const float amp = h * (0.28f + 0.14f * energy) * pumpWave;

                // If Echo is active, draw a soft trailing ghost waveform behind the live wave
                const int passes = s.echo > 0.08f ? 2 : 1;
                for (int pass = passes - 1; pass >= 0; --pass)
                {
                    const bool ghost = pass == 1;
                    const float phaseOff = ghost ? -0.9f : 0.0f;
                    juce::Path wave;
                    constexpr int segs = 56;
                    for (int i = 0; i <= segs; ++i)
                    {
                        const float u = (float) i / (float) segs;
                        const float ph = u * 3.0f + t * (1.8f + s.character * 1.4f) + phaseOff;
                        float val = 0.0f;

                        if (isDrums)
                        {
                            // Punchy decaying drum transient with pitch-bend sweep + metallic FM clang
                            const float env = std::exp(-u * (1.8f + (1.0f - s.decay) * 4.5f));
                            const float pitchSweep = 1.0f + s.depth * 3.2f * std::exp(-u * 6.0f);
                            const float body = std::sin(u * 14.0f * pitchSweep + t * 4.0f);
                            const float clang = s.bite * 0.65f * std::sin(u * 47.0f + t * 9.0f);
                            val = (body + clang) * env;
                        }
                        else if (s.engineName == "Super Saw" || s.engineName == "Strings" || s.engineName == "String Machine")
                        {
                            // Layered detuned saw/string chorus voices
                            const float det = 0.08f + s.depth * 0.35f;
                            const float saw1 = 2.0f * (ph - std::floor(ph)) - 1.0f;
                            const float ph2 = ph * (1.0f + det) + 0.33f;
                            const float saw2 = 2.0f * (ph2 - std::floor(ph2)) - 1.0f;
                            const float ph3 = ph * (1.0f - det) + 0.67f;
                            const float saw3 = 2.0f * (ph3 - std::floor(ph3)) - 1.0f;
                            val = (saw1 + saw2 * 0.7f + saw3 * 0.7f) * 0.45f;
                        }
                        else if (s.engineName == "Phat Pulse")
                        {
                            const float pw = 0.5f + 0.35f * std::sin(t * 2.2f) * s.depth;
                            const float frac = ph - std::floor(ph);
                            const float sq = frac < pw ? 0.85f : -0.85f;
                            const float subW = s.character * 0.45f * std::sin(ph * juce::MathConstants<float>::pi);
                            val = sq * 0.7f + subW;
                        }
                        else if (s.engineName == "Classic FM")
                        {
                            const float ratio = 1.0f + std::round(s.character * 6.0f);
                            const float carrier = std::sin(ph * juce::MathConstants<float>::twoPi
                                                           + (0.5f + s.depth * 3.4f) * std::sin(ph * ratio * juce::MathConstants<float>::twoPi));
                            const float tine = s.engineName == "Classic FM"
                                ? 0.28f * s.depth * std::sin(ph * (ratio * 2.0f) * juce::MathConstants<float>::twoPi)
                                : 0.0f;
                            val = juce::jlimit(-1.0f, 1.0f, carrier * 0.85f + tine);
                        }
                        else if (s.engineName == "Wub")
                        {
                            const float lfo = 0.5f + 0.5f * std::sin(t * (2.5f + s.character * 9.0f));
                            const float mod = (0.3f + s.depth * 2.2f * lfo);
                            val = std::tanh(std::sin(ph * juce::MathConstants<float>::twoPi) * (1.2f + mod * 1.4f));
                        }
                        else if (s.engineName == "Karplus")
                        {
                            const float decay = std::exp(-u * (0.8f + (1.0f - s.depth) * 2.4f));
                            val = std::sin(ph * juce::MathConstants<float>::twoPi) * decay
                                  + s.character * 0.35f * std::sin(ph * 3.0f * juce::MathConstants<float>::twoPi) * decay;
                        }
                        else if (s.engineName == "Dub Siren")
                        {
                            const float sweep = 1.0f + (0.4f + s.depth * 1.4f) * std::sin(t * 4.5f + u * 2.5f);
                            const float p = ph * sweep;
                            val = ((p - std::floor(p)) < 0.5f ? 0.85f : -0.85f) * (0.75f + 0.25f * std::sin(t * 9.0f));
                        }
                        else if (s.engineName == "Acid 303")
                        {
                            const float sawA = 2.0f * (ph - std::floor(ph)) - 1.0f;
                            const float squelch = std::sin(ph * juce::MathConstants<float>::twoPi * (3.0f + s.bite * 5.0f)) * s.bite * 0.55f;
                            val = std::tanh((sawA + squelch) * (1.2f + s.depth * 1.5f));
                        }
                        else if (s.engineName == "Reese & Hoover")
                        {
                            const float p1 = ph, p2 = ph * (1.05f + s.depth * 0.12f);
                            const float s1 = 2.0f * (p1 - std::floor(p1)) - 1.0f;
                            const float s2 = 2.0f * (p2 - std::floor(p2)) - 1.0f;
                            val = std::tanh((s1 + s2 + 0.6f * std::sin(ph * juce::MathConstants<float>::pi)) * 0.65f);
                        }
                        else if (s.engineName == "Chip & Lo-Fi")
                        {
                            const float raw = ((ph - std::floor(ph)) < 0.25f ? 0.8f : -0.8f);
                            val = std::round(raw * 4.0f) / 4.0f;
                        }
                        else if (s.engineName == "Vocal Synth")
                        {
                            const float formant = std::sin(ph * juce::MathConstants<float>::twoPi * (2.5f + s.brightness * 3.5f));
                            const float carrier = std::sin(ph * juce::MathConstants<float>::twoPi + 0.4f * std::sin(t * 5.0f));
                            val = juce::jlimit(-1.0f, 1.0f, 0.55f * carrier + 0.45f * formant * (0.5f + 0.5f * std::sin(u * 3.14159f)));
                        }
                        else
                        {
                            // Classic Analog / Sampler blend
                            const float sawW = (2.0f * (ph - std::floor(ph)) - 1.0f) * s.saw;
                            const float pulW = ((ph - std::floor(ph)) < 0.5f ? 0.8f : -0.8f) * s.pulse;
                            const float subW = std::sin(ph * juce::MathConstants<float>::pi) * s.sub;
                            const float sineW = std::sin(ph * juce::MathConstants<float>::twoPi) * 0.55f;
                            val = juce::jlimit(-1.0f, 1.0f, (sawW * 0.55f + pulW * 0.55f + subW * 0.45f + sineW * (1.0f - 0.5f * s.saw)));
                        }

                        // Dirt / overdrive soft-clipping & fiery harmonics
                        if (s.dirt > 0.02f)
                            val = std::tanh(val * (1.0f + s.dirt * 4.5f));
                        // Filter brightness smooths sharp edges visually
                        val *= (0.55f + 0.45f * s.brightness);
                        // Blend in live audio scope wiggle when playing!
                        const float liveSample = audio.wave[(size_t) juce::jlimit(0, (int) audio.wave.size() - 1, (int) (u * (float) (audio.wave.size() - 1)))];
                        val = juce::jlimit(-1.0f, 1.0f, val * 0.72f + liveSample * (0.55f + 0.35f * energy));

                        const float px = x0 + u * w;
                        const float py = midY - val * amp;
                        if (i == 0) wave.startNewSubPath(px, py);
                        else wave.lineTo(px, py);
                    }

                    const juce::Colour waveCol = ghost
                        ? kLeaf.withAlpha(0.32f * s.echo)
                        : trackCol.interpolatedWith(kText, 0.35f).interpolatedWith(juce::Colour(0xffff9642), s.dirt * 0.45f);
                    if (!ghost && intensity > 0.01f)
                    {
                        g.setColour(waveCol.withAlpha(0.28f));
                        g.strokePath(wave, juce::PathStrokeType(4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    }
                    g.setColour(waveCol);
                    g.strokePath(wave, juce::PathStrokeType(ghost ? 1.4f : 2.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                }

                // 4. Mini ADSR Envelope Silhouette Pill in the top-right corner of the OLED display
                if (!isDrums)
                {
                    const Area envBox { scope.getRight() - 62.0f, scope.getY() + 2.0f, 58.0f, 22.0f };
                    g.setColour(kBack.withAlpha(0.75f));
                    g.fillRoundedRectangle(envBox, 5.0f);
                    const Area ei = envBox.reduced(4.0f, 3.0f);
                    const float ax = ei.getX() + ei.getWidth() * (0.06f + s.attack * 0.24f);
                    const float dx = ax + ei.getWidth() * (0.08f + s.decay * 0.24f);
                    const float sx = dx + ei.getWidth() * 0.20f;
                    const float rx = juce::jmin(ei.getRight(), sx + ei.getWidth() * (0.06f + s.release * 0.24f));
                    const float sy = ei.getBottom() - s.sustain * ei.getHeight();
                    juce::Path env;
                    env.startNewSubPath(ei.getX(), ei.getBottom());
                    env.lineTo(ax, ei.getY());
                    env.lineTo(dx, sy);
                    env.lineTo(sx, sy);
                    env.lineTo(rx, ei.getBottom());
                    g.setColour(kLeaf.withAlpha(0.9f));
                    g.strokePath(env, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                }

                // 5. Sleek 16-step live pattern pulse bar tucked cleanly along the bottom edge
                const float stripY = box.getBottom() - 11.0f;
                const float stepW = (box.getWidth() - 16.0f) / 16.0f;
                for (int i = 0; i < 16; ++i)
                {
                    const int at = firstStep + i;
                    const float sx = box.getX() + 8.0f + (float) i * stepW;
                    bool hasNote = false;
                    for (const auto& note : pattern.notes)
                    {
                        if (at >= note.step && at < note.step + note.length
                            && (!isDrums || note.pitch == cursorPitch))
                        {
                            hasNote = true;
                            break;
                        }
                    }
                    const bool isPlay = (playStep == at);
                    g.setColour(isPlay ? kText : hasNote ? trackCol : (i % 4 == 0 ? kDim.withAlpha(0.45f) : kCell));
                    g.fillRoundedRectangle(sx + 1.0f, stripY, juce::jmax(2.0f, stepW - 2.5f), isPlay ? 6.5f : 5.0f, 2.0f);
                }
            }

            // Crisp OLED glass bezel
            g.setColour(trackCol.withAlpha(0.32f + 0.18f * pulse));
            g.drawRoundedRectangle(box, 12.0f, 1.4f);
        }

        //----------------------------------------------------------------------
        // PURPOSE-BUILT MINI VISUAL WIDGET FOR EACH SYNTH CONTROL
        //----------------------------------------------------------------------
        inline void paintControlVisual(juce::Graphics& g,
                                       Area box,
                                       ControlKind kind,
                                       float amount,
                                       const AudioReactor& audio,
                                       juce::Colour col,
                                       juce::Colour kBack,
                                       juce::Colour kCell,
                                       juce::Colour kText,
                                       bool focused,
                                       const SynthSnapshot& snap)
        {
            const float t = (float) audio.clock;
            const float v = juce::jlimit(0.0f, 1.0f, amount);

            // Recessed mini screen backdrop
            g.setColour(kBack.withAlpha(focused ? 0.92f : 0.72f));
            g.fillRoundedRectangle(box, 7.0f);
            g.setColour((focused ? col : kCell).withAlpha(focused ? 0.65f : 0.45f));
            g.drawRoundedRectangle(box, 7.0f, 1.0f);

            const Area in = box.reduced(4.0f, 3.5f);
            const float x0 = in.getX(), y0 = in.getY(), w = in.getWidth(), h = in.getHeight(), midY = in.getCentreY();

            switch (kind)
            {
                case ControlKind::FilterCutoff:
                {
                    const float fc = 0.14f + v * 0.78f;
                    juce::Path fill, line;
                    for (int i = 0; i <= 18; ++i)
                    {
                        const float u = (float) i / 18.0f;
                        const float r = u / juce::jmax(0.06f, fc);
                        const float lp = 1.0f / std::sqrt(1.0f + std::pow(r, 6.0f));
                        const float px = x0 + u * w;
                        const float py = in.getBottom() - lp * (h * 0.85f);
                        if (i == 0) { fill.startNewSubPath(px, in.getBottom()); fill.lineTo(px, py); line.startNewSubPath(px, py); }
                        else { fill.lineTo(px, py); line.lineTo(px, py); }
                    }
                    fill.lineTo(in.getRight(), in.getBottom());
                    fill.closeSubPath();
                    g.setColour(col.withAlpha(0.28f));
                    g.fillPath(fill);
                    g.setColour(col);
                    g.strokePath(line, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    g.setColour(kText);
                    g.fillEllipse(x0 + fc * w - 2.5f, in.getBottom() - h * 0.65f - 2.5f, 5.0f, 5.0f);
                    break;
                }
                case ControlKind::FilterResonance:
                {
                    const float fc = 0.56f;
                    juce::Path fill, line;
                    for (int i = 0; i <= 20; ++i)
                    {
                        const float u = (float) i / 20.0f;
                        const float lp = 1.0f / std::sqrt(1.0f + std::pow(u / fc, 6.0f));
                        const float d = (u - fc) / 0.11f;
                        const float peak = v * 0.72f * std::exp(-d * d);
                        const float mag = juce::jlimit(0.05f, 1.0f, lp * 0.34f + peak);
                        const float px = x0 + u * w;
                        const float py = in.getBottom() - mag * h;
                        if (i == 0) { fill.startNewSubPath(px, in.getBottom()); fill.lineTo(px, py); line.startNewSubPath(px, py); }
                        else { fill.lineTo(px, py); line.lineTo(px, py); }
                    }
                    fill.lineTo(in.getRight(), in.getBottom());
                    fill.closeSubPath();
                    const auto hotCol = col.interpolatedWith(juce::Colour(0xffffdf59), v * 0.55f);
                    g.setColour(hotCol.withAlpha(0.28f));
                    g.fillPath(fill);
                    g.setColour(hotCol);
                    g.strokePath(line, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    break;
                }
                case ControlKind::FilterHighPass:
                {
                    const float fc = 0.10f + v * 0.76f;
                    juce::Path fill, line;
                    for (int i = 0; i <= 18; ++i)
                    {
                        const float u = (float) i / 18.0f;
                        const float r = fc / juce::jmax(0.04f, u);
                        const float hp = 1.0f / std::sqrt(1.0f + std::pow(r, 6.0f));
                        const float px = x0 + u * w;
                        const float py = in.getBottom() - hp * (h * 0.85f);
                        if (i == 0) { fill.startNewSubPath(px, in.getBottom()); fill.lineTo(px, py); line.startNewSubPath(px, py); }
                        else { fill.lineTo(px, py); line.lineTo(px, py); }
                    }
                    fill.lineTo(in.getRight(), in.getBottom());
                    fill.closeSubPath();
                    g.setColour(col.withAlpha(0.28f));
                    g.fillPath(fill);
                    g.setColour(col);
                    g.strokePath(line, juce::PathStrokeType(1.8f));
                    break;
                }
                case ControlKind::EnvAttack:
                case ControlKind::EnvDecay:
                case ControlKind::EnvSustain:
                case ControlKind::EnvRelease:
                {
                    // Full ADSR curve dimly drawn, with the active segment glowing bright!
                    const float a = kind == ControlKind::EnvAttack ? v : snap.attack;
                    const float d = kind == ControlKind::EnvDecay ? v : snap.decay;
                    const float s = kind == ControlKind::EnvSustain ? v : snap.sustain;
                    const float r = kind == ControlKind::EnvRelease ? v : snap.release;
                    const float p0x = x0, p0y = in.getBottom();
                    const float p1x = x0 + w * (0.08f + a * 0.24f), p1y = y0 + 1.0f;
                    const float p2x = p1x + w * (0.08f + d * 0.24f), p2y = in.getBottom() - s * (h - 2.0f);
                    const float p3x = p2x + w * 0.18f, p3y = p2y;
                    const float p4x = juce::jmin(in.getRight(), p3x + w * (0.08f + r * 0.24f)), p4y = in.getBottom();

                    juce::Path full;
                    full.startNewSubPath(p0x, p0y);
                    full.lineTo(p1x, p1y);
                    full.lineTo(p2x, p2y);
                    full.lineTo(p3x, p3y);
                    full.lineTo(p4x, p4y);
                    g.setColour(col.withAlpha(0.32f));
                    g.strokePath(full, juce::PathStrokeType(1.4f));

                    // Highlight the exact segment this control edits!
                    juce::Path seg;
                    juce::Point<float> dot;
                    if (kind == ControlKind::EnvAttack)       { seg.startNewSubPath(p0x, p0y); seg.lineTo(p1x, p1y); dot = { p1x, p1y }; }
                    else if (kind == ControlKind::EnvDecay)   { seg.startNewSubPath(p1x, p1y); seg.lineTo(p2x, p2y); dot = { p2x, p2y }; }
                    else if (kind == ControlKind::EnvSustain) { seg.startNewSubPath(p2x, p2y); seg.lineTo(p3x, p3y); dot = { (p2x + p3x) * 0.5f, p2y }; }
                    else                                      { seg.startNewSubPath(p3x, p3y); seg.lineTo(p4x, p4y); dot = { p4x, p4y }; }
                    g.setColour(col);
                    g.strokePath(seg, juce::PathStrokeType(2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    g.setColour(kText);
                    g.fillEllipse(dot.x - 2.5f, dot.y - 2.5f, 5.0f, 5.0f);
                    break;
                }
                case ControlKind::WaveSaw:
                case ControlKind::WavePulse:
                case ControlKind::WaveMulti:
                case ControlKind::WaveWobble:
                case ControlKind::WaveFM:
                case ControlKind::WaveSub:
                {
                    const int layers = kind == ControlKind::WaveMulti ? (v > 0.15f ? 3 : 1) : 1;
                    for (int l = 0; l < layers; ++l)
                    {
                        juce::Path p;
                        for (int i = 0; i <= 22; ++i)
                        {
                            const float u = (float) i / 22.0f;
                            const float ph = u * 2.0f + (focused ? t * 1.4f : 0.0f) + (float) l * (0.14f + v * 0.25f);
                            const float frac = ph - std::floor(ph);
                            float yv = 0.0f;
                            if (kind == ControlKind::WaveSaw)
                                yv = (2.0f * frac - 1.0f) * (0.25f + 0.75f * v);
                            else if (kind == ControlKind::WavePulse)
                                yv = (frac < (0.5f - v * 0.36f) ? 0.85f : -0.85f);
                            else if (kind == ControlKind::WaveMulti)
                                yv = (2.0f * frac - 1.0f) * (l == 0 ? 0.8f : 0.55f * v);
                            else if (kind == ControlKind::WaveWobble)
                                yv = std::sin(u * juce::MathConstants<float>::twoPi * 2.0f + t * 3.0f)
                                     * (0.2f + 0.8f * v * (0.5f + 0.5f * std::sin(u * juce::MathConstants<float>::pi)));
                            else if (kind == ControlKind::WaveFM)
                                yv = std::sin(u * juce::MathConstants<float>::twoPi * 1.5f
                                              + v * 2.8f * std::sin(u * juce::MathConstants<float>::twoPi * 4.5f));
                            else // Sub
                                yv = std::sin(u * juce::MathConstants<float>::twoPi) * (0.25f + 0.75f * v);
                            const float px = x0 + u * w;
                            const float py = midY - yv * (h * 0.42f);
                            if (i == 0) p.startNewSubPath(px, py);
                            else p.lineTo(px, py);
                        }
                        g.setColour(col.withAlpha(l == 0 ? 0.95f : 0.42f));
                        g.strokePath(p, juce::PathStrokeType(l == 0 ? 1.8f : 1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    }
                    break;
                }
                case ControlKind::WaveGlide:
                {
                    juce::Path p;
                    p.startNewSubPath(x0, in.getBottom() - 2.0f);
                    const float bend = 0.12f + v * 0.76f;
                    p.lineTo(x0 + w * (0.5f - bend * 0.45f), in.getBottom() - 2.0f);
                    p.cubicTo(x0 + w * 0.5f, in.getBottom() - 2.0f,
                              x0 + w * 0.5f, y0 + 2.0f,
                              x0 + w * (0.5f + bend * 0.45f), y0 + 2.0f);
                    p.lineTo(in.getRight(), y0 + 2.0f);
                    g.setColour(col);
                    g.strokePath(p, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    break;
                }
                case ControlKind::WaveNoise:
                {
                    juce::Random rng(1337);
                    const int bars = 11;
                    const float bw = w / (float) bars;
                    for (int i = 0; i < bars; ++i)
                    {
                        const float nh = (0.15f + rng.nextFloat() * 0.85f) * h * (0.15f + 0.85f * v);
                        g.setColour(col.withAlpha(0.35f + 0.65f * v));
                        g.fillRoundedRectangle(x0 + (float) i * bw + 1.0f, midY - nh * 0.5f, juce::jmax(1.5f, bw - 2.0f), nh, 1.0f);
                    }
                    break;
                }
                case ControlKind::RhythmPump:
                {
                    juce::Path fill, line;
                    const int cycles = 2;
                    const float eff = juce::jmax(0.16f, v); // gentle visible dip even at 0% so icon stays intuitive
                    for (int i = 0; i <= 24; ++i)
                    {
                        const float u = (float) i / 24.0f;
                        const float cyc = std::fmod(u * (float) cycles + (focused ? t * 0.6f : 0.0f), 1.0f);
                        const float dip = 1.0f - eff * 0.85f * std::exp(-cyc * 4.5f);
                        const float px = x0 + u * w;
                        const float py = in.getBottom() - dip * (h * 0.86f);
                        if (i == 0) { fill.startNewSubPath(px, in.getBottom()); fill.lineTo(px, py); line.startNewSubPath(px, py); }
                        else { fill.lineTo(px, py); line.lineTo(px, py); }
                    }
                    fill.lineTo(in.getRight(), in.getBottom());
                    fill.closeSubPath();
                    g.setColour(col.withAlpha(v > 0.01f ? 0.28f : 0.10f));
                    g.fillPath(fill);
                    g.setColour(col.withAlpha(v > 0.01f ? 1.0f : 0.45f));
                    g.strokePath(line, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    break;
                }
                case ControlKind::Overdrive:
                {
                    juce::Path p;
                    for (int i = 0; i <= 20; ++i)
                    {
                        const float u = (float) i / 20.0f;
                        const float raw = std::sin(u * juce::MathConstants<float>::twoPi * 1.5f);
                        const float driven = std::tanh(raw * (1.0f + v * 6.5f));
                        const float px = x0 + u * w;
                        const float py = midY - driven * (h * 0.42f);
                        if (i == 0) p.startNewSubPath(px, py);
                        else p.lineTo(px, py);
                    }
                    const auto hot = col.interpolatedWith(juce::Colour(0xffff5a36), v * 0.8f);
                    g.setColour(hot);
                    g.strokePath(p, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    break;
                }
                case ControlKind::EchoTrails:
                {
                    const int count = 5;
                    const float stepX = w / (float) count;
                    for (int i = 0; i < count; ++i)
                    {
                        const float decay = std::pow(0.45f + 0.42f * v, (float) i);
                        const float bh = h * 0.88f * decay * (i == 0 ? 1.0f : (0.15f + 0.85f * v));
                        g.setColour(col.withAlpha(i == 0 ? 0.95f : (0.25f + 0.7f * v) * decay));
                        g.fillRoundedRectangle(x0 + (float) i * stepX + 1.5f, in.getBottom() - bh,
                                               juce::jmax(2.0f, stepX - 3.5f), bh, 1.5f);
                    }
                    break;
                }
                case ControlKind::ReverbHalos:
                {
                    const auto c = in.getCentre();
                    const float maxR = juce::jmin(w, h) * 0.48f;
                    for (int r = 3; r >= 1; --r)
                    {
                        const float rad = maxR * ((float) r / 3.0f) * (0.45f + 0.55f * v);
                        const float alpha = (r == 1 ? 0.9f : (0.22f + 0.55f * v) / (float) r);
                        g.setColour(col.withAlpha(alpha));
                        g.drawEllipse(c.x - rad * 1.4f, c.y - rad, rad * 2.8f, rad * 2.0f, 1.4f);
                    }
                    g.setColour(kText);
                    g.fillEllipse(c.x - 2.0f, c.y - 2.0f, 4.0f, 4.0f);
                    break;
                }
                case ControlKind::PanArc:
                case ControlKind::PitchArc:
                {
                    const auto c = in.getCentre();
                    const float r = juce::jmin(w * 0.42f, h * 0.46f);
                    juce::Path track;
                    track.addCentredArc(c.x, c.y + 2.0f, r, r, 0.0f, -2.2f, 2.2f, true);
                    g.setColour(kCell);
                    g.strokePath(track, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    const float angle = -2.2f + v * 4.4f;
                    juce::Path arc;
                    arc.addCentredArc(c.x, c.y + 2.0f, r, r, 0.0f, 0.0f, angle, true);
                    g.setColour(col);
                    g.strokePath(arc, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    const float px = c.x + std::sin(angle) * r;
                    const float py = c.y + 2.0f - std::cos(angle) * r;
                    g.setColour(kText);
                    g.fillEllipse(px - 2.5f, py - 2.5f, 5.0f, 5.0f);
                    break;
                }
                case ControlKind::DiscreteChoice:
                {
                    const int dots = 4;
                    const int active = juce::jlimit(0, dots - 1, juce::roundToInt(v * (float) (dots - 1)));
                    const float dw = (w - 6.0f) / (float) dots;
                    for (int i = 0; i < dots; ++i)
                    {
                        g.setColour(i == active ? col : kCell);
                        g.fillRoundedRectangle(x0 + 3.0f + (float) i * dw, midY - 3.5f, juce::jmax(3.0f, dw - 3.0f), 7.0f, 3.0f);
                    }
                    break;
                }
                case ControlKind::LevelMeter:
                default:
                {
                    const auto c = in.getCentre();
                    const float r = juce::jmin(w * 0.42f, h * 0.46f);
                    juce::Path track;
                    track.addCentredArc(c.x, c.y + 2.0f, r, r, 0.0f, -2.25f, 2.25f, true);
                    g.setColour(kCell);
                    g.strokePath(track, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    if (v > 0.01f)
                    {
                        juce::Path arc;
                        arc.addCentredArc(c.x, c.y + 2.0f, r, r, 0.0f, -2.25f, -2.25f + v * 4.5f, true);
                        g.setColour(col);
                        g.strokePath(arc, juce::PathStrokeType(2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    }
                    const float ang = -2.25f + v * 4.5f;
                    g.setColour(kText);
                    g.drawLine(c.x, c.y + 2.0f, c.x + std::sin(ang) * (r * 0.78f), c.y + 2.0f - std::cos(ang) * (r * 0.78f), 1.8f);
                    break;
                }
            }
        }

        //----------------------------------------------------------------------
        // MIXER GRAPHICAL SEND MINI-DIAL & FX SLOT ICON
        //----------------------------------------------------------------------
        inline void paintSendMiniDial(juce::Graphics& g,
                                      Area box,
                                      const juce::String& shortLabel,
                                      float amount,
                                      juce::Colour col,
                                      juce::Colour kBack,
                                      juce::Colour kCell,
                                      juce::Colour kText,
                                      juce::Colour kDim,
                                      bool focused)
        {
            const float v = juce::jlimit(0.0f, 1.0f, amount);
            g.setColour(focused ? col.withAlpha(0.24f) : v > 0.01f ? kBack.interpolatedWith(col, 0.14f) : kBack.withAlpha(0.65f));
            g.fillRoundedRectangle(box, 7.0f);
            if (focused || v > 0.01f)
            {
                g.setColour(col.withAlpha(focused ? 0.95f : 0.42f));
                g.drawRoundedRectangle(box, 7.0f, focused ? 1.6f : 1.0f);
            }
            // Mini rotary arc on left
            const float dialD = juce::jmin(box.getHeight() - 4.0f, 19.0f);
            const juce::Point<float> c { box.getX() + 4.0f + dialD * 0.5f, box.getCentreY() };
            const float r = dialD * 0.44f;
            juce::Path bg;
            bg.addCentredArc(c.x, c.y, r, r, 0.0f, -2.3f, 2.3f, true);
            g.setColour(kCell);
            g.strokePath(bg, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            if (v > 0.01f)
            {
                juce::Path fg;
                fg.addCentredArc(c.x, c.y, r, r, 0.0f, -2.3f, -2.3f + v * 4.6f, true);
                g.setColour(col);
                g.strokePath(fg, juce::PathStrokeType(2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            const float ang = -2.3f + v * 4.6f;
            g.setColour(v > 0.01f ? kText : kDim);
            g.fillEllipse(c.x + std::sin(ang) * r - 1.8f, c.y - std::cos(ang) * r - 1.8f, 3.6f, 3.6f);

            const Area textArea = box.withTrimmedLeft(dialD + 6.0f).withTrimmedRight(3.0f);
            g.setColour(v > 0.01f || focused ? kText : kDim);
            g.setFont(juce::Font(juce::FontOptions(12.5f, juce::Font::bold)));
            g.drawFittedText(shortLabel, textArea.toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
        }

        inline juce::Colour fxSlotColour(const juce::String& fxName, juce::Colour trackCol, juce::Colour leaf, juce::Colour aura, juce::Colour prism)
        {
            if (fxName == "Drive")   return juce::Colour(0xffff6b3d);
            if (fxName == "Duck")    return aura;
            if (fxName == "Chorus")  return prism;
            if (fxName == "Phaser")  return juce::Colour(0xffd966ff);
            if (fxName == "Flanger") return juce::Colour(0xff2ee8c8);
            if (fxName == "Filter")  return leaf;
            if (fxName == "Wah")     return juce::Colour(0xffffc845);
            if (fxName == "Echo")    return juce::Colour(0xff4df0ff);
            if (fxName == "Reverb")  return juce::Colour(0xffa47aff);
            if (fxName == "Spring")  return juce::Colour(0xff5ce89b);
            if (fxName == "AutoPan")  return juce::Colour(0xffff72c6);
            if (fxName == "Doubler")  return juce::Colour(0xff52f5d4);
            if (fxName == "Vocoder")  return juce::Colour(0xff38f2ff);
            if (fxName == "AutoTune") return juce::Colour(0xffc97aff);
            if (fxName == "Pitch")    return juce::Colour(0xff6bb6ff);
            if (fxName == "Punch")    return juce::Colour(0xffff9a3d);
            return trackCol;
        }
    }
}
