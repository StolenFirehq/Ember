#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "EmberSaturator.h"
#include "SampleFifo.h"

namespace ParamIDs
{
    inline constexpr auto input    = "input";
    inline constexpr auto heat     = "heat";
    inline constexpr auto mode     = "mode";
    inline constexpr auto tone     = "tone";
    inline constexpr auto mix      = "mix";
    inline constexpr auto output   = "output";
    inline constexpr auto autoGain = "autoGain";
    inline constexpr auto quality  = "quality";
}

class EmberAudioProcessor final : public juce::AudioProcessor
{
public:
    EmberAudioProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Ember"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    // Factory presets (BinaryData XML) exposed as host programs.
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState apvts { *this, nullptr, "Parameters", createLayout() };

    // ---- UI feeds (audio thread writes, UI reads) ----
    stolenfire::SampleFifo<1 << 15> outputScope;   // mono-summed post-processing output
    std::atomic<float> inPeak { 0.0f }, outPeak { 0.0f }; // linear peak since last UI read (UI exchanges with 0)

private:
    void updateLatency (int qualityIndex);

    EmberSaturator saturator;
    int preparedQuality = -1;
    double currentSampleRate = 44100.0;
    int currentBlockSize = 512;
    int currentProgram = 0;
    juce::HeapBlock<float> monoScratch;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EmberAudioProcessor)
};
