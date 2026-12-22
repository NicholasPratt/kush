#pragma once

#include <juce_audio_formats/juce_audio_formats.h>

namespace Kush
{
    struct Breaks
    {
        juce::Array<juce::File> files;
        int selected = 0;
        double start = 0, length = 2, duration = 0;
        juce::AudioBuffer<float> audio;
        double rate = 44100;
        int bars = 1, pitch = 0;
        bool transients = true, mono = true, gritty = false;
        std::array<int, 17> boundaries {};
        int estimateBars(double bpm) const;
        void analyse();
        void colour(juce::AudioBuffer<float>&) const;
        double speed(double bpm) const { return length * bpm / (240 * bars) * std::exp2(pitch / 12.0); }
        std::array<float, 320> peaks {};

        void browse(const juce::File& library, double bpm, const juce::File& preferred = {});
        void read(double bpm, bool detect = true);
        juce::String saveSlices(const juce::File& library) const;
    };

    struct VideoImport
    {
        static constexpr auto alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
        static juce::String videoID(juce::String);
        juce::String id;
        int cursor = 0;
        juce::ChildProcess process;
        juce::File result;
        bool busy = false;
        ~VideoImport();
        juce::String download(const juce::File& library);
    };
}
