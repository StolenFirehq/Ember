#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace oddly
{
// Small header icon button: a 16 px icon box (1.6 px ink stroke) centred in the component,
// whose extra bounds act as a comfortable hit area. Idle ink 85 %, hover 100 %.
class HeaderIconButton final : public juce::Button
{
public:
    enum class Icon
    {
        power,  // circle with a gap at the top + short vertical stroke
        menu,   // two horizontal lines
        window  // square with a small filled square inside, top-right
    };

    static constexpr float boxSize = 16.0f;

    HeaderIconButton (Icon, const juce::String& title);

    void paintButton (juce::Graphics&, bool over, bool down) override;

    // Draws the icon into a 16 x 16 box (also usable without a button).
    static void drawIcon (juce::Graphics&, Icon, juce::Rectangle<float> box, juce::Colour);

private:
    Icon icon;
};
} // namespace oddly
