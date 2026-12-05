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

    addKnob (jawari,  ParamIDs::jawari,     "Jawari");
    addKnob (tone,    ParamIDs::jawariTone, "Tone");
    addKnob (sustain, ParamIDs::sustain,    "Sustain");
    addKnob (meend,   ParamIDs::meend,      "Meend");

    addKnob (symp,    ParamIDs::symp,       "Taraf");
    addKnob (ring,    ParamIDs::sympDecay,  "Ring");
    addKnob (chikari, ParamIDs::chikari,    "Chikari");
    addKnob (drone,   ParamIDs::drone,      "Drone");

    addKnob (body,    ParamIDs::body,       "Body");
    addKnob (gourd,   ParamIDs::gourd,      "Gourd");
    addKnob (space,   ParamIDs::space,      "Space");
    addKnob (width,   ParamIDs::width,      "Width");

    addKnob (tanpura,      ParamIDs::tanpura,      "Level");
    addKnob (tanpuraCycle, ParamIDs::tanpuraCycle, "Speed");

    addKnob (input,   ParamIDs::inputGain,  "Input");
    addKnob (gate,    ParamIDs::gate,       "Gate");
    addKnob (mix,     ParamIDs::mix,        "Mix");
    addKnob (output,  ParamIDs::outputGain, "Output");

    addChoice (mode,      ParamIDs::mode,      "Mode");
    addChoice (pitchMode, ParamIDs::pitchMode, "Pitch");
    addChoice (octave,    ParamIDs::octave,    "Octave");
    addChoice (key,       ParamIDs::key,       "Sa");
    addChoice (raga,      ParamIDs::raga,      "Raga");

    sections = {
        { "MAIN STRING",       { &jawari, &tone, &sustain, &meend }, {} },
        { "SYMPATHETIC & DRONE", { &symp, &ring, &chikari, &drone }, {} },
        { "BODY & ROOM",       { &body, &gourd, &space, &width }, {} },
        { "TANPURA",           { &tanpura, &tanpuraCycle }, {} },
        { "IN / OUT",          { &input, &gate, &mix, &output }, {} },
    };

    // One-tap sounds: a button per preset (the same presets the host lists).
    for (int i = 0; i < processor.getNumPrograms(); ++i)
    {
        auto* b = presetButtons.add (new juce::TextButton (processor.getProgramName (i)));
        b->setColour (juce::TextButton::buttonColourId, Colours::panel);
        b->setColour (juce::TextButton::buttonOnColourId, Colours::brass);
        b->setColour (juce::TextButton::textColourOffId, Colours::text);
        b->setColour (juce::TextButton::textColourOnId, Colours::background);
        b->setClickingTogglesState (false);
        b->onClick = [this, i]
        {
            processor.setCurrentProgram (i);
            updatePresetButtons();
        };
        addAndMakeVisible (b);
    }
    updatePresetButtons();

    setSize (940, 620);
    startTimerHz (20);
}

