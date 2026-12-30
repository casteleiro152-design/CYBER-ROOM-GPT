#pragma once
#include <juce_core/juce_core.h>
#include <vector>

struct EqBandSpec
{
    float freqHz = 1000.0f;
    float gainDb = 0.0f;
    float q = 1.0f;
    int type = 0; // 0 = Peak, 1 = LowShelf, 2 = HighShelf
};

struct HeadphoneProfile
{
    juce::String name;
    juce::String manufacturer;
    juce::String source;
    std::vector<EqBandSpec> bands;
};

class HeadphoneProfiles
{
public:
    static const std::vector<HeadphoneProfile>& getProfiles();
    static int getProfileCount();
    static juce::StringArray getProfileNames();
    static const HeadphoneProfile& getProfile (int index);
};
