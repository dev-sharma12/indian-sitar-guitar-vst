#include "PluginProcessor.h"
#include "PluginEditor.h"

JawariProcessor::JawariProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "JawariState", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout JawariProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto db = [] (float v, int) { return String (v, 1) + " dB"; };
    auto pct = [] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; };

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::inputGain, 1 }, "Input",
        NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f, AudioParameterFloatAttributes().withStringFromValueFunction (db)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::gate, 1 }, "Gate",
        NormalisableRange<float> (-90.0f, -20.0f, 0.5f), -70.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
            { return v <= -89.0f ? String ("Off") : String (v, 1) + " dB"; })));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::jawari, 1 }, "Jawari",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.6f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::jawariTone, 1 }, "Tone",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::body, 1 }, "Body",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::symp, 1 }, "Sympathetic",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.4f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::sympDecay, 1 }, "Ring",
        NormalisableRange<float> (0.5f, 8.0f, 0.01f, 0.5f), 3.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " s"; })));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::drone, 1 }, "Drone",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::width, 1 }, "Width",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.7f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::mix, 1 }, "Mix",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::outputGain, 1 }, "Output",
        NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f, AudioParameterFloatAttributes().withStringFromValueFunction (db)));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::key, 1 }, "Key (Sa)",
        StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 1));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::mode, 1 }, "Mode",
        StringArray { "Sitar string", "Guitar effect" }, 0));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::octave, 1 }, "Octave",
        StringArray { "-1", "0", "+1" }, 1));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::sustain, 1 }, "Sustain",
        NormalisableRange<float> (1.0f, 12.0f, 0.01f, 0.5f), 5.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " s"; })));

    // ---- Pro ----------------------------------------------------------------------
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::pitchMode, 1 }, "Pitch",
        StringArray { "Free", "Snap to raga" }, 0));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::meend, 1 }, "Meend",
        NormalisableRange<float> (5.0f, 250.0f, 0.1f, 0.4f), 12.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " ms"; })));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::gourd, 1 }, "Gourd",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.35f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::chikari, 1 }, "Chikari",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.2f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::tanpura, 1 }, "Tanpura",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::tanpuraCycle, 1 }, "Tanpura speed",
        NormalisableRange<float> (2.0f, 8.0f, 0.01f), 4.5f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " s"; })));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::space, 1 }, "Space",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.2f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));

    StringArray ragas;
    for (const auto& r : sitar::ragaScales())
        ragas.add (r.name);
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::raga, 1 }, "Raga (thaat)", ragas, 0));

    return layout;
}

sitar::Params JawariProcessor::readParams() const
{
    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    sitar::Params p;
    p.inputGainDb     = get (ParamIDs::inputGain);
    p.gateThresholdDb = get (ParamIDs::gate);
    p.jawari          = get (ParamIDs::jawari);
    p.jawariTone      = get (ParamIDs::jawariTone);
    p.body            = get (ParamIDs::body);
    p.sympLevel       = get (ParamIDs::symp);
    p.sympDecaySec    = get (ParamIDs::sympDecay);
    p.droneLevel      = get (ParamIDs::drone);
    p.width           = get (ParamIDs::width);
    p.mix             = get (ParamIDs::mix);
    p.outputGainDb    = get (ParamIDs::outputGain);
    p.key             = (int) get (ParamIDs::key);
    p.raga            = (int) get (ParamIDs::raga);
    p.mode            = (int) get (ParamIDs::mode);
    p.octave          = (int) get (ParamIDs::octave) - 1;
    p.sustainSec      = get (ParamIDs::sustain);
    p.snapToRaga      = get (ParamIDs::pitchMode) > 0.5f;
    p.meendSec        = get (ParamIDs::meend) * 0.001f;
    p.gourd           = get (ParamIDs::gourd);
    p.chikari         = get (ParamIDs::chikari);
    p.tanpura         = get (ParamIDs::tanpura);
    p.tanpuraCycleSec = get (ParamIDs::tanpuraCycle);
    p.space           = get (ParamIDs::space);
    return p;
}

void JawariProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    monoBuffer.setSize (1, samplesPerBlock);
    engine.setParams (readParams());
    engine.prepare (sampleRate);
}

