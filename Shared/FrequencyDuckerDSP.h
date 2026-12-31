#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <algorithm>
#include "SonicCryptKickLink.h"

namespace SonicCrypt
{

/**
 * Topology-Preserving Transform (Cytomic) State Variable Bell EQ.
 * Unconditionally stable under fast audio-rate cutoff and gain modulation
 * (e.g., tracking a kick pitch sweep from 600 Hz down to 48 Hz in 20 ms)
 * with exact inverse symmetry and zero zipper artifacts.
 */
struct TptSvfBell
{
    double ic1eq = 0.0;
    double ic2eq = 0.0;
    double a1 = 0.0, a2 = 0.0, a3 = 0.0, m1 = 0.0;
    bool bypass = true;

    void reset() noexcept
    {
        ic1eq = 0.0;
        ic2eq = 0.0;
    }

    void setCoefficients (double freqHz, double q, double gainDb, double sampleRate) noexcept
    {
        if (std::abs (gainDb) < 0.05)
        {
            bypass = true;
            m1 = 0.0;
            return;
        }

        bypass = false;
        const double sr  = std::max (8000.0, sampleRate);
        const double fc  = std::clamp (freqHz, 18.0, 0.45 * sr);
        const double Q   = std::clamp (q, 0.35, 10.0);
        const double A   = std::pow (10.0, std::clamp (gainDb, -36.0, 24.0) * 0.025); // 10^(dB/40)
        const double g   = std::tan (3.14159265358979323846 * fc / sr);
        const double k   = 1.0 / (Q * A);

        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
        m1 = k * (A * A - 1.0);
    }

    inline double processSample (double v0) noexcept
    {
        if (bypass)
        {
            // Keep state gently decaying when bypassed so re-engaging is click-free
            ic1eq *= 0.995;
            ic2eq *= 0.995;
            return v0;
        }

        const double v3 = v0 - ic2eq;
        const double v1 = a1 * ic1eq + a2 * v3;
        const double v2 = ic2eq + a2 * ic1eq + a3 * v3;
        ic1eq = 2.0 * v1 - ic1eq;
        ic2eq = 2.0 * v2 - ic2eq;
        return v0 + m1 * v1;
    }

    /** Exact analog-matched magnitude response in dB at testFreqHz (for UI EQ curve) */
    static float responseDbAt (double testFreqHz, double centerFreqHz, double q, double gainDb) noexcept
    {
        if (std::abs (gainDb) < 0.05 || testFreqHz <= 0.0 || centerFreqHz <= 0.0)
            return 0.0f;

        const double A  = std::pow (10.0, std::clamp (gainDb, -36.0, 24.0) * 0.025);
        const double Q  = std::clamp (q, 0.35, 10.0);
        const double w  = testFreqHz / centerFreqHz;
        const double w2 = w * w;
        const double diff = 1.0 - w2;
        const double numRe = diff;
        const double numIm = (A / Q) * w;
        const double denRe = diff;
        const double denIm = (1.0 / (Q * A)) * w;
        const double mag2  = (numRe * numRe + numIm * numIm) / std::max (1e-18, denRe * denRe + denIm * denIm);
        return static_cast<float> (10.0 * std::log10 (std::max (1e-12, mag2)));
    }
};

/** Lightweight 2-pole SVF for external sidechain band splitting & pitch extraction */
struct SimpleSvf
{
    double ic1 = 0.0, ic2 = 0.0;
    double a1 = 0.0, a2 = 0.0, a3 = 0.0, k = 1.41421356;

    void reset() noexcept { ic1 = 0.0; ic2 = 0.0; }

