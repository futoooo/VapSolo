#pragma once
#include "PluginProcessor.h"

// Draws a glowing purple rotary knob
class VapLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                           float pos, float startAngle, float endAngle,
                           juce::Slider&) override;
};

class VapSoloEditor : public juce::AudioProcessorEditor
{
public:
    explicit VapSoloEditor (VapSoloProcessor&);
    ~VapSoloEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    VapSoloProcessor& processor;
    VapLookAndFeel laf;
    juce::Slider blurKnob { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
    juce::Label  blurLabel;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VapSoloEditor)
};
