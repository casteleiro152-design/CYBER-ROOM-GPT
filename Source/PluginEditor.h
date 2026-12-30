#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "CustomLookAndFeel.h"

class CyberRoomRefAudioProcessorEditor : public juce::AudioProcessorEditor,
                                         private juce::Timer
{
public:
    explicit CyberRoomRefAudioProcessorEditor (CyberRoomRefAudioProcessor&);
    ~CyberRoomRefAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void configureKnob (juce::Slider& s, juce::Label& l, const juce::String& text, const juce::String& suffix);
    void drawDualCurveVisualizer (juce::Graphics& g, juce::Rectangle<float> area);
    void drawRoomWizardOverlay (juce::Graphics& g, juce::Rectangle<float> area);
    void drawLedMeterColumn (juce::Graphics& g, juce::Rectangle<float> area, float peakL, float peakR, const juce::String& title);

    CyberRoomRefAudioProcessor& audioProcessor;
    CyberRoomLookAndFeel lnf;

    // Header Profile + Wizard
    juce::ComboBox profileBox;
    juce::TextButton loadFileBtn { "LOAD .TXT" };
    juce::TextButton wizardBtn   { "ECM8000 WIZARD" };

    // Custom Target & Dry/Wet knobs
    juce::Slider bassSlider, midSlider, airSlider, mixSlider;
    juce::Label  bassLabel, midLabel, airLabel, mixLabel;

    // Phase Mode (3-position selector buttons)
    juce::TextButton phaseZeroBtn   { "Zero Latency" };
    juce::TextButton phaseMixedBtn  { "Mixed Phase" };
    juce::TextButton phaseLinearBtn { "Linear Phase" };
    int currentPhaseMode = 1;

    // Monitoring toggles
    juce::ToggleButton safeHeadroomBtn { "SAFE HEADROOM" };
    juce::ToggleButton monoBtn         { "MONO" };
    juce::ToggleButton swapLRBtn       { "L/R SWAP" };

    // Translation Check rotary selector (Flat, Car, Laptop, Phone)
    juce::Slider translationSlider;
    juce::Label  translationLabel;

    // Room Measurement Wizard Controls
    bool showWizard = false;
    juce::TextButton measureSweepBtn { "MEASURE SWEEP" };
    juce::TextButton nextPointBtn    { "NEXT POINT" };
    juce::TextButton resetWizardBtn  { "RESET" };

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<ComboAtt>  profileAtt;
    std::unique_ptr<SliderAtt> bassAtt, midAtt, airAtt, mixAtt, translationAtt;
    std::unique_ptr<ButtonAtt> safeHeadroomAtt, monoAtt, swapLRAtt;

    std::unique_ptr<juce::FileChooser> fileChooser;

    float dispInL = 0.0f, dispInR = 0.0f;
    float dispOutL = 0.0f, dispOutR = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CyberRoomRefAudioProcessorEditor)
};
