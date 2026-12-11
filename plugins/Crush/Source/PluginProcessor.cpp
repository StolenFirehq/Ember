#include "PluginProcessor.h"
#include "PluginEditor.h"

CrushAudioProcessor::CrushAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    driveParam  = apvts.getRawParameterValue (ParamIDs::drive);
    toneParam   = apvts.getRawParameterValue (ParamIDs::tone);
    mixParam    = apvts.getRawParameterValue (ParamIDs::mix);
    bypassValue = apvts.getRawParameterValue (ParamIDs::bypass);
    bypassParam = apvts.getParameter (ParamIDs::bypass);
}

juce::AudioProcessorValueTreeState::ParameterLayout CrushAudioProcessor::createLayout()
{
    using namespace juce;
    auto unit = [] (const String& id, const String& name, float def)
    {
        return std::make_unique<AudioParameterFloat> (
            ParameterID { id, 1 }, name, NormalisableRange<float> (0.0f, 1.0f, 0.001f), def,
            AudioParameterFloatAttributes()
                .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)) + "%"; })
                .withValueFromStringFunction ([] (const String& s) { return s.trimCharactersAtEnd ("%").getFloatValue() * 0.01f; }));
    };

    return {
        unit (ParamIDs::drive, "drive", 0.35f),
        unit (ParamIDs::tone,  "tone",  0.5f),
        unit (ParamIDs::mix,   "mix",   1.0f),
        std::make_unique<AudioParameterBool> (ParameterID { ParamIDs::bypass, 1 }, "bypass", false),
    };
}

bool CrushAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void CrushAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    CrushDSP::Params p;
    p.drive = driveParam->load();
    p.tone = toneParam->load();
    p.mix = mixParam->load();
    p.bypass = bypassValue->load() > 0.5f;
    dsp.setParams (p);
    dsp.prepare (sampleRate, samplesPerBlock, juce::jmax (1, getTotalNumOutputChannels()));
    levelEnv = 0.0f;
    outputLevel.store (0.0f);
}

void CrushAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numCh = getTotalNumOutputChannels();
    const int n = buffer.getNumSamples();

    for (int ch = getTotalNumInputChannels(); ch < numCh; ++ch)
        buffer.clear (ch, 0, n);

    CrushDSP::Params p;
    p.drive = driveParam->load();
    p.tone = toneParam->load();
    p.mix = mixParam->load();
    p.bypass = bypassValue->load() > 0.5f;
    dsp.setParams (p);
    dsp.process (buffer.getArrayOfWritePointers(), numCh, n);

    // Visualizer level: block RMS of the wet signal through an attack/release follower.
    if (n > 0)
    {
        const auto rms = std::sqrt (dsp.getLastWetMeanSquare());
        const auto blockSeconds = (double) n / currentSampleRate;
        const auto tau = rms > levelEnv ? 0.040 : 0.250;
        const auto a = (float) std::exp (-blockSeconds / tau);
        levelEnv = rms + a * (levelEnv - rms);
        if (! std::isfinite (levelEnv))
            levelEnv = 0.0f;
        outputLevel.store (levelEnv, std::memory_order_relaxed);
    }
}

juce::AudioProcessorEditor* CrushAudioProcessor::createEditor()
{
    return new CrushAudioProcessorEditor (*this);
}

void CrushAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void CrushAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CrushAudioProcessor();
}
