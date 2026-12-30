#include "CustomLookAndFeel.h"

CyberRoomLookAndFeel::CyberRoomLookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xFF160E2B));
    setColour (juce::ComboBox::textColourId, textMain());
    setColour (juce::ComboBox::outlineColourId, blueBinary().withAlpha (0.6f));
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xFF120A22));
    setColour (juce::PopupMenu::textColourId, textMain());
    setColour (juce::PopupMenu::highlightedBackgroundColourId, purpleNeon().withAlpha (0.5f));
    setColour (juce::Label::textColourId, textMain());
}

void CyberRoomLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                             float sliderPos, float rotaryStartAngle,
                                             float rotaryEndAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (6.0f);
    auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    auto centre = bounds.getCentre();
    auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Outer track
    juce::Path bgArc;
    bgArc.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (0xFF23163F));
    g.strokePath (bgArc, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active neon arc (gradient purple -> binary blue)
    juce::Path valArc;
    valArc.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, rotaryStartAngle, angle, true);
    juce::ColourGradient grad (purpleNeon(), centre.x - radius, centre.y,
                               cyanNeon(), centre.x + radius, centre.y, false);
    g.setGradientFill (grad);
    g.strokePath (valArc, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Knob body
    float innerR = radius * 0.72f;
    juce::ColourGradient bodyGrad (juce::Colour (0xFF23173D), centre.x, centre.y - innerR,
                                   juce::Colour (0xFF0E081B), centre.x, centre.y + innerR, false);
    g.setGradientFill (bodyGrad);
    g.fillEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);

    g.setColour (purpleGlow().withAlpha (0.45f));
    g.drawEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f, 1.2f);

    // Pointer indicator
    juce::Path pointer;
    pointer.addRoundedRectangle (-1.8f, -innerR + 4.0f, 3.6f, innerR * 0.48f, 1.5f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    g.setColour (cyanNeon());
    g.fillPath (pointer);
}

void CyberRoomLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                                 const juce::Colour&, bool highlighted, bool down)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);
    bool toggled = button.getToggleState();

    juce::Colour base = toggled ? purpleNeon().withAlpha (0.35f) : juce::Colour (0xFF180F2E);
    if (highlighted) base = base.brighter (0.15f);
    if (down) base = base.darker (0.15f);

    g.setColour (base);
    g.fillRoundedRectangle (bounds, 5.0f);

    g.setColour (toggled ? cyanNeon() : blueBinary().withAlpha (0.45f));
    g.drawRoundedRectangle (bounds, 5.0f, toggled ? 1.6f : 1.0f);
}

void CyberRoomLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                             bool highlighted, bool)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);
    bool on = button.getToggleState();

    juce::Colour fill = on ? juce::Colour (0xFF28124D) : juce::Colour (0xFF140D26);
    if (highlighted) fill = fill.brighter (0.12f);

    g.setColour (fill);
    g.fillRoundedRectangle (bounds, 5.0f);

    g.setColour (on ? cyanNeon() : panelBorder());
    g.drawRoundedRectangle (bounds, 5.0f, on ? 1.6f : 1.0f);

    g.setColour (on ? textMain() : textMuted());
    g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
    g.drawText (button.getButtonText(), bounds, juce::Justification::centred, false);
}

void CyberRoomLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                         int, int, int, int, juce::ComboBox&)
{
    auto bounds = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height)).reduced (1.0f);
    g.setColour (juce::Colour (0xFF150D29));
    g.fillRoundedRectangle (bounds, 5.0f);
    g.setColour (blueBinary().withAlpha (0.65f));
    g.drawRoundedRectangle (bounds, 5.0f, 1.2f);

    // Arrow
    juce::Path p;
    float cx = static_cast<float> (width - 14);
    float cy = static_cast<float> (height) * 0.5f;
    p.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
    g.setColour (cyanNeon());
    g.fillPath (p);
}
