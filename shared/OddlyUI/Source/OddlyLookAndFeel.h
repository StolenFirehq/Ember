#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace oddly
{
// Cream / ink palette (see plugins/Crush/DESIGN.md).
namespace colours
{
    inline const juce::Colour surface       { 0xffe4dfd5 };
    inline const juce::Colour surfaceTop    { 0xffe8e3da };
    inline const juce::Colour surfaceBottom { 0xffddd6ca };
    inline const juce::Colour ink           { 0xff141414 };
    inline const juce::Colour inkSoft       { 0xff3a3733 };
    inline const juce::Colour hairline      { ink.withAlpha (0.14f) };
    inline const juce::Colour frameBorder   { 0xffc9c1b4 };
    inline const juce::Colour outside       { 0xff1b1a19 };  // host-window corners outside the radius
    inline const juce::Colour knobFaceLit   { 0xffe9e5dd };
    inline const juce::Colour knobFaceShade { 0xffd8d2c7 };
}

// Embedded fonts. Sizes are CSS-style px (em size), so they match the web prototype.
namespace fonts
{
    juce::Font bold   (float px);  // DM Sans Bold (wordmark)
    juce::Font medium (float px);  // DM Sans Medium (labels, "crush")
    juce::Font mono   (float px);  // JetBrains Mono Medium (version, readouts)

    // Draws `text` with its left edge at x and its line box vertically centred on yCentre
    // (CSS line-height: normal). Returns the advance width.
    float drawCentredLeft (juce::Graphics&, const juce::Font&, const juce::String& text, float x, float yCentre);
    // Same, for a line box whose top is at `top`, horizontally centred on xCentre.
    void drawTopCentred (juce::Graphics&, const juce::Font&, const juce::String& text, float xCentre, float top);
    float width (const juce::Font&, const juce::String& text);
}

inline constexpr float iconStroke = 1.6f;

// Knob / fader / menu look. Knob diameter is derived from the slider bounds minus
// `knobShadowMargin` on each side (room for the contact shadow).
class OddlyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    static constexpr float knobShadowMargin = 12.0f;
    static constexpr float faderThumbDiameter = 22.0f;
    static constexpr float faderEndMargin = 14.0f; // track ends this far in from the slider's top/bottom

    OddlyLookAndFeel();

    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;
    juce::Font getPopupMenuFont() override { return fonts::medium (14.0f); }

    // Cream face with radial light from top-left, 2.5 px ink rim, contact shadow, pointer line. No arc.
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;

    // Vertical: thin ink track with round caps + solid ink circle thumb with a faint highlight.
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float sliderPos,
                           float minPos, float maxPos, juce::Slider::SliderStyle, juce::Slider&) override;

    void drawCornerResizer (juce::Graphics&, int w, int h, bool over, bool dragging) override;

    // Track geometry for a vertical fader occupying `bounds` (local coords): top = value 1.
    static juce::Line<float> faderTrack (juce::Rectangle<float> bounds);
};
} // namespace oddly
