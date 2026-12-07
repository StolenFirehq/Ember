#pragma once

#include "PluginProcessor.h"
#include "Widgets.h"

// "Heat Shape": a ring drawn through the real shaper. A quadrature sine pair (cos, sin) is pushed through
// EmberSaturator::transfer and plotted X/Y, so a clean signal draws a circle and saturation flattens it
// into a square; in Blaze the same flatness bends the circle toward a triangle instead. Live output level
// drives how hard the ring hits the shaper, and the latest output samples add a small radial ripple.
// All buffers are preallocated; nothing allocates per frame.
class EmberVisualizer final : public stolenfire::ShapeVisualizer
{
public:
    explicit EmberVisualizer (EmberAudioProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void advanceFrame() override;
    void pullSamples();
    void computeShape();

    static constexpr int numPoints = 192, windowSize = 512;

    EmberAudioProcessor& processor;
    std::atomic<float>& heatParam;
    std::atomic<float>& modeParam;

    std::array<float, 2048> scratch {};
    std::array<float, windowSize> window {};  // latest output samples (ring)
    int windowHead = 0;
    float framePeak = 0;

    std::array<float, numPoints> cosT {}, sinT {}, ripple {};
    std::array<juce::Point<float>, numPoints> shape {}, modeShape {};
    Outline points {};

    float heat = 0, level = 0;
    std::array<float, 3> modeWeight { 1.0f, 0.0f, 0.0f };
    int frame = 0;

    juce::Point<float> centre;
    float baseRadius = 64;
};
