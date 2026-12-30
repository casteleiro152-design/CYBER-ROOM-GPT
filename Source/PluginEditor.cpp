#include "PluginEditor.h"
#include "HeadphoneProfiles.h"

CyberRoomRefAudioProcessorEditor::CyberRoomRefAudioProcessorEditor (CyberRoomRefAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&lnf);

    // Discreet profile bar (includes Audio-Technica ATH-M40x default)
    profileBox.addItemList (HeadphoneProfiles::getProfileNames(), 1);
    addAndMakeVisible (profileBox);
    profileAtt = std::make_unique<ComboAtt> (audioProcessor.apvts, "profile", profileBox);

    loadFileBtn.onClick = [this] {
        fileChooser = std::make_unique<juce::FileChooser> (
            "Load Calibration Profile (.txt / .csv)", juce::File{}, "*.txt;*.csv");
        fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this] (const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.existsAsFile())
                    audioProcessor.engine.loadCalibrationFile (file);
            });
    };
    addAndMakeVisible (loadFileBtn);

    wizardBtn.setClickingTogglesState (true);
    wizardBtn.setEnabled (false);
    wizardBtn.setTooltip ("Room measurement is not implemented in this build.");
    wizardBtn.onClick = [this] {
        showWizard = wizardBtn.getToggleState();
        measureSweepBtn.setVisible (showWizard);
        nextPointBtn.setVisible (showWizard);
        resetWizardBtn.setVisible (showWizard);
        repaint();
    };
    addAndMakeVisible (wizardBtn);

    measureSweepBtn.onClick = [this] { audioProcessor.engine.startSweepMeasurement(); };
    nextPointBtn.onClick    = [this] { audioProcessor.engine.advanceMeasurementPoint(); };
    resetWizardBtn.onClick  = [this] { audioProcessor.engine.resetMeasurement(); };
    addChildComponent (measureSweepBtn);
    addChildComponent (nextPointBtn);
    addChildComponent (resetWizardBtn);

    // Custom Target & Dry/Wet knobs
    configureKnob (bassSlider, bassLabel, "BASS TILT", " dB");
    configureKnob (midSlider,  midLabel,  "MID DIP",   " dB");
    configureKnob (airSlider,  airLabel,  "AIR",       " dB");
    configureKnob (mixSlider,  mixLabel,  "DRY/WET",   "%");

    bassAtt = std::make_unique<SliderAtt> (audioProcessor.apvts, "bassTilt", bassSlider);
    midAtt  = std::make_unique<SliderAtt> (audioProcessor.apvts, "midDip",   midSlider);
    airAtt  = std::make_unique<SliderAtt> (audioProcessor.apvts, "airTilt",  airSlider);
    mixAtt  = std::make_unique<SliderAtt> (audioProcessor.apvts, "mix",      mixSlider);

    // Phase Mode buttons (3-position vertical selector)
    auto setPhase = [this] (int mode) {
        currentPhaseMode = mode;
        if (auto* param = audioProcessor.apvts.getParameter ("phaseMode"))
            param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (mode)));
        phaseZeroBtn.setToggleState   (mode == 0, juce::dontSendNotification);
        phaseMixedBtn.setToggleState  (mode == 1, juce::dontSendNotification);
        phaseLinearBtn.setToggleState (mode == 2, juce::dontSendNotification);
    };
    for (auto* b : { &phaseZeroBtn, &phaseMixedBtn, &phaseLinearBtn })
    {
        b->setClickingTogglesState (false);
        addAndMakeVisible (*b);
    }
    phaseMixedBtn.setEnabled (false);
    phaseMixedBtn.setTooltip ("Mixed Phase processing is not implemented in this build.");
    phaseLinearBtn.setEnabled (false);
    phaseLinearBtn.setTooltip ("Linear Phase FIR processing is not implemented in this build.");
    phaseZeroBtn.onClick   = [setPhase] { setPhase (0); };
    phaseMixedBtn.onClick  = [setPhase] { setPhase (1); };
    phaseLinearBtn.onClick = [setPhase] { setPhase (2); };
    setPhase (static_cast<int> (*audioProcessor.apvts.getRawParameterValue ("phaseMode")));

    // Toggles
    addAndMakeVisible (safeHeadroomBtn);
    addAndMakeVisible (monoBtn);
    addAndMakeVisible (swapLRBtn);

    safeHeadroomAtt = std::make_unique<ButtonAtt> (audioProcessor.apvts, "safeHeadroom", safeHeadroomBtn);
    monoAtt         = std::make_unique<ButtonAtt> (audioProcessor.apvts, "mono",         monoBtn);
    swapLRAtt       = std::make_unique<ButtonAtt> (audioProcessor.apvts, "swapLR",       swapLRBtn);

    // Translation Check rotary selector
    translationSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    translationSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible (translationSlider);
    translationAtt = std::make_unique<SliderAtt> (audioProcessor.apvts, "translation", translationSlider);

    translationLabel.setText ("TRANSLATION CHECK", juce::dontSendNotification);
    translationLabel.setJustificationType (juce::Justification::centred);
    translationLabel.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    translationLabel.setColour (juce::Label::textColourId, CyberRoomLookAndFeel::textMain());
    addAndMakeVisible (translationLabel);

    setSize (960, 560);
    startTimerHz (30);
}

