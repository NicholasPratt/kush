#include "Breaks.h"
#include "../Audio/PocketFM.h"

namespace Kush
{
    void Breaks::browse(const juce::File& library, double bpm, const juce::File& preferred)
    {
        files.clear();
        const auto home = juce::File::getSpecialLocation(juce::File::userHomeDirectory);
        for (auto folder : { library, home.getChildFile("Music"), home.getChildFile("Downloads") })
            for (auto& file : folder.findChildFiles(juce::File::findFiles, false, "*"))
                if (file.hasFileExtension("wav;aif;aiff;flac;mp3;m4a;ogg"))
                    files.addIfNotAlreadyThere(file);
        files.sort();
        files.insert(0, juce::File());  // original built-in loop
        selected = juce::jmax(0, files.indexOf(preferred));
        start = 0;
        length = 240 / bpm;
        read(bpm);
    }

    void Breaks::read(double bpm)
    {
        audio.setSize(0, 0);
        peaks.fill(0);
        duration = 0;
        if (selected == 0)
        {
            start = 0;
            duration = length = 240 / bpm;
            rate = 44100;
            const int count = juce::roundToInt(rate * length);
            audio.setSize(1, count);
            audio.clear();
            for (int i = 0; i < 16; ++i)
            {
                const int pad = i == 0 || i == 7 || i == 10 ? 0 : i == 4 || i == 12 || i == 15 ? 1 : i == 6 ? 3 : 2;
                PocketFM::Drum hit {};
                hit.start(pad, (float) rate, .65f, .68f, .17f);
                for (int n = i * count / 16; n < count && hit.amp > .0001f; ++n)
                    audio.addSample(0, n, hit.tick(1) * (pad == 2 ? .38f : .84f));
            }
        }
        else
        {
            juce::AudioFormatManager formats;
            formats.registerBasicFormats();
            std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(files[selected]));
            if (!reader || reader->sampleRate < 8000 || reader->sampleRate > 384000 || !reader->numChannels) return;
            rate = reader->sampleRate;
            duration = (double) reader->lengthInSamples / rate;
            if (duration < .16) return;
            length = juce::jlimit(.16, juce::jmin(duration, 16.), length);
            start = juce::jlimit(0., duration - length, start);
            audio.setSize(juce::jmin(2, (int) reader->numChannels), (int) (rate * length));
            if (!reader->read(&audio, 0, audio.getNumSamples(), (juce::int64) (start * rate), true, true))
                audio.setSize(0, 0);
        }
        const int count = audio.getNumSamples();
        if (!count) return;
        for (int i = 0; i < (int) peaks.size(); ++i)
            peaks[(size_t) i] = audio.getMagnitude((int) ((double) count * i / 320), count / 320);
    }

    juce::String Breaks::saveSlices(const juce::File& library) const
    {
        if (!audio.getNumSamples()) return {};
        const auto name = "Break " + juce::Uuid().toString();
        const auto folder = library.getChildFile("Slices").getChildFile(name);
        if (folder.createDirectory().failed()) return {};
        for (int pad = 0; pad < 16; ++pad)
        {
            const int begin = audio.getNumSamples() * pad / 16;
            const int count = audio.getNumSamples() * (pad + 1) / 16 - begin;
            juce::AudioBuffer<float> slice(audio.getNumChannels(), count);
            const int edge = juce::jmin(count / 4, (int) (.001 * rate));
            for (int ch = 0; ch < audio.getNumChannels(); ++ch)
            {
                slice.copyFrom(ch, 0, audio, ch, begin, count);
                slice.applyGainRamp(ch, 0, edge, 0, 1);
                slice.applyGainRamp(ch, count - edge, edge, 1, 0);
            }
            const auto file = folder.getChildFile(juce::String(pad) + ".wav");
            std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
            auto writer = juce::WavAudioFormat().createWriterFor(stream, juce::AudioFormatWriterOptions()
                .withSampleRate(rate).withNumChannels(slice.getNumChannels()).withBitsPerSample(24));
            if (!writer || !writer->writeFromAudioSampleBuffer(slice, 0, count))
            {
                writer.reset();
                stream.reset();
                folder.deleteRecursively();
                return {};
            }
        }
        return name;
    }

    juce::String VideoImport::videoID(juce::String input)
    {
        input = input.trim();
        if (input.contains("/"))
        {
            juce::URL url(input);
            const auto host = url.getDomain().toLowerCase();
            if (host == "youtu.be" || host == "www.youtu.be")
                input = url.getSubPath();
            else if (host == "youtube.com" || host.endsWith(".youtube.com"))
            {
                if (url.getSubPath().startsWith("shorts/"))
                    input = url.getSubPath().fromFirstOccurrenceOf("/", false, false);
                else if (const int index = url.getParameterNames().indexOf("v"); index >= 0)
                    input = url.getParameterValues()[index];
                else return {};
            }
            else return {};
        }
        return input.length() == 11 && input.containsOnly(alphabet) ? input : juce::String();
    }

    VideoImport::~VideoImport()
    {
        if (busy && process.isRunning()) process.kill();
    }

    juce::String VideoImport::download(const juce::File& library)
    {
        if (busy) return "Already importing";
        if (videoID(id).isEmpty()) return "Enter the 11 characters after v=";
        if (library.createDirectory().failed()) return "Cannot write to Music/Kush";
        auto tool = [](juce::String name)
        {
           #if JUCE_WINDOWS
            name << ".exe";
            const juce::String venvBin = "youtube/Scripts/", separator = ";";
           #else
            const juce::String venvBin = "youtube/bin/", separator = ":";
           #endif
            auto dir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
            for (int i = 0; i < 7; ++i, dir = dir.getParentDirectory())
                if (dir.getFileName() == "build" && dir.getChildFile(venvBin + name).existsAsFile())
                    return dir.getChildFile(venvBin + name).getFullPathName();
            // Apps opened from the Finder don't inherit the shell's PATH, so look in the usual places first.
            auto roots = juce::StringArray { "/opt/homebrew/bin", "/usr/local/bin", "/usr/bin" };
            roots.addTokens(juce::SystemStats::getEnvironmentVariable("PATH", {}), separator, "\"");
            for (auto& root : roots)
                if (juce::File::isAbsolutePath(root) && juce::File(root).getChildFile(name).existsAsFile())
                    return juce::File(root).getChildFile(name).getFullPathName();
            return juce::String();
        };
        const auto downloader = tool("yt-dlp"), ffmpeg = tool("ffmpeg"), node = tool("node");
        if (downloader.isEmpty() || ffmpeg.isEmpty()) return "Install yt-dlp and FFmpeg to import";
        result = library.getNonexistentChildFile("YouTube " + id, ".wav", false);
        juce::StringArray args { downloader, "--ignore-config", "--no-playlist", "--no-progress", "--quiet",
            "--no-overwrites", "--max-filesize", "150M", "--match-filter", "duration <= 1200 & !is_live",
            "--ffmpeg-location", ffmpeg, "-f", "bestaudio/best", "-x", "--audio-format", "wav",
            "-o", result.withFileExtension("").getFullPathName().replace("%", "%%") + ".%(ext)s" };
        if (node.isNotEmpty()) args.addArray(juce::StringArray { "--js-runtimes", "node:" + node });
        args.add("https://www.youtube.com/watch?v=" + id);
        busy = process.start(args, 0);
        return busy ? "Importing to Music/Kush..." : "Could not start yt-dlp";
    }
}