    void set (double freqHz, double q, double sr) noexcept
    {
        const double fc = std::clamp (freqHz, 18.0, 0.45 * std::max (8000.0, sr));
        const double g  = std::tan (3.14159265358979323846 * fc / std::max (8000.0, sr));
        k  = 1.0 / std::clamp (q, 0.4, 8.0);
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    inline void process (double v0, double& lp, double& bp, double& hp) noexcept
    {
        const double v3 = v0 - ic2;
        const double v1 = a1 * ic1 + a2 * v3;
        const double v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0 * v1 - ic1;
        ic2 = 2.0 * v2 - ic2;
        lp = v2;
        bp = v1;
        hp = v0 - k * v1 - v2;
    }
};

struct FrequencyDuckerParams
{
    bool  enabled        = true;
    int   sourceMode     = 0;       // 0 = KickLink Bus, 1 = External Sidechain
    int   linkChannel    = 0;       // 0..7 (CH 1..8)
    float amount         = 1.0f;    // 0..1 Master duck intensity
    float coreDepthDb    = 18.0f;   // 0..36 dB surgical cut at live sweep freq
    float coreQ          = 1.8f;    // 0.6..6.0 Q
    float subDepthDb     = 16.0f;   // 0..36 dB surgical cut at sub fundamental
    float subQ           = 1.5f;    // 0.6..5.0 Q
    float clickDepthDb   = 10.0f;   // 0..24 dB surgical cut at click freq
    float clickQ         = 2.0f;    // 0.8..6.0 Q
    float broadbandBlend = 0.15f;   // 0..1 classic broadband volume duck blend
    float attackMs       = 1.5f;    // 0.2..30 ms
    float releaseMs      = 75.0f;   // 10..400 ms
    float sensitivity    = 1.0f;    // 0.25..4.0 envelope sensitivity / threshold boost
    float freqOffsetPct  = 0.0f;    // -25..+25% fine tuning shift on tracked frequencies
    bool  listenDelta    = false;   // Solo carved delta signal (dry - wet)
    float outputGainDb   = 0.0f;    // -12..+12 dB
};

struct FrequencyDuckerTelemetry
{
    float coreFreqHz    = 55.0f;
    float subFreqHz     = 50.0f;
    float clickFreqHz   = 3200.0f;
    float coreCutDb     = 0.0f;
    float subCutDb      = 0.0f;
    float clickCutDb    = 0.0f;
    float broadbandDb   = 0.0f;
    float totalGrDb     = 0.0f;
    float kickEnv       = 0.0f;
    bool  linkActive    = false;
    bool  usingExtSc    = false;
};

/**
 * Surgical Frequency-Tracking Bass Ducker DSP Engine.
 * Shared identically by KickForgeDucker (standalone companion plugin)
 * and KickForge (optional inline bass ducking mode).
 */
class FrequencyDuckerEngine
{
public:
    void prepare (double sr, int /*maxBlockSize*/) noexcept
    {
        sampleRate = std::max (8000.0, sr);
        reset();

        scLowSplit.set (115.0, 0.707, sampleRate);
        scMidSplit.set (240.0, 0.55, sampleRate);
        scHighSplit.set (1800.0, 0.707, sampleRate);
        scClickHi.set (4200.0, 0.707, sampleRate);
    }

    void reset() noexcept
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            coreBell[ch].reset();
            subBell[ch].reset();
            clickBell[ch].reset();
        }
        scLowSplit.reset();
        scMidSplit.reset();
        scHighSplit.reset();
        scClickHi.reset();

        envCore  = 0.0;
        envSub   = 0.0;
        envClick = 0.0;
        envTotal = 0.0;

        smCoreFreq  = 55.0;
        smSubFreq   = 50.0;
        smClickFreq = 3200.0;

        scPrevSample = 0.0;
        scSamplesSinceZero = 0;
        scDetectedCoreHz = 65.0;
        scDetectedSubHz  = 52.0;
        scDetectedClickHz = 3000.0;
        scSubEnv   = 0.0;
        scMidEnv   = 0.0;
        scClickEnv = 0.0;
        scHiClickEnv = 0.0;
        lastTelemetry = FrequencyDuckerTelemetry {};
    }