CyberRoomRefAudioProcessorEditor::~CyberRoomRefAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void CyberRoomRefAudioProcessorEditor::configureKnob (juce::Slider& s, juce::Label& l,
                                                      const juce::String& text, const juce::String& suffix)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 68, 18);
    s.setTextValueSuffix (suffix);
    s.setColour (juce::Slider::textBoxTextColourId, CyberRoomLookAndFeel::cyanNeon());
    s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (s);

    l.setText (text, juce::dontSendNotification);
    l.setJustificationType (juce::Justification::centred);
    l.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    l.setColour (juce::Label::textColourId, CyberRoomLookAndFeel::textMuted());
    addAndMakeVisible (l);
}

void CyberRoomRefAudioProcessorEditor::timerCallback()
{
    dispInL  = juce::jmax (audioProcessor.engine.getInputPeakL(),  dispInL * 0.85f);
    dispInR  = juce::jmax (audioProcessor.engine.getInputPeakR(),  dispInR * 0.85f);
    dispOutL = juce::jmax (audioProcessor.engine.getOutputPeakL(), dispOutL * 0.85f);
    dispOutR = juce::jmax (audioProcessor.engine.getOutputPeakR(), dispOutR * 0.85f);
    repaint();
}

void CyberRoomRefAudioProcessorEditor::drawDualCurveVisualizer (juce::Graphics& g, juce::Rectangle<float> area)
{
    g.setColour (juce::Colour (0xFF0A0614));
    g.fillRoundedRectangle (area, 10.0f);
    g.setColour (CyberRoomLookAndFeel::purpleGlow().withAlpha (0.85f));
    g.drawRoundedRectangle (area, 10.0f, 1.8f);

    // Legend bar inside visualizer
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.setColour (CyberRoomLookAndFeel::purpleGlow());
    g.fillRect (area.getX() + 18.0f, area.getY() + 14.0f, 14.0f, 3.0f);
    g.setColour (CyberRoomLookAndFeel::textMain());
    g.drawText ("ROOM MEASUREMENT", area.getX() + 38.0f, area.getY() + 6.0f, 160.0f, 18.0f, juce::Justification::left);

    g.setColour (CyberRoomLookAndFeel::cyanNeon());
    g.fillRect (area.getX() + 230.0f, area.getY() + 14.0f, 14.0f, 3.0f);
    g.setColour (CyberRoomLookAndFeel::textMain());
    g.drawText ("CORRECTION CURVE", area.getX() + 250.0f, area.getY() + 6.0f, 160.0f, 18.0f, juce::Justification::left);

    g.setColour (CyberRoomLookAndFeel::textMuted());
    g.drawText ("REAL-TIME CURVE (20Hz - 20kHz)", area.getRight() - 230.0f, area.getY() + 6.0f, 212.0f, 18.0f, juce::Justification::right);

    auto plot = area.reduced (44.0f, 30.0f).withTrimmedTop (6.0f);

    // Grid lines
    const float freqs[] = { 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000 };
    const char* fLabels[] = { "20", "50", "100", "200", "500", "1k", "2k", "5k", "10k", "20k" };
    g.setFont (juce::Font (juce::FontOptions (10.5f)));
    for (int i = 0; i < 10; ++i)
    {
        float xNorm = std::log10 (freqs[i] / 20.0f) / 3.0f;
        float x = plot.getX() + xNorm * plot.getWidth();
        g.setColour (CyberRoomLookAndFeel::blueBinary().withAlpha (0.14f));
        g.drawVerticalLine (static_cast<int> (x), plot.getY(), plot.getBottom());
        g.setColour (CyberRoomLookAndFeel::textMuted());
        g.drawText (fLabels[i], static_cast<int> (x - 16), static_cast<int> (plot.getBottom() + 4), 32, 14, juce::Justification::centred);
    }

    const float dbs[] = { -12, -6, 0, 6, 12 };
    for (float db : dbs)
    {
        float y = plot.getCentreY() - (db / 12.0f) * (plot.getHeight() * 0.5f);
        g.setColour (db == 0.0f ? CyberRoomLookAndFeel::textMuted().withAlpha (0.45f)
                                : CyberRoomLookAndFeel::purpleNeon().withAlpha (0.12f));
        g.drawHorizontalLine (static_cast<int> (y), plot.getX(), plot.getRight());
        g.setColour (CyberRoomLookAndFeel::textMuted());
        juce::String lbl = db > 0 ? ("+" + juce::String (static_cast<int> (db)) + "dB")
                                  : (juce::String (static_cast<int> (db)) + "dB");
        g.drawText (lbl, static_cast<int> (area.getX() + 4), static_cast<int> (y - 7), 34, 14, juce::Justification::right);
    }

    // Dual curves: ROOM MEASUREMENT (magenta/purple) + CORRECTION CURVE (electric cyan/blue)
    juce::Path measCurve, corrCurve, corrFill;
    const int steps = 160;
    for (int i = 0; i <= steps; ++i)
    {
        float t = static_cast<float> (i) / static_cast<float> (steps);
        float freq = 20.0f * std::pow (1000.0f, t);
        float mDb = audioProcessor.engine.getMeasurementGainDbAtFreq (freq);
        float cDb = audioProcessor.engine.getCurveGainDbAtFreq (freq);
        float x = plot.getX() + t * plot.getWidth();
        float ym = juce::jlimit (plot.getY(), plot.getBottom(), plot.getCentreY() - (mDb / 12.0f) * (plot.getHeight() * 0.5f));
        float yc = juce::jlimit (plot.getY(), plot.getBottom(), plot.getCentreY() - (cDb / 12.0f) * (plot.getHeight() * 0.5f));

        if (i == 0)
        {
            measCurve.startNewSubPath (x, ym);
            corrCurve.startNewSubPath (x, yc);
            corrFill.startNewSubPath (x, plot.getCentreY());
            corrFill.lineTo (x, yc);
        }
        else
        {
            measCurve.lineTo (x, ym);
            corrCurve.lineTo (x, yc);
            corrFill.lineTo (x, yc);
        }
    }
    corrFill.lineTo (plot.getRight(), plot.getCentreY());
    corrFill.closeSubPath();

    g.setColour (CyberRoomLookAndFeel::blueBinary().withAlpha (0.14f));
    g.fillPath (corrFill);

    g.setColour (CyberRoomLookAndFeel::purpleGlow().withAlpha (0.9f));
    g.strokePath (measCurve, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (CyberRoomLookAndFeel::cyanNeon());
    g.strokePath (corrCurve, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void CyberRoomRefAudioProcessorEditor::drawRoomWizardOverlay (juce::Graphics& g, juce::Rectangle<float> area)
{
    g.setColour (juce::Colour (0xFF0A0614));
    g.fillRoundedRectangle (area, 10.0f);
    g.setColour (CyberRoomLookAndFeel::cyanNeon().withAlpha (0.85f));
    g.drawRoundedRectangle (area, 10.0f, 1.8f);

    int pt = audioProcessor.engine.getMeasurementPoint();
    int total = audioProcessor.engine.getTotalMeasurementPoints();
    float prog = audioProcessor.engine.getMeasurementProgress();
    bool measuring = audioProcessor.engine.isMeasuring();

    g.setColour (CyberRoomLookAndFeel::textMain());
    g.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
    g.drawText ("ASISTENTE DE MEDICION - BEHRINGER ECM8000 (+48V)",
                area.getX() + 18.0f, area.getY() + 12.0f, area.getWidth() - 36.0f, 22.0f, juce::Justification::left);

    const char* ptNames[] = {
        "1. Sweet Spot (Centro, altura oidos)",
        "2. 20 cm Izquierda",
        "3. 20 cm Derecha",
        "4. 20 cm Adelante",
        "5. 20 cm Atras",
        "6. 15 cm Arriba",
        "7. 15 cm Abajo"
    };
    g.setColour (CyberRoomLookAndFeel::cyanNeon());
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.drawText ("Punto (" + juce::String (pt) + "/" + juce::String (total) + "): " + ptNames[juce::jlimit (0, 6, pt - 1)],
                area.getX() + 18.0f, area.getY() + 38.0f, area.getWidth() - 36.0f, 20.0f, juce::Justification::left);

    auto cx = area.getCentreX();
    auto cy = area.getCentreY() + 10.0f;
    const juce::Point<float> pts[7] = {
        { cx, cy }, { cx - 60, cy }, { cx + 60, cy },
        { cx, cy - 38 }, { cx, cy + 38 },
        { cx - 30, cy - 22 }, { cx + 30, cy + 22 }
    };

    g.setColour (CyberRoomLookAndFeel::purpleNeon());
    g.fillRoundedRectangle (cx - 130.0f, cy - 68.0f, 26.0f, 18.0f, 3.0f);
    g.fillRoundedRectangle (cx + 104.0f, cy - 68.0f, 26.0f, 18.0f, 3.0f);
    g.setColour (CyberRoomLookAndFeel::textMain());
    g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    g.drawText ("L", cx - 130.0f, cy - 68.0f, 26.0f, 18.0f, juce::Justification::centred);
    g.drawText ("R", cx + 104.0f, cy - 68.0f, 26.0f, 18.0f, juce::Justification::centred);

    for (int i = 0; i < 7; ++i)
    {
        bool active = (i + 1 == pt);
        bool done = (i + 1 < pt);
        float r = active ? 11.0f : 7.5f;
        g.setColour (active ? CyberRoomLookAndFeel::cyanNeon()
                            : (done ? CyberRoomLookAndFeel::purpleGlow() : juce::Colour (0xFF2A1B4E)));
        g.fillEllipse (pts[i].x - r, pts[i].y - r, r * 2.0f, r * 2.0f);
        g.setColour (CyberRoomLookAndFeel::bgDark());
        g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
        g.drawText (juce::String (i + 1), pts[i].x - r, pts[i].y - r, r * 2.0f, r * 2.0f, juce::Justification::centred);
    }

    auto bar = juce::Rectangle<float> (area.getX() + 18.0f, area.getBottom() - 62.0f, area.getWidth() - 36.0f, 10.0f);
    g.setColour (juce::Colour (0xFF1E1336));
    g.fillRoundedRectangle (bar, 4.0f);
    if (prog > 0.0f)
    {
        g.setColour (measuring ? CyberRoomLookAndFeel::cyanNeon() : CyberRoomLookAndFeel::purpleGlow());
        g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * juce::jlimit (0.0f, 1.0f, prog)), 4.0f);
    }
}

void CyberRoomRefAudioProcessorEditor::drawLedMeterColumn (juce::Graphics& g, juce::Rectangle<float> area,
                                                           float peakL, float peakR, const juce::String& title)
{
    g.setColour (CyberRoomLookAndFeel::textMain());
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText (title, area.getX(), area.getY(), area.getWidth(), 16.0f, juce::Justification::centred);
    g.setColour (CyberRoomLookAndFeel::textMuted());
    g.setFont (juce::Font (juce::FontOptions (9.5f)));
    g.drawText ("L     R", area.getX(), area.getY() + 16.0f, area.getWidth(), 14.0f, juce::Justification::centred);

    auto bars = area.withTrimmedTop (34.0f).withTrimmedBottom (18.0f).reduced (4.0f, 0.0f);
    float w = (bars.getWidth() - 5.0f) * 0.5f;
    auto bL = juce::Rectangle<float> (bars.getX(), bars.getY(), w, bars.getHeight());
    auto bR = juce::Rectangle<float> (bars.getX() + w + 5.0f, bars.getY(), w, bars.getHeight());

    auto drawSegments = [&g] (juce::Rectangle<float> b, float level) {
        const int numSegs = 28;
        float gap = 2.0f;
        float segH = (b.getHeight() - gap * (numSegs - 1)) / numSegs;
        int lit = static_cast<int> (juce::jlimit (0.0f, 1.0f, std::sqrt (level)) * numSegs);
        for (int i = 0; i < numSegs; ++i)
        {
            float y = b.getBottom() - (i + 1) * segH - i * gap;
            float frac = static_cast<float> (i) / static_cast<float> (numSegs);
            juce::Colour c = frac > 0.65f ? CyberRoomLookAndFeel::cyanNeon()
                                          : (frac > 0.35f ? CyberRoomLookAndFeel::blueBinary()
                                                          : CyberRoomLookAndFeel::purpleNeon());
            g.setColour (i < lit ? c : juce::Colour (0xFF19102D));
            g.fillRoundedRectangle (b.getX(), y, b.getWidth(), segH, 1.2f);
        }
    };

    drawSegments (bL, peakL);
    drawSegments (bR, peakR);

    g.setColour (CyberRoomLookAndFeel::textMuted());
    g.setFont (juce::Font (juce::FontOptions (9.5f)));
    g.drawText (title, area.getX(), area.getBottom() - 16.0f, area.getWidth(), 14.0f, juce::Justification::centred);
}

void CyberRoomRefAudioProcessorEditor::paint (juce::Graphics& g)
{
    juce::ColourGradient bgGrad (juce::Colour (0xFF100A1D), 0.0f, 0.0f,
                                 juce::Colour (0xFF07040F), static_cast<float> (getWidth()), static_cast<float> (getHeight()), false);
    g.setGradientFill (bgGrad);
    g.fillAll();

    // Outer metallic border
    g.setColour (juce::Colour (0xFF2B2340));
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (4.0f), 10.0f, 2.0f);

    // Header Title: CYBER ROOM
    g.setColour (CyberRoomLookAndFeel::purpleGlow());
    g.setFont (juce::Font (juce::FontOptions (30.0f, juce::Font::bold)));
    g.drawText ("CYBER ROOM", 0, 10, getWidth(), 32, juce::Justification::centred);

    g.setColour (CyberRoomLookAndFeel::textMain().withAlpha (0.85f));
    g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
    g.drawText ("VST3  |  MONITOR CALIBRATION & ROOM CORRECTION", 0, 42, getWidth(), 16, juce::Justification::centred);

    // Visualizer or Wizard
    auto visArea = juce::Rectangle<float> (20.0f, 94.0f, 774.0f, 260.0f);
    if (showWizard)
        drawRoomWizardOverlay (g, visArea);
    else
        drawDualCurveVisualizer (g, visArea);

    // Right LED Meters Panel
    auto meterPanel = juce::Rectangle<float> (808.0f, 94.0f, 132.0f, 446.0f);
    g.setColour (CyberRoomLookAndFeel::panelBg());
    g.fillRoundedRectangle (meterPanel, 8.0f);
    g.setColour (CyberRoomLookAndFeel::panelBorder());
    g.drawRoundedRectangle (meterPanel, 8.0f, 1.2f);

    drawLedMeterColumn (g, { 818.0f, 106.0f, 44.0f, 422.0f }, dispInL, dispInR, "INPUT");
    drawLedMeterColumn (g, { 886.0f, 106.0f, 44.0f, 422.0f }, dispOutL, dispOutR, "OUTPUT");

    // Standard dB scale labels between meters
    const char* dbScale[] = { "+6", "+3", "0", "-3", "-6", "-12", "-20", "-32", "-INF" };
    g.setColour (CyberRoomLookAndFeel::textMuted());
    g.setFont (juce::Font (juce::FontOptions (9.0f)));
    for (int i = 0; i < 9; ++i)
    {
        float y = 142.0f + i * 44.0f;
        g.drawText (dbScale[i], 858, static_cast<int> (y), 30, 12, juce::Justification::centred);
    }

    // Bottom Control Deck Panel
    auto deck = juce::Rectangle<float> (20.0f, 368.0f, 774.0f, 172.0f);
    g.setColour (CyberRoomLookAndFeel::panelBg());
    g.fillRoundedRectangle (deck, 8.0f);
    g.setColour (CyberRoomLookAndFeel::panelBorder());
    g.drawRoundedRectangle (deck, 8.0f, 1.2f);

    // Section headers in bottom deck
    g.setColour (CyberRoomLookAndFeel::textMain());
    g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
    g.drawText ("CUSTOM TARGET", 32, 376, 300, 16, juce::Justification::centred);
    g.drawText ("PHASE MODE",    468, 376, 130, 16, juce::Justification::centred);

    // Translation check tick labels around rotary selector
    g.setColour (CyberRoomLookAndFeel::textMuted());
    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    g.drawText ("Flat",   630, 412, 36, 14, juce::Justification::right);
    g.drawText ("Car",    678, 396, 36, 14, juce::Justification::centred);
    g.drawText ("Laptop", 718, 412, 48, 14, juce::Justification::left);
    g.drawText ("Phone",  722, 434, 48, 14, juce::Justification::left);
}

