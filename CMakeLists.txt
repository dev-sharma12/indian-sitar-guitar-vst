cmake_minimum_required(VERSION 3.22)

project(Jawari VERSION 0.4.0 LANGUAGES C CXX)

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

# jawari_plugin(<target> <source dir> <product name> <plugin code>)
function(jawari_plugin target src product code)
    juce_add_plugin(${target}
        COMPANY_NAME               "Jawari Project"
        PLUGIN_MANUFACTURER_CODE   Jwpj
        PLUGIN_CODE                ${code}
        FORMATS                    VST3 Standalone
        PRODUCT_NAME               "${product}"
        IS_SYNTH                   FALSE
        NEEDS_MIDI_INPUT           FALSE
        NEEDS_MIDI_OUTPUT          FALSE
        IS_MIDI_EFFECT             FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD    FALSE
        VST3_CATEGORIES            Fx Distortion
    )

    file(GLOB_RECURSE sources CONFIGURE_DEPENDS ${src}/*.cpp)
    target_sources(${target} PRIVATE ${sources})
    target_include_directories(${target} PRIVATE ${src})

    target_compile_definitions(${target} PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
    )

    target_link_libraries(${target}
        PRIVATE
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags
    )
endfunction()

# Frozen copy (tag v0.3-classic). Same plugin code as before, so existing
# FL Studio projects keep loading it.
jawari_plugin(Jawari classic/Source "Jawari" Jwri)

# The version that keeps growing.
jawari_plugin(JawariPro Source "Jawari Pro" Jwrp)

# Offline DSP checks: render a synthetic guitar through each engine to WAV.
add_executable(jawari_render tools/render_test.cpp Source/dsp/SitarEngine.cpp Source/dsp/PitchTracker.cpp)
target_include_directories(jawari_render PRIVATE Source)

add_executable(jawari_classic_render classic/tools/render_test.cpp
    classic/Source/dsp/SitarEngine.cpp classic/Source/dsp/PitchTracker.cpp)
target_include_directories(jawari_classic_render PRIVATE classic/Source)

# Ghost-note test (noise must never play notes), for both plugins.
add_executable(jawari_noise_test tools/noise_test.cpp Source/dsp/SitarEngine.cpp Source/dsp/PitchTracker.cpp)
target_include_directories(jawari_noise_test PRIVATE Source)

add_executable(jawari_classic_noise_test tools/noise_test.cpp
    classic/Source/dsp/SitarEngine.cpp classic/Source/dsp/PitchTracker.cpp)
target_include_directories(jawari_classic_noise_test PRIVATE classic/Source)
