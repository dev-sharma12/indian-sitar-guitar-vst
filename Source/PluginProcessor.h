#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/SitarEngine.h"

#include <atomic>

namespace ParamIDs
{
    inline constexpr auto inputGain  = "inputGain";
    inline constexpr auto gate       = "gate";
    inline constexpr auto jawari     = "jawari";
    inline constexpr auto jawariTone = "jawariTone";
    inline constexpr auto body       = "body";
    inline constexpr auto symp       = "symp";
    inline constexpr auto sympDecay  = "sympDecay";
    inline constexpr auto drone      = "drone";
    inline constexpr auto width      = "width";
    inline constexpr auto mix        = "mix";
    inline constexpr auto outputGain = "outputGain";
    inline constexpr auto key        = "key";
    inline constexpr auto raga       = "raga";
    inline constexpr auto mode       = "mode";
    inline constexpr auto octave     = "octave";
    inline constexpr auto sustain    = "sustain";
    // Pro
    inline constexpr auto pitchMode  = "pitchMode";
    inline constexpr auto meend      = "meend";
    inline constexpr auto gourd      = "gourd";
    inline constexpr auto chikari    = "chikari";
    inline constexpr auto tanpura    = "tanpura";
    inline constexpr auto tanpuraCycle = "tanpuraCycle";
    inline constexpr auto space      = "space";
}

class JawariProcessor : public juce::AudioProcessor
{
public:
    JawariProcessor();
    ~JawariProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }

    // Factory presets.
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Pitch the sitar string is playing, for the UI (0 = silent).
    float getDisplayFrequency() const { return displayHz.load(); }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    sitar::Params readParams() const;

    sitar::SitarEngine engine;
    juce::AudioBuffer<float> monoBuffer;
    std::atomic<float> displayHz { 0.0f };
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JawariProcessor)
};
