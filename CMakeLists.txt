cmake_minimum_required(VERSION 3.22)

project(Kush VERSION 0.1.0)

# Audio code needs the optimiser: a Debug build runs the DSP many times slower. Builds made
# without saying which kind are Release; use -DCMAKE_BUILD_TYPE=Debug to debug.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)   # Tracktion Engine requires C++20
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(APPLE AND NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS version")
endif()

# Tracktion Engine (git submodule) and the JUCE version it is pinned to.
#   git submodule update --init --recursive
add_subdirectory(tracktion_engine/modules/juce)
add_subdirectory(tracktion_engine/modules)

# WinRT exposes paired Bluetooth LE MIDI ports to JUCE and Tracktion.
if(WIN32 AND MSVC)
    set_source_files_properties(
        tracktion_engine/modules/juce/modules/juce_audio_devices/juce_audio_devices.cpp
        tracktion_engine/modules/juce/modules/juce_events/juce_events.cpp
        PROPERTIES COMPILE_DEFINITIONS JUCE_USE_WINRT_MIDI=1)
endif()

# Link LAME into the app when its development files are available.
find_path(LAME_INCLUDE_DIR NAMES lame/lame.h HINTS /opt/homebrew/include)
find_file(LAME_LIBRARY NAMES ${CMAKE_STATIC_LIBRARY_PREFIX}mp3lame${CMAKE_STATIC_LIBRARY_SUFFIX}
          PATHS /opt/homebrew /usr/local /usr PATH_SUFFIXES lib/${CMAKE_LIBRARY_ARCHITECTURE} lib)
find_library(LAME_LIBRARY NAMES mp3lame HINTS /opt/homebrew/lib)
if(LAME_INCLUDE_DIR AND LAME_LIBRARY)
    set_source_files_properties(Source/Audio/Mp3Encoder.cpp PROPERTIES COMPILE_DEFINITIONS HACHI_HAS_LAME=1)
    # Some static builds of LAME (including Homebrew's) use mpg123 for decoding.
    if(LAME_LIBRARY MATCHES "\\${CMAKE_STATIC_LIBRARY_SUFFIX}$")
        find_file(LAME_MPG123_LIBRARY NAMES ${CMAKE_STATIC_LIBRARY_PREFIX}mpg123${CMAKE_STATIC_LIBRARY_SUFFIX}
                  PATHS /opt/homebrew /usr/local /usr PATH_SUFFIXES lib/${CMAKE_LIBRARY_ARCHITECTURE} lib)
        find_library(LAME_MPG123_LIBRARY NAMES mpg123 HINTS /opt/homebrew/lib)
    endif()
else()
    message(STATUS "LAME not found. This build will offer WAV export only.")
endif()

# SDL3 reads the game controllers (and rumbles them). Only that part of it is built.
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
foreach(part AUDIO VIDEO GPU RENDER CAMERA DIALOG TRAY POWER)
    set(SDL_${part} OFF CACHE BOOL "" FORCE)
endforeach()
set(SDL_UNIX_CONSOLE_BUILD ON CACHE BOOL "" FORCE)   # no X11 or Wayland: JUCE owns the window
add_subdirectory(ThirdParty/SDL EXCLUDE_FROM_ALL)

# ---------------------------------------------------------------------------
# Sounds built into the app
# ---------------------------------------------------------------------------
file(GLOB NAVE_CABINET_IRS CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/nave-cabinet-irs/modelled_*.wav)
juce_add_binary_data(NaveCabinetIRs
    HEADER_NAME NaveCabinetIRs.h
    NAMESPACE NaveCabinetIRs
    SOURCES ${NAVE_CABINET_IRS})

file(GLOB FACTORY_DRUM_SAMPLES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/factory-drum-kits/*.flac)
juce_add_binary_data(FactoryDrumSamples
    HEADER_NAME FactoryDrumSamples.h
    NAMESPACE FactoryDrumSamples
    SOURCES ${FACTORY_DRUM_SAMPLES})

# Settings shared by the app and the tests (both build Tracktion Engine).
file(GLOB FACTORY_KEY_SAMPLES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/factory-keys/*.flac)
juce_add_binary_data(FactoryKeySamples
    HEADER_NAME FactoryKeySamples.h
    NAMESPACE FactoryKeySamples
    SOURCES ${FACTORY_KEY_SAMPLES})

function(configure_hachi_target target)
    target_compile_definitions(${target} PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        TRACKTION_ENABLE_CONTROL_SURFACES=1
        JUCE_PLUGINHOST_AU=1
        JUCE_PLUGINHOST_VST3=1
        JUCE_MODAL_LOOPS_PERMITTED=1
        JUCE_STRICT_REFCOUNTEDPOINTER=1)

    target_link_libraries(${target}
        PRIVATE
            NaveCabinetIRs
            FactoryKeySamples
            FactoryDrumSamples
            tracktion::tracktion_core
            tracktion::tracktion_engine
            tracktion::tracktion_graph
            juce::juce_audio_devices
            juce::juce_audio_processors
            juce::juce_audio_utils
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)

    set_target_properties(${target} PROPERTIES C_VISIBILITY_PRESET hidden CXX_VISIBILITY_PRESET hidden)
    if(APPLE)
        target_compile_options(${target} PRIVATE -fno-aligned-allocation)
    elseif(UNIX)
        target_link_libraries(${target} PRIVATE atomic)   # Tracktion's wider atomics live in libatomic on Linux
    elseif(MSVC)
        target_compile_definitions(${target} PRIVATE _USE_MATH_DEFINES)   # M_PI, used by the KR-106 sources
    endif()
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(${target} PRIVATE -Wno-c2y-extensions)   # noise from Tracktion headers on clang 22
    endif()
    if(LAME_INCLUDE_DIR AND LAME_LIBRARY)
        target_include_directories(${target} PRIVATE ${LAME_INCLUDE_DIR})
        target_link_libraries(${target} PRIVATE ${LAME_LIBRARY})
        if(LAME_MPG123_LIBRARY)
            target_link_libraries(${target} PRIVATE ${LAME_MPG123_LIBRARY})
        endif()
    endif()
endfunction()

# ---------------------------------------------------------------------------
# kush_core: Hachi's engine and the groovebox, compiled once for the app and its tests.
# ---------------------------------------------------------------------------
file(GLOB KUSH_CORE_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/Audio/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/Model/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/Project/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/Kush/*.cpp)
list(REMOVE_ITEM KUSH_CORE_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/Source/Kush/Main.cpp)
add_library(kush_core STATIC ${KUSH_CORE_SOURCES})
configure_hachi_target(kush_core)
juce_add_binary_data(KushArtwork
    HEADER_NAME KushArtwork.h
    NAMESPACE KushArtwork
    SOURCES Assets/Kush.png)
target_link_libraries(kush_core PRIVATE SDL3::SDL3-static KushArtwork)
target_compile_definitions(kush_core PRIVATE KUSH=1)
# JUCE modules are source: compile them here only, and hand on what including them needs.
target_compile_definitions(kush_core INTERFACE $<TARGET_PROPERTY:kush_core,COMPILE_DEFINITIONS>)
target_include_directories(kush_core INTERFACE $<TARGET_PROPERTY:kush_core,INCLUDE_DIRECTORIES>)
if(APPLE)
    target_compile_options(kush_core INTERFACE -fno-aligned-allocation)
endif()

juce_add_gui_app(Kush
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Kush.png"
    PRODUCT_NAME "Kush"
    COMPANY_NAME "Kush"
    BUNDLE_ID "com.kushgroovebox.app"
    VERSION ${PROJECT_VERSION}
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "Kush records audio from your selected input into the looper."
    BLUETOOTH_PERMISSION_ENABLED TRUE
    BLUETOOTH_PERMISSION_TEXT "Kush uses Bluetooth to connect game controllers and MIDI keyboards.")
target_sources(Kush PRIVATE Source/Kush/Main.cpp)
target_link_libraries(Kush PRIVATE kush_core)
target_compile_definitions(Kush PRIVATE
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:Kush,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:Kush,JUCE_VERSION>")
if(APPLE)
    add_custom_command(TARGET Kush POST_BUILD
        COMMAND codesign --force --deep --sign - --identifier com.kushgroovebox.app "$<TARGET_BUNDLE_DIR:Kush>"
        # Finder and the Dock keep showing an old icon until the bundle's own date changes.
        COMMAND ${CMAKE_COMMAND} -E touch "$<TARGET_BUNDLE_DIR:Kush>"
        COMMENT "Ad-hoc signing Kush.app")
endif()

#   cmake --build build --target KushTests && ./build/KushTests_artefacts/Release/KushTests
juce_add_console_app(KushTests PRODUCT_NAME "KushTests")
target_sources(KushTests PRIVATE Tests/KushTests.cpp)
target_link_libraries(KushTests PRIVATE kush_core)

# ---------------------------------------------------------------------------
# Tests of the engine Kush shares with Hachi Studio (built only when asked for): the arrangement model, and Project/AudioEngine against a real Tracktion Edit.
#   cmake --build build --target HachiStudioTests && ./build/HachiStudioTests_artefacts/Debug/HachiStudioTests
# ---------------------------------------------------------------------------
juce_add_console_app(HachiStudioTests PRODUCT_NAME "HachiStudioTests")
set_target_properties(HachiStudioTests PROPERTIES EXCLUDE_FROM_ALL TRUE)

target_sources(HachiStudioTests PRIVATE
    Tests/TestMain.cpp
    Source/Model/Arrangement.cpp
    Source/Audio/AudioEngine.cpp
    Source/Audio/Pedalboard.cpp
    Source/Audio/LinuxAudioDevices.cpp
    Source/Audio/Effects.cpp
    Source/Audio/NoiseGenerator.cpp
    Source/Audio/EffectTypes.cpp
    Source/Audio/Presets.cpp
    Source/Audio/AutomationLanes.cpp
    Source/Audio/FactoryPresets.cpp
    Source/Audio/Dynamics.cpp
    Source/Audio/EqDeEsser.cpp
    Source/Audio/Drive.cpp
    Source/Audio/ChorusEffect.cpp
    Source/Audio/DoublerEffect.cpp
    Source/Audio/ReverbEffect.cpp
    Source/Audio/SpringReverb.cpp
    Source/Audio/Arpeggiator.cpp
    Source/Audio/MidiControl.cpp
    Source/Audio/PluginModulation.cpp
    Source/Audio/AnalogSynth.cpp
    Source/Audio/Samples.cpp
    Source/Audio/DrumSampler.cpp
    Source/Audio/KeySampler.cpp
    Source/Audio/CloudSeedCore.cpp
    Source/Audio/MidiOut.cpp
    Source/Audio/ChordPreview.cpp
    Source/Audio/TunerCapture.cpp
    Source/Audio/Mp3Encoder.cpp
    Source/Audio/ExportAnalysis.cpp
    Source/Audio/MasterAnalysis.cpp
    Source/Audio/ChordDetect.cpp
    Source/Audio/PitchCorrect.cpp
    Source/Audio/VocoderEffect.cpp
    Source/Audio/NoiseReduction.cpp
    Source/Project/Project.cpp
    Source/Project/DrumClip.cpp
    Source/Model/DrumPresets.cpp
    Source/Project/LegacyNames.cpp
    Source/Project/SongLibrary.cpp
    Source/UI/DrumClipEditor.cpp
    Source/UI/DrumSequencer.cpp
    Source/UI/EffectEditor.cpp
    Source/UI/AutomationMenus.cpp
    Source/UI/EqEditor.cpp
    Source/UI/NoiseReductionEditor.cpp
    Source/UI/ExternalArranger.cpp
    Source/UI/ExternalMidiPanel.cpp
    Source/UI/PianoRoll.cpp
    Source/UI/Ruler.cpp
    Source/UI/SamplerEditors.cpp
    Source/UI/PatternArranger.cpp
    Source/UI/ShortcutHelp.cpp
    Source/UI/StripEq.cpp
    Source/UI/TrackLanes.cpp
    Source/UI/ZoomScrollBar.cpp)

configure_hachi_target(HachiStudioTests)
target_compile_definitions(HachiStudioTests PRIVATE JUCE_UNIT_TESTS=1)
