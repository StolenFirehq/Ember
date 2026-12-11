#include "HeaderIcons.h"
#include "OddlyLookAndFeel.h"

namespace oddly
{
HeaderIconButton::HeaderIconButton (Icon i, const juce::String& title)
    : juce::Button (title), icon (i)
{
    setTitle (title);
    setTooltip (title);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setWantsKeyboardFocus (true);
}

void HeaderIconButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto colour = colours::ink.withAlpha (over || down ? 1.0f : 0.85f);

    // Power reflects bypass: toggled on = bypassed = soft ink (still well above the 45 % dimmed UI).
    if (icon == Icon::power && getToggleState())
        colour = colours::inkSoft.withAlpha (over ? 1.0f : 0.9f);

    const auto box = juce::Rectangle<float> (boxSize, boxSize).withCentre (getLocalBounds().toFloat().getCentre());
    drawIcon (g, icon, down ? box.reduced (0.5f) : box, colour);

    if (hasKeyboardFocus (false))
    {
        g.setColour (colours::ink.withAlpha (0.35f));
        g.drawRoundedRectangle (box.expanded (3.0f), 3.0f, 1.0f);
    }
}

void HeaderIconButton::drawIcon (juce::Graphics& g, Icon icon, juce::Rectangle<float> box, juce::Colour colour)
{
    using namespace juce;
    const auto sw = iconStroke;
    const PathStrokeType stroke (sw, PathStrokeType::curved, PathStrokeType::rounded);
    g.setColour (colour);
    Path p;

    switch (icon)
    {
        case Icon::power:
        {
            const auto c = box.getCentre();
            const auto r = box.getWidth() * 0.5f - sw * 0.5f - 0.5f;
            const auto gap = degreesToRadians (38.0f);
            p.addCentredArc (c.x, c.y + 0.5f, r, r, 0.0f, gap, MathConstants<float>::twoPi - gap, true);
            p.startNewSubPath (c.x, box.getY() + 0.5f);
            p.lineTo (c.x, c.y + 0.5f);
            g.strokePath (p, stroke);
            break;
        }
        case Icon::menu:
        {
            const auto x0 = box.getX() + 1.5f, x1 = box.getRight() - 1.5f;
            for (auto dy : { -2.75f, 2.75f })
            {
                p.startNewSubPath (x0, box.getCentreY() + dy);
                p.lineTo (x1, box.getCentreY() + dy);
            }
            g.strokePath (p, stroke);
            break;
        }
        case Icon::window:
        {
            const auto sq = box.reduced (1.5f);
            g.drawRoundedRectangle (sq, 1.0f, sw);
            const auto inner = sq.getWidth() * 0.32f;
            g.fillRect (Rectangle<float> (inner, inner).withPosition (sq.getRight() - sw - 1.2f - inner, sq.getY() + sw + 1.2f));
            break;
        }
    }
}
} // namespace oddly
