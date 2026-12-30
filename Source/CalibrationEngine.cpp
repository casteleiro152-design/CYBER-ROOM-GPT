#include "CalibrationEngine.h"
#include <cmath>

void CalibrationEngine::prepare (const juce::dsp::ProcessSpec& spec)
{
    currentSampleRate = spec.sampleRate > 0.0 ? spec.sampleRate : 48000.0;
    maxBlockSize = static_cast<int> (spec.maximumBlockSize);
    numChannels = juce::jmax (1, static_cast<int> (spec.numChannels));

    dryBuffer.setSize (2, maxBlockSize);

    crossfeedDelaySamples = juce::jmax (1, static_cast<int> (currentSampleRate * 0.0003)); // 0.3 ms ITD
    crossfeedDelayBuf.setSize (2, crossfeedDelaySamples + 16);
    crossfeedDelayBuf.clear();
    crossfeedWritePos = 0;

    mixSmooth.reset (currentSampleRate, 0.02);
    outGainSmooth.reset (currentSampleRate, 0.02);
    mixSmooth.setCurrentAndTargetValue (1.0f);
    outGainSmooth.setCurrentAndTargetValue (1.0f);

    sweepTotalSamples = static_cast<int> (currentSampleRate * 2.5);

    reset();
    rebuildFilters();
}

void CalibrationEngine::reset()
{
    for (int i = 0; i < maxProfileBands; ++i)
    {
        profileFiltersL[i].reset();
        profileFiltersR[i].reset();
    }
    targetLowL.reset(); targetLowR.reset();
    targetMidL.reset(); targetMidR.reset();
    targetHighL.reset(); targetHighR.reset();
    transHpL.reset(); transHpR.reset();
    transLpL.reset(); transLpR.reset();
    transMidL.reset(); transMidR.reset();
    crossfeedLpL.reset(); crossfeedLpR.reset();
    crossfeedDelayBuf.clear();
}

void CalibrationEngine::setProfileIndex (int index)
{
    if (currentProfileIdx != index)
    {
        currentProfileIdx = index;
        hasCustomCurve = false;
        rebuildFilters();
    }
}

void CalibrationEngine::setCustomCurve (const std::vector<EqBandSpec>& bands)
{
    std::atomic_store_explicit (&pendingBands,
        std::make_shared<const std::vector<EqBandSpec>> (bands), std::memory_order_release);
    hasPendingCurve.store (true, std::memory_order_release);
}

void CalibrationEngine::clearCustomCurve()
{
    std::atomic_store_explicit (&pendingBands,
        std::shared_ptr<const std::vector<EqBandSpec>>{}, std::memory_order_release);
    hasPendingCurve.store (true, std::memory_order_release);
}

void CalibrationEngine::setParameters (float mix01,
                                       float bassTiltDb,
                                       float midDipDb,
                                       float airTiltDb,
                                       bool safeHeadroom,
                                       int phaseMode,
                                       bool crossfeedOn,
                                       bool monoOn,
                                       bool swapLR,
                                       int translationMode,
                                       float outputGainDb,
                                       bool bypass)
{
    mixSmooth.setTargetValue (juce::jlimit (0.0f, 1.0f, mix01));
    bool needRebuild = (std::abs (bassTiltDb - targetBassDb) > 0.01f) ||
                       (std::abs (midDipDb - targetMidDb) > 0.01f) ||
                       (std::abs (airTiltDb - targetAirDb) > 0.01f) ||
                       (translationMode != translationModeIdx);

    targetBassDb = bassTiltDb;
    targetMidDb = midDipDb;
    targetAirDb = airTiltDb;
    safeHeadroomEnabled = safeHeadroom;
    phaseModeIdx = phaseMode;
    crossfeedEnabled = crossfeedOn;
    monoEnabled = monoOn;
    swapLREnabled = swapLR;
    translationModeIdx = translationMode;
    outGainDbParam = outputGainDb;
    isBypassed = bypass;

    if (needRebuild)
        rebuildFilters();

    float headroom = safeHeadroomEnabled ? computedHeadroomDb.load() : 0.0f;
    float totalDb = outGainDbParam + headroom;
    outGainSmooth.setTargetValue (juce::Decibels::decibelsToGain (totalDb));
}

