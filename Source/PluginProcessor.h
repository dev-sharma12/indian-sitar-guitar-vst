#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/SitarEngine.h"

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

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    sitar::Params readParams() const;

    sitar::SitarEngine engine;
    juce::AudioBuffer<float> monoBuffer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JawariProcessor)
};
