#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "CrushDSP.h"

namespace ParamIDs
{
    inline constexpr auto drive  = "drive";
    inline constexpr auto tone   = "tone";
    inline constexpr auto mix    = "mix";
    inline constexpr auto bypass = "bypass";
}

class CrushAudioProcessor final : public juce::AudioProcessor
{
public:
    static constexpr const char* versionString = "1.0.0";

    CrushAudioProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "crush"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState apvts { *this, nullptr, "Parameters", createLayout() };

    // ---- UI feed (audio thread writes, UI reads) ----
    // Smoothed RMS of the wet output (attack 40 ms, release 250 ms), linear.
    std::atomic<float> outputLevel { 0.0f };

private:
    CrushDSP dsp;
    double currentSampleRate = 44100.0;
    float levelEnv = 0.0f;

    std::atomic<float>* driveParam = nullptr;
    std::atomic<float>* toneParam = nullptr;
    std::atomic<float>* mixParam = nullptr;
    std::atomic<float>* bypassValue = nullptr;
    juce::AudioProcessorParameter* bypassParam = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CrushAudioProcessor)
};
