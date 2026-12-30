#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "HeadphoneProfiles.h"

CyberRoomRefAudioProcessor::CyberRoomRefAudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout()),
      presetManager (apvts)
{
}

juce::AudioProcessorValueTreeState::ParameterLayout CyberRoomRefAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID ("profile", 1), "Headphone / Profile",
        HeadphoneProfiles::getProfileNames(), 1)); // Default: Audio-Technica ATH-M40x

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID ("mix", 1), "Dry/Wet Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 100.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID ("bassTilt", 1), "Bass Tilt",
        juce::NormalisableRange<float> (-6.0f, 6.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID ("midDip", 1), "Mid Dip",
        juce::NormalisableRange<float> (-4.0f, 0.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID ("airTilt", 1), "Air Shelf",
        juce::NormalisableRange<float> (-6.0f, 6.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID ("outputGain", 1), "Output Trim",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID ("safeHeadroom", 1), "Safe Headroom", true));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID ("phaseMode", 1), "Phase Mode",
        juce::StringArray { "Zero Latency", "Mixed Phase", "Linear Phase" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID ("crossfeed", 1), "Crossfeed", false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID ("mono", 1), "Mono", false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID ("swapLR", 1), "L/R Swap", false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID ("bypass", 1), "Bypass", false));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID ("translation", 1), "Translation Check",
        juce::StringArray { "Flat", "Car", "Laptop", "Phone" }, 0));

    return { params.begin(), params.end() };
}

void CyberRoomRefAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32> (getTotalNumOutputChannels());
    engine.prepare (spec);
}

void CyberRoomRefAudioProcessor::releaseResources()
{
    engine.reset();
}

bool CyberRoomRefAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainIn = layouts.getMainInputChannelSet();
    const auto& mainOut = layouts.getMainOutputChannelSet();
    if (mainIn != mainOut)
        return false;
    return mainOut == juce::AudioChannelSet::mono() || mainOut == juce::AudioChannelSet::stereo();
}

void CyberRoomRefAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    int profileIdx = static_cast<int> (*apvts.getRawParameterValue ("profile"));
    float mix = *apvts.getRawParameterValue ("mix") * 0.01f;
    float bass = *apvts.getRawParameterValue ("bassTilt");
    float mid  = *apvts.getRawParameterValue ("midDip");
    float air  = *apvts.getRawParameterValue ("airTilt");
    float outG = *apvts.getRawParameterValue ("outputGain");
    bool safeH = *apvts.getRawParameterValue ("safeHeadroom") > 0.5f;
    int phaseM = static_cast<int> (*apvts.getRawParameterValue ("phaseMode"));
    bool cf    = *apvts.getRawParameterValue ("crossfeed") > 0.5f;
    bool mono  = *apvts.getRawParameterValue ("mono") > 0.5f;
    bool swap  = *apvts.getRawParameterValue ("swapLR") > 0.5f;
    bool byp   = *apvts.getRawParameterValue ("bypass") > 0.5f;
    int trans  = static_cast<int> (*apvts.getRawParameterValue ("translation"));

    engine.setProfileIndex (profileIdx);
    engine.setParameters (mix, bass, mid, air, safeH, phaseM, cf, mono, swap, trans, outG, byp);
    engine.process (buffer);
}

juce::AudioProcessorEditor* CyberRoomRefAudioProcessor::createEditor()
{
    return new CyberRoomRefAudioProcessorEditor (*this);
}

void CyberRoomRefAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void CyberRoomRefAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CyberRoomRefAudioProcessor();
}
