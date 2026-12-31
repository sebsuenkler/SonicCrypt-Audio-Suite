#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <memory>
#include <vector>
#include "SonicCryptKickLink.h"
#include "FrequencyDuckerDSP.h"

namespace SonicCrypt
{

static constexpr double kTwoPi = 6.283185307179586476925;

inline juce::String freqToMusicalNote (float hz)
{
    if (hz < 16.0f || hz > 4200.0f)
        return juce::String (hz, 1) + " Hz";
    static const char* kNotes[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const double midiExact = 69.0 + 12.0 * std::log2 (static_cast<double> (hz) / 440.0);
    const int midiRound    = static_cast<int> (std::lround (midiExact));
    const int noteIdx      = ((midiRound % 12) + 12) % 12;
    const int octave       = (midiRound / 12) - 1;
    const int cents        = static_cast<int> (std::lround ((midiExact - static_cast<double> (midiRound)) * 100.0));
    juce::String s = juce::String (hz, 1) + " Hz (" + kNotes[noteIdx] + juce::String (octave);
    if (std::abs (cents) >= 3)
        s += (cents > 0 ? "+" : "") + juce::String (cents) + "c";
    s += ")";
    return s;
}

struct KickForgeParams
{
    // Layer 1: Sub / Body Core
    int   coreShape     = 0;       // 0=Sine, 1=Warm Tri-Sine, 2=Analog Pulse-Sub, 3=Sat Sine
    float pitchStartHz  = 680.0f;  // 80..2500 Hz
    float pitchMidHz    = 135.0f;  // 50..500 Hz
    float subRootHz     = 49.0f;   // 28..110 Hz (G1)
    bool  keytrack      = false;   // Use MIDI note pitch as subRootHz
    float pitchTime1Ms  = 14.0f;   // 2..80 ms (Start -> Mid)
    float pitchTime2Ms  = 70.0f;   // 10..350 ms (Mid -> Root)
    float pitchCurve    = 0.55f;   // 0.15..3.0 shape exponent
    float coreAttackMs  = 0.4f;    // 0..15 ms
    float coreHoldMs    = 25.0f;   // 0..250 ms
    float coreDecayMs   = 320.0f;  // 35..1600 ms
    float coreAmpCurve  = 1.2f;    // 0.3..3.0
    float phaseStartDeg = 0.0f;    // 0..360 deg phase lock
    float coreLevel     = 1.0f;    // 0..1.5
    bool  coreSolo      = false;
    bool  coreMute      = false;

    // Layer 2: Punch / Mid-Body
    float punchFreqHz   = 160.0f;  // 70..480 Hz
    float punchSweepOct = 0.7f;    // 0..2.0 octaves downward bend
    float punchDecayMs  = 75.0f;   // 12..260 ms
    float punchDrive    = 0.35f;   // 0..1
    float punchLevel    = 0.45f;   // 0..1.2
    bool  punchSolo     = false;
    bool  punchMute     = false;

    // Layer 3: Click / Transient
    int   clickMode     = 0;       // 0=Impulse, 1=Noise, 2=Analog Rim, 3=Metal FM, 4=Vinyl Snap, 5=Hard Tick
    float clickFreqHz   = 3400.0f; // 600..11000 Hz
    float clickQ        = 1.8f;    // 0.6..8.0
    float clickDecayMs  = 14.0f;   // 1.5..90 ms
    float clickLevel    = 0.42f;   // 0..1.2
    bool  clickSolo     = false;
    bool  clickMute     = false;

    // Layer 4: Industrial Rumble (auto-ducked against Core!)
    float rumbleLevel    = 0.0f;   // 0..1
    float rumbleCutoffHz = 130.0f; // 55..320 Hz
    float rumbleDecay    = 0.55f;  // 0.1..0.95 feedback
    float rumbleDrive    = 0.45f;  // 0..1
    float rumbleDuck     = 0.85f;  // 0..1 auto-duck amount against kick core
    int   rumbleSync     = 1;      // 0=Free(110ms), 1=1/16, 2=1/8, 3=Dotted 1/16
    bool  rumbleSolo     = false;
    bool  rumbleMute     = false;

    // Master 4x Oversampled Drive, Tone & Clipper
    int   driveMode     = 1;       // 0=Clean, 1=Tube, 2=Hard Clip, 3=Schranz, 4=Wavefold
    float masterDrive   = 0.28f;   // 0..1
    float masterTone    = 0.0f;    // -1..+1 tilt EQ
    float masterClip    = 0.25f;   // 0..1 soft/hard ceiling
    float masterGainDb  = 0.0f;    // -18..+12 dB

    // KickLink Telemetry & Optional Inline Bass Ducking
    int   linkChannel       = 0;   // 0..7 (CH 1..8)
    bool  inlineDuckEnabled = false;
    float inlineDuckDepthDb = 18.0f;
    float inlineDuckQ       = 1.8f;
    float inlineDuckRelMs   = 70.0f;
    float inlineDuckBbBlend = 0.15f;

    double hostBpm = 135.0;
};

/** Compact mono diffused dark rumble reverb tank for Techno / Industrial kick tails */
class IndustrialRumbleTank
{
public:
    void prepare (double sr)
    {
        sampleRate = std::max (8000.0, sr);
        const int maxDelay = static_cast<int> (sampleRate * 0.65) + 64;
        preDelayBuf.assign (static_cast<size_t> (maxDelay), 0.0f);
        preWriteIdx = 0;

        static constexpr double kCombMs[4] = { 29.7, 37.1, 41.1, 43.7 };
        for (int i = 0; i < 4; ++i)
        {
            const int len = std::max (16, static_cast<int> (kCombMs[i] * 0.001 * sampleRate));
            combBuf[i].assign (static_cast<size_t> (len), 0.0f);
            combIdx[i] = 0;
            combLp[i]  = 0.0f;
        }
        static constexpr double kApMs[2] = { 5.0, 1.7 };
        for (int i = 0; i < 2; ++i)
        {
            const int len = std::max (8, static_cast<int> (kApMs[i] * 0.001 * sampleRate));
            apBuf[i].assign (static_cast<size_t> (len), 0.0f);
            apIdx[i] = 0;
        }
        lpf.reset();
        hpf.reset();
        hpf.set (28.0, 0.707, sampleRate);
    }

    void reset() noexcept
    {
        std::fill (preDelayBuf.begin(), preDelayBuf.end(), 0.0f);
        for (int i = 0; i < 4; ++i)
        {
            std::fill (combBuf[i].begin(), combBuf[i].end(), 0.0f);
            combLp[i] = 0.0f;
        }
        for (int i = 0; i < 2; ++i)
            std::fill (apBuf[i].begin(), apBuf[i].end(), 0.0f);
        lpf.reset();
        hpf.reset();
    }

    void setCutoff (float cutoffHz) noexcept
    {
        lpf.set (std::clamp (static_cast<double> (cutoffHz), 55.0, 340.0), 0.85, sampleRate);
    }

    float process (float kickMono, float coreEnv, const KickForgeParams& p) noexcept
    {
        if (preDelayBuf.empty())
            return 0.0f;
        if (p.rumbleLevel <= 0.0005f)
        {
            if (filled) { reset(); filled = false; } // otherwise the old tail bursts out when the level goes up again
            return 0.0f;
        }
        filled = true;

        // Pre-delay synced to host BPM
        const double bpm = std::clamp (p.hostBpm, 40.0, 260.0); // same range as the processor, long delays are limited below
        const double beatSec = 60.0 / bpm;
        double delaySec = 0.110;
        switch (p.rumbleSync)
        {
            case 1: delaySec = beatSec * 0.25;  break; // 1/16
            case 2: delaySec = beatSec * 0.50;  break; // 1/8
            case 3: delaySec = beatSec * 0.375; break; // dotted 1/16
            default: delaySec = 0.110; break;
        }
        const int maxD = static_cast<int> (preDelayBuf.size()) - 2;
        const int dSamp = std::clamp (static_cast<int> (delaySec * sampleRate), 16, maxD);
        int readIdx = preWriteIdx - dSamp;
        if (readIdx < 0) readIdx += static_cast<int> (preDelayBuf.size());

        const float preOut = preDelayBuf[static_cast<size_t> (readIdx)];
        preDelayBuf[static_cast<size_t> (preWriteIdx)] = kickMono;
        if (++preWriteIdx >= static_cast<int> (preDelayBuf.size()))
            preWriteIdx = 0;

        // 4 parallel damped combs
        const float fb = std::clamp (0.50f + p.rumbleDecay * 0.43f, 0.50f, 0.93f);
        float sum = 0.0f;
        for (int i = 0; i < 4; ++i)
        {
            auto& buf = combBuf[i];
            int& idx  = combIdx[i];
            const float y = buf[static_cast<size_t> (idx)];
            combLp[i] = 0.35f * y + 0.65f * combLp[i];
            buf[static_cast<size_t> (idx)] = preOut + combLp[i] * fb;
            if (++idx >= static_cast<int> (buf.size()))
                idx = 0;
            sum += y;
        }
        float x = sum * 0.28f;

        // 2 allpass diffusers
        for (int i = 0; i < 2; ++i)
        {
            auto& buf = apBuf[i];
            int& idx  = apIdx[i];
            const float b = buf[static_cast<size_t> (idx)];
            const float v = x + b * 0.5f;
            buf[static_cast<size_t> (idx)] = v;
            x = b - 0.5f * v;
            if (++idx >= static_cast<int> (buf.size()))
                idx = 0;
        }

        // Rumble saturation + lowpass + sub-rumble highpass
        const float drv = 1.0f + p.rumbleDrive * 10.0f;
        x = std::tanh (x * drv) / std::tanh (drv * 0.65f + 0.35f);

        double lp = 0.0, bp = 0.0, hp = 0.0;
        lpf.process (static_cast<double> (x), lp, bp, hp);
        double lp2 = 0.0, bp2 = 0.0, hp2 = 0.0;
        hpf.process (lp, lp2, bp2, hp2);

        // Automatic sidechain ducking against the active kick core!
        const float duckMult = 1.0f - std::clamp (p.rumbleDuck, 0.0f, 1.0f) * std::clamp (coreEnv * 1.15f, 0.0f, 1.0f);
        return static_cast<float> (hp2) * duckMult * p.rumbleLevel * 1.45f;
    }

private:
    double sampleRate = 48000.0;
    std::vector<float> preDelayBuf;
    int preWriteIdx = 0;
    bool filled = false;
    std::vector<float> combBuf[4];
    int combIdx[4] {};
    float combLp[4] {};
    std::vector<float> apBuf[2];
    int apIdx[2] {};
    SimpleSvf lpf, hpf;
};

/**
 * Modular 4-Layer Kick Synthesizer Engine + 4x Polyphase Oversampled Drive
 * + Real-Time Frequency Telemetry Transmitter (SonicCryptKickLink).
 */
class KickForgeEngine
{
public:
    static constexpr int kWaveCaptureLen  = 512;
    static constexpr int kPitchCaptureLen = 128;

    void prepare (double sr, int maxBlockSize)
    {
        sampleRate = std::max (8000.0, sr);
        blockSize  = std::max (16, maxBlockSize);

        // Fixed 4x Polyphase IIR Oversampling for master kick drive/clipper
        oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
            2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
        oversampler->initProcessing (static_cast<size_t> (blockSize));
        oversampler->reset();

        rumbleTank.prepare (sampleRate);
        clickFilter.reset();
        tiltLowFilter.reset();
        tiltHighFilter.reset();
        tiltLowFilter.set  (180.0, 0.65, sampleRate);
        tiltHighFilter.set (2200.0, 0.65, sampleRate);

        inlineDucker.prepare (sampleRate, blockSize);
        inlineBassBuf.setSize (2, blockSize, false, true, true);
        kickWorkBuf.setSize   (2, blockSize, false, true, true);

        reset();
    }

    /** Largest block processBlock() may be called with (longer ones have to be split) */
    int getMaxBlockSize() const noexcept { return blockSize; }

    int getLatencySamples() const noexcept
    {
        return (oversampler != nullptr) ? static_cast<int> (std::lround (oversampler->getLatencyInSamples())) : 0;
    }

    void reset() noexcept
    {
        voiceActive = false;
        retrigTail  = lastVoice = 0.0f;
        sampleIndex = 0;
        corePhase   = 0.0;
        punchPhase  = 0.0;
        clickPhase1 = 0.0;
        clickPhase2 = 0.0;
        dcPrevIn[0] = dcPrevIn[1] = 0.0f;
        dcPrevOut[0] = dcPrevOut[1] = 0.0f;
        rumbleTank.reset();
        clickFilter.reset();
        inlineDucker.reset();
        if (oversampler != nullptr)
            oversampler->reset();

        waveCapturePos = kWaveCaptureLen;
        pitchCapturePos = kPitchCaptureLen;
        std::fill (waveDisplay.begin(), waveDisplay.end(), 0.0f);
        std::fill (pitchCurveDisplay.begin(), pitchCurveDisplay.end(), 50.0f);
        lastTelemetry = KickTelemetry {};
    }

    void triggerNote (int midiNote, float velocity, const KickForgeParams& p) noexcept
    {
        retrigTail  = lastVoice; // the hit that is still sounding fades out instead of being cut off
        voiceActive = true;
        sampleIndex = 0;
        noteVelocity = std::clamp (velocity, 0.08f, 1.0f);

        if (p.keytrack && midiNote >= 12 && midiNote <= 72)
            activeSubRootHz = std::clamp (440.0 * std::pow (2.0, (static_cast<double> (midiNote) - 69.0) / 12.0), 26.0, 140.0);
        else
            activeSubRootHz = std::clamp (static_cast<double> (p.subRootHz), 26.0, 140.0);

        // Exact phase-locked start!
        corePhase   = (static_cast<double> (p.phaseStartDeg) / 360.0) * kTwoPi;
        punchPhase  = 0.0;
        clickPhase1 = 0.0;
        clickPhase2 = 0.0;
        clickFilter.reset();
        rngState = 0x9E3779B9u ^ static_cast<uint32_t> (midiNote * 2654435761u);

        // Arm UI oscilloscope & pitch-curve capture
        waveCapturePos  = 0;
        pitchCapturePos = 0;
        waveCaptureStride = std::max (1, static_cast<int> ((0.35 * sampleRate) / static_cast<double> (kWaveCaptureLen)));
        pitchCaptureStride = std::max (1, static_cast<int> ((0.22 * sampleRate) / static_cast<double> (kPitchCaptureLen)));
        waveStrideCtr  = 0;
        pitchStrideCtr = 0;
    }

    void processBlock (juce::AudioBuffer<float>& buffer,
                       juce::MidiBuffer& midi,
                       const KickForgeParams& params,
                       KickLinkBus* linkBus,
                       bool manualTrigger) noexcept
    {
        const int numSamples  = buffer.getNumSamples();
        const int numChannels = std::min (2, buffer.getNumChannels());
        if (numSamples <= 0 || numChannels <= 0)
            return;

        if (kickWorkBuf.getNumSamples() < numSamples)
            kickWorkBuf.setSize (2, numSamples, false, false, true);
        if (inlineBassBuf.getNumSamples() < numSamples)
            inlineBassBuf.setSize (2, numSamples, false, false, true);

        // Snapshot incoming audio if Inline Bass Ducking is enabled
        if (params.inlineDuckEnabled)
        {
            for (int ch = 0; ch < numChannels; ++ch)
                inlineBassBuf.copyFrom (ch, 0, buffer, ch, 0, numSamples);
            if (numChannels == 1)
                inlineBassBuf.copyFrom (1, 0, buffer, 0, 0, numSamples);
        }

        kickWorkBuf.clear (0, numSamples);
        float* kL = kickWorkBuf.getWritePointer (0);
        float* kR = kickWorkBuf.getWritePointer (1);

        // Collect MIDI note-on trigger offsets in this block
        auto midiIt = midi.begin();
        const auto midiEnd = midi.end();

        if (manualTrigger)
            triggerNote (36, 1.0f, params);

        const bool anySolo = params.coreSolo || params.punchSolo || params.clickSolo || params.rumbleSolo;
        const bool coreOn   = ! params.coreMute   && (! anySolo || params.coreSolo);
        const bool punchOn  = ! params.punchMute  && (! anySolo || params.punchSolo);
        const bool clickOn  = ! params.clickMute  && (! anySolo || params.clickSolo);
        const bool rumbleOn = ! params.rumbleMute && (! anySolo || params.rumbleSolo);

        const double t1Samples   = std::max (1.0, static_cast<double> (params.pitchTime1Ms) * 0.001 * sampleRate);
        const double t2Samples   = std::max (1.0, static_cast<double> (params.pitchTime2Ms) * 0.001 * sampleRate);
        const double atkSamples  = std::max (1.0, std::max (0.15, static_cast<double> (params.coreAttackMs)) * 0.001 * sampleRate);
        const double holdSamples = std::max (0.0, static_cast<double> (params.coreHoldMs)   * 0.001 * sampleRate);
        const double decSamples  = std::max (16.0, static_cast<double> (params.coreDecayMs) * 0.001 * sampleRate);
        const double punchDecS   = std::max (12.0, static_cast<double> (params.punchDecayMs) * 0.001 * sampleRate);
        const double clickDecS   = std::max (4.0, static_cast<double> (params.clickDecayMs)  * 0.001 * sampleRate);

        const double pCurve   = std::clamp (static_cast<double> (params.pitchCurve), 0.15, 3.0);
        const double ampCurve = std::clamp (static_cast<double> (params.coreAmpCurve), 0.3, 3.0);

        clickFilter.set (std::clamp (static_cast<double> (params.clickFreqHz), 500.0, 12000.0),
                         std::clamp (static_cast<double> (params.clickQ), 0.55, 8.0),
                         sampleRate);
        rumbleTank.setCutoff (params.rumbleCutoffHz);

        const float retrigFade = static_cast<float> (std::exp (-1.0 / (0.0015 * sampleRate)));
        float blockPeakCoreEnv  = 0.0f;
        float blockPeakPunchEnv = 0.0f;
        float blockPeakClickEnv = 0.0f;
        float blockPeakTotalEnv = 0.0f;
        float blockCoreFreq     = static_cast<float> (activeSubRootHz);
        float blockPeakSample   = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            while (midiIt != midiEnd && (*midiIt).samplePosition <= i)
            {
                const auto msg = (*midiIt).getMessage();
                if (msg.isNoteOn())
                    triggerNote (msg.getNoteNumber(), msg.getFloatVelocity(), params);
                ++midiIt;
            }

            float coreSample  = 0.0f;
            float punchSample = 0.0f;
            float clickSample = 0.0f;
            float coreEnv     = 0.0f;
            float punchEnv    = 0.0f;
            float clickEnv    = 0.0f;
            double instCoreHz = activeSubRootHz;

            if (voiceActive)
            {
                const double t = static_cast<double> (sampleIndex);

                // --- LAYER 1: SUB / BODY CORE ---
                // 3-point Pitch Envelope (Start Hz -> Mid Hz -> Root Hz)
                const double startHz = std::max (activeSubRootHz, static_cast<double> (params.pitchStartHz));
                const double midHz   = std::clamp (static_cast<double> (params.pitchMidHz), activeSubRootHz, startHz);

                if (t < t1Samples)
                {
                    const double u = std::pow (t / t1Samples, pCurve);
                    // Log-frequency interpolation sounds exponentially musical
                    instCoreHz = startHz * std::pow (midHz / std::max (1.0, startHz), u);
                }
                else if (t < t1Samples + t2Samples)
                {
                    const double u = std::pow ((t - t1Samples) / t2Samples, pCurve);
                    instCoreHz = midHz * std::pow (activeSubRootHz / std::max (1.0, midHz), u);
                }
                else
                {
                    instCoreHz = activeSubRootHz;
                }

                // Core Amp Envelope (Attack -> Hold -> Shaped Decay)
                if (t < atkSamples)
                {
                    coreEnv = static_cast<float> (t / atkSamples);
                }
                else if (t < atkSamples + holdSamples)
                {
                    coreEnv = 1.0f;
                }
                else
                {
                    const double td = (t - atkSamples - holdSamples) / decSamples;
                    if (td >= 1.0)
                        coreEnv = 0.0f;
                    else
                        coreEnv = static_cast<float> (std::pow (1.0 - td, ampCurve));
                }

                // Core Oscillator waveforms
                const double s = std::sin (corePhase);
                double osc = s;
                switch (params.coreShape)
                {
                    case 1: // Warm Tri-Sine
                        osc = 0.78 * s + 0.22 * (2.0 / 3.141592653589793) * std::asin (s);
                        break;
                    case 2: // Analog Pulse-Sub (adds warm 2nd & 3rd harmonics without harsh aliasing)
                        osc = std::tanh (1.85 * s + 0.35 * std::sin (2.0 * corePhase)) / std::tanh (1.85);
                        break;
                    case 3: // Saturated Sine
                        osc = std::tanh (2.6 * s) / std::tanh (2.6);
                        break;
                    default: // Pure Sine
                        osc = s;
                        break;
                }
                corePhase += (kTwoPi * instCoreHz) / sampleRate;
                if (corePhase >= kTwoPi) corePhase -= kTwoPi;

                coreSample = static_cast<float> (osc) * coreEnv * params.coreLevel * noteVelocity;

                // --- LAYER 2: PUNCH / MID-BODY ---
                if (t < punchDecS * 3.5)
                {
                    punchEnv = static_cast<float> (std::exp (-3.5 * t / punchDecS));
                    const double pFreq = static_cast<double> (params.punchFreqHz)
                                         * std::pow (2.0, static_cast<double> (params.punchSweepOct) * static_cast<double> (punchEnv));
                    const double pRaw = std::sin (punchPhase) + 0.35 * std::sin (2.0 * punchPhase);
                    const double pDrv = 1.0 + static_cast<double> (params.punchDrive) * 5.0;
                    const double pSat = std::tanh (pRaw * pDrv) / std::tanh (pDrv);
                    punchPhase += (kTwoPi * std::min (pFreq, 0.42 * sampleRate)) / sampleRate;
                    if (punchPhase >= kTwoPi) punchPhase -= kTwoPi;

                    punchSample = static_cast<float> (pSat) * punchEnv * params.punchLevel * noteVelocity;
                }

                // --- LAYER 3: CLICK / TRANSIENT (6 Modes) ---
                if (t < clickDecS * 4.0)
                {
                    clickEnv = static_cast<float> (std::exp (-4.2 * t / clickDecS));
                    double rawClick = 0.0;
                    const double cFreq = std::clamp (static_cast<double> (params.clickFreqHz), 500.0, 0.42 * sampleRate);

                    switch (params.clickMode)
                    {
                        case 0: // Crisp Impulse
                        {
                            const double imp = (sampleIndex < 3) ? (sampleIndex == 0 ? 1.0 : -0.65) : 0.0;
                            rawClick = imp * 2.5 + nextWhiteNoise() * 0.35;
                            break;
                        }
                        case 1: // Filtered Noise
                            rawClick = nextWhiteNoise();
                            break;
                        case 2: // Analog Rim (dual inharmonic modes)
                            rawClick = 0.65 * std::sin (clickPhase1) + 0.45 * std::sin (clickPhase2);
                            clickPhase1 += (kTwoPi * cFreq * 0.45) / sampleRate;
                            clickPhase2 += (kTwoPi * cFreq * 0.79) / sampleRate;
                            break;
                        case 3: // Metallic FM
                        {
                            const double mod = std::sin (clickPhase2) * (3.2 * static_cast<double> (clickEnv));
                            rawClick = std::sin (clickPhase1 + mod);
                            clickPhase1 += (kTwoPi * cFreq * 0.62) / sampleRate;
                            clickPhase2 += (kTwoPi * cFreq * 1.47) / sampleRate;
                            break;
                        }
                        case 4: // Vinyl Snap
                            rawClick = (sampleIndex < 6 ? 1.1 : 0.0) * std::sin (clickPhase1) + nextWhiteNoise() * 0.65;
                            clickPhase1 += (kTwoPi * cFreq) / sampleRate;
                            break;
                        default: // 5: Hard Techno Tick
                            rawClick = std::tanh (3.5 * (std::sin (clickPhase1) + 0.5 * nextWhiteNoise()));
                            clickPhase1 += (kTwoPi * cFreq * 0.85) / sampleRate;
                            break;
                    }

                    double clp = 0.0, cbp = 0.0, chp = 0.0;
                    clickFilter.process (rawClick, clp, cbp, chp);
                    const double shapedClick = (params.clickMode == 2 || params.clickMode == 3)
                                                   ? (0.55 * rawClick + 0.45 * cbp)
                                                   : (0.70 * cbp + 0.30 * chp);
                    clickSample = static_cast<float> (shapedClick) * clickEnv * params.clickLevel * noteVelocity;
                }

                // Pitch curve capture for UI
                if (pitchCapturePos < kPitchCaptureLen)
                {
                    if (pitchStrideCtr == 0)
                        pitchCurveDisplay[static_cast<size_t> (pitchCapturePos++)] = static_cast<float> (instCoreHz);
                    if (++pitchStrideCtr >= pitchCaptureStride)
                        pitchStrideCtr = 0;
                }

                ++sampleIndex;
                if (t > atkSamples + holdSamples + decSamples + 64.0 && punchEnv < 1e-4f && clickEnv < 1e-4f)
                    voiceActive = false;
            }

            // Sum dry layers (Core + Punch + Click)
            float dryKick = (coreOn ? coreSample : 0.0f)
                          + (punchOn ? punchSample : 0.0f)
                          + (clickOn ? clickSample : 0.0f);
            retrigTail *= retrigFade;
            if (std::abs (retrigTail) < 1.0e-6f) retrigTail = 0.0f;
            dryKick += retrigTail;
            lastVoice = dryKick;

            // Layer 4: Industrial Rumble (fed by dryKick, auto-ducked by coreEnv!)
            float rumbleSample = rumbleTank.process (coreSample + punchSample * 0.6f, coreEnv, params);
            if (! rumbleOn)
                rumbleSample = 0.0f;

            const float monoSum = dryKick + rumbleSample;
            kL[i] = monoSum;
            kR[i] = monoSum;

            blockPeakCoreEnv  = std::max (blockPeakCoreEnv,  coreEnv);
            blockPeakPunchEnv = std::max (blockPeakPunchEnv, punchEnv);
            blockPeakClickEnv = std::max (blockPeakClickEnv, clickEnv);
            blockPeakTotalEnv = std::max (blockPeakTotalEnv, std::clamp (std::max ({ coreEnv, punchEnv * 0.85f, clickEnv * 0.65f }), 0.0f, 1.0f));
            if (i == numSamples / 2 || (voiceActive && sampleIndex < 128))
                blockCoreFreq = static_cast<float> (instCoreHz);
        }

        // --- MASTER 4x POLYPHASE OVERSAMPLED DRIVE & CLIPPER (always active for constant PDC latency) ---
        if (oversampler != nullptr)
        {
            juce::dsp::AudioBlock<float> baseBlock (kickWorkBuf.getArrayOfWritePointers(), 2, static_cast<size_t> (numSamples));
            auto osBlock = oversampler->processSamplesUp (baseBlock);
            if (params.masterDrive > 0.002f || params.masterClip > 0.002f)
            {
                const size_t osLen = osBlock.getNumSamples();
                const float drv  = 1.0f + params.masterDrive * 14.0f;
                const float clipCeil = 1.0f - params.masterClip * 0.55f;

                auto shape = [&] (float x) noexcept
                {
                    if (params.masterDrive > 0.002f)
                        x = applyDrive (x, drv, params.driveMode);
                    if (params.masterClip > 0.002f)
                    {
                        const float scaled = x / std::max (0.15f, clipCeil);
                        x = (std::abs (scaled) > 0.85f)
                                ? (std::copysign (0.85f + 0.15f * std::tanh ((std::abs (scaled) - 0.85f) * 6.0f), scaled) * clipCeil)
                                : x;
                        x /= std::max (0.45f, clipCeil);
                    }
                    return x;
                };
                const float rest = shape (0.0f); // Tube has a DC offset even in silence: it thumped at every start

                for (size_t ch = 0; ch < osBlock.getNumChannels(); ++ch)
                {
                    float* data = osBlock.getChannelPointer (ch);
                    for (size_t s = 0; s < osLen; ++s)
                        data[s] = shape (data[s]) - rest;
                }
            }
            oversampler->processSamplesDown (baseBlock);
        }

        // Tilt Tone EQ + DC Blocker + Output Gain + True-Peak Safety Ceiling (-0.1 dBFS)
        const float outGain = std::pow (10.0f, std::clamp (params.masterGainDb, -18.0f, 12.0f) / 20.0f);
        const float toneAmt = std::clamp (params.masterTone, -1.0f, 1.0f);
        // 0.9965 at 48 kHz, same corner frequency at every sample rate (otherwise 96/192 kHz lose the sub)
        const float dcR     = static_cast<float> (std::pow (0.9965, 48000.0 / sampleRate));

        for (int i = 0; i < numSamples; ++i)
        {
            float sL = kL[i];
            if (std::abs (toneAmt) > 0.005f)
            {
                double lp1, bp1, hp1, lp2, bp2, hp2;
                tiltLowFilter.process  (static_cast<double> (sL), lp1, bp1, hp1);
                tiltHighFilter.process (static_cast<double> (sL), lp2, bp2, hp2);
                sL += static_cast<float> (-toneAmt * 0.35 * lp1 + toneAmt * 0.45 * hp2);
            }

            // DC blocker
            const float dcOut = sL - dcPrevIn[0] + dcR * dcPrevOut[0];
            dcPrevIn[0]  = sL;
            dcPrevOut[0] = dcOut;

            float finalS = dcOut * outGain;
            if (! std::isfinite (finalS)) finalS = 0.0f;
            // True-peak safety soft-ceiling at 0.988 (-0.1 dBFS)
            if (std::abs (finalS) > 0.92f)
                finalS = std::copysign (0.92f + 0.068f * std::tanh ((std::abs (finalS) - 0.92f) * 8.0f), finalS);

            kL[i] = finalS;
            kR[i] = finalS;
            blockPeakSample = std::max (blockPeakSample, std::abs (finalS));

            if (waveCapturePos < kWaveCaptureLen)
            {
                if (waveStrideCtr == 0)
                    waveDisplay[static_cast<size_t> (waveCapturePos++)] = finalS;
                if (++waveStrideCtr >= waveCaptureStride)
                    waveStrideCtr = 0;
            }
        }

        // Build and publish live KickTelemetry to SonicCryptKickLink (CH 1..8)
        KickTelemetry tel {};
        tel.coreFreqHz  = blockCoreFreq;
        tel.subFreqHz   = static_cast<float> (activeSubRootHz);
        tel.punchFreqHz = params.punchFreqHz;
        tel.clickFreqHz = params.clickFreqHz;
        tel.coreEnv     = blockPeakCoreEnv;
        tel.punchEnv    = blockPeakPunchEnv;
        tel.clickEnv    = blockPeakClickEnv;
        tel.totalEnv    = blockPeakTotalEnv;
        tel.kickPeak    = blockPeakSample;
        tel.sampleRate  = static_cast<float> (sampleRate);
        tel.active      = voiceActive ? 1u : 0u;
        lastTelemetry   = tel;

        if (linkBus != nullptr)
            linkBus->publish (params.linkChannel, tel);

        // Optional Inline Bass Ducking: duck incoming audio buffer using live KickTelemetry, then sum with kick!
        if (params.inlineDuckEnabled)
        {
            FrequencyDuckerParams dp {};
            dp.enabled        = true;
            dp.amount         = 1.0f;
            dp.coreDepthDb    = params.inlineDuckDepthDb;
            dp.coreQ          = params.inlineDuckQ;
            dp.subDepthDb     = params.inlineDuckDepthDb * 0.85f;
            dp.subQ           = std::max (0.8f, params.inlineDuckQ * 0.85f);
            dp.clickDepthDb   = params.inlineDuckDepthDb * 0.45f;
            dp.clickQ         = 2.0f;
            dp.broadbandBlend = params.inlineDuckBbBlend;
            dp.attackMs       = 1.2f;
            dp.releaseMs      = params.inlineDuckRelMs;

            juce::AudioBuffer<float> bassSlice (inlineBassBuf.getArrayOfWritePointers(), 2, numSamples);
            inlineDucker.process (bassSlice, nullptr, nullptr, &tel, dp);

            for (int ch = 0; ch < numChannels; ++ch)
            {
                float* dst = buffer.getWritePointer (ch);
                const float* kickSrc = kickWorkBuf.getReadPointer (ch);
                const float* bassSrc = inlineBassBuf.getReadPointer (ch);
                for (int i = 0; i < numSamples; ++i)
                    dst[i] = kickSrc[i] + bassSrc[i];
            }
        }
        else
        {
            for (int ch = 0; ch < numChannels; ++ch)
                buffer.copyFrom (ch, 0, kickWorkBuf, ch, 0, numSamples);
        }
    }

    const KickTelemetry& getTelemetry() const noexcept { return lastTelemetry; }
    const FrequencyDuckerTelemetry& getInlineDuckTelemetry() const noexcept { return inlineDucker.getTelemetry(); }
    const std::array<float, kWaveCaptureLen>&  getWaveDisplay()  const noexcept { return waveDisplay; }
    const std::array<float, kPitchCaptureLen>& getPitchDisplay() const noexcept { return pitchCurveDisplay; }

private:
    static inline float applyDrive (float x, float drv, int mode) noexcept
    {
        switch (mode)
        {
            case 0: // Clean subtle warmth
                return std::tanh (x * (1.0f + (drv - 1.0f) * 0.18f));
            case 1: // Tube Warmth (asymmetric)
            {
                const float a = x * drv * 0.55f + 0.08f * (drv - 1.0f) * 0.05f;
                return std::tanh (a) / std::tanh (std::max (0.5f, drv * 0.45f));
            }
            case 2: // Hard Clip
                return std::clamp (x * (1.0f + (drv - 1.0f) * 0.45f), -0.95f, 0.95f);
            case 3: // Schranz Crunch (hard rectifying industrial bite)
            {
                const float g = 1.0f + (drv - 1.0f) * 0.75f;
                const float y = x * g;
                return std::tanh (y + 0.25f * y * y * (y > 0.0f ? 1.0f : -1.0f));
            }
            case 4: // Wavefold (aggressive metallic overtones)
            {
                const float g = 1.0f + (drv - 1.0f) * 0.35f;
                return std::sin (std::clamp (x * g, -4.5f, 4.5f) * 1.45f);
            }
            default:
                return std::tanh (x * drv * 0.5f);
        }
    }

    inline double nextWhiteNoise() noexcept
    {
        rngState = rngState * 1664525u + 1013904223u;
        return (static_cast<double> (rngState >> 8) / 8388608.0) - 1.0;
    }

    double sampleRate = 48000.0;
    int    blockSize  = 512;

    bool   voiceActive     = false;
    int    sampleIndex     = 0;
    float  retrigTail      = 0.0f;
    float  lastVoice       = 0.0f;
    float  noteVelocity    = 1.0f;
    double activeSubRootHz = 49.0;
    double corePhase       = 0.0;
    double punchPhase      = 0.0;
    double clickPhase1     = 0.0;
    double clickPhase2     = 0.0;
    uint32_t rngState      = 0x12345678u;

    SimpleSvf clickFilter;
    SimpleSvf tiltLowFilter;
    SimpleSvf tiltHighFilter;
    IndustrialRumbleTank rumbleTank;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;

    float dcPrevIn[2]  { 0.0f, 0.0f };
    float dcPrevOut[2] { 0.0f, 0.0f };

    juce::AudioBuffer<float> kickWorkBuf;
    juce::AudioBuffer<float> inlineBassBuf;
    FrequencyDuckerEngine inlineDucker;

    KickTelemetry lastTelemetry;

    std::array<float, kWaveCaptureLen>  waveDisplay {};
    std::array<float, kPitchCaptureLen> pitchCurveDisplay {};
    int waveCapturePos     = kWaveCaptureLen;
    int pitchCapturePos    = kPitchCaptureLen;
    int waveCaptureStride  = 32;
    int pitchCaptureStride = 64;
    int waveStrideCtr      = 0;
    int pitchStrideCtr     = 0;
};

} // namespace SonicCrypt
