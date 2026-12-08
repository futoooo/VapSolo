#include "PluginEditor.h"

static const juce::Colour pinkTop  { 0xffe9c6f5 };
static const juce::Colour purpleMid{ 0xffa78bf0 };
static const juce::Colour deepBase { 0xff1d0f6b };
static const juce::Colour accent   { 0xff4a2fd6 };

void VapLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                       float pos, float startAngle, float endAngle,
                                       juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (12.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    const auto centre = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);

    // Glow that grows with the value (the "blur")
    for (int i = 6; i >= 1; --i)
    {
        g.setColour (accent.withAlpha (0.04f + 0.05f * pos));
        g.fillEllipse (juce::Rectangle<float> (radius * 2 + i * 6.0f * (0.5f + pos),
                                               radius * 2 + i * 6.0f * (0.5f + pos)).withCentre (centre));
    }

    // Body
    g.setGradientFill (juce::ColourGradient (purpleMid, centre.x, centre.y - radius,
                                             deepBase, centre.x, centre.y + radius, false));
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2, radius * 2);

    // Value arc
    juce::Path arc;
    arc.addCentredArc (centre.x, centre.y, radius + 6, radius + 6, 0.0f, startAngle, angle, true);
    g.setColour (pinkTop);
    g.strokePath (arc, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));

    // Pointer
    juce::Path p;
    p.addRoundedRectangle (-2.5f, -radius + 6, 5.0f, radius * 0.38f, 2.5f);
    g.setColour (juce::Colours::white);
    g.fillPath (p, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

VapSoloEditor::VapSoloEditor (VapSoloProcessor& p)
    : AudioProcessorEditor (&p), processor (p),
      attachment (p.apvts, "blur", blurKnob)
{
    setSize (300, 560);

    blurKnob.setLookAndFeel (&laf);
    blurKnob.setRotaryParameters (juce::degreesToRadians (225.0f),
                                  juce::degreesToRadians (495.0f), true);
    addAndMakeVisible (blurKnob);

    blurLabel.setText ("BLUR", juce::dontSendNotification);
    blurLabel.setJustificationType (juce::Justification::centred);
    blurLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    blurLabel.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    addAndMakeVisible (blurLabel);
}

VapSoloEditor::~VapSoloEditor()
{
    blurKnob.setLookAndFeel (nullptr);
}

void VapSoloEditor::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();

    // Pink -> lavender -> deep purple, like the reference bottle
    juce::ColourGradient grad (pinkTop, 0, 0, deepBase, 0, b.getHeight(), false);
    grad.addColour (0.45, purpleMid);
    grad.addColour (0.75, accent);
    g.setGradientFill (grad);
    g.fillAll();

    g.setColour (accent);
    g.setFont (juce::FontOptions (46.0f, juce::Font::bold | juce::Font::italic));
    g.drawFittedText ("VapSolo", getLocalBounds().removeFromTop (150), juce::Justification::centred, 1);
}

void VapSoloEditor::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop (170);
    blurKnob.setBounds (area.removeFromTop (240).reduced (30));
    blurLabel.setBounds (area.removeFromTop (30));
}
