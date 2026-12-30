#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <iterator>
#include <vector>

namespace
{
constexpr int pointCount = 7;
constexpr int fftOrder = 18;
constexpr int fftSize = 1 << fftOrder;

struct Take
{
    std::vector<float> left;
    std::vector<float> right;
};

class SweepDeviceCallback final : public juce::AudioIODeviceCallback
{
public:
    void audioDeviceAboutToStart (juce::AudioIODevice* device) override
    {
        sampleRate = device != nullptr ? device->getCurrentSampleRate() : 48000.0;
        sweepSamples = static_cast<int> (sampleRate * 3.0);
        tailSamples = static_cast<int> (sampleRate * 0.6);
        segmentSamples = sweepSamples + tailSamples;
        left.assign (static_cast<size_t> (segmentSamples), 0.0f);
        right.assign (static_cast<size_t> (segmentSamples), 0.0f);
        reference.assign (static_cast<size_t> (sweepSamples), 0.0f);
        for (int n = 0; n < sweepSamples; ++n)
        {
            const double t = static_cast<double> (n) / static_cast<double> (sweepSamples);
            const double ratio = std::log (20000.0 / 20.0);
            const double phase = (2.0 * juce::MathConstants<double>::pi * 20.0 * 3.0 / ratio)
                               * (std::exp (t * ratio) - 1.0);
            const double edge = juce::jmin (1.0, t / 0.015, (1.0 - t) / 0.02);
            reference[static_cast<size_t> (n)] = static_cast<float> (0.18 * edge * std::sin (phase));
        }
        index.store (0);
        ready.store (false);
    }

    void audioDeviceStopped() override {}

    void start()
    {
        index.store (0);
        ready.store (false);
        running.store (true);
    }

    bool isRunning() const noexcept { return running.load(); }
    bool isReady() const noexcept { return ready.load(); }
    double getSampleRate() const noexcept { return sampleRate; }

    Take copyTake() const
    {
        Take result;
        result.left = left;
        result.right = right;
        return result;
    }

    const std::vector<float>& getReference() const noexcept { return reference; }
    int getSegmentSamples() const noexcept { return segmentSamples; }

    void audioDeviceIOCallbackWithContext (const float* const* inputs, int numInputs,
                                           float* const* outputs, int numOutputs,
                                           int numSamples,
                                           const juce::AudioIODeviceCallbackContext&) override
    {
        const int start = index.load();
        const bool active = running.load();
        for (int ch = 0; ch < numOutputs; ++ch)
            juce::FloatVectorOperations::clear (outputs[ch], numSamples);

        if (! active)
            return;

        const float* mic = numInputs > 0 && inputs != nullptr ? inputs[0] : nullptr;
        for (int i = 0; i < numSamples; ++i)
        {
            const int absolute = start + i;
            if (absolute >= 2 * segmentSamples)
            {
                running.store (false);
                ready.store (true);
                break;
            }

            const int side = absolute / segmentSamples;
            const int local = absolute % segmentSamples;
            if (local < sweepSamples && numOutputs > side)
                outputs[side][i] = reference[static_cast<size_t> (local)];

            if (mic != nullptr && local < segmentSamples)
            {
                if (side == 0) left[static_cast<size_t> (local)] = mic[i];
                else           right[static_cast<size_t> (local)] = mic[i];
            }
        }
        index.store (juce::jmin (start + numSamples, 2 * segmentSamples));
        if (index.load() >= 2 * segmentSamples)
        {
            running.store (false);
            ready.store (true);
        }
    }

private:
    double sampleRate = 48000.0;
    int sweepSamples = 144000;
    int tailSamples = 28800;
    int segmentSamples = 172800;
    std::atomic<int> index { 0 };
    std::atomic<bool> running { false };
    std::atomic<bool> ready { false };
    std::vector<float> left, right, reference;
};

class MeasureWindow final : public juce::Component,
                            private juce::Timer
{
public:
    MeasureWindow()
    {
        deviceManager.initialise (1, 2, nullptr, true);
        deviceManager.addAudioCallback (&callback);

        setSize (760, 570);
        setLookAndFeel (&look);

        title.setText ("CYBER ROOM  /  ROOM MEASURE", juce::dontSendNotification);
        title.setFont (juce::Font (juce::FontOptions (23.0f, juce::Font::bold)));
        title.setColour (juce::Label::textColourId, juce::Colour (0xffe76aff));
        addAndMakeVisible (title);

        instructions.setJustificationType (juce::Justification::centredLeft);
        instructions.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.86f));
        instructions.setText (pointInstruction(), juce::dontSendNotification);
        addAndMakeVisible (instructions);