void CyberRoomRefAudioProcessorEditor::resized()
{
    // Discreet profile bar above visualizer
    profileBox.setBounds  (20,  62, 290, 24);
    loadFileBtn.setBounds (318, 62, 92,  24);
    wizardBtn.setBounds   (644, 62, 150, 24);

    // Wizard overlay buttons
    int wy = 310;
    measureSweepBtn.setBounds (46,  wy, 140, 30);
    nextPointBtn.setBounds    (198, wy, 120, 30);
    resetWizardBtn.setBounds  (330, wy, 88,  30);

    // Knobs
    int ky = 414;
    int ks = 96;
    bassLabel.setBounds (36,  396, ks, 16);
    bassSlider.setBounds (36,  ky, ks, ks);

    midLabel.setBounds (144, 396, ks, 16);
    midSlider.setBounds (144, ky, ks, ks);

    airLabel.setBounds (252, 396, ks, 16);
    airSlider.setBounds (252, ky, ks, ks);

    mixLabel.setBounds (362, 396, ks, 16);
    mixSlider.setBounds (362, ky, ks, ks);

    // Phase Mode vertical stack
    phaseZeroBtn.setBounds   (476, 398, 120, 24);
    phaseMixedBtn.setBounds  (476, 426, 120, 24);
    phaseLinearBtn.setBounds (476, 454, 120, 24);

    safeHeadroomBtn.setBounds (476, 486, 120, 22);
    monoBtn.setBounds         (476, 512, 56,  20);
    swapLRBtn.setBounds       (540, 512, 56,  20);

    // Translation Check selector
    translationSlider.setBounds (656, 418, 76, 76);
    translationLabel.setBounds  (620, 504, 148, 18);
}
