#include "PluginEditor.h"

namespace sf = stolenfire;

namespace
{
// Short values: they sit inside the knobs.
juce::String formatDb (double v)      { return std::abs (v) < 0.05 ? "0.0" : (v > 0 ? "+" : "") + juce::String (v, 1); }
juce::String formatPercent (double v) { return juce::String (juce::roundToInt (v)) + "%"; }
juce::String formatTone (double v)    { const auto i = juce::roundToInt (v); return (i > 0 ? "+" : "") + juce::String (i); }

// Bottom row geometry (design space). Everything centres on y = 328; captions sit on y 384..400.
constexpr int captionY = 384;
constexpr int inMeterX = 654, outMeterX = 680; // meters span y 280..376
const juce::Rectangle<int> qualityRow { 552, 344, 80, 24 };
} // namespace

EmberAudioProcessorEditor::EmberAudioProcessorEditor (EmberAudioProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      heat   (p.apvts, ParamIDs::heat,   "Heat",   formatPercent, true),
      input  (p.apvts, ParamIDs::input,  "Input",  formatDb),
      tone   (p.apvts, ParamIDs::tone,   "Tone",   formatTone),
      mix    (p.apvts, ParamIDs::mix,    "Mix",    formatPercent),
      output (p.apvts, ParamIDs::output, "Output", formatDb),
      mode (*p.apvts.getParameter (ParamIDs::mode), "Mode",
            [] (int i, const juce::String& name) { return std::make_unique<sf::ShapeButton> (name, (sf::ShapeButton::Shape) i); }),
      quality (*p.apvts.getParameter (ParamIDs::quality), "Quality",
               [] (int, const juce::String& name) { return std::make_unique<sf::Pill> (name, false); }),
      autoGainAttachment (p.apvts, ParamIDs::autoGain, autoGain)
{
    setLookAndFeel (&lnf);
    setTitle ("Ember");
    autoGain.setTitle ("Auto Gain");
    autoGain.setClickingTogglesState (true);
    autoGain.setTooltip ("Keep loudness steady as Heat changes");

    addAndMakeVisible (content);
    for (juce::Component* c : { (juce::Component*) &presets, (juce::Component*) &visualizer,
                                (juce::Component*) &heat, (juce::Component*) &input, (juce::Component*) &tone,
                                (juce::Component*) &mix, (juce::Component*) &output, (juce::Component*) &mode,
                                (juce::Component*) &quality, (juce::Component*) &autoGain,
                                (juce::Component*) &inMeter, (juce::Component*) &outMeter })
        content.addAndMakeVisible (c);

    // Animations on/off persists with the plugin state as a non-parameter property.
    visualizer.setAnimationsEnabled (proc.apvts.state.getProperty ("animations", true));
    visualizer.onAnimationsToggled = [this] (bool on) { proc.apvts.state.setProperty ("animations", on, nullptr); };

    content.setSize (designWidth, designHeight);
    layout();

    setResizable (true, true);
    setResizeLimits (designWidth * 3 / 4, designHeight * 3 / 4, designWidth * 2, designHeight * 2);
    getConstrainer()->setFixedAspectRatio ((double) designWidth / designHeight);
    setSize (designWidth, designHeight);

    startTimerHz (30);
}

EmberAudioProcessorEditor::~EmberAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void EmberAudioProcessorEditor::resized()
{
    content.setTransform (juce::AffineTransform::scale ((float) getWidth() / designWidth));
}

void EmberAudioProcessorEditor::timerCallback()
{
    inMeter.push (proc.inPeak.exchange (0.0f));
    outMeter.push (proc.outPeak.exchange (0.0f));
}

void EmberAudioProcessorEditor::layout()
{
    presets.setBounds (240, 16, 240, 24);
    visualizer.setBounds (24, 56, 672, 208);

    heat.setBounds (24, 280, 96, 120);
    mode.setBounds (144, 312, 144, 88);
    int x = 312;
    for (auto* k : { &input, &tone, &mix, &output })
        k->setBounds ((x += 56) - 56, 304, 56, 96);

    autoGain.setBounds (552, 304, 80, 24);
    quality.setBounds (qualityRow);

    inMeter.setBounds (inMeterX, 280, 10, 96);
    outMeter.setBounds (outMeterX, 280, 10, 96);
}

void EmberAudioProcessorEditor::Content::paint (juce::Graphics& g)
{
    g.fillAll (sf::colours::background);

    // Top bar: glyph + EMBER on the left, Stolen Fire lockup on the right.
    glyph.draw (g, *this, { 24.0f, 16.0f, 24.0f, 24.0f });
    g.setColour (sf::colours::text);
    g.setFont (sf::fonts::title (18.0f).withExtraKerningFactor (0.12f));
    g.drawText ("EMBER", 56, 16, 120, 24, juce::Justification::centredLeft, false);

    const auto wordmark = sf::fonts::title (11.0f).withExtraKerningFactor (0.12f);
    const auto wordW = juce::GlyphArrangement::getStringWidth (wordmark, "STOLEN FIRE");
    const auto logoX = 696.0f - wordW - 28.0f;
    logo.draw (g, *this, { logoX, 18.0f, 20.0f, 20.0f });
    g.setColour (sf::colours::textDim);
    g.setFont (wordmark);
    g.drawText ("STOLEN FIRE", juce::Rectangle<float> (logoX + 28.0f, 16.0f, wordW + 4.0f, 24.0f), juce::Justification::centredLeft, false);

    // The one separation: a hairline above the controls.
    g.setColour (sf::colours::line);
    g.fillRect (24, 271, 672, 1);

    g.setColour (sf::colours::textDim);
    g.setFont (sf::fonts::caption());
    g.drawText ("QUALITY", qualityRow.withY (captionY).withHeight (16), juce::Justification::centred, false);
    g.drawText ("IN",  juce::Rectangle<int> (32, 16).withCentre ({ inMeterX + 3, captionY + 8 }), juce::Justification::centred, false);
    g.drawText ("OUT", juce::Rectangle<int> (32, 16).withCentre ({ outMeterX + 3, captionY + 8 }), juce::Justification::centred, false);
}