        selector = std::make_unique<juce::AudioDeviceSelectorComponent> (
            deviceManager, 1, 2, 2, 2, false, false, true, false);
        addAndMakeVisible (*selector);

        styleButton (measureButton, "MEASURE THIS POSITION");
        measureButton.onClick = [this] { startPoint(); };
        addAndMakeVisible (measureButton);

        styleButton (nextButton, "NEXT POSITION");
        nextButton.onClick = [this] { advancePoint(); };
        nextButton.setEnabled (false);
        addAndMakeVisible (nextButton);

        styleButton (micCalButton, "LOAD MIC CAL FILE");
        micCalButton.onClick = [this] { chooseMicCalibration(); };
        addAndMakeVisible (micCalButton);

        styleButton (saveButton, "SAVE ROOM PROFILE");
        saveButton.onClick = [this] { saveProfile(); };
        saveButton.setEnabled (false);
        addAndMakeVisible (saveButton);

        progress.setRange (0.0, static_cast<double> (pointCount));
        progress.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        progress.setEnabled (false);
        progress.setColour (juce::Slider::trackColourId, juce::Colour (0xff38d9ff));
        addAndMakeVisible (progress);

        status.setColour (juce::Label::textColourId, juce::Colour (0xff8fdff4));
        status.setText ("Connect the ECM8000, enable phantom power, route the mic input, and turn monitor level down before measuring.",
                        juce::dontSendNotification);
        addAndMakeVisible (status);
        startTimerHz (20);
    }

    ~MeasureWindow() override
    {
        stopTimer();
        deviceManager.removeAudioCallback (&callback);
        deviceManager.closeAudioDevice();
        setLookAndFeel (nullptr);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff080a11));
        auto bounds = getLocalBounds().toFloat().reduced (12.0f);
        g.setColour (juce::Colour (0xff111522));
        g.fillRoundedRectangle (bounds, 14.0f);
        g.setColour (juce::Colour (0xffa536ef));
        g.drawRoundedRectangle (bounds, 14.0f, 1.5f);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (28);
        title.setBounds (area.removeFromTop (42));
        area.removeFromTop (10);
        instructions.setBounds (area.removeFromTop (64));
        progress.setBounds (area.removeFromTop (24));
        area.removeFromTop (8);
        status.setBounds (area.removeFromTop (28));
        auto controls = area.removeFromTop (38);
        measureButton.setBounds (controls.removeFromLeft (220));
        controls.removeFromLeft (10);
        nextButton.setBounds (controls.removeFromLeft (150));
        controls.removeFromLeft (10);
        saveButton.setBounds (controls.removeFromLeft (160));
        area.removeFromTop (8);
        micCalButton.setBounds (area.removeFromTop (32).removeFromLeft (180));
        area.removeFromTop (6);
        if (selector != nullptr) selector->setBounds (area);
    }

