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
