#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>

namespace Kush
{
    // The device callback only copies enabled input channels into the disk writer FIFO.
    class LoopCapture final : public juce::AudioIODeviceCallback
    {
    public:
        LoopCapture(int length, int latency, int channels, double sampleRate)
            : total(length), skip(latency), inputs(channels), rate(sampleRate) {}

        bool open(const juce::File& file)
        {
            std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
            if (!stream) return false;
            auto wav = juce::WavAudioFormat().createWriterFor(stream, juce::AudioFormatWriterOptions()
                .withSampleRate(rate).withNumChannels(inputs).withBitsPerSample(24));
            if (!wav || !disk.startThread()) return false;
            writer = std::make_unique<juce::AudioFormatWriter::ThreadedWriter>(wav.release(), disk, 131072);
            return true;
        }

        void audioDeviceAboutToStart(juce::AudioIODevice* device) override
        {
            if (device->getCurrentSampleRate() != rate) failed = true;
        }

        void audioDeviceStopped() override { failed = true; }

        void audioDeviceIOCallbackWithContext(const float* const* in, int numIn, float* const* out,
                                              int numOut, int frames, const juce::AudioIODeviceCallbackContext&) override
        {
            for (int i = 0; i < numOut; ++i)
                if (out[i]) juce::FloatVectorOperations::clear(out[i], frames);
            const int start = written.load();
            if (failed || start == total) return;
            float peak = 0;
            for (int i = 0; i < inputs; ++i)
            {
                if (i >= numIn || !in[i]) { failed = true; return; }
                const auto range = juce::FloatVectorOperations::findMinAndMax(in[i], frames);
                peak = std::max({ peak, -range.getStart(), range.getEnd() });
            }
            inputPeak = std::max(peak, inputPeak.load() * .92f);
            if (countingIn && countingIn()) return;
            const int offset = std::min(skip, frames);
            skip -= offset;
            const int count = std::min(frames - offset, total - start);
            if (!count) return;
            const float* data[2] {};
            for (int i = 0; i < inputs; ++i)
                data[i] = in[i] + offset;
            if (writer->write(data, count)) written = start + count;
            else failed = true;
        }

        const int total;
        std::function<bool()> countingIn;
        std::atomic<float> inputPeak { 0.f };
        std::atomic<int> written { 0 };
        std::atomic<bool> failed { false };
    private:
        int skip;
        const int inputs;
        const double rate;
        juce::TimeSliceThread disk { "Kush loop writer" };
        std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> writer;
    };
}
