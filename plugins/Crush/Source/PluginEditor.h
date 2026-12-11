#pragma once

#include "PluginProcessor.h"
#include "BlobVisualizer.h"
#include "OddlyLookAndFeel.h"
#include "HeaderIcons.h"

// Slider with the crush interaction rules (DESIGN.md "Interaction"):
// 200 px drag = full range (vertical, horizontal adds), Shift = fine (x0.2), wheel steps 1 %,
// double-click resets (setDoubleClickReturnValue). Faders also jump when the track is clicked.
class CrushSlider final : public juce::Slider
{
public:
    enum class Kind { knob, fader };

    CrushSlider (Kind, const juce::String& title);

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool hitTest (int x, int y) override;

    static constexpr double pixelsForFullRange = 200.0;
    static constexpr double fineFactor = 0.2;

private:
    bool isOnThumb (juce::Point<float>);
    float faderThumbY();

    Kind kind;
    juce::Point<float> lastPos;
    double dragProportion = 0.0;
    bool dragging = false;
};

// Everything is laid out in the fixed 560 x 420 design space inside `content`, which is scaled
// with an AffineTransform (fixed aspect, 0.75x - 2x).
class CrushAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit CrushAudioProcessorEditor (CrushAudioProcessor&);
    ~CrushAudioProcessorEditor() override;

    void resized() override;
    void parentHierarchyChanged() override;

    static constexpr int designWidth = 560, designHeight = 420;

    BlobVisualizer& getVisualizer() noexcept { return visualizer; }

private:
    // Background: surface, grain, frame. Never dimmed.
    struct Content final : juce::Component
    {
        void paint (juce::Graphics&) override;
    };

    // Everything that dims to 45 % when bypassed (all but the power icon).
    struct Foreground final : juce::Component
    {
        explicit Foreground (CrushAudioProcessorEditor& e) : editor (e) { setInterceptsMouseClicks (false, true); }
        void paint (juce::Graphics& g) override { editor.paintForeground (g); }
        CrushAudioProcessorEditor& editor;
    };

    struct Readout
    {
        CrushSlider* slider;
        float xCentre, labelTop;
        float alpha = 0.0f;
        double lastActiveMs = -1.0e9;
        juce::Rectangle<int> area() const;
    };

    void timerCallback() override;
    void layout();
    void paintForeground (juce::Graphics&);
    void showMenu();
    void resetAll();
    void toggleWindowSize();
    void updateBypassDim();

    CrushAudioProcessor& proc;
    juce::SharedResourcePointer<oddly::OddlyLookAndFeel> lnf; // shared: also the default LnF
    juce::TooltipWindow tooltips { this, 800 };

    Content content;
    Foreground foreground { *this };

    CrushSlider drive { CrushSlider::Kind::knob, "drive" },
                tone  { CrushSlider::Kind::knob, "tone" },
                mix   { CrushSlider::Kind::fader, "mix" };
    juce::AudioProcessorValueTreeState::SliderAttachment driveAttachment, toneAttachment, mixAttachment;

    BlobVisualizer visualizer;

    oddly::HeaderIconButton powerButton  { oddly::HeaderIconButton::Icon::power,  "bypass" },
                            menuButton   { oddly::HeaderIconButton::Icon::menu,   "menu" },
                            windowButton { oddly::HeaderIconButton::Icon::window, "window size" };
    juce::AudioProcessorValueTreeState::ButtonAttachment bypassAttachment;

    std::array<Readout, 3> readouts;
    float statusDotAlpha = 1.0f;
    double animTime = 0.0;
    bool lastBypassed = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CrushAudioProcessorEditor)
};