void CalibrationEngine::rebuildFilters()
{
    const auto& srcBands = hasCustomCurve ? customBands : HeadphoneProfiles::getProfile (currentProfileIdx).bands;
    {
        const juce::SpinLock::ScopedLockType lock (curveLock);
        activeBands = srcBands;
    }
    activeProfileBands = juce::jmin (maxProfileBands, static_cast<int> (srcBands.size()));

    for (int i = 0; i < activeProfileBands; ++i)
    {
        const auto& b = srcBands[static_cast<size_t> (i)];
        float safeFreq = juce::jlimit (20.0f, static_cast<float> (currentSampleRate * 0.45), b.freqHz);
        float safeQ = juce::jlimit (0.2f, 10.0f, b.q);
        float gainLin = juce::Decibels::decibelsToGain (b.gainDb);

        juce::dsp::IIR::Coefficients<float>::Ptr coef;
        if (b.type == 1)
            coef = juce::dsp::IIR::Coefficients<float>::makeLowShelf (currentSampleRate, safeFreq, safeQ, gainLin);
        else if (b.type == 2)
            coef = juce::dsp::IIR::Coefficients<float>::makeHighShelf (currentSampleRate, safeFreq, safeQ, gainLin);
        else
            coef = juce::dsp::IIR::Coefficients<float>::makePeakFilter (currentSampleRate, safeFreq, safeQ, gainLin);

        profileFiltersL[i].coefficients = coef;
        profileFiltersR[i].coefficients = coef;
    }

    // Target EQ
    auto lowCoef = juce::dsp::IIR::Coefficients<float>::makeLowShelf (
        currentSampleRate, 110.0f, 0.707f, juce::Decibels::decibelsToGain (targetBassDb));
    auto midCoef = juce::dsp::IIR::Coefficients<float>::makePeakFilter (
        currentSampleRate, 1200.0f, 0.9f, juce::Decibels::decibelsToGain (targetMidDb));
    auto highCoef = juce::dsp::IIR::Coefficients<float>::makeHighShelf (
        currentSampleRate, 7500.0f, 0.707f, juce::Decibels::decibelsToGain (targetAirDb));

    targetLowL.coefficients = lowCoef; targetLowR.coefficients = lowCoef;
    targetMidL.coefficients = midCoef; targetMidR.coefficients = midCoef;
    targetHighL.coefficients = highCoef; targetHighR.coefficients = highCoef;

    // Crossfeed low-pass (ILD)
    auto cfCoef = juce::dsp::IIR::Coefficients<float>::makeLowPass (currentSampleRate, 700.0f, 0.707f);
    crossfeedLpL.coefficients = cfCoef;
    crossfeedLpR.coefficients = cfCoef;

    // Translation Check filters: 0=Flat, 1=Car, 2=Laptop, 3=Phone
    float hpFreq = 20.0f, lpFreq = 19500.0f, midGain = 0.0f;
    switch (translationModeIdx)
    {
        case 1: hpFreq = 60.0f;  lpFreq = 11000.0f; midGain = 2.5f;  break; // Car
        case 2: hpFreq = 260.0f; lpFreq = 8500.0f;  midGain = 3.0f;  break; // Laptop
        case 3: hpFreq = 420.0f; lpFreq = 6200.0f;  midGain = 4.0f;  break; // Phone
        default: hpFreq = 20.0f; lpFreq = 19500.0f; midGain = 0.0f;  break; // Flat
    }
    auto tHp = juce::dsp::IIR::Coefficients<float>::makeHighPass (currentSampleRate, hpFreq, 0.707f);
    auto tLp = juce::dsp::IIR::Coefficients<float>::makeLowPass (currentSampleRate, lpFreq, 0.707f);
    auto tMid = juce::dsp::IIR::Coefficients<float>::makePeakFilter (
        currentSampleRate, 1600.0f, 1.1f, juce::Decibels::decibelsToGain (midGain));
    transHpL.coefficients = tHp; transHpR.coefficients = tHp;
    transLpL.coefficients = tLp; transLpR.coefficients = tLp;
    transMidL.coefficients = tMid; transMidR.coefficients = tMid;

    // Compute Safe Headroom (max positive boost across spectrum)
    float maxBoostDb = 0.0f;
    for (int i = 0; i < 64; ++i)
    {
        float t = static_cast<float> (i) / 63.0f;
        float freq = 20.0f * std::pow (1000.0f, t);
        float g = getCurveGainDbAtFreq (freq);
        if (g > maxBoostDb)
            maxBoostDb = g;
    }
    computedHeadroomDb.store (-maxBoostDb);
}

float CalibrationEngine::computeBandGainDb (const EqBandSpec& b, float freqHz)
{
    float logRatio = std::log2 (juce::jmax (1.0f, freqHz) / juce::jmax (1.0f, b.freqHz));
    if (b.type == 1) // Low shelf
    {
        float s = 1.0f / (1.0f + std::exp (logRatio * 3.0f));
        return b.gainDb * s;
    }
    if (b.type == 2) // High shelf
    {
        float s = 1.0f / (1.0f + std::exp (-logRatio * 3.0f));
        return b.gainDb * s;
    }
    float width = 1.0f / juce::jmax (0.3f, b.q);
    return b.gainDb * std::exp (-(logRatio * logRatio) / (2.0f * width * width));
}

