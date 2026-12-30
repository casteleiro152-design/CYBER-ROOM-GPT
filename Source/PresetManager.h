#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState& apvts);

    int getNumPresets() const { return static_cast<int> (presetNames.size()); }
    juce::StringArray getAllPresets() const { return presetNames; }
    int getCurrentPresetIndex() const { return currentIndex; }
    void setCurrentPreset (int index);
    void nextPreset();
    void prevPreset();

    void savePresetToFile (const juce::File& file);
    void loadPresetFromFile (const juce::File& file);

private:
    struct FactoryPreset
    {
        juce::String name;
        int profileIdx;
        float mix;
        float bassTilt;
        float midDip;
        float airTilt;
        bool safeHeadroom;
        bool crossfeed;
        int translation;
    };

    void initFactoryPresets();
    void setParam (const juce::String& id, float value);

    juce::AudioProcessorValueTreeState& valueTreeState;
    juce::StringArray presetNames;
    std::vector<FactoryPreset> factoryPresets;
    int currentIndex = 0;
};
