#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <atomic>

// The ink blob (DESIGN.md "The blob"): a closed Catmull-Rom spline through 19 control points,
// breathing with the smoothed wet-output RMS, slightly pixelated at high drive, printed-ink grain
// clipped to its outline. 60 Hz timer; no heap allocation per frame in this class
// (the outline lives in fixed arrays and the Path keeps its preallocated storage across clear()).
class BlobVisualizer final : public juce::Component, private juce::Timer
{
public:
    static constexpr int numControlPoints = 19;
    static constexpr int subdivisions = 16;
    static constexpr int numOutlinePoints = numControlPoints * subdivisions;

    // Space around the blob region inside this component, so the swelling blob is never clipped.
    static constexpr float margin = 28.0f;

    // Normalised to the blob region (0..1), clockwise from the top-left lobe. Copied from DESIGN.md.
    static const std::array<juce::Point<float>, numControlPoints> controlPoints;

    struct Sources
    {
        const std::atomic<float>* level = nullptr;   // smoothed wet RMS, linear
        const std::atomic<float>* drive = nullptr;   // 0..1
        const std::atomic<float>* tone = nullptr;    // 0..1
        const std::atomic<float>* bypass = nullptr;  // > 0.5 = bypassed
    };

    explicit BlobVisualizer (Sources);
    ~BlobVisualizer() override;

    void setAnimationsEnabled (bool);
    bool areAnimationsEnabled() const noexcept { return animationsOn; }

    // Advances the animation by dt seconds (the timer calls this; also handy for offscreen renders).
    void advance (double dtSeconds);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void buildOutline();

    Sources src;
    bool animationsOn = true;
    double lastTickMs = 0.0;
    double t = 0.0;

    // Displayed values, lerped toward their targets (time constant ~80 ms).
    float shownLevel = 0.0f, shownDrive = 0.0f, shownTone = 0.5f, activity = 1.0f;

    std::array<juce::Point<float>, numControlPoints> restPoints {}, animPoints {};
    juce::Point<float> centroid;
    std::array<juce::Point<float>, numOutlinePoints> outline {};
    juce::Path path;
    bool dirty = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlobVisualizer)
};
