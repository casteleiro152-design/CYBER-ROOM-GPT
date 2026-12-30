#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

class CyberRoomLookAndFeel : public juce::LookAndFeel_V4
{
public:
    CyberRoomLookAndFeel();

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider& slider) override;

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted,
                           bool shouldDrawButtonAsDown) override;

    void drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox& box) override;

    static juce::Colour bgDark()       { return juce::Colour (0xFF0A0614); }
    static juce::Colour panelBg()      { return juce::Colour (0xFF130B24); }
    static juce::Colour panelBorder()  { return juce::Colour (0xFF2A1B4E); }
    static juce::Colour purpleNeon()   { return juce::Colour (0xFF9D4EDD); }
    static juce::Colour purpleGlow()   { return juce::Colour (0xFFC77DFF); }
    static juce::Colour blueBinary()   { return juce::Colour (0xFF00B4D8); }
    static juce::Colour blueElectric() { return juce::Colour (0xFF0077FF); }
    static juce::Colour cyanNeon()     { return juce::Colour (0xFF00F5FF); }
    static juce::Colour textMain()     { return juce::Colour (0xFFF0EBFF); }
    static juce::Colour textMuted()    { return juce::Colour (0xFF8A7CA8); }
};
