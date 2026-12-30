#include "HeadphoneProfiles.h"

const std::vector<HeadphoneProfile>& HeadphoneProfiles::getProfiles()
{
    static const std::vector<HeadphoneProfile> profiles = {
        {
            "Flat / Bypass (Reference)",
            "CyberAudio",
            "Internal",
            {}
        },
        {
            "Audio-Technica ATH-M40x",
            "Audio-Technica",
            "Starter approximation (unverified)",
            {
                {   32.0f,  1.8f, 0.70f, 1 },
                {   68.0f, -1.6f, 1.40f, 0 },
                {  145.0f, -2.1f, 1.25f, 0 },
                {  320.0f,  1.1f, 1.60f, 0 },
                {  880.0f, -1.2f, 2.20f, 0 },
                { 1950.0f,  1.9f, 1.90f, 0 },
                { 3400.0f,  2.8f, 2.10f, 0 },
                { 5600.0f, -2.4f, 3.20f, 0 },
                { 8200.0f,  1.5f, 2.50f, 0 },
                {11500.0f, -1.8f, 0.70f, 2 }
            }
        },
        {
            "Audio-Technica ATH-M50x",
            "Audio-Technica",
            "Starter approximation (unverified)",
            {
                {   40.0f,  1.2f, 0.70f, 1 },
                {  110.0f, -3.2f, 1.15f, 0 },
                {  260.0f,  1.4f, 1.50f, 0 },
                {  650.0f, -1.1f, 2.00f, 0 },
                { 1800.0f,  2.1f, 1.80f, 0 },
                { 3200.0f,  3.1f, 2.10f, 0 },
                { 4900.0f, -2.6f, 3.00f, 0 },
                { 7800.0f, -1.9f, 2.40f, 0 },
                {12000.0f, -1.5f, 0.70f, 2 }
            }
        },
        {
            "Sony MDR-7506",
            "Sony",
            "Starter approximation (unverified)",
            {
                {   50.0f,  2.5f, 0.70f, 1 },
                {  160.0f, -1.4f, 1.30f, 0 },
                {  420.0f,  0.9f, 1.60f, 0 },
                { 1200.0f, -0.8f, 2.00f, 0 },
                { 3100.0f, -2.9f, 2.40f, 0 },
                { 4800.0f, -3.4f, 2.80f, 0 },
                { 7500.0f, -2.1f, 2.50f, 0 },
                {10500.0f, -3.0f, 0.70f, 2 }
            }
        },
        {
            "Beyerdynamic DT 770 Pro (80/250 Ohm)",
            "Beyerdynamic",
            "Starter approximation (unverified)",
            {
                {   45.0f,  1.5f, 0.70f, 1 },
                {  130.0f, -1.2f, 1.50f, 0 },
                {  230.0f,  2.4f, 2.10f, 0 },
                { 1100.0f, -0.9f, 1.80f, 0 },
                { 3600.0f,  3.2f, 2.60f, 0 },
                { 5800.0f, -2.5f, 3.00f, 0 },
                { 8400.0f, -4.6f, 3.20f, 0 },
                {12000.0f, -2.0f, 0.70f, 2 }
            }
        },
        {
            "Beyerdynamic DT 990 Pro (250 Ohm)",
            "Beyerdynamic",
            "Starter approximation (unverified)",
            {
                {   35.0f,  4.2f, 0.70f, 1 },
                {  140.0f, -2.3f, 1.20f, 0 },
                {  520.0f,  1.2f, 1.50f, 0 },
                { 2100.0f,  1.8f, 1.90f, 0 },
                { 4200.0f, -1.5f, 2.50f, 0 },
                { 8500.0f, -5.2f, 3.00f, 0 },
                {11500.0f, -2.8f, 0.70f, 2 }
            }
        },
        {
            "Sennheiser HD 600",
            "Sennheiser",
            "Starter approximation (unverified)",
            {
                {   38.0f,  4.5f, 0.70f, 1 },
                {  120.0f, -0.8f, 1.40f, 0 },
                { 1200.0f, -0.9f, 1.60f, 0 },
                { 3300.0f, -1.4f, 2.20f, 0 },
                { 5500.0f,  1.1f, 2.00f, 0 },
                {10500.0f,  1.2f, 0.70f, 2 }
            }
        },
        {
            "Sennheiser HD 650 / HD 6XX",
            "Sennheiser",
            "Starter approximation (unverified)",
            {
                {   35.0f,  4.8f, 0.70f, 1 },
                {  150.0f, -1.3f, 1.25f, 0 },
                { 1150.0f, -0.8f, 1.70f, 0 },
                { 3200.0f,  1.2f, 2.10f, 0 },
                { 5800.0f,  1.9f, 2.00f, 0 },
                {11000.0f,  2.4f, 0.70f, 2 }
            }
        },
        {
            "AKG K240 Studio",
            "AKG",
            "Starter approximation (unverified)",
            {
                {   40.0f,  4.6f, 0.70f, 1 },
                {  180.0f, -2.5f, 1.20f, 0 },
                {  820.0f, -0.7f, 1.90f, 0 },
                { 2200.0f,  2.2f, 1.80f, 0 },
                { 4500.0f,  1.5f, 2.40f, 0 },
                { 9800.0f, -2.8f, 2.80f, 0 }
            }
        },
        {
            "AKG K371",
            "AKG",
            "Starter approximation (unverified)",
            {
                {   45.0f, -0.6f, 0.70f, 1 },
                {  140.0f,  0.5f, 1.40f, 0 },
                {  650.0f, -0.4f, 2.00f, 0 },
                { 2900.0f, -0.8f, 2.50f, 0 },
                { 5200.0f,  1.4f, 2.40f, 0 },
                {10500.0f, -0.9f, 0.70f, 2 }
            }
        }
    };
    return profiles;
}

int HeadphoneProfiles::getProfileCount()
{
    return static_cast<int> (getProfiles().size());
}

juce::StringArray HeadphoneProfiles::getProfileNames()
{
    juce::StringArray names;
    for (const auto& p : getProfiles())
        names.add (p.name);
    return names;
}

const HeadphoneProfile& HeadphoneProfiles::getProfile (int index)
{
    const auto& profiles = getProfiles();
    int safeIdx = juce::jlimit (0, static_cast<int> (profiles.size()) - 1, index);
    return profiles[static_cast<size_t> (safeIdx)];
}

