cmake_minimum_required(VERSION 3.22)
project(NocturnalRig VERSION 0.1.2)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows: link the C++ runtime statically so the .exe / .vst3 run without
# the Visual C++ Redistributable installed.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# To build against a JUCE checkout you already have:
#   cmake -B build -DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(NocturnalRig
    COMPANY_NAME "Decu"
    PLUGIN_MANUFACTURER_CODE Decu
    PLUGIN_CODE Ncrg
    PRODUCT_NAME "Nocturnal Rig"
    FORMATS VST3 Standalone
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    VST3_CATEGORIES Fx Distortion Amp
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(NocturnalRig PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/Parameters.h
    Source/RigEngine.h
    Source/PresetManager.cpp
    Source/PresetManager.h
    Source/FactoryPresets.h
    Source/UI/Theme.cpp
    Source/UI/Stone.cpp
    Source/UI/Theme.h
    Source/UI/Widgets.cpp
    Source/UI/Widgets.h)

# Embedded fonts (SIL OFL 1.1 - see Resources/Fonts) and cabinet IRs (Guitarix, GPL-3.0-or-later -
# see Resources/IRs/CREDITS.md)
juce_add_binary_data(NocturnalData SOURCES
    Resources/Fonts/MetalMania-Regular.ttf
    Resources/Fonts/Cinzel-Variable.ttf
    Resources/Fonts/ShareTechMono-Regular.ttf
    Resources/IRs/Guitarix-4x12.wav
    Resources/IRs/Guitarix-Mesa-4x12.wav
    Resources/IRs/Guitarix-HighGain.wav
    Resources/IRs/Guitarix-2x12.wav
    Resources/IRs/Guitarix-Marshall.wav)

target_compile_definitions(NocturnalRig PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

# Linux: ALSA (default) plus JACK for the Standalone's audio device list.
option(GR_HEADLESS_TEST_BUILD "Build without ALSA/JACK and optional X11 extensions (CI/test machines only)" OFF)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    if(GR_HEADLESS_TEST_BUILD)
        target_compile_definitions(NocturnalRig PUBLIC JUCE_ALSA=0 JUCE_JACK=0
            JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XRENDER=0)
    else()
        target_compile_definitions(NocturnalRig PUBLIC JUCE_ALSA=1 JUCE_JACK=1)
    endif()
endif()

target_link_libraries(NocturnalRig
    PRIVATE juce::juce_audio_utils
            juce::juce_dsp
            NocturnalData
    PUBLIC  juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)

# Optional tests: presets, IRs, tuner, state, MIDI CC learn + editor screenshots.
#   cmake -B build -DGR_BUILD_TESTS=ON && cmake --build build --target NocturnalTests
option(GR_BUILD_TESTS "Build the plugin test programs" OFF)
if(GR_BUILD_TESTS)
    juce_add_console_app(NocturnalTests PRODUCT_NAME "NocturnalTests")
    get_target_property(gr_sources NocturnalRig SOURCES)
    target_sources(NocturnalTests PRIVATE Tests/plugin_tests.cpp ${gr_sources})
    target_include_directories(NocturnalTests PRIVATE Source)
    target_compile_definitions(NocturnalTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
    if(GR_HEADLESS_TEST_BUILD)
        target_compile_definitions(NocturnalTests PRIVATE JUCE_ALSA=0 JUCE_JACK=0
            JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XRENDER=0)
    endif()
    target_link_libraries(NocturnalTests PRIVATE juce::juce_audio_utils juce::juce_dsp NocturnalData
                                          juce::juce_recommended_config_flags)

    juce_add_console_app(NocturnalHostTest PRODUCT_NAME "NocturnalHostTest")
    target_sources(NocturnalHostTest PRIVATE Tests/vst3_host_test.cpp)
    target_compile_definitions(NocturnalHostTest PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    if(GR_HEADLESS_TEST_BUILD)
        target_compile_definitions(NocturnalHostTest PRIVATE JUCE_ALSA=0 JUCE_JACK=0
            JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XRENDER=0)
    endif()
    target_link_libraries(NocturnalHostTest PRIVATE juce::juce_audio_processors juce::juce_recommended_config_flags)
endif()
