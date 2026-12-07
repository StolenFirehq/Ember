#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "StolenFireLookAndFeel.h"

namespace stolenfire
{
//==============================================================================
// Brand marks in a 24 x 24 unit box, stroke 1.75 units (same geometry as /branding SVGs).
struct Mark
{
    juce::Path outline, fragment;               // outline is stroked in text colour, fragment filled with the accent
    juce::Point<float> gradientFrom, gradientTo; // fragment gradient (bottom-left -> top-right)

    static Mark logo();        // the stolen fragment: cut triangle + lifted tip
    static Mark emberGlyph();  // circle with the fragment inside

    void draw (juce::Graphics&, const juce::Component& accentSource, juce::Rectangle<float> box) const;
};

//==============================================================================
// Ease-out (cubic) over 150 ms. Call get() from paint with the wanted target; returns the eased
// value and reports whether it is still moving so the caller can keep repainting.
struct Fade
{
    float get (float target, bool& moving);

private:
    float from = 0, to = 0;
    double start = 0;
    bool first = true;
};

// A Button whose toggle state fades in/out. Subclasses paint with on() in 0..1.
class AnimatedButton : public juce::Button, private juce::Timer
{
public:
    using juce::Button::Button;

protected:
    float on();

private:
    void timerCallback() override;
    Fade fade;
};

// Choice icon: circle / rounded square / triangle with its name below.
// Inactive = outline in the secondary colour, active = filled with the accent gradient.
class ShapeButton final : public AnimatedButton
{
public:
    enum class Shape { circle, roundedSquare, triangle };
    ShapeButton (const juce::String& name, Shape);
    void paintButton (juce::Graphics&, bool over, bool down) override;

private:
    const Shape shape;
};

// Small text pill. Active = solid #2A2A33 with primary text; inactive = outline (or nothing) with secondary text.
class Pill final : public AnimatedButton
{
public:
    Pill (const juce::String& name, bool outlineWhenOff);
    void paintButton (juce::Graphics&, bool over, bool down) override;

private:
    const bool outlineWhenOff;
};

//==============================================================================
// A choice parameter as a row of radio buttons made by `make` (one per choice).
class ChoiceGroup final : public juce::Component
{
public:
    using Factory = std::function<std::unique_ptr<juce::Button> (int index, const juce::String& name)>;
    ChoiceGroup (juce::RangedAudioParameter& choiceParam, const juce::String& title, const Factory& make);
    void resized() override;

private:
    std::vector<std::unique_ptr<juce::Button>> buttons;
    juce::ParameterAttachment attachment;
};

//==============================================================================
// Rotary knob with a caption underneath; the value is drawn inside by StolenFireLookAndFeel.
// Double-click resets to the default.
class Knob final : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& paramID, const juce::String& name,
          std::function<juce::String (double)> formatValue, bool large = false);

    void paint (juce::Graphics&) override;
    void resized() override;

    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };

private:
    juce::String name;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};

//==============================================================================
// "‹  Name  ›" in plain text. The name opens a menu of all programs (juce::AudioProcessor programs API).
class PresetBrowser final : public juce::Component, private juce::Timer
{
public:
    explicit PresetBrowser (juce::AudioProcessor&);
    void resized() override;

private:
    struct Arrow final : juce::Button
    {
        explicit Arrow (bool left);
        void paintButton (juce::Graphics&, bool over, bool down) override;
        const bool left;
    };
    struct Name final : juce::Button
    {
        Name() : juce::Button ("Preset") {}
        void paintButton (juce::Graphics&, bool over, bool down) override;
    };

    void step (int delta);
    void showMenu();
    void timerCallback() override; // picks up program changes made by the host
    void refresh();

    juce::AudioProcessor& processor;
    Arrow prev { true }, next { false };
    Name name;
    int shownProgram = -1;
};

//==============================================================================
// A thin vertical line filling upward (-60..0 dBFS) with a tiny triangle marking the peak hold.
// Call push() from a UI timer (~30 Hz); it handles decay.
class LineMeter final : public juce::Component
{
public:
    explicit LineMeter (const juce::String& title);
    void push (float linearPeak);
    void paint (juce::Graphics&) override;

private:
    float level = 0, peak = 0;
    int holdFrames = 0;
};

//==============================================================================
// Base for a plugin's centre "shape" visualizer: 60 fps timer (10 fps with animations off), a tiny
// animations toggle (bottom-right), and a short ring of past outlines for trails.
// Subclasses compute `points` in advanceFrame() and draw in paint(); neither may allocate.
class ShapeVisualizer : public juce::Component, private juce::Timer
{
public:
    ShapeVisualizer();

    void setAnimationsEnabled (bool);
    bool areAnimationsEnabled() const { return toggle.getToggleState(); }
    std::function<void (bool)> onAnimationsToggled;

    void resized() override; // overriders must call ShapeVisualizer::resized()

protected:
    static constexpr int maxPoints = 256, historyLength = 3;
    using Outline = std::array<juce::Point<float>, maxPoints>;

    virtual void advanceFrame() = 0;

    // Copies `outline` into the trail ring (call every few frames).
    void pushHistory (const Outline& outline);
    // Past outline, age 1 = most recent. Only valid for age <= historyCount().
    const Outline& history (int age) const;
    int historyCount() const { return numHistory; }

    // Strokes the closed polyline through the first n points, optionally with a soft glow.
    // Reuses member paths: no allocation in our code.
    void strokeOutline (juce::Graphics&, const Outline&, int n, juce::Colour, float width, float glow = 0.0f);

private:
    struct Toggle final : juce::Button
    {
        Toggle();
        void paintButton (juce::Graphics&, bool over, bool down) override;
    };

    void timerCallback() override { advanceFrame(); repaint(); }

    Toggle toggle;
    std::array<Outline, historyLength> ring {};
    int head = 0, numHistory = 0;
    juce::Path path, stroked;
};
} // namespace stolenfire
