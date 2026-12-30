#pragma once
#include <juce_dsp/juce_dsp.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <memory>
#include <vector>
#include "HeadphoneProfiles.h"

class CalibrationEngine
{
public:
    CalibrationEngine() = default;

    void prepare (const juce::dsp::ProcessSpec& spec);
    void reset();

    void setProfileIndex (int index);
    void setCustomCurve (const std::vector<EqBandSpec>& bands);
    void clearCustomCurve();

    void setParameters (float mix01,
                        float bassTiltDb,
                        float midDipDb,
                        float airTiltDb,
                        bool safeHeadroom,
                        int phaseMode, // 0 = Zero Latency, 1 = Mixed Phase, 2 = Linear Phase
                        bool crossfeedOn,
                        bool monoOn,
                        bool swapLR,
                        int translationMode,
                        float outputGainDb,
                        bool bypass);

    void process (juce::AudioBuffer<float>& buffer);

    // Room Measurement (ECM8000 Sine Sweep Wizard)
    void startSweepMeasurement();
    void stopSweepMeasurement();
    bool isMeasuring() const noexcept { return measuring.load(); }
    float getMeasurementProgress() const noexcept { return measureProgress.load(); }
    int getMeasurementPoint() const noexcept { return currentPoint.load(); }
    int getTotalMeasurementPoints() const noexcept { return totalPoints; }
    void advanceMeasurementPoint();
    void resetMeasurement();

    // Metering & curve query
    float getInputPeakL() const noexcept { return inPeakL.load(); }
    float getInputPeakR() const noexcept { return inPeakR.load(); }
    float getOutputPeakL() const noexcept { return outPeakL.load(); }
    float getOutputPeakR() const noexcept { return outPeakR.load(); }
    float getSafeHeadroomDb() const noexcept { return computedHeadroomDb.load(); }
    float getCurveGainDbAtFreq (float freqHz) const;
    float getMeasurementGainDbAtFreq (float freqHz) const;

    bool loadCalibrationFile (const juce::File& file);

private:
    void rebuildFilters();
    static float computeBandGainDb (const EqBandSpec& b, float freqHz);

    double currentSampleRate = 48000.0;
    int maxBlockSize = 512;
    int numChannels = 2;

    static constexpr int maxProfileBands = 12;
    using FilterPair = juce::dsp::IIR::Filter<float>;
    FilterPair profileFiltersL[maxProfileBands];
    FilterPair profileFiltersR[maxProfileBands];
    int activeProfileBands = 0;

    // Target EQ (Bass Tilt, Mid Dip, Air Shelf)
    FilterPair targetLowL, targetLowR;
    FilterPair targetMidL, targetMidR;
    FilterPair targetHighL, targetHighR;

    // Translation Check filters
    FilterPair transHpL, transHpR;
    FilterPair transLpL, transLpR;
    FilterPair transMidL, transMidR;

    // Crossfeed filter
    FilterPair crossfeedLpL, crossfeedLpR;
    juce::AudioBuffer<float> crossfeedDelayBuf;
    int crossfeedWritePos = 0;
    int crossfeedDelaySamples = 14;

    // Smoothing
    juce::SmoothedValue<float> mixSmooth;
    juce::SmoothedValue<float> outGainSmooth;

    // State
    int currentProfileIdx = 1; // Default ATH-M40x
    bool hasCustomCurve = false;
    std::vector<EqBandSpec> customBands;
    std::vector<EqBandSpec> activeBands;
    std::shared_ptr<const std::vector<EqBandSpec>> pendingBands;
    std::atomic<bool> hasPendingCurve { false };
    mutable juce::SpinLock curveLock;

    float targetBassDb = 0.0f;
    float targetMidDb = 0.0f;
    float targetAirDb = 0.0f;
    bool safeHeadroomEnabled = true;
    int phaseModeIdx = 0; // 0 = Zero Latency, 1 = Mixed Phase, 2 = Linear Phase
    bool crossfeedEnabled = false;
    bool monoEnabled = false;
    bool swapLREnabled = false;
    int translationModeIdx = 0; // 0=Flat, 1=Car, 2=Laptop, 3=Phone
    bool isBypassed = false;
    float outGainDbParam = 0.0f;

    juce::AudioBuffer<float> dryBuffer;

    // Lock-free telemetry
    std::atomic<float> inPeakL { 0.0f };
    std::atomic<float> inPeakR { 0.0f };
    std::atomic<float> outPeakL { 0.0f };
    std::atomic<float> outPeakR { 0.0f };
    std::atomic<float> computedHeadroomDb { 0.0f };

    // Sine sweep measurement state
    std::atomic<bool> measuring { false };
    std::atomic<float> measureProgress { 0.0f };
    std::atomic<int> currentPoint { 1 };
    static constexpr int totalPoints = 7;
    double sweepPhase = 0.0;
    int sweepSamplePos = 0;
    int sweepTotalSamples = 48000 * 3;
};