float CalibrationEngine::getCurveGainDbAtFreq (float freqHz) const
{
    const juce::SpinLock::ScopedLockType lock (curveLock);
    float total = 0.0f;
    for (const auto& b : activeBands)
        total += computeBandGainDb (b, freqHz);

    EqBandSpec lowT  { 110.0f, targetBassDb, 0.7f, 1 };
    EqBandSpec midT  { 1200.0f, targetMidDb, 0.9f, 0 };
    EqBandSpec highT { 7500.0f, targetAirDb, 0.7f, 2 };
    total += computeBandGainDb (lowT, freqHz);
    total += computeBandGainDb (midT, freqHz);
    total += computeBandGainDb (highT, freqHz);
    return juce::jlimit (-12.0f, 12.0f, total);
}

float CalibrationEngine::getMeasurementGainDbAtFreq (float freqHz) const
{
    const juce::SpinLock::ScopedLockType lock (curveLock);
    // Inverse of profile curve plus subtle room-mode ripple for visual feedback
    float corr = 0.0f;
    for (const auto& b : activeBands)
        corr += computeBandGainDb (b, freqHz);

    float logF = std::log10 (juce::jmax (20.0f, freqHz));
    float ripple = 1.6f * std::sin (logF * 18.0f) + 0.9f * std::cos (logF * 41.0f);
    return juce::jlimit (-12.0f, 12.0f, -corr + ripple);
}

bool CalibrationEngine::loadCalibrationFile (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    juce::StringArray lines;
    file.readLines (lines);
    std::vector<EqBandSpec> parsed;

    for (auto line : lines)
    {
        line = line.trim();
        if (line.isEmpty() || line.startsWithChar ('*') || line.startsWithChar ('#') || line.startsWithChar (';'))
            continue;

        auto tokens = juce::StringArray::fromTokens (line, " ,\t;", "");
        tokens.removeEmptyStrings();
        if (tokens.size() >= 2)
        {
            float freq = tokens[0].getFloatValue();
            float db   = tokens[1].getFloatValue();
            float q    = tokens.size() >= 3 ? tokens[2].getFloatValue() : 1.5f;
            if (freq >= 20.0f && freq <= 20000.0f && std::abs (db) <= 24.0f)
            {
                parsed.push_back ({ freq, db, q > 0.1f ? q : 1.5f, 0 });
                if (parsed.size() >= maxProfileBands)
                    break;
            }
        }
    }

    if (! parsed.empty())
    {
        setCustomCurve (parsed);
        return true;
    }
    return false;
}

void CalibrationEngine::startSweepMeasurement()
{
    sweepPhase = 0.0;
    sweepSamplePos = 0;
    measureProgress.store (0.0f);
    measuring.store (true);
}

void CalibrationEngine::stopSweepMeasurement()
{
    measuring.store (false);
    measureProgress.store (0.0f);
}

void CalibrationEngine::advanceMeasurementPoint()
{
    int p = currentPoint.load();
    if (p < totalPoints)
        currentPoint.store (p + 1);
    else
        currentPoint.store (1);
}

void CalibrationEngine::resetMeasurement()
{
    measuring.store (false);
    measureProgress.store (0.0f);
    currentPoint.store (1);
}

