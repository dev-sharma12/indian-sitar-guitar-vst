cmake_minimum_required(VERSION 3.22)

project(Jawari VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE is downloaded at configure time (AGPLv3 / commercial dual licence).
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Jawari
    COMPANY_NAME               "Jawari Project"
    PLUGIN_MANUFACTURER_CODE   Jwpj
    PLUGIN_CODE                Jwri
    FORMATS                    VST3 Standalone
    PRODUCT_NAME               "Jawari"
    IS_SYNTH                   FALSE
    NEEDS_MIDI_INPUT           FALSE
    NEEDS_MIDI_OUTPUT          FALSE
    IS_MIDI_EFFECT             FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD    FALSE
    VST3_CATEGORIES            Fx Distortion
)

target_sources(Jawari PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/dsp/SitarEngine.cpp
    Source/dsp/PitchTracker.cpp
)

target_include_directories(Jawari PRIVATE Source)

target_compile_definitions(Jawari PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

# Offline DSP check: renders a synthetic guitar through the engine to WAV.
add_executable(jawari_render tools/render_test.cpp Source/dsp/SitarEngine.cpp Source/dsp/PitchTracker.cpp)
target_include_directories(jawari_render PRIVATE Source)

target_link_libraries(Jawari
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
