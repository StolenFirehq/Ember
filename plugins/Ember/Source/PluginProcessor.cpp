#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "EmberPresets.h"

namespace
{
    // Order defines program order. Must match the files listed in CMakeLists (BinaryData names).
    struct PresetEntry { const char* name; const char* resource; };
    constexpr PresetEntry presets[] = {
        { "Candlelight",  "Candlelight_xml" },
        { "Warm Bus",     "WarmBus_xml" },
        { "Bass Coal",    "BassCoal_xml" },
        { "Vocal Ember",  "VocalEmber_xml" },
        { "Drum Burn",    "DrumBurn_xml" },
        { "Guitar Blaze", "GuitarBlaze_xml" },
        { "Wildfire",     "Wildfire_xml" },
    };
    constexpr int numPresets = (int) std::size (presets);
}

EmberAudioProcessor::EmberAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

juce::AudioProcessorValueTreeState::ParameterLayout EmberAudioProcessor::createLayout()
{
    using namespace juce;
    auto db = [] (const String& id, const String& name)
    {
        return std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name,
            NormalisableRange<float> (-24.0f, 24.0f, 0.01f), 0.0f,
            AudioParameterFloatAttributes().withLabel ("dB"));
    };
    auto pct = [] (const String& id, const String& name, float def)
    {
        return std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name,
            NormalisableRange<float> (0.0f, 100.0f, 0.01f), def,
            AudioParameterFloatAttributes().withLabel ("%"));
    };

    return {
        db (ParamIDs::input, "Input"),
        pct (ParamIDs::heat, "Heat", 25.0f),
        std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::mode, 1 }, "Mode",
                                                StringArray { "Glow", "Burn", "Blaze" }, 0),
        std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::tone, 1 }, "Tone",
                                               NormalisableRange<float> (-100.0f, 100.0f, 0.01f), 0.0f),
        pct (ParamIDs::mix, "Mix", 100.0f),
        db (ParamIDs::output, "Output"),
        std::make_unique<AudioParameterBool> (ParameterID { ParamIDs::autoGain, 1 }, "Auto Gain", true),
        std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::quality, 1 }, "Quality",
                                                StringArray { "1x", "2x", "4x", "8x" }, 2),
    };
}

bool EmberAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void EmberAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    currentBlockSize = samplesPerBlock;
    saturator.prepare (sampleRate, samplesPerBlock, juce::jmax (1, getTotalNumOutputChannels()));
    monoScratch.allocate ((size_t) samplesPerBlock, true);
    preparedQuality = -1; // force latency refresh
    updateLatency ((int) apvts.getRawParameterValue (ParamIDs::quality)->load());
}

void EmberAudioProcessor::updateLatency (int q)
{
    if (q == preparedQuality)
        return;
    preparedQuality = q;
    saturator.setQuality (q);
    setLatencySamples (saturator.getLatencySamples());
}

void EmberAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numCh = getTotalNumOutputChannels();
    const int n = buffer.getNumSamples();

    for (int ch = getTotalNumInputChannels(); ch < numCh; ++ch)
        buffer.clear (ch, 0, n);

    updateLatency ((int) apvts.getRawParameterValue (ParamIDs::quality)->load());

    EmberSaturator::Params p;
    p.inputDb  = apvts.getRawParameterValue (ParamIDs::input)->load();
    p.heat     = apvts.getRawParameterValue (ParamIDs::heat)->load() * 0.01f;
    p.mode     = (EmberSaturator::Mode) (int) apvts.getRawParameterValue (ParamIDs::mode)->load();
    p.tone     = apvts.getRawParameterValue (ParamIDs::tone)->load() * 0.01f;
    p.mix      = apvts.getRawParameterValue (ParamIDs::mix)->load() * 0.01f;
    p.outputDb = apvts.getRawParameterValue (ParamIDs::output)->load();
    p.autoGain = apvts.getRawParameterValue (ParamIDs::autoGain)->load() > 0.5f;
    saturator.setParams (p);

    auto peakOf = [&]
    {
        float m = 0.0f;
        for (int ch = 0; ch < numCh; ++ch)
            m = juce::jmax (m, buffer.getMagnitude (ch, 0, n));
        return m;
    };
    auto storeMax = [] (std::atomic<float>& a, float v)
    {
        float prev = a.load (std::memory_order_relaxed);
        while (prev < v && ! a.compare_exchange_weak (prev, v, std::memory_order_relaxed)) {}
    };

    storeMax (inPeak, peakOf());

    juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), (size_t) numCh, (size_t) n);
    saturator.process (block);

    storeMax (outPeak, peakOf());

    // Mono sum for the visualizer. Hosts may exceed the prepared block size; clamp.
    const int m = juce::jmin (n, currentBlockSize);
    juce::FloatVectorOperations::copy (monoScratch.get(), buffer.getReadPointer (0), m);
    if (numCh > 1)
    {
        juce::FloatVectorOperations::add (monoScratch.get(), buffer.getReadPointer (1), m);
        juce::FloatVectorOperations::multiply (monoScratch.get(), 0.5f, m);
    }
    outputScope.push (monoScratch.get(), m);
}

juce::AudioProcessorEditor* EmberAudioProcessor::createEditor()
{
    return new EmberAudioProcessorEditor (*this);
}

int EmberAudioProcessor::getNumPrograms() { return numPresets; }

const juce::String EmberAudioProcessor::getProgramName (int index)
{
    return juce::isPositiveAndBelow (index, numPresets) ? presets[index].name : "";
}

void EmberAudioProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, numPresets))
        return;

    int size = 0;
    const char* data = EmberPresets::getNamedResource (presets[index].resource, size);
    if (data == nullptr)
        return;

    if (auto xml = juce::parseXML (juce::String::fromUTF8 (data, size)))
    {
        // Presets list only the params they set; reset the rest to defaults first.
        for (auto* param : getParameters())
            if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (param))
                p->setValueNotifyingHost (p->getDefaultValue());

        for (auto* el : xml->getChildWithTagNameIterator ("PARAM"))
            if (auto* p = apvts.getParameter (el->getStringAttribute ("id")))
                p->setValueNotifyingHost (p->convertTo0to1 ((float) el->getDoubleAttribute ("value")));

        currentProgram = index;
    }
}

void EmberAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void EmberAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = tree.getProperty ("program", 0);
            apvts.replaceState (tree);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EmberAudioProcessor();
}
