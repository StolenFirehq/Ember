#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace stolenfire
{
// Brand palette (shared by every Stolen Fire plugin).
namespace colours
{
    inline const juce::Colour background { 0xff0b0b0e };
    inline const juce::Colour panel      { 0xff16161c };
    inline const juce::Colour line       { 0xff2a2a33 }; // lines + inactive elements (never put text on it)
    inline const juce::Colour text       { 0xffedeae4 };
    inline const juce::Colour textDim    { 0xff8c8a93 }; // 5.8:1 on background, 5.3:1 on panel (WCAG AA)
}

// Per-plugin accent gradient, stored as LookAndFeel colours so any component can findColour() it.
enum ColourIds
{
    accentStartColourId = 0x5f1e0001, // hot end (e.g. #FF4D1A)
    accentEndColourId   = 0x5f1e0002  // light end (e.g. #FFB23F)
};

juce::ColourGradient accentGradient (const juce::Component&, juce::Point<float> from, juce::Point<float> to);

// Embedded brand fonts.
namespace fonts
{
    juce::Font title (float height); // Space Grotesk Medium
    juce::Font label (float height); // Inter Medium
    juce::Font mono  (float height); // JetBrains Mono Medium
    juce::Font caption();            // small caps-style labels under controls
}

// Stroke weights of the shape language (px at 1x).
inline constexpr float thinStroke = 1.5f, boldStroke = 2.0f;

// Flat, dark, vector-only look. Draws the rotary knobs (see Knob) and themes menus/tooltips.
class StolenFireLookAndFeel : public juce::LookAndFeel_V4
{
public:
    StolenFireLookAndFeel (juce::Colour accentStart, juce::Colour accentEnd);

    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;
    juce::Font getPopupMenuFont() override { return fonts::label (14.0f); }

    // Thin track, gradient value arc, solid triangle pointer, value centred in mono.
    // Slider property "large" = true adds the soft glow and bigger type.
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;

    void drawCornerResizer (juce::Graphics&, int w, int h, bool over, bool dragging) override;
};
} // namespace stolenfire