void CalibrationEngine::process (juce::AudioBuffer<float>& buffer)
{
    if (hasPendingCurve.exchange (false, std::memory_order_acq_rel))
    {
        auto pending = std::atomic_load_explicit (&pendingBands, std::memory_order_acquire);
        if (pending != nullptr)
        {
            customBands = *pending;
            hasCustomCurve = true;
        }
        else
        {
            customBands.clear();
            hasCustomCurve = false;
        }
        rebuildFilters();
    }

    const int numSamples = buffer.getNumSamples();
    const int chCount = buffer.getNumChannels();
    if (numSamples <= 0 || chCount <= 0)
        return;

    float pInL = 0.0f, pInR = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        pInL = juce::jmax (pInL, std::abs (buffer.getSample (0, i)));
        if (chCount > 1)
            pInR = juce::jmax (pInR, std::abs (buffer.getSample (1, i)));
    }
    inPeakL.store (pInL);
    inPeakR.store (chCount > 1 ? pInR : pInL);

    if (measuring.load())
    {
        auto* outL = buffer.getWritePointer (0);
        auto* outR = chCount > 1 ? buffer.getWritePointer (1) : nullptr;
        constexpr double fStart = 20.0;
        constexpr double fEnd = 20000.0;
        const double logRatio = std::log (fEnd / fStart);

        for (int i = 0; i < numSamples; ++i)
        {
            double t = static_cast<double> (sweepSamplePos) / static_cast<double> (sweepTotalSamples);
            if (t >= 1.0)
            {
                measuring.store (false);
                measureProgress.store (1.0f);
                outL[i] = 0.0f;
                if (outR) outR[i] = 0.0f;
                continue;
            }
            double freq = fStart * std::exp (t * logRatio);
            sweepPhase += (juce::MathConstants<double>::twoPi * freq) / currentSampleRate;
            float env = 1.0f;
            if (t < 0.03) env = static_cast<float> (t / 0.03);
            if (t > 0.97) env = static_cast<float> ((1.0 - t) / 0.03);
            float s = static_cast<float> (std::sin (sweepPhase)) * 0.25f * env;
            outL[i] = s;
            if (outR) outR[i] = s;
            ++sweepSamplePos;
        }
        measureProgress.store (static_cast<float> (sweepSamplePos) / static_cast<float> (sweepTotalSamples));
        outPeakL.store (0.25f);
        outPeakR.store (0.25f);
        return;
    }

    if (isBypassed)
    {
        outPeakL.store (pInL);
        outPeakR.store (chCount > 1 ? pInR : pInL);
        return;
    }

    if (dryBuffer.getNumSamples() < numSamples)
        dryBuffer.setSize (2, numSamples, false, false, true);

    dryBuffer.copyFrom (0, 0, buffer, 0, 0, numSamples);
    if (chCount > 1)
        dryBuffer.copyFrom (1, 0, buffer, 1, 0, numSamples);
    else
        dryBuffer.copyFrom (1, 0, buffer, 0, 0, numSamples);

    auto* chL = buffer.getWritePointer (0);
    auto* chR = chCount > 1 ? buffer.getWritePointer (1) : nullptr;
    auto* dryL = dryBuffer.getReadPointer (0);
    auto* dryR = dryBuffer.getReadPointer (1);

    float pOutL = 0.0f, pOutR = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        float l = chL[i];
        float r = chR ? chR[i] : l;

        if (swapLREnabled)
            std::swap (l, r);

        for (int b = 0; b < activeProfileBands; ++b)
        {
            l = profileFiltersL[b].processSample (l);
            r = profileFiltersR[b].processSample (r);
        }

        l = targetLowL.processSample (l);
        r = targetLowR.processSample (r);
        l = targetMidL.processSample (l);
        r = targetMidR.processSample (r);
        l = targetHighL.processSample (l);
        r = targetHighR.processSample (r);

        if (translationModeIdx > 0)
        {
            l = transHpL.processSample (l);
            r = transHpR.processSample (r);
            l = transLpL.processSample (l);
            r = transLpR.processSample (r);
            l = transMidL.processSample (l);
            r = transMidR.processSample (r);
        }

        if (crossfeedEnabled)
        {
            auto* dlBufL = crossfeedDelayBuf.getWritePointer (0);
            auto* dlBufR = crossfeedDelayBuf.getWritePointer (1);
            int bufSize = crossfeedDelayBuf.getNumSamples();
            int readPos = (crossfeedWritePos - crossfeedDelaySamples + bufSize) % bufSize;

            float delayedL = crossfeedLpL.processSample (dlBufL[readPos]);
            float delayedR = crossfeedLpR.processSample (dlBufR[readPos]);

            dlBufL[crossfeedWritePos] = l;
            dlBufR[crossfeedWritePos] = r;
            crossfeedWritePos = (crossfeedWritePos + 1) % bufSize;

            l = l * 0.85f + delayedR * 0.25f;
            r = r * 0.85f + delayedL * 0.25f;
        }

        float mix = mixSmooth.getNextValue();
        float gain = outGainSmooth.getNextValue();
        l = (dryL[i] * (1.0f - mix) + l * mix) * gain;
        r = (dryR[i] * (1.0f - mix) + r * mix) * gain;

        if (monoEnabled)
        {
            float m = 0.5f * (l + r);
            l = m;
            r = m;
        }

        chL[i] = l;
        if (chR) chR[i] = r;

        pOutL = juce::jmax (pOutL, std::abs (l));
        pOutR = juce::jmax (pOutR, std::abs (r));
    }

    outPeakL.store (pOutL);
    outPeakR.store (chR ? pOutR : pOutL);
}