bool JawariProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;

    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void JawariProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();

    if (monoBuffer.getNumSamples() < numSamples)
        monoBuffer.setSize (1, numSamples, false, false, true);

    // A guitar is mono. FL Studio often feeds the same signal on both inputs,
    // or the guitar on only one side, so sum the inputs into one channel.
    auto* mono = monoBuffer.getWritePointer (0);
    if (numIn == 0)
    {
        juce::FloatVectorOperations::clear (mono, numSamples);
    }
    else
    {
        juce::FloatVectorOperations::copy (mono, buffer.getReadPointer (0), numSamples);
        if (numIn > 1)
        {
            const auto* r = buffer.getReadPointer (1);
            for (int i = 0; i < numSamples; ++i)
            {
                // Use whichever side is louder per sample so a one-sided input
                // isn't halved, and a centred input isn't doubled.
                mono[i] = std::abs (r[i]) > std::abs (mono[i]) ? r[i] : mono[i];
            }
        }
    }

    engine.setParams (readParams());

    if (numOut >= 2)
    {
        engine.process (mono, buffer.getWritePointer (0), buffer.getWritePointer (1), numSamples);
        for (int ch = 2; ch < numOut; ++ch)
            buffer.clear (ch, 0, numSamples);
    }
    else if (numOut == 1)
    {
        // Mono output: render stereo into the scratch buffer, then fold down.
        auto* outL = buffer.getWritePointer (0);
        engine.process (mono, outL, mono, numSamples);
        for (int i = 0; i < numSamples; ++i)
            outL[i] = 0.5f * (outL[i] + mono[i]);
    }

    displayHz.store (engine.getDisplayFrequency());
}

//==============================================================================
namespace
{
    struct Preset
    {
        const char* name;
        std::vector<std::pair<const char*, float>> values; // real units; choices = index
    };

