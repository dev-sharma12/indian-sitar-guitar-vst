#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class JawariLookAndFeel : public juce::LookAndFeel_V4
{
public:
    JawariLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
};

class JawariEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit JawariEditor (JawariProcessor&);
    ~JawariEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    struct Choice
    {
        juce::ComboBox box;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
    };

    struct Section
    {
        juce::String title;
        std::vector<Knob*> knobs;
        juce::Rectangle<int> area;
    };

    void addKnob (Knob&, const char* paramId, const juce::String& text);
    void addChoice (Choice&, const char* paramId, const juce::String& text);
    void timerCallback() override;

    JawariProcessor& processor;
    JawariLookAndFeel lnf;

    Knob input, gate, mix, output;
    Knob jawari, tone, sustain, meend;
    Knob symp, ring, chikari, drone;
    Knob body, gourd, space, width;
    Knob tanpura, tanpuraCycle;
    Choice mode, pitchMode, octave, key, raga;

    juce::OwnedArray<juce::TextButton> presetButtons;
    int shownProgram = -1;
    void updatePresetButtons();
    juce::String noteText = "-", noteDetail;

    std::vector<Section> sections;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JawariEditor)
};
