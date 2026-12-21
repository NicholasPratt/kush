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
        std::array<float, 320> peaks {};

        void browse(const juce::File& library, double bpm, const juce::File& preferred = {});
        void read(double bpm);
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
