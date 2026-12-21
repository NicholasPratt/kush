#pragma once

#include <juce_core/juce_core.h>

/** The names this app keeps its files under. Kush is a fork of Hachi Studio and shares its engine, so
    every folder and settings name lives here: the two apps must never write to each other's files. */
namespace AppIdentity
{
   #if KUSH
    inline constexpr const char* name = "Kush";
    inline constexpr const char* songsFolder = "Kush Songs";   // in Documents
    inline constexpr bool opensAudioInputs = false;            // an open input drops Bluetooth headphones to call quality
   #else
    inline constexpr const char* name = "Hachi Studio";
    inline constexpr const char* songsFolder = "Hachi Studio Projects";
    inline constexpr bool opensAudioInputs = true;
   #endif

    /** Tests point this at a temporary folder before creating an AudioEngine. */
    inline juce::File& testRoot() { static juce::File root; return root; }
    inline bool testing() { return testRoot() != juce::File(); }

    inline juce::String settingsName() { return testing() ? juce::String(name) + " Tests" : juce::String(name); }
    inline juce::File songsRoot()
    {
        return testing() ? testRoot().getChildFile(songsFolder)
                         : juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(songsFolder);
    }
    inline juce::File presetsRoot()
    {
        return testing() ? testRoot().getChildFile("Presets")
                         : juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile(name).getChildFile("Presets");
    }
}
