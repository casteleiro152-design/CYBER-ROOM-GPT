#include "PresetManager.h"

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& apvts)
    : valueTreeState (apvts)
{
    initFactoryPresets();
}

void PresetManager::initFactoryPresets()
{
    factoryPresets = {
        { "ATH-M40x Flat Reference",   1, 100.0f,  0.0f,  0.0f,  0.0f, true,  false, 0 },
        { "ATH-M40x Mix Crossfeed",    1, 100.0f,  0.0f,  0.0f,  0.0f, true,  true,  0 },
        { "ATH-M50x Flat Reference",   2, 100.0f,  0.0f,  0.0f,  0.0f, true,  false, 0 },
        { "Sony MDR-7506 Neutral",     3, 100.0f,  0.0f,  0.0f,  0.0f, true,  false, 0 },
        { "DT 770 Pro Studio Flat",    4, 100.0f,  0.0f,  0.0f,  0.0f, true,  false, 0 },
        { "DT 990 Pro De-Harsh",       5, 100.0f,  0.0f,  0.0f, -1.5f, true,  true,  0 },
        { "Sennheiser HD 600 Flat",    6, 100.0f,  0.0f,  0.0f,  0.0f, true,  false, 0 },
        { "Sennheiser HD 650 Bright",  7, 100.0f,  0.0f,  0.0f,  1.2f, true,  false, 0 },
        { "Check: Car Stereo",         1, 100.0f,  0.0f,  0.0f,  0.0f, true,  false, 1 },
        { "Check: Laptop Speakers",    1, 100.0f,  0.0f,  0.0f,  0.0f, true,  false, 2 },
        { "Check: Smartphone",         1, 100.0f,  0.0f,  0.0f,  0.0f, true,  false, 3 },
        { "Club Sub Check",            1, 100.0f,  2.5f, -1.0f,  0.0f, true,  false, 4 }
    };

    presetNames.clear();
    for (const auto& p : factoryPresets)
        presetNames.add (p.name);
}

void PresetManager::setParam (const juce::String& id, float value)
{
    if (auto* param = valueTreeState.getParameter (id))
        param->setValueNotifyingHost (param->convertTo0to1 (value));
}

void PresetManager::setCurrentPreset (int index)
{
    if (factoryPresets.empty())
        return;

    currentIndex = juce::jlimit (0, static_cast<int> (factoryPresets.size()) - 1, index);
    const auto& p = factoryPresets[static_cast<size_t> (currentIndex)];

    setParam ("profile", static_cast<float> (p.profileIdx));
    setParam ("mix", p.mix);
    setParam ("bassTilt", p.bassTilt);
    setParam ("midDip", p.midDip);
    setParam ("airTilt", p.airTilt);
    setParam ("safeHeadroom", p.safeHeadroom ? 1.0f : 0.0f);
    setParam ("crossfeed", p.crossfeed ? 1.0f : 0.0f);
    setParam ("translation", static_cast<float> (p.translation));
}

void PresetManager::nextPreset()
{
    int next = (currentIndex + 1) % getNumPresets();
    setCurrentPreset (next);
}

void PresetManager::prevPreset()
{
    int prev = (currentIndex - 1 + getNumPresets()) % getNumPresets();
    setCurrentPreset (prev);
}

void PresetManager::savePresetToFile (const juce::File& file)
{
    auto state = valueTreeState.copyState();
    if (auto xml = state.createXml())
        xml->writeTo (file);
}

void PresetManager::loadPresetFromFile (const juce::File& file)
{
    if (auto xml = juce::XmlDocument::parse (file))
        if (xml->hasTagName (valueTreeState.state.getType()))
            valueTreeState.replaceState (juce::ValueTree::fromXml (*xml));
}
