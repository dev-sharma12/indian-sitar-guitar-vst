#include "PluginEditor.h"

namespace Colours
{
    const juce::Colour background { 0xff1b1410 };
    const juce::Colour panel      { 0xff2a1f18 };
    const juce::Colour brass      { 0xffd9a441 };
    const juce::Colour text       { 0xfff1e4cc };
    const juce::Colour dim        { 0xff8a7a66 };
}

//==============================================================================
JawariLookAndFeel::JawariLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, Colours::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, Colours::text);
    setColour (juce::ComboBox::backgroundColourId, Colours::panel);
    setColour (juce::ComboBox::textColourId, Colours::text);
    setColour (juce::ComboBox::outlineColourId, Colours::brass.withAlpha (0.5f));
    setColour (juce::ComboBox::arrowColourId, Colours::brass);
    setColour (juce::PopupMenu::backgroundColourId, Colours::panel);
    setColour (juce::PopupMenu::textColourId, Colours::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Colours::brass);
    setColour (juce::PopupMenu::highlightedTextColourId, Colours::background);
}

void JawariLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                          float startAngle, float endAngle, juce::Slider&)
{
    const auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (6.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float track = 4.0f;

    juce::Path bg;
    bg.addCentredArc (centre.x, centre.y, radius - track, radius - track, 0.0f, startAngle, endAngle, true);
    g.setColour (Colours::dim.withAlpha (0.4f));
    g.strokePath (bg, juce::PathStrokeType (track, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value;
    value.addCentredArc (centre.x, centre.y, radius - track, radius - track, 0.0f, startAngle, angle, true);
    g.setColour (Colours::brass);
    g.strokePath (value, juce::PathStrokeType (track, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float knobR = radius - track * 3.0f;
    g.setColour (Colours::panel.brighter (0.15f));
    g.fillEllipse (centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f);

    const auto tip = centre.getPointOnCircumference (knobR * 0.8f, angle);
    g.setColour (Colours::text);
    g.drawLine ({ centre.getPointOnCircumference (knobR * 0.3f, angle), tip }, 2.5f);
}

//==============================================================================
JawariEditor::JawariEditor (JawariProcessor& p)
    : AudioProcessorEditor (p), processor (p)
{
    setLookAndFeel (&lnf);

    addKnob (input,  ParamIDs::inputGain,  "Input");
    addKnob (gate,   ParamIDs::gate,       "Gate");
    addKnob (jawari, ParamIDs::jawari,     "Jawari");
    addKnob (tone,   ParamIDs::jawariTone, "Tone");
    addKnob (body,   ParamIDs::body,       "Body");
    addKnob (sustain, ParamIDs::sustain,   "Sustain");
    addKnob (symp,   ParamIDs::symp,       "Taraf");
    addKnob (ring,   ParamIDs::sympDecay,  "Ring");
    addKnob (drone,  ParamIDs::drone,      "Drone");
    addKnob (width,  ParamIDs::width,      "Width");
    addKnob (mix,    ParamIDs::mix,        "Mix");
    addKnob (output, ParamIDs::outputGain, "Output");

    addChoice (mode,   ParamIDs::mode,   "Mode");
    addChoice (octave, ParamIDs::octave, "Octave");
    addChoice (key,    ParamIDs::key,    "Sa (key)");
    addChoice (raga,   ParamIDs::raga,   "Raga");

    setSize (760, 400);
}

JawariEditor::~JawariEditor()
{
    setLookAndFeel (nullptr);
}

void JawariEditor::addKnob (Knob& k, const char* paramId, const juce::String& text)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
    k.label.setText (text, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    addAndMakeVisible (k.slider);
    addAndMakeVisible (k.label);
    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, paramId, k.slider);
}

void JawariEditor::addChoice (Choice& c, const char* paramId, const juce::String& text)
{
    if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter (paramId)))
        c.box.addItemList (param->choices, 1);

    c.label.setText (text, juce::dontSendNotification);
    c.label.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    addAndMakeVisible (c.box);
    addAndMakeVisible (c.label);
    c.attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, paramId, c.box);
}

void JawariEditor::paint (juce::Graphics& g)
{
    g.fillAll (Colours::background);

    g.setColour (Colours::brass);
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("JAWARI", 20, 12, 300, 32, juce::Justification::centredLeft);

    g.setColour (Colours::dim);
    g.setFont (juce::FontOptions (13.0f));
    g.drawText ("guitar in, sitar out", 140, 18, 300, 24, juce::Justification::centredLeft);

    g.setColour (Colours::panel);
    g.fillRoundedRectangle (12.0f, 104.0f, (float) getWidth() - 24.0f, (float) getHeight() - 116.0f, 10.0f);
}

void JawariEditor::resized()
{
    // Header row: key and raga selectors.
    // Header row: mode, octave, key and raga selectors.
    int x = 20;
    auto place = [&x] (Choice& c, int labelW, int boxW)
    {
        c.label.setBounds (x, 60, labelW, 26);
        c.box.setBounds (x + labelW, 60, boxW, 26);
        x += labelW + boxW + 16;
    };
    place (mode, 46, 130);
    place (octave, 56, 60);
    place (key, 66, 60);
    place (raga, 44, 120);

    // Two rows of knobs inside the panel.
    Knob* top[]    = { &input, &gate, &jawari, &tone, &sustain, &body };
    Knob* bottom[] = { &symp, &ring, &drone, &width, &mix, &output };

    auto layoutRow = [this] (Knob** knobs, int count, int y)
    {
        const int cell = (getWidth() - 40) / 6;
        int x = 20 + (6 - count) * cell / 2;
        for (int i = 0; i < count; ++i, x += cell)
        {
            knobs[i]->label.setBounds (x, y, cell, 18);
            knobs[i]->slider.setBounds (x + 8, y + 18, cell - 16, 112);
        }
    };

    layoutRow (top, 6, 112);
    layoutRow (bottom, 6, 254);
}