    // Each preset starts from the defaults, then applies its own values.
    const std::vector<Preset>& presets()
    {
        using namespace ParamIDs;
        // One-tap sounds. Names describe the style; every value is our own setting.
        static const std::vector<Preset> list {
            { "Default", {} },

            // ---- Best tone right now: Guitar effect mode -------------------------
            // Tuned by ear on a real guitar (presets/FL Studio/.../Sitar Best Tone.fst).
            { "Sitar Best Tone", {
                { mode, 1.0f }, { key, 1.0f }, { raga, 0.0f }, { octave, 2.0f }, { pitchMode, 1.0f },
                { jawari, 0.58f }, { jawariTone, 0.368f }, { sustain, 12.0f }, { meend, 97.1f },
                { body, 1.0f }, { gourd, 0.0f }, { symp, 0.592f }, { sympDecay, 6.15f },
                { chikari, 0.828f }, { drone, 0.128f }, { tanpura, 0.0f }, { tanpuraCycle, 2.0f },
                { space, 0.0f }, { width, 1.0f }, { gate, -70.0f }, { mix, 1.0f } } },

            // ---- Classical ------------------------------------------------------
            { "Maestro Concert", {
                { raga, 1.0f }, { key, 1.0f }, { pitchMode, 1.0f }, { meend, 60.0f },
                { jawari, 0.7f }, { jawariTone, 0.5f }, { sustain, 7.0f }, { body, 0.55f },
                { gourd, 0.5f }, { symp, 0.65f }, { sympDecay, 5.0f }, { chikari, 0.25f },
                { drone, 0.2f }, { tanpura, 0.35f }, { tanpuraCycle, 4.5f }, { space, 0.3f } } },
            { "Bhairavi Evening", {
                { raga, 5.0f }, { key, 2.0f }, { pitchMode, 1.0f }, { meend, 70.0f },
                { jawari, 0.6f }, { jawariTone, 0.4f }, { sustain, 7.0f }, { gourd, 0.5f },
                { symp, 0.6f }, { sympDecay, 5.0f }, { chikari, 0.15f }, { tanpura, 0.35f },
                { tanpuraCycle, 5.5f }, { space, 0.3f } } },
            { "Morning Bhairav", {
                { raga, 6.0f }, { key, 1.0f }, { pitchMode, 1.0f }, { meend, 80.0f },
                { jawari, 0.65f }, { jawariTone, 0.35f }, { sustain, 8.0f }, { gourd, 0.55f },
                { symp, 0.6f }, { sympDecay, 6.0f }, { drone, 0.25f }, { tanpura, 0.4f },
                { tanpuraCycle, 6.0f }, { space, 0.35f } } },
            { "Jhala Fireworks", {
                { raga, 1.0f }, { key, 1.0f }, { jawari, 0.85f }, { jawariTone, 0.6f },
                { sustain, 2.5f }, { meend, 8.0f }, { chikari, 0.75f }, { symp, 0.5f },
                { space, 0.2f } } },
            { "Deep Surbahar", {
                { octave, 0.0f }, { jawari, 0.5f }, { jawariTone, 0.3f }, { sustain, 9.0f },
                { meend, 90.0f }, { body, 0.6f }, { gourd, 0.6f }, { symp, 0.5f },
                { sympDecay, 6.0f }, { chikari, 0.1f }, { space, 0.3f } } },

            // ---- Pop, rock and film ----------------------------------------------
            { "Swinging 60s Pop", {
                { raga, 2.0f }, { key, 4.0f }, { jawari, 0.75f }, { jawariTone, 0.7f },
                { sustain, 3.0f }, { meend, 15.0f }, { body, 0.4f }, { gourd, 0.25f },
                { symp, 0.25f }, { chikari, 0.15f }, { space, 0.3f } } },
            { "Raga Rock Riff", {
                { raga, 4.0f }, { key, 4.0f }, { jawari, 0.9f }, { jawariTone, 0.75f },
                { sustain, 3.5f }, { meend, 12.0f }, { gourd, 0.3f }, { symp, 0.35f },
                { chikari, 0.3f }, { space, 0.2f }, { width, 0.9f } } },
            { "Electric Sitar Soul", {
                { raga, 0.0f }, { jawari, 0.85f }, { jawariTone, 0.8f }, { sustain, 2.5f },
                { body, 0.3f }, { gourd, 0.1f }, { symp, 0.45f }, { sympDecay, 2.0f },
                { chikari, 0.0f }, { space, 0.25f } } },
            { "Psychedelic Haze", {
                { raga, 3.0f }, { key, 4.0f }, { jawari, 1.0f }, { jawariTone, 0.85f },
                { sustain, 4.0f }, { body, 0.3f }, { gourd, 0.2f }, { symp, 0.5f },
                { chikari, 0.35f }, { space, 0.55f }, { width, 1.0f } } },
            { "Bollywood Romance", {
                { raga, 2.0f }, { key, 2.0f }, { jawari, 0.7f }, { jawariTone, 0.6f },
                { sustain, 5.0f }, { meend, 35.0f }, { gourd, 0.35f }, { symp, 0.5f },
                { chikari, 0.2f }, { space, 0.45f }, { width, 0.8f } } },
            { "Bollywood Lead", {
                { raga, 2.0f }, { jawari, 0.8f }, { jawariTone, 0.7f }, { sustain, 4.0f },
                { meend, 20.0f }, { gourd, 0.3f }, { symp, 0.4f }, { chikari, 0.3f },
                { space, 0.35f }, { width, 0.8f } } },
            { "Film Score Drone", {
                { raga, 6.0f }, { pitchMode, 1.0f }, { meend, 100.0f }, { jawari, 0.6f },
                { sustain, 9.0f }, { symp, 0.6f }, { sympDecay, 7.0f }, { drone, 0.3f },
                { tanpura, 0.6f }, { tanpuraCycle, 6.0f }, { space, 0.6f }, { width, 1.0f } } },
            { "Tanpura Practice", {
                { tanpura, 0.7f }, { tanpuraCycle, 5.0f }, { symp, 0.3f }, { space, 0.3f } } },
        };
        return list;
    }
}

int JawariProcessor::getNumPrograms()
{
    return (int) presets().size();
}

const juce::String JawariProcessor::getProgramName (int index)
{
    if (index >= 0 && index < (int) presets().size())
        return presets()[(size_t) index].name;
    return {};
}

void JawariProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= (int) presets().size())
        return;

    currentProgram = index;

    // Back to defaults first, so presets don't inherit each other's values.
    for (auto* p : getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (p))
            ranged->setValueNotifyingHost (ranged->getDefaultValue());

    for (const auto& [id, value] : presets()[(size_t) index].values)
        if (auto* ranged = apvts.getParameter (id))
            ranged->setValueNotifyingHost (ranged->convertTo0to1 (value));
}

void JawariProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void JawariProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* JawariProcessor::createEditor()
{
    return new JawariEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new JawariProcessor();
}