private:
    struct CyberLook final : juce::LookAndFeel_V4
    {
        CyberLook()
        {
            setColour (juce::TextButton::buttonColourId, juce::Colour (0xff20243a));
            setColour (juce::TextButton::textColourOffId, juce::Colour (0xffeaf8ff));
            setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff373064));
        }
    } look;

    static void styleButton (juce::TextButton& b, const juce::String& text)
    {
        b.setButtonText (text);
        b.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff20243a));
        b.setColour (juce::TextButton::textColourOffId, juce::Colour (0xffeaf8ff));
    }

    juce::String pointInstruction() const
    {
        static const juce::StringArray labels {
            "1 / 7 — Sweet spot: microphone at ear height, centered between the speakers.",
            "2 / 7 — Move the microphone about 20 cm to the left.",
            "3 / 7 — Move the microphone about 20 cm to the right.",
            "4 / 7 — Move the microphone about 20 cm forward.",
            "5 / 7 — Move the microphone about 20 cm backward.",
            "6 / 7 — Move the microphone about 15 cm upward.",
            "7 / 7 — Move the microphone about 15 cm downward."
        };
        if (pointIndex >= pointCount)
            return "All positions captured. Save a smoothed stereo room profile for the VST3.";
        return labels[pointIndex];
    }

    void startPoint()
    {
        if (pointIndex >= pointCount || callback.isRunning()) return;
        auto* device = deviceManager.getCurrentAudioDevice();
        if (device == nullptr || device->getActiveInputChannels().countNumberOfSetBits() == 0
                             || device->getActiveOutputChannels().countNumberOfSetBits() < 2)
        {
            status.setText ("Select one microphone input and stereo monitor outputs below.", juce::dontSendNotification);
            return;
        }
        measureButton.setEnabled (false);
        nextButton.setEnabled (false);
        status.setText ("Sweeping left, then right. Keep quiet and leave the microphone still.", juce::dontSendNotification);
        callback.start();
    }

    void advancePoint()
    {
        if (pointIndex < pointCount) ++pointIndex;
        progress.setValue (static_cast<double> (pointIndex), juce::dontSendNotification);
        instructions.setText (pointInstruction(), juce::dontSendNotification);
        nextButton.setEnabled (false);
        measureButton.setEnabled (pointIndex < pointCount);
        saveButton.setEnabled (pointIndex == pointCount && takes.size() == pointCount);
    }

    void timerCallback() override
    {
        if (callback.isReady() && ! callback.isRunning() && pointIndex < pointCount
            && takes.size() == static_cast<size_t> (pointIndex))
        {
            auto take = callback.copyTake();
            float peak = 0.0f;
            for (float s : take.left)  peak = juce::jmax (peak, std::abs (s));
            for (float s : take.right) peak = juce::jmax (peak, std::abs (s));
            if (peak < 1.0e-5f)
            {
                status.setText ("No mic signal detected. Check the input channel, cable, and phantom power, then repeat.",
                                juce::dontSendNotification);
                measureButton.setEnabled (true);
                return;
            }
            if (peak > 0.98f)
            {
                status.setText ("Mic input clipped. Lower the input gain and repeat this position.",
                                juce::dontSendNotification);
                measureButton.setEnabled (true);
                return;
            }
            takes.push_back (std::move (take));
            status.setText ("Position captured. Move to the next location when ready.", juce::dontSendNotification);
            nextButton.setEnabled (true);
            measureButton.setEnabled (false);
            if (takes.size() == pointCount)
            {
                pointIndex = pointCount;
                progress.setValue (static_cast<double> (pointIndex), juce::dontSendNotification);
                instructions.setText (pointInstruction(), juce::dontSendNotification);
                nextButton.setEnabled (false);
                saveButton.setEnabled (true);
                status.setText ("Seven positions captured. Select SAVE ROOM PROFILE.", juce::dontSendNotification);
            }
        }
    }

    static float magnitudeAt (const juce::dsp::FFT& fft, const std::vector<float>& reference,
                              const std::vector<float>& measured, double sampleRate, double freq)
    {
        std::vector<float> a (2 * fftSize, 0.0f), b (2 * fftSize, 0.0f);
        const auto copyLen = static_cast<int> (juce::jmin (reference.size(), measured.size(), static_cast<size_t> (fftSize)));
        std::copy_n (reference.begin(), copyLen, a.begin());
        std::copy_n (measured.begin(), copyLen, b.begin());
        fft.performRealOnlyForwardTransform (a.data());
        fft.performRealOnlyForwardTransform (b.data());
        const int bin = juce::jlimit (1, fftSize / 2 - 1,
            static_cast<int> (std::round (freq * static_cast<double> (fftSize) / sampleRate)));
        const float refMag = std::hypot (a[2 * bin], a[2 * bin + 1]);
        const float micMag = std::hypot (b[2 * bin], b[2 * bin + 1]);
        return juce::Decibels::gainToDecibels (micMag / juce::jmax (1.0e-12f, refMag), -120.0f);
    }

    float micCalibrationAt (double freq) const
    {
        if (micCalibration.empty()) return 0.0f;
        auto hi = std::lower_bound (micCalibration.begin(), micCalibration.end(), freq,
            [] (const auto& p, double f) { return p.first < f; });
        if (hi == micCalibration.begin()) return hi->second;
        if (hi == micCalibration.end()) return micCalibration.back().second;
        auto lo = std::prev (hi);
        const double t = (std::log (freq) - std::log (lo->first)) / (std::log (hi->first) - std::log (lo->first));
        return static_cast<float> (juce::jmap (t, static_cast<double> (lo->second), static_cast<double> (hi->second)));
    }

    void chooseMicCalibration()
    {
        chooser = std::make_unique<juce::FileChooser> ("Load microphone response calibration", juce::File{}, "*.txt;*.csv;*.cal");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this] (const juce::FileChooser& c)
            {
                const auto file = c.getResult();
                if (! file.existsAsFile()) return;
                juce::StringArray lines;
                file.readLines (lines);
                std::vector<std::pair<double, float>> parsed;
                for (auto line : lines)
                {
                    auto tokens = juce::StringArray::fromTokens (line.trim(), ",; \t", "");
                    tokens.removeEmptyStrings();
                    if (tokens.size() < 2) continue;
                    const double f = tokens[0].getDoubleValue();
                    const float db = tokens[1].getFloatValue();
                    if (f >= 20.0 && f <= 20000.0 && std::abs (db) <= 20.0f)
                        parsed.emplace_back (f, db);
                }
                std::sort (parsed.begin(), parsed.end(), [] (auto a, auto b) { return a.first < b.first; });
                micCalibration = std::move (parsed);
                status.setText (micCalibration.empty() ? "No usable mic calibration points found."
                                                       : "Microphone calibration loaded.", juce::dontSendNotification);
            });
    }

    void saveProfile()
    {
        if (takes.size() != pointCount) return;
        chooser = std::make_unique<juce::FileChooser> ("Save CYBER ROOM profile", juce::File{}, "*.csv");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
            [this] (const juce::FileChooser& c)
            {
                auto file = c.getResult();
                if (file == juce::File{}) return;
                if (! file.hasFileExtension ("csv")) file = file.withFileExtension ("csv");
                const auto& ref = callback.getReference();
                juce::dsp::FFT fft (fftOrder);
                static constexpr double centers[] = { 31.5, 63.0, 125.0, 250.0, 500.0, 1000.0,
                                                       2000.0, 4000.0, 6000.0, 8000.0, 12000.0, 16000.0 };
                std::vector<float> avgDb (std::size (centers), 0.0f);
                const double sr = callback.getSampleRate();
                for (const auto& take : takes)
                {
                    for (size_t i = 0; i < std::size (centers); ++i)
                    {
                        const float l = magnitudeAt (fft, ref, take.left, sr, centers[i]);
                        const float r = magnitudeAt (fft, ref, take.right, sr, centers[i]);
                        avgDb[i] += 0.5f * (l + r);
                    }
                }
                for (auto& db : avgDb) db /= static_cast<float> (takes.size());
                const float referenceDb = avgDb[5];

                juce::String csv = "frequency_hz,gain_db,q\n";
                for (size_t i = 0; i < std::size (centers); ++i)
                {
                    float correction = -(avgDb[i] - referenceDb + micCalibrationAt (centers[i]) - micCalibrationAt (1000.0));
                    correction = juce::jlimit (-12.0f, 6.0f, correction);
                    csv += juce::String (centers[i], 1) + "," + juce::String (correction, 2) + ",0.70\n";
                }
                if (file.replaceWithText (csv))
                    status.setText ("Profile saved. Load this CSV in the CyberRoomRef VST3.", juce::dontSendNotification);
                else
                    status.setText ("Could not write profile file.", juce::dontSendNotification);
            });
    }

    CyberLook look;
    SweepDeviceCallback callback;
    juce::AudioDeviceManager deviceManager;
    std::unique_ptr<juce::AudioDeviceSelectorComponent> selector;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Label title, instructions, status;
    juce::TextButton measureButton, nextButton, micCalButton, saveButton;
    juce::Slider progress;
    int pointIndex = 0;
    std::vector<Take> takes;
    std::vector<std::pair<double, float>> micCalibration;
};

class CyberRoomMeasureApplication final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "CyberRoomMeasure"; }
    const juce::String getApplicationVersion() override { return "1.0.0"; }
    void initialise (const juce::String&) override
    {
        window = std::make_unique<juce::DocumentWindow> (
            getApplicationName(), juce::Colour (0xff080a11), juce::DocumentWindow::allButtons);
        window->setUsingNativeTitleBar (true);
        window->setContentOwned (new MeasureWindow(), true);
        window->centreWithSize (780, 600);
        window->setVisible (true);
    }
    void shutdown() override { window.reset(); }
    void systemRequestedQuit() override { quit(); }
private:
    std::unique_ptr<juce::DocumentWindow> window;
};
}

START_JUCE_APPLICATION (CyberRoomMeasureApplication)