JawariEditor::~JawariEditor()
{
    stopTimer();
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

void JawariEditor::timerCallback()
{
    // Show the note being played as sargam (relative to Sa) and as a note name.
    const float hz = processor.getDisplayFrequency();
    juce::String text = "-", detail;

    if (hz > 0.0f)
    {
        static const char* sargam[12]  = { "Sa", "re", "Re", "ga", "Ga", "Ma", "Ma'", "Pa", "dha", "Dha", "ni", "Ni" };
        static const char* western[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

        const float midi = 69.0f + 12.0f * std::log2 (hz / 440.0f);
        const int nearest = juce::roundToInt (midi);
        const int cents = juce::roundToInt ((midi - (float) nearest) * 100.0f);
        const int keyIndex = (int) processor.apvts.getRawParameterValue (ParamIDs::key)->load();
        const int fromSa = ((nearest - keyIndex) % 12 + 12) % 12;

        text = sargam[fromSa];
        detail = juce::String (western[(nearest % 12 + 12) % 12]) + juce::String (nearest / 12 - 1)
               + "  " + (cents >= 0 ? "+" : "") + juce::String (cents) + " c";
    }

    if (text != noteText || detail != noteDetail)
    {
        noteText = text;
        noteDetail = detail;
        repaint (getWidth() - 200, 0, 200, 96);
    }

    if (shownProgram != processor.getCurrentProgram())
        updatePresetButtons();
}

void JawariEditor::updatePresetButtons()
{
    shownProgram = processor.getCurrentProgram();
    for (int i = 0; i < presetButtons.size(); ++i)
        presetButtons[i]->setToggleState (i == shownProgram, juce::dontSendNotification);
}

void JawariEditor::paint (juce::Graphics& g)
{
    g.fillAll (Colours::background);

    g.setColour (Colours::brass);
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("JAWARI PRO", 20, 10, 220, 34, juce::Justification::centredLeft);

    g.setColour (Colours::dim);
    g.setFont (juce::FontOptions (13.0f));
    g.drawText ("guitar in, sitar out", 196, 18, 200, 22, juce::Justification::centredLeft);

    // Note display.
    const juce::Rectangle<int> note (getWidth() - 190, 10, 170, 80);
    g.setColour (Colours::panel);
    g.fillRoundedRectangle (note.toFloat(), 8.0f);
    g.setColour (Colours::brass);
    g.setFont (juce::FontOptions (34.0f, juce::Font::bold));
    g.drawText (noteText, note.withHeight (50), juce::Justification::centred);
    g.setColour (Colours::text);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText (noteDetail, note.withTrimmedTop (50).withHeight (24), juce::Justification::centred);

    g.setColour (Colours::brass.withAlpha (0.85f));
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("ONE-TAP SOUNDS", 20, 98, 300, 18, juce::Justification::centredLeft);

    // Section panels and titles.
    for (const auto& s : sections)
    {
        g.setColour (Colours::panel);
        g.fillRoundedRectangle (s.area.toFloat(), 10.0f);
        g.setColour (Colours::brass.withAlpha (0.85f));
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText (s.title, s.area.withHeight (24).reduced (12, 0), juce::Justification::centredLeft);
    }
}

void JawariEditor::resized()
{
    // One-tap sound buttons: two rows.
    {
        const int perRow = (presetButtons.size() + 1) / 2;
        const int margin = 18, gap = 6, h = 28;
        const int w = (getWidth() - 2 * margin - gap * (perRow - 1)) / perRow;
        for (int i = 0; i < presetButtons.size(); ++i)
        {
            const int row = i / perRow, col = i % perRow;
            presetButtons[i]->setBounds (margin + col * (w + gap), 118 + row * (h + gap), w, h);
        }
    }

    // Selector row.
    int x = 20;
    auto place = [&x] (Choice& c, int labelW, int boxW)
    {
        c.label.setBounds (x, 56, labelW, 26);
        c.box.setBounds (x + labelW, 56, boxW, 26);
        x += labelW + boxW + 12;
    };
    place (mode, 44, 124);
    place (pitchMode, 42, 118);
    place (octave, 54, 56);
    place (key, 26, 58);
    place (raga, 40, 104);

    // Two rows of section panels, each knob cell the same width within a row.
    auto layoutRow = [this] (std::vector<Section*> row, int y, int h)
    {
        const int gap = 12, margin = 18;
        int knobs = 0;
        for (auto* s : row) knobs += (int) s->knobs.size();
        const int cell = (getWidth() - 2 * margin - gap * ((int) row.size() - 1)) / knobs;

        int sx = margin;
        for (auto* s : row)
        {
            const int w = cell * (int) s->knobs.size();
            s->area = { sx, y, w, h };
            int kx = sx;
            for (auto* k : s->knobs)
            {
                k->label.setBounds (kx, y + 26, cell, 18);
                k->slider.setBounds (kx + 6, y + 44, cell - 12, h - 52);
                kx += cell;
            }
            sx += w + gap;
        }
    };

    layoutRow ({ &sections[0], &sections[1] }, 190, 205);
    layoutRow ({ &sections[2], &sections[3], &sections[4] }, 405, 205);
}
