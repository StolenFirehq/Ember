#include "StolenFireLookAndFeel.h"
#include "StolenFireFonts.h"

namespace stolenfire
{
juce::ColourGradient accentGradient (const juce::Component& c, juce::Point<float> from, juce::Point<float> to)
{
    return { c.findColour (accentStartColourId), from, c.findColour (accentEndColourId), to, false };
}

namespace fonts
{
    namespace
    {
        struct Typefaces
        {
            static juce::Typeface::Ptr load (const char* data, int size)
            {
                return juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
            }

            juce::Typeface::Ptr title = load (StolenFireFonts::SpaceGroteskMedium_ttf, StolenFireFonts::SpaceGroteskMedium_ttfSize);
            juce::Typeface::Ptr label = load (StolenFireFonts::InterMedium_ttf, StolenFireFonts::InterMedium_ttfSize);
            juce::Typeface::Ptr mono  = load (StolenFireFonts::JetBrainsMonoMedium_ttf, StolenFireFonts::JetBrainsMonoMedium_ttfSize);
        };

        juce::Font make (juce::Typeface::Ptr Typefaces::* which, float height)
        {
            const juce::SharedResourcePointer<Typefaces> tf;
            return juce::Font (juce::FontOptions ((*tf).*which).withHeight (height));
        }
    }

    juce::Font title (float h) { return make (&Typefaces::title, h); }
    juce::Font label (float h) { return make (&Typefaces::label, h); }
    juce::Font mono  (float h) { return make (&Typefaces::mono, h); }
    juce::Font caption()       { return label (11.0f).withExtraKerningFactor (0.08f); }
}

//==============================================================================
StolenFireLookAndFeel::StolenFireLookAndFeel (juce::Colour accentStart, juce::Colour accentEnd)
{
    using namespace juce;
    setColour (accentStartColourId, accentStart);
    setColour (accentEndColourId, accentEnd);

    auto& scheme = getCurrentColourScheme();
    scheme.setUIColour (ColourScheme::windowBackground, colours::background);
    scheme.setUIColour (ColourScheme::widgetBackground, colours::panel);
    scheme.setUIColour (ColourScheme::menuBackground, colours::panel);
    scheme.setUIColour (ColourScheme::outline, colours::line);
    scheme.setUIColour (ColourScheme::defaultText, colours::text);
    scheme.setUIColour (ColourScheme::defaultFill, accentStart);
    scheme.setUIColour (ColourScheme::highlightedText, colours::text);
    scheme.setUIColour (ColourScheme::highlightedFill, colours::line);
    scheme.setUIColour (ColourScheme::menuText, colours::text);
    setColourScheme (scheme);

    setColour (PopupMenu::backgroundColourId, colours::panel);
    setColour (PopupMenu::textColourId, colours::text);
    setColour (PopupMenu::highlightedBackgroundColourId, colours::line);
    setColour (PopupMenu::highlightedTextColourId, colours::text);
    setColour (TooltipWindow::backgroundColourId, colours::panel);
    setColour (TooltipWindow::textColourId, colours::text);
    setColour (TooltipWindow::outlineColourId, colours::panel);
}

juce::Typeface::Ptr StolenFireLookAndFeel::getTypefaceForFont (const juce::Font& f)
{
    // Any default-sans text (menus, tooltips, dialogs) uses Inter.
    if (f.getTypefaceName() == juce::Font::getDefaultSansSerifFontName())
        return fonts::label (f.getHeight()).getTypefacePtr();

    return LookAndFeel_V4::getTypefaceForFont (f);
}

void StolenFireLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                              float startAngle, float endAngle, juce::Slider& s)
{
    using namespace juce;
    const bool large   = s.getProperties()["large"];
    const bool hover   = s.isMouseOverOrDragging() && s.isEnabled();
    const auto bounds  = Rectangle<int> (x, y, w, h).toFloat();
    const auto centre  = bounds.getCentre();
    const auto stroke  = large ? boldStroke : thinStroke;
    const auto radius  = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f - (large ? 6.0f : 1.0f) - stroke * 0.5f;
    const auto angle   = startAngle + pos * (endAngle - startAngle);
    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const auto from    = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    const PathStrokeType arcStroke (stroke, PathStrokeType::curved, PathStrokeType::rounded);

    Path arc;
    arc.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
    g.setColour (hover ? colours::line.brighter (0.5f) : colours::line);
    g.strokePath (arc, arcStroke);

    arc.clear();
    arc.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, jmin (from, angle), jmax (from, angle), true);
    g.setGradientFill (accentGradient (s, { centre.x - radius, centre.y + radius }, { centre.x + radius, centre.y - radius }));
    if (large) // soft glow under the active accent only
    {
        g.setOpacity (hover ? 0.16f : 0.11f);
        g.strokePath (arc, PathStrokeType (stroke * 4.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setOpacity (1.0f);
    }
    g.strokePath (arc, arcStroke);

    // Solid triangle pointer riding just inside the arc, tip toward it.
    const auto side = large ? 7.0f : 5.0f;
    const auto tipR = radius - stroke - 1.5f;
    const auto dir  = Point<float> (std::sin (angle), -std::cos (angle));
    const auto perp = Point<float> (-dir.y, dir.x) * (side * 0.5f);
    const auto base = centre + dir * (tipR - side * 0.866f);
    Path tri;
    tri.addTriangle (centre + dir * tipR, base + perp, base - perp);
    g.setColour (hover ? colours::text : colours::text.withAlpha (0.92f));
    g.fillPath (tri);

    g.setFont (fonts::mono (large ? 15.0f : 10.0f));
    g.setColour (colours::text);
    g.drawText (s.getTextFromValue (s.getValue()), bounds.withSizeKeepingCentre (radius * 1.6f, 20.0f),
                Justification::centred, false);
}

void StolenFireLookAndFeel::drawCornerResizer (juce::Graphics& g, int w, int h, bool over, bool dragging)
{
    g.setColour (over || dragging ? colours::textDim : colours::line);
    for (float i : { 0.35f, 0.65f })
        g.drawLine ((float) w * i, (float) h - 2.0f, (float) w - 2.0f, (float) h * i, thinStroke);
}
} // namespace stolenfire
