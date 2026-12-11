#include "OddlyLookAndFeel.h"
#include "OddlyFonts.h"

namespace oddly
{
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

            juce::Typeface::Ptr bold   = load (OddlyFonts::DMSansBold_ttf, OddlyFonts::DMSansBold_ttfSize);
            juce::Typeface::Ptr medium = load (OddlyFonts::DMSansMedium_ttf, OddlyFonts::DMSansMedium_ttfSize);
            juce::Typeface::Ptr mono   = load (OddlyFonts::JetBrainsMonoMedium_ttf, OddlyFonts::JetBrainsMonoMedium_ttfSize);
        };

        juce::Font make (juce::Typeface::Ptr Typefaces::* which, float px)
        {
            const juce::SharedResourcePointer<Typefaces> tf;
            // Point height = em size = CSS font-size.
            return juce::Font (juce::FontOptions ((*tf).*which).withPointHeight (px));
        }
    }

    juce::Font bold   (float px) { return make (&Typefaces::bold, px); }
    juce::Font medium (float px) { return make (&Typefaces::medium, px); }
    juce::Font mono   (float px) { return make (&Typefaces::mono, px); }

    float width (const juce::Font& f, const juce::String& text)
    {
        return juce::GlyphArrangement::getStringWidth (f, text);
    }

    float drawCentredLeft (juce::Graphics& g, const juce::Font& f, const juce::String& text, float x, float yCentre)
    {
        // Centre the ascent+descent box, like a CSS line box with line-height: normal.
        const auto baseline = yCentre + (f.getAscent() - f.getDescent()) * 0.5f;
        g.setFont (f);
        g.drawSingleLineText (text, juce::roundToInt (x), juce::roundToInt (baseline));
        return width (f, text);
    }

    void drawTopCentred (juce::Graphics& g, const juce::Font& f, const juce::String& text, float xCentre, float top)
    {
        g.setFont (f);
        g.drawSingleLineText (text, juce::roundToInt (xCentre), juce::roundToInt (top + f.getAscent()),
                              juce::Justification::horizontallyCentred);
    }
}

//==============================================================================
OddlyLookAndFeel::OddlyLookAndFeel()
{
    using namespace juce;
    auto& scheme = getCurrentColourScheme();
    scheme.setUIColour (ColourScheme::windowBackground, colours::surface);
    scheme.setUIColour (ColourScheme::widgetBackground, colours::surface);
    scheme.setUIColour (ColourScheme::menuBackground, colours::surfaceTop);
    scheme.setUIColour (ColourScheme::outline, colours::frameBorder);
    scheme.setUIColour (ColourScheme::defaultText, colours::ink);
    scheme.setUIColour (ColourScheme::defaultFill, colours::ink);
    scheme.setUIColour (ColourScheme::highlightedText, colours::surface);
    scheme.setUIColour (ColourScheme::highlightedFill, colours::ink);
    scheme.setUIColour (ColourScheme::menuText, colours::ink);
    setColourScheme (scheme);

    setColour (PopupMenu::backgroundColourId, colours::surfaceTop);
    setColour (PopupMenu::textColourId, colours::ink);
    setColour (PopupMenu::headerTextColourId, colours::inkSoft);
    setColour (PopupMenu::highlightedBackgroundColourId, colours::ink);
    setColour (PopupMenu::highlightedTextColourId, colours::surface);
    setColour (TooltipWindow::backgroundColourId, colours::ink);
    setColour (TooltipWindow::textColourId, colours::surface);
    setColour (TooltipWindow::outlineColourId, colours::ink);
    setColour (AlertWindow::backgroundColourId, colours::surfaceTop);
    setColour (AlertWindow::textColourId, colours::ink);
    setColour (AlertWindow::outlineColourId, colours::frameBorder);
    setColour (TextButton::buttonColourId, colours::surface);
    setColour (TextButton::textColourOffId, colours::ink);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
}

juce::Typeface::Ptr OddlyLookAndFeel::getTypefaceForFont (const juce::Font& f)
{
    // Default-sans text (menus, tooltips, dialogs) uses DM Sans.
    if (f.getTypefaceName() == juce::Font::getDefaultSansSerifFontName())
        return fonts::medium (f.getHeight()).getTypefacePtr();

    // A missing system font gives a null typeface, and JUCE 8.0.4's text shaper crashes on it
    // (Wine looks for "Bitstream Vera Sans", which most prefixes lack). Fall back to DM Sans.
    if (auto t = LookAndFeel_V4::getTypefaceForFont (f))
        return t;

    return fonts::medium (f.getHeight()).getTypefacePtr();
}

void OddlyLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                         float startAngle, float endAngle, juce::Slider& s)
{
    using namespace juce;
    const auto bounds = Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const auto d = jmin (bounds.getWidth(), bounds.getHeight()) - 2.0f * knobShadowMargin;
    if (d <= 4.0f)
        return;

    const auto r = d * 0.5f;
    const auto c = bounds.getCentre();
    const auto disc = Rectangle<float> (d, d).withCentre (c);

    Path circle;
    circle.addEllipse (disc);

    // Contact shadow: black 25 %, blur 8, y + 4.
    DropShadow (Colours::black.withAlpha (0.25f), 8, { 0, 4 }).drawForPath (g, circle);

    // Face: soft radial light from the top-left.
    ColourGradient face (colours::knobFaceLit, c.x - r * 0.45f, c.y - r * 0.5f,
                         colours::knobFaceShade, c.x + r * 0.55f, c.y + r * 0.75f, true);
    g.setGradientFill (face);
    g.fillEllipse (disc);

    // Rim (2.5 px, inside the edge). Hover / drag darkens it slightly.
    const auto rimW = 2.5f;
    const auto hot = s.isMouseOverOrDragging() && s.isEnabled();
    g.setColour (colours::ink.withAlpha (hot ? 1.0f : 0.88f));
    g.drawEllipse (disc.reduced (rimW * 0.5f), rimW);

    // Pointer: 22 % .. 88 % radius, 2 px, round caps. Angle 0 = straight up.
    const auto angle = startAngle + pos * (endAngle - startAngle);
    const auto dir = Point<float> (std::sin (angle), -std::cos (angle));
    Path pointer;
    pointer.startNewSubPath (c + dir * (r * 0.22f));
    pointer.lineTo (c + dir * (r * 0.88f));
    g.setColour (colours::ink);
    g.strokePath (pointer, PathStrokeType (2.0f, PathStrokeType::curved, PathStrokeType::rounded));
}

juce::Line<float> OddlyLookAndFeel::faderTrack (juce::Rectangle<float> b)
{
    const auto cx = b.getCentreX();
    return { cx, b.getY() + faderEndMargin, cx, b.getBottom() - faderEndMargin };
}

void OddlyLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float, float, float,
                                         juce::Slider::SliderStyle style, juce::Slider& s)
{
    using namespace juce;
    if (style != Slider::LinearVertical)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, 0.0f, 0.0f, 0.0f, style, s);
        return;
    }

    const auto track = faderTrack (s.getLocalBounds().toFloat());
    Path line;
    line.startNewSubPath (track.getStart());
    line.lineTo (track.getEnd());
    g.setColour (colours::ink);
    g.strokePath (line, PathStrokeType (1.5f, PathStrokeType::curved, PathStrokeType::rounded));

    const auto prop = (float) s.valueToProportionOfLength (s.getValue());
    const auto thumbY = track.getEndY() - prop * (track.getEndY() - track.getStartY());
    const auto scale = s.isMouseButtonDown() ? 1.08f : 1.0f;
    const auto d = faderThumbDiameter * scale;
    const auto thumb = Rectangle<float> (d, d).withCentre ({ track.getStartX(), thumbY });

    g.setColour (colours::ink.withAlpha (s.isMouseOverOrDragging() ? 1.0f : 0.96f));
    g.fillEllipse (thumb);

    // Faint highlight, top-left.
    ColourGradient hl (Colours::white.withAlpha (0.16f), thumb.getX() + d * 0.32f, thumb.getY() + d * 0.28f,
                       Colours::white.withAlpha (0.0f), thumb.getX() + d * 0.32f, thumb.getY() + d * 0.75f, true);
    g.setGradientFill (hl);
    g.fillEllipse (thumb.reduced (1.0f));
}

void OddlyLookAndFeel::drawCornerResizer (juce::Graphics& g, int w, int h, bool over, bool dragging)
{
    using namespace juce;
    g.setColour (colours::ink.withAlpha (over || dragging ? 0.55f : 0.25f));
    const auto s = (float) jmin (w, h);
    for (float f : { 0.35f, 0.65f })
        g.drawLine ((float) w - s * f, (float) h - 2.0f, (float) w - 2.0f, (float) h - s * f, 1.2f);
}
} // namespace oddly
