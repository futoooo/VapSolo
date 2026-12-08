#include "PluginProcessor.h"
#include "PluginEditor.h"

VapSoloProcessor::VapSoloProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout VapSoloProcessor::createLayout()
{
    // Any parameter added here shows up in FL Studio as automatable:
    // right-click the knob -> "Create automation clip".
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "blur", 1 },
        "Blur",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    return { params.begin(), params.end() };
}

void VapSoloProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    reverb.setSampleRate (sampleRate);
    reverb.reset();
    for (auto& f : lowpass) f.reset();
    smoothedBlur.reset (sampleRate, 0.05);
    smoothedBlur.setCurrentAndTargetValue (*apvts.getRawParameterValue ("blur"));
}

bool VapSoloProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo();
}

void VapSoloProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    smoothedBlur.setTargetValue (apvts.getRawParameterValue ("blur")->load());
    smoothedBlur.skip (buffer.getNumSamples());
    const float blur = smoothedBlur.getCurrentValue();

    // Lowpass closes as blur goes up (20 kHz -> ~800 Hz, exponential feel)
    const float cutoff = 20000.0f * std::pow (800.0f / 20000.0f, blur);
    for (auto& f : lowpass)
        f.setCoefficients (juce::IIRCoefficients::makeLowPass (sr, cutoff));

    // Diffuse wash
    juce::Reverb::Parameters p;
    p.roomSize   = 0.35f + 0.6f * blur;
    p.damping    = 0.4f;
    p.wetLevel   = 0.55f * blur;
    p.dryLevel   = 1.0f - 0.5f * blur;
    p.width      = 1.0f;
    p.freezeMode = 0.0f;
    reverb.setParameters (p);

    const int n = buffer.getNumSamples();
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getWritePointer (1);

    lowpass[0].processSamples (l, n);
    lowpass[1].processSamples (r, n);
    reverb.processStereo (l, r, n);
}

juce::AudioProcessorEditor* VapSoloProcessor::createEditor()
{
    return new VapSoloEditor (*this);
}

void VapSoloProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void VapSoloProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VapSoloProcessor();
}