    /**
     * Process a stereo (or mono) bass buffer in-place.
     * - If `directTelemetry != nullptr`, uses it directly (KickForge inline mode).
     * - Else if `params.sourceMode == 0`, reads `linkBus` on `params.linkChannel`.
     * - Else (`sourceMode == 1`), analyzes `extSidechain` audio buffer in real time.
     */
    void process (juce::AudioBuffer<float>& mainBus,
                  const juce::AudioBuffer<float>* extSidechain,
                  const KickLinkBus* linkBus,
                  const KickTelemetry* directTelemetry,
                  const FrequencyDuckerParams& params) noexcept
    {
        const int numSamples  = mainBus.getNumSamples();
        const int numChannels = std::min (2, mainBus.getNumChannels());
        if (numSamples <= 0 || numChannels <= 0)
            return;

        if (! params.enabled)
        {
            lastTelemetry.coreCutDb   = 0.0f;
            lastTelemetry.subCutDb    = 0.0f;
            lastTelemetry.clickCutDb  = 0.0f;
            lastTelemetry.broadbandDb = 0.0f;
            lastTelemetry.totalGrDb   = 0.0f;
            return;
        }

        // 1. Determine tracking source for this block
        KickTelemetry tel {};
        bool linkLive = false;
        const bool useExtSc = (directTelemetry == nullptr && params.sourceMode == 1);

        if (directTelemetry != nullptr)
        {
            tel      = *directTelemetry;
            linkLive = true;
        }
        else if (! useExtSc && linkBus != nullptr)
        {
            linkBus->read (params.linkChannel, tel, linkLive);
        }

        const double atkCoeff = std::exp (-1.0 / (std::max (0.15f, params.attackMs) * 0.001 * sampleRate));
        const double relCoeff = std::exp (-1.0 / (std::max (8.0f, params.releaseMs) * 0.001 * sampleRate));
        const double freqSmooth = std::exp (-1.0 / (0.0035 * sampleRate)); // 3.5 ms glide tracks fast kick sweeps cleanly
        const double freqMult   = 1.0 + static_cast<double> (std::clamp (params.freqOffsetPct, -25.0f, 25.0f)) * 0.01;
        const double outGain    = std::pow (10.0, static_cast<double> (std::clamp (params.outputGainDb, -12.0f, 12.0f)) / 20.0);
        const double amt        = std::clamp (static_cast<double> (params.amount), 0.0, 1.0);
        const double sens       = std::clamp (static_cast<double> (params.sensitivity), 0.25, 4.0);
        const double bbBlend    = std::clamp (static_cast<double> (params.broadbandBlend), 0.0, 1.0);

        const float* scL = (useExtSc && extSidechain != nullptr && extSidechain->getNumChannels() > 0)
                               ? extSidechain->getReadPointer (0) : nullptr;
        const float* scR = (useExtSc && extSidechain != nullptr && extSidechain->getNumChannels() > 1)
                               ? extSidechain->getReadPointer (1) : scL;
        const int scNumSamples = (extSidechain != nullptr) ? extSidechain->getNumSamples() : 0;

        float* ch0 = mainBus.getWritePointer (0);
        float* ch1 = (numChannels > 1) ? mainBus.getWritePointer (1) : nullptr;

        double maxCoreCut = 0.0, maxSubCut = 0.0, maxClickCut = 0.0, maxBbCut = 0.0;
        double peakKickEnv = 0.0;

        // Update filter coefficients every 8 samples (~0.16 ms @ 48 kHz) — sample-accurate feel & ultra-low CPU
        constexpr int kCtrlInterval = 8;
        int ctrlCounter = 0;

        for (int i = 0; i < numSamples; ++i)
        {
            double targetCoreEnv  = 0.0;
            double targetSubEnv   = 0.0;
            double targetClickEnv = 0.0;
            double targetTotalEnv = 0.0;
            double targetCoreHz   = smCoreFreq;
            double targetSubHz    = smSubFreq;
            double targetClickHz  = smClickFreq;

            if (useExtSc && scL != nullptr && i < scNumSamples)
            {
                double scIn = 0.5 * (static_cast<double> (scL[i]) + static_cast<double> (scR[i]));
                if (! std::isfinite (scIn)) scIn = 0.0;
                double lpLow, bpLow, hpLow;
                scLowSplit.process (scIn, lpLow, bpLow, hpLow);

                double lpMid, bpMid, hpMid;
                scMidSplit.process (scIn, lpMid, bpMid, hpMid);

                double lpHi, bpHi, hpHi;
                scHighSplit.process (scIn, lpHi, bpHi, hpHi);

                double lpHi2, bpHi2, hpHi2;
                scClickHi.process (hpHi, lpHi2, bpHi2, hpHi2);

                // Fast envelope followers on sidechain bands
                const double envAtk = 0.92;
                const double envRel = 0.9985;
                auto follow = [&] (double& st, double v) noexcept
                {
                    const double a = std::abs (v);
                    st = (a > st) ? (envAtk * st + (1.0 - envAtk) * a)
                                  : (envRel * st + (1.0 - envRel) * a);
                };
                follow (scSubEnv, lpLow);
                follow (scMidEnv, lpMid + bpMid);
                follow (scClickEnv, hpHi);
                follow (scHiClickEnv, hpHi2);

                // Real-time zero-crossing pitch tracker on kick body (lpMid)
                ++scSamplesSinceZero;
                if (scPrevSample <= 0.0 && lpMid > 0.0 && scMidEnv > 0.015)
                {
                    if (scSamplesSinceZero > 10)
                    {
                        const double instHz = sampleRate / static_cast<double> (scSamplesSinceZero);
                        if (instHz >= 28.0 && instHz <= 650.0)
                        {
                            scDetectedCoreHz = 0.65 * scDetectedCoreHz + 0.35 * instHz;
                            if (instHz <= 125.0)
                                scDetectedSubHz = 0.85 * scDetectedSubHz + 0.15 * instHz;
                        }
                    }
                    scSamplesSinceZero = 0;
                }
                scPrevSample = lpMid;

                // Spectral centroid proxy for click center frequency
                const double hiRatio = scHiClickEnv / (scClickEnv + 1e-6);
                scDetectedClickHz = std::clamp (1600.0 + hiRatio * 5500.0, 1400.0, 7500.0);

                targetSubEnv   = std::clamp (scSubEnv * 2.4 * sens, 0.0, 1.0);
                targetCoreEnv  = std::clamp (std::max (scSubEnv, scMidEnv) * 2.2 * sens, 0.0, 1.0);
                targetClickEnv = std::clamp (scClickEnv * 3.0 * sens, 0.0, 1.0);
                targetTotalEnv = std::clamp (std::max ({ targetSubEnv, targetCoreEnv, targetClickEnv * 0.7 }), 0.0, 1.0);

                targetCoreHz  = scDetectedCoreHz;
                targetSubHz   = scDetectedSubHz;
                targetClickHz = scDetectedClickHz;
            }
            else if (linkLive)
            {
                targetCoreEnv  = std::clamp (static_cast<double> (tel.coreEnv) * sens, 0.0, 1.0);
                targetSubEnv   = std::clamp (static_cast<double> (std::max (tel.coreEnv, tel.totalEnv)) * sens, 0.0, 1.0);
                targetClickEnv = std::clamp (static_cast<double> (tel.clickEnv) * sens, 0.0, 1.0);
                targetTotalEnv = std::clamp (static_cast<double> (tel.totalEnv) * sens, 0.0, 1.0);

                targetCoreHz  = std::clamp (static_cast<double> (tel.coreFreqHz), 24.0, 1400.0);
                targetSubHz   = std::clamp (static_cast<double> (tel.subFreqHz), 22.0, 160.0);
                targetClickHz = std::clamp (static_cast<double> (tel.clickFreqHz), 600.0, 12000.0);
            }

            // Smooth envelopes with independent attack & release
            auto smoothEnv = [&] (double& st, double target) noexcept
            {
                const double c = (target > st) ? atkCoeff : relCoeff;
                st = c * st + (1.0 - c) * target;
            };
            smoothEnv (envCore,  targetCoreEnv);
            smoothEnv (envSub,   targetSubEnv);
            smoothEnv (envClick, targetClickEnv);
            smoothEnv (envTotal, targetTotalEnv);

            smCoreFreq  = freqSmooth * smCoreFreq  + (1.0 - freqSmooth) * (targetCoreHz * freqMult);
            smSubFreq   = freqSmooth * smSubFreq   + (1.0 - freqSmooth) * (targetSubHz  * freqMult);
            smClickFreq = freqSmooth * smClickFreq + (1.0 - freqSmooth) * (targetClickHz * freqMult);

            const double coreCutDb  = -amt * static_cast<double> (params.coreDepthDb)  * envCore;
            // Avoid double-cutting when core sweep has already settled onto subFreqHz:
            // reduce sub band overlap smoothly as coreFreq approaches subFreq
            const double octDist = std::abs (std::log2 (std::max (1.0, smCoreFreq) / std::max (1.0, smSubFreq)));
            const double subIndependence = std::clamp (0.35 + 0.65 * octDist, 0.35, 1.0);
            const double subCutDb   = -amt * static_cast<double> (params.subDepthDb)   * envSub * subIndependence;
            const double clickCutDb = -amt * static_cast<double> (params.clickDepthDb) * envClick;

            const double bbCutDb = -amt * bbBlend * 24.0 * envTotal;
            const double bbGain  = (bbCutDb < -0.02) ? std::pow (10.0, bbCutDb / 20.0) : 1.0;

            if (ctrlCounter == 0)
            {
                for (int ch = 0; ch < numChannels; ++ch)
                {
                    coreBell[ch].setCoefficients  (smCoreFreq,  params.coreQ,  coreCutDb,  sampleRate);
                    subBell[ch].setCoefficients   (smSubFreq,   params.subQ,   subCutDb,   sampleRate);
                    clickBell[ch].setCoefficients (smClickFreq, params.clickQ, clickCutDb, sampleRate);
                }
            }
            if (++ctrlCounter >= kCtrlInterval)
                ctrlCounter = 0;

            // Process stereo channels through 3-band surgical TPT-SVF chain + optional broadband duck
            const double dry0 = std::isfinite (ch0[i]) ? static_cast<double> (ch0[i]) : 0.0;
            double wet0 = coreBell[0].processSample (dry0);
            wet0 = subBell[0].processSample (wet0);
            wet0 = clickBell[0].processSample (wet0);
            wet0 *= bbGain;
            ch0[i] = static_cast<float> ((params.listenDelta ? (dry0 - wet0) : wet0) * outGain);

            if (ch1 != nullptr)
            {
                const double dry1 = std::isfinite (ch1[i]) ? static_cast<double> (ch1[i]) : 0.0;
                double wet1 = coreBell[1].processSample (dry1);
                wet1 = subBell[1].processSample (wet1);
                wet1 = clickBell[1].processSample (wet1);
                wet1 *= bbGain;
                ch1[i] = static_cast<float> ((params.listenDelta ? (dry1 - wet1) : wet1) * outGain);
            }

            maxCoreCut  = std::min (maxCoreCut,  coreCutDb);
            maxSubCut   = std::min (maxSubCut,   subCutDb);
            maxClickCut = std::min (maxClickCut, clickCutDb);
            maxBbCut    = std::min (maxBbCut,    bbCutDb);
            peakKickEnv = std::max (peakKickEnv, envTotal);
        }

        lastTelemetry.coreFreqHz  = static_cast<float> (smCoreFreq);
        lastTelemetry.subFreqHz   = static_cast<float> (smSubFreq);
        lastTelemetry.clickFreqHz = static_cast<float> (smClickFreq);
        lastTelemetry.coreCutDb   = static_cast<float> (maxCoreCut);
        lastTelemetry.subCutDb    = static_cast<float> (maxSubCut);
        lastTelemetry.clickCutDb  = static_cast<float> (maxClickCut);
        lastTelemetry.broadbandDb = static_cast<float> (maxBbCut);
        lastTelemetry.totalGrDb   = static_cast<float> (std::min ({ maxCoreCut + maxBbCut, maxSubCut + maxBbCut, maxClickCut + maxBbCut }));
        lastTelemetry.kickEnv     = static_cast<float> (peakKickEnv);
        lastTelemetry.linkActive  = linkLive;
        lastTelemetry.usingExtSc  = useExtSc;
    }

    const FrequencyDuckerTelemetry& getTelemetry() const noexcept { return lastTelemetry; }

private:
    double sampleRate = 48000.0;

    TptSvfBell coreBell[2];
    TptSvfBell subBell[2];
    TptSvfBell clickBell[2];

    SimpleSvf scLowSplit, scMidSplit, scHighSplit, scClickHi;

    double envCore  = 0.0;
    double envSub   = 0.0;
    double envClick = 0.0;
    double envTotal = 0.0;

    double smCoreFreq  = 55.0;
    double smSubFreq   = 50.0;
    double smClickFreq = 3200.0;

    // External sidechain analyzer state
    double scPrevSample = 0.0;
    int    scSamplesSinceZero = 0;
    double scDetectedCoreHz  = 65.0;
    double scDetectedSubHz   = 52.0;
    double scDetectedClickHz = 3000.0;
    double scSubEnv   = 0.0;
    double scMidEnv   = 0.0;
    double scClickEnv = 0.0;
    double scHiClickEnv = 0.0;

    FrequencyDuckerTelemetry lastTelemetry;
};

} // namespace SonicCrypt
