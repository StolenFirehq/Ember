#pragma once

#include "PluginProcessor.h"
#include "EmberVisualizer.h"

// Everything is laid out in a fixed 720 x 420 design space (8 px grid) inside `content`, which is scaled
// with an AffineTransform. JUCE renders transformed components as vectors, so any size stays sharp.
class EmberAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit EmberAudioProcessorEditor (EmberAudioProcessor&);
    ~EmberAudioProcessorEditor() override;

    void resized() override;

    static constexpr int designWidth = 720, designHeight = 420;

private:
    struct Content final : juce::Component
    {
        void paint (juce::Graphics&) override;
        const stolenfire::Mark glyph = stolenfire::Mark::emberGlyph(), logo = stolenfire::Mark::logo();
    };

    void timerCallback() override;
    void layout();

    EmberAudioProcessor& proc;
    stolenfire::StolenFireLookAndFeel lnf { juce::Colour (0xffff4d1a), juce::Colour (0xffffb23f) };
    juce::TooltipWindow tooltips { this, 800 };

    Content content;
    stolenfire::PresetBrowser presets { proc };
    EmberVisualizer visualizer { proc };

    stolenfire::Knob heat, input, tone, mix, output;
    stolenfire::ChoiceGroup mode, quality;
    stolenfire::Pill autoGain { "AUTO GAIN", true };
    juce::AudioProcessorValueTreeState::ButtonAttachment autoGainAttachment;
    stolenfire::LineMeter inMeter { "Input level" }, outMeter { "Output level" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EmberAudioProcessorEditor)
};
