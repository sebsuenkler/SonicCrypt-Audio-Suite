#pragma once

#include <JuceHeader.h>
#include "GlitchSequencer.h"
#include <array>
#include <cmath>
#include <vector>

namespace Antigravity
{

struct GlitchParameters
{
    // Sequencer & Transport
    bool  seqEnabled         = true;
    int   stepDivision       = 2;     // 0=1/4, 1=1/8, 2=1/16, 3=1/32
    int   numActiveSteps     = 16;    // 1..16
    float swingAmount        = 0.0f;  // 0.0..0.65

    // 1. Trance / Glitch Gate (Separate Attack & Release + Filter Env + Stereo Ping-Pong)
    float gateDepth          = 1.0f;
    float gateWidth          = 0.68f;
    float gateAttackMs       = 3.0f;   // 0.5..35 ms
    float gateReleaseMs      = 24.0f;  // 2..140 ms (smooth pumping Trance Gate tail!)
    float gateFilterEnv      = 0.0f;   // 0..1 classic Trance Gate resonant LP sweep
    float gateStereoPan      = 0.0f;   // 0..1 alternating ping-pong width

    // 2. Stutter
    int   stutterSubdiv      = 1;
    float stutterMix         = 1.0f;
    float stutterPitchRamp   = 0.0f;
    float stutterDecay       = 0.15f;
    float stutterWindow      = 0.08f;

    // 3. Tape Stop
    float tapeStopCurve      = 0.65f;
    float tapeMix            = 1.0f;
    float tapeSpeed          = 1.0f;
    int   tapeDirection      = 0;

    // 4. Reverse
    float reverseMix         = 1.0f;
    int   reverseLength      = 2;
    float reverseSpeed       = 1.0f;
    float reverseFade        = 0.12f;
    bool  reverseStereoSwap  = false;

    // 5. Pitch Shift
    float pitchSemitones     = 12.0f;
    float pitchFineCents     = 0.0f;
    float pitchGrainMs       = 42.0f;
    float pitchMix           = 0.85f;
    float pitchGlide         = 0.0f;

    // 6. Ring Mod
    float ringModFreq        = 220.0f;
    float ringModSweep       = 0.25f;
    int   ringModWave        = 0;
    float ringModMix         = 0.45f;
    float ringModStereo      = 4.0f;

    // 7. Bitcrusher / Decimator
    float crushBitDepth      = 8.0f;
    float crushDownsample    = 5.0f;
    float crushMix           = 0.85f;
    float crushJitter        = 0.0f;
    bool  crushGlobalOn      = false;

    // 8. Distortion (now optional ALWAYS ON — default step-triggered only!)
    int   distMode           = 0;
    float distDriveDb        = 14.0f;
    float distStepBoostDb    = 10.0f;
    float distMix            = 0.75f;
    float distAsym           = 0.18f;
    bool  distGlobalOn       = false;

    // 9. Filter & Step Wobble
    int   wobbleFilterType   = 0;
    float toneFilter         = 0.0f;
    float filterReso         = 0.90f;
    float filterWobbleDepth  = 0.75f;
    int   filterWobbleRate   = 1;
    int   filterWobbleShape  = 0;

    // 10. Comb / Micro-Delay
    float combDelayMs        = 12.0f;
    float combFeedback       = 0.65f;
    float combMix            = 0.55f;
    float combStereoSpread   = 0.18f;
    float combDamp           = 0.45f;

    // 11. Granular Synthesis Cloud
    int   granularMode       = 2;      // 0=Forward, 1=Reverse, 2=Octave Shimmer, 3=Frozen Spray
    float granularDensity    = 20.0f;
    float granularSizeMs     = 75.0f;
    float granularSpray      = 0.35f;
    float granularPitchSt    = 0.0f;
    float granularMix        = 0.75f;

    // 12. Hilbert Bode Frequency Shifter
    float freqShiftHz        = 45.0f;
    float freqShiftStereo    = 0.65f;
    float freqShiftFeedback  = 0.25f;
    float freqShiftSweep     = 0.20f;
    float freqShiftMix       = 0.55f;

    // Master
    float dryWetMix          = 1.0f;
    float outputGainDb       = 0.0f;
};

struct HilbertChannel
{
    static constexpr float kA[4] = { 0.6923878f, 0.9360654322959f, 0.9882295226860f, 0.9987488452737f };
    static constexpr float kB[4] = { 0.4021921162426f, 0.8561710882420f, 0.9722909545651f, 0.9952884791278f };

    float ax1[4] {}, ax2[4] {}, ay1[4] {}, ay2[4] {};
    float bx1[4] {}, bx2[4] {}, by1[4] {}, by2[4] {};
    float prevA = 0.0f;

    void reset() noexcept
    {
        for (int i = 0; i < 4; ++i)
        {
            ax1[i] = ax2[i] = ay1[i] = ay2[i] = 0.0f;
            bx1[i] = bx2[i] = by1[i] = by2[i] = 0.0f;
        }
        prevA = 0.0f;
    }

    void process (float x, float& outI, float& outQ) noexcept
    {
        float sigA = x;
        float sigB = x;

        for (int i = 0; i < 4; ++i)
        {
            const float cA = kA[i] * kA[i];
            const float yA = cA * (sigA + ay2[i]) - ax2[i];
            ax2[i] = ax1[i]; ax1[i] = sigA;
            ay2[i] = ay1[i]; ay1[i] = yA;
            sigA = yA;

            const float cB = kB[i] * kB[i];
            const float yB = cB * (sigB + by2[i]) - bx2[i];
            bx2[i] = bx1[i]; bx1[i] = sigB;
            by2[i] = by1[i]; by1[i] = yB;
            sigB = yB;
        }

        outI = prevA;
        prevA = sigA;
        outQ = sigB;
    }
};

struct GranularVoice
{
    bool   active      = false;
    double readPos     = 0.0;
    double speed       = 1.0;
    double ageSamples  = 0.0;
    double lifeSamples = 2000.0;
    float  panL        = 0.707f;
    float  panR        = 0.707f;
};

class GlitchDSPEngine
{
public:
    void prepare (double newSampleRate, int /*maxBlockSize*/, int numChannels)
    {
        sampleRate = (newSampleRate > 1000.0) ? newSampleRate : 44100.0;
        channels = juce::jmax (1, numChannels);

        maxBufferSamples = static_cast<int> (sampleRate * 4.0);
        captureBuffer.setSize (channels, maxBufferSamples);
        captureBuffer.clear();

        maxCombSamples = juce::jmax (256, static_cast<int> (sampleRate * 0.14));
        combBuffer.setSize (channels, maxCombSamples);
        combBuffer.clear();
        combWritePos = 0;
        combDampStateL = 0.0f;
        combDampStateR = 0.0f;

        // Fast 4 ms click-free smoothing coefficient for step effect transitions
        fxSmoothAlpha = std::exp (-1.0f / static_cast<float> (sampleRate * 0.004));

        outGainSmooth = wetSmooth = -1.0f; // take over the first values directly
        dcBlockR = static_cast<float> (1.0 - 0.005 * juce::jmin (1.0, 48000.0 / sampleRate));
        srAboveBase = static_cast<float> (juce::jmax (1.0, sampleRate / 48000.0));

        writePos = 0;
        stepStartWritePos = 0;
        lastAbsoluteStep = -1;
        tapeReadOffset = 0.0;
        stutterReadOffset = 0.0;
        pitchGrainPhase = 0.0;
        ringModPhaseL = 0.0;
        ringModPhaseR = 0.0;
        freqShiftPhaseL = 0.0;
        freqShiftPhaseR = 0.0;
        freqShiftFbL = 0.0f;
        freqShiftFbR = 0.0f;
        hilbertL.reset();
        hilbertR.reset();

        granSpawnAccum = 0.0;
        envGran = 0.0f;
        granDucking = false;
        for (auto& g : granVoices)
            g.active = false;

        gateEnvL = 1.0f;
        gateEnvR = 1.0f;
        currentStepEnvForUI.store (1.0f);

        envPitch = envRing = envFreqShift = envCrush = envDist = envFilter = envComb = 0.0f;

        downsampleCounter = 0.0f;
        heldSampleL = 0.0f;
        heldSampleR = 0.0f;
        dcX1L = dcY1L = dcX1R = dcY1R = 0.0f;
        jitterRng = 123456789u;

        juce::dsp::ProcessSpec spec;
        spec.sampleRate = sampleRate;
        spec.maximumBlockSize = 512;
        spec.numChannels = 2; // Always two filter states: mono runs L and R through separate channels

        svfFilter.prepare (spec);
        svfFilter.reset();

        toneSvf.prepare (spec);
        toneSvf.reset();

        gateFilter.prepare (spec);
        gateFilter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        gateFilter.reset();
    }

    void reset()
    {
        captureBuffer.clear();
        combBuffer.clear();
        writePos = 0;
        combWritePos = 0;
        stepStartWritePos = 0;
        lastAbsoluteStep = -1;
        tapeReadOffset = 0.0;
        stutterReadOffset = 0.0;
        pitchGrainPhase = 0.0;
        ringModPhaseL = 0.0;
        ringModPhaseR = 0.0;
        freqShiftPhaseL = 0.0;
        freqShiftPhaseR = 0.0;
        freqShiftFbL = 0.0f;
        freqShiftFbR = 0.0f;
        hilbertL.reset();
        hilbertR.reset();
        granSpawnAccum = 0.0;
        envGran = 0.0f;
        granDucking = false;
        for (auto& g : granVoices)
            g.active = false;
        gateEnvL = 1.0f;
        gateEnvR = 1.0f;
        envPitch = envRing = envFreqShift = envCrush = envDist = envFilter = envComb = 0.0f;
        combDampStateL = 0.0f;
        combDampStateR = 0.0f;
        svfFilter.reset();
        toneSvf.reset();
        gateFilter.reset();
    }

    // Makes the next sample count as the start of a new step (e.g. after a MIDI / audio retrigger)
    void forceStepStart() noexcept { lastAbsoluteStep = -1; }

    float getLastGateEnvelope() const noexcept
    {
        return currentStepEnvForUI.load (std::memory_order_relaxed);
    }

    void processSample (float& left,
                        float& right,
                        int stepIndex,
                        juce::int64 absoluteStep,
                        double stepPhase,
                        double stepDurationSamples,
                        const GlitchSequencerData& seq,
                        const GlitchParameters& params) noexcept
    {
        const float dryL = left;
        const float dryR = right;

        // 1. Detect step transition (absolute counter, so 1-step sequences and transport starts count too)
        if (absoluteStep != lastAbsoluteStep)
        {
            lastAbsoluteStep = absoluteStep;
            stepStartWritePos = writePos;
            tapeReadOffset = 0.0;
            stutterReadOffset = 0.0;
        }

        // 2. Write incoming audio into circular capture buffer
        if (maxBufferSamples > 0)
        {
            captureBuffer.setSample (0, writePos, left);
            if (channels > 1)
                captureBuffer.setSample (1, writePos, right);
        }

        const auto& step = seq.getStep (stepIndex);
        const bool seqActive = params.seqEnabled;

        float procL = left;
        float procR = right;

        // 3. Buffer Effects: Stutter / Tape Stop / Reverse / Pitch Shift / Granular Cloud
        if (maxBufferSamples > 16 && stepDurationSamples > 32.0)
        {
            const bool doStutter  = seqActive && seq.isLaneEffectivelyEnabled (EffectLane::Stutter)    && step.stutterActive.load (std::memory_order_relaxed);
            const bool doTapeStop = seqActive && seq.isLaneEffectivelyEnabled (EffectLane::TapeStop)   && step.tapeStopActive.load (std::memory_order_relaxed);
            const bool doReverse  = seqActive && seq.isLaneEffectivelyEnabled (EffectLane::Reverse)    && step.reverseActive.load (std::memory_order_relaxed);
            const bool doPitch    = seqActive && seq.isLaneEffectivelyEnabled (EffectLane::PitchShift) && step.pitchShiftActive.load (std::memory_order_relaxed);
            const bool doGranular = seqActive && seq.isLaneEffectivelyEnabled (EffectLane::Granular)   && step.granularActive.load (std::memory_order_relaxed);

            // --- LIVE-CAPTURE STUTTER (captures the FRESH first grain of this step, then loops it!) ---
            if (doStutter && params.stutterMix > 0.001f)
            {
                const int subdivMult = (1 << juce::jlimit (0, 3, params.stutterSubdiv));
                const double grainLen = juce::jmax (64.0, stepDurationSamples / static_cast<double> (subdivMult));
                const double posInStep = stepPhase * stepDurationSamples;

                // "1x Step" has no room for a live first grain, so it repeats the previous step instead
                const bool repeatPrevious = (subdivMult == 1);
                const double liveLen = repeatPrevious ? 0.0 : grainLen;

                // During the very first grain of the step, pass & capture fresh live audio (so Step 1 hits cleanly!)
                if (posInStep >= liveLen)
                {
                    const double rampSemi = static_cast<double> (params.stutterPitchRamp) * ((posInStep - liveLen) / juce::jmax (1.0, stepDurationSamples));
                    const double speed = std::pow (2.0, rampSemi / 12.0);
                    stutterReadOffset = std::fmod (stutterReadOffset + speed, grainLen);
                    if (stutterReadOffset < 0.0)
                        stutterReadOffset += grainLen;

                    // Read from the freshly captured first grain starting at stepStartWritePos!
                    const double readIdx = static_cast<double> (stepStartWritePos) - (repeatPrevious ? grainLen : 0.0) + stutterReadOffset;

                    const double normGrain = stutterReadOffset / grainLen;
                    const double fadeEdge = juce::jlimit (0.02, 0.40, static_cast<double> (params.stutterWindow));
                    float win = 1.0f;
                    if (normGrain < fadeEdge)
                        win = static_cast<float> (normGrain / fadeEdge);
                    else if (normGrain > (1.0 - fadeEdge))
                        win = static_cast<float> ((1.0 - normGrain) / fadeEdge);

                    const float decayGain = 1.0f - params.stutterDecay * static_cast<float> (stepPhase) * 0.78f;

                    const float sL = readBufferInterpolated (0, readIdx) * win * decayGain;
                    const float sR = readBufferInterpolated (channels > 1 ? 1 : 0, readIdx) * win * decayGain;

                    const float mix = clamp01 (params.stutterMix);
                    procL = procL * (1.0f - mix) + sL * mix;
                    procR = procR * (1.0f - mix) + sR * mix;
                }
            }
            // --- SEAMLESS TAPE STOP / SPIN-UP (catches live audio seamlessly at speed=1.0 -> 0.0!) ---
            else if (doTapeStop && params.tapeMix > 0.001f)
            {
                const double curve = static_cast<double> (juce::jlimit (0.1f, 1.0f, params.tapeStopCurve));
                const double effPhase = juce::jlimit (0.0, 1.0, stepPhase * static_cast<double> (params.tapeSpeed));
                double speed = 1.0;

                if (params.tapeDirection == 0)
                    speed = std::pow (juce::jmax (0.0, 1.0 - effPhase), 0.7 + curve * 2.0); // Smooth turntable brake
                else
                    speed = std::pow (effPhase, 0.6 + curve * 1.8);                        // Smooth spin-up

                // Starts right at stepStartWritePos and naturally falls behind writePos as speed < 1.0!
                const double readIdx = (params.tapeDirection == 0)
                                     ? (static_cast<double> (stepStartWritePos) + tapeReadOffset)
                                     : (static_cast<double> (stepStartWritePos) - stepDurationSamples * 0.5 + tapeReadOffset);
                tapeReadOffset += speed; // after the read position is taken, otherwise it runs ahead of the write head

                float fade = 1.0f;
                if (params.tapeDirection == 0 && effPhase > 0.88)
                    fade = static_cast<float> ((1.0 - effPhase) / 0.12);
                else if (params.tapeDirection == 1 && effPhase < 0.10)
                    fade = static_cast<float> (effPhase / 0.10);

                const float tL = readBufferInterpolated (0, readIdx) * fade;
                const float tR = readBufferInterpolated (channels > 1 ? 1 : 0, readIdx) * fade;

                const float mix = clamp01 (params.tapeMix);
                procL = procL * (1.0f - mix) + tL * mix;
                procR = procR * (1.0f - mix) + tR * mix;
            }
            // --- REVERSE GRAIN ---
            else if (doReverse && params.reverseMix > 0.001f)
            {
                static constexpr double kRevLenMult[4] = { 0.25, 0.5, 1.0, 2.0 };
                const double lenMult = kRevLenMult[juce::jlimit (0, 3, params.reverseLength)];
                const double grainSamples = juce::jmax (64.0, stepDurationSamples * lenMult);

                const double revSpeed = juce::jlimit (0.5, 2.0, static_cast<double> (params.reverseSpeed));
                const double posInGrain = std::fmod (stepPhase * stepDurationSamples * revSpeed, grainSamples);
                const double normPos = posInGrain / grainSamples;

                const double readIdx = static_cast<double> (stepStartWritePos) - 1.0 - posInGrain;

                const double fadeEdge = juce::jlimit (0.04, 0.45, static_cast<double> (params.reverseFade));
                float win = 1.0f;
                if (normPos < fadeEdge)
                    win = static_cast<float> (normPos / fadeEdge);
                else if (normPos > (1.0 - fadeEdge))
                    win = static_cast<float> ((1.0 - normPos) / fadeEdge);

                float rL = readBufferInterpolated (0, readIdx) * win;
                float rR = readBufferInterpolated (channels > 1 ? 1 : 0, readIdx) * win;

                if (params.reverseStereoSwap)
                    std::swap (rL, rR);

                const float mix = clamp01 (params.reverseMix);
                procL = procL * (1.0f - mix) + rL * mix;
                procR = procR * (1.0f - mix) + rR * mix;
            }

            // --- DUAL-GRAIN PITCH SHIFTER (with click-free 4ms envelope!) ---
            envPitch = smoothEnvelope (envPitch, doPitch ? 1.0f : 0.0f);
            if (envPitch > 0.002f && params.pitchMix > 0.001f)
            {
                const double totalSemi = static_cast<double> (params.pitchSemitones)
                                       + static_cast<double> (params.pitchFineCents) * 0.01
                                       + static_cast<double> (params.pitchGlide) * 12.0 * stepPhase;

                if (std::abs (totalSemi) > 0.02)
                {
                    const double pitchRatio = std::pow (2.0, totalSemi / 12.0);
                    const double grainSamples = juce::jlimit (128.0, sampleRate * 0.15,
                                                              static_cast<double> (params.pitchGrainMs) * 0.001 * sampleRate);
                    const double phaseInc = (1.0 - pitchRatio) / grainSamples;

                    pitchGrainPhase = std::fmod (pitchGrainPhase + phaseInc, 1.0);
                    if (pitchGrainPhase < 0.0)
                        pitchGrainPhase += 1.0;

                    const double phaseA = pitchGrainPhase;
                    const double phaseB = std::fmod (pitchGrainPhase + 0.5, 1.0);

                    const double delayA = phaseA * grainSamples;
                    const double delayB = phaseB * grainSamples;

                    const float winA = static_cast<float> (0.5 * (1.0 - std::cos (juce::MathConstants<double>::twoPi * phaseA)));
                    const float winB = static_cast<float> (0.5 * (1.0 - std::cos (juce::MathConstants<double>::twoPi * phaseB)));

                    const double readA = static_cast<double> (writePos) - delayA - 2.0;
                    const double readB = static_cast<double> (writePos) - delayB - 2.0;

                    const float pL = readBufferInterpolated (0, readA) * winA
                                   + readBufferInterpolated (0, readB) * winB;
                    const float pR = readBufferInterpolated (channels > 1 ? 1 : 0, readA) * winA
                                   + readBufferInterpolated (channels > 1 ? 1 : 0, readB) * winB;

                    const float mix = clamp01 (params.pitchMix) * envPitch;
                    procL = procL * (1.0f - mix) + pL * mix;
                    procR = procR * (1.0f - mix) + pR * mix;
                }
            }

            // --- 16-VOICE STEREO GRANULAR SYNTHESIS CLOUD (gain-normalized!) ---
            if (doGranular && params.granularMix > 0.001f)
            {
                const double spawnInterval = sampleRate / juce::jlimit (4.0, 65.0, static_cast<double> (params.granularDensity));
                granSpawnAccum += 1.0;
                if (granSpawnAccum >= spawnInterval)
                {
                    granSpawnAccum -= spawnInterval;
                    spawnGranularVoice (params);
                }
            }

            float granSumL = 0.0f;
            float granSumR = 0.0f;
            int activeGrains = 0;
            for (auto& gv : granVoices)
            {
                if (! gv.active)
                    continue;

                const double normAge = gv.ageSamples / gv.lifeSamples;
                if (normAge >= 1.0)
                {
                    gv.active = false;
                    continue;
                }

                const float env = static_cast<float> (0.5 * (1.0 - std::cos (juce::MathConstants<double>::twoPi * normAge)));
                const float gL = readBufferInterpolated (0, gv.readPos) * env;
                const float gR = readBufferInterpolated (channels > 1 ? 1 : 0, gv.readPos) * env;

                granSumL += gL * gv.panL;
                granSumR += gR * gv.panR;

                gv.readPos += gv.speed;
                gv.ageSamples += 1.0;
                ++activeGrains;
            }

            // Dry ducking starts with the first grain, holds until the step ends and is always click-free
            granDucking = doGranular && (granDucking || activeGrains > 0);
            envGran = smoothEnvelope (envGran, granDucking ? 1.0f : 0.0f);

            if ((activeGrains > 0 || envGran > 0.0005f) && params.granularMix > 0.001f)
            {
                // Constant gain from the expected overlap (a per-sample grain count would step at every grain edge)
                const float overlap = juce::jlimit (4.0f, 65.0f, params.granularDensity)
                                    * juce::jlimit (0.004f, 0.22f, params.granularSizeMs * 0.001f);
                const float normGain = 0.85f / std::sqrt (juce::jlimit (1.0f, static_cast<float> (kNumGranVoices), overlap));
                const float gMix = clamp01 (params.granularMix);
                const float dryAtten = 1.0f - gMix * 0.55f * envGran;
                procL = procL * dryAtten + granSumL * normGain * gMix;
                procR = procR * dryAtten + granSumR * normGain * gMix;
            }
        }

        // Advance circular buffer write pointer
        if (maxBufferSamples > 0)
        {
            if (++writePos >= maxBufferSamples)
                writePos = 0;
        }

        // 4. Ring Modulator Lane (click-free 4ms envelope!)
        const bool doRing = seqActive && seq.isLaneEffectivelyEnabled (EffectLane::RingMod)
                         && step.ringModActive.load (std::memory_order_relaxed);
        envRing = smoothEnvelope (envRing, doRing ? 1.0f : 0.0f);
        if (envRing > 0.002f && params.ringModMix > 0.001f)
        {
            const double sweepFactor = std::pow (2.0, static_cast<double> (params.ringModSweep) * stepPhase * 1.2);
            const double baseFreq = static_cast<double> (params.ringModFreq) * sweepFactor;
            const double freqL = juce::jlimit (20.0, sampleRate * 0.42, baseFreq);
            const double freqR = juce::jlimit (20.0, sampleRate * 0.42, baseFreq + static_cast<double> (params.ringModStereo));

            ringModPhaseL = std::fmod (ringModPhaseL + freqL / sampleRate, 1.0);
            ringModPhaseR = std::fmod (ringModPhaseR + freqR / sampleRate, 1.0);

            const float cL = evaluateWave (ringModPhaseL, params.ringModWave);
            const float cR = evaluateWave (ringModPhaseR, params.ringModWave);

            const float mix = clamp01 (params.ringModMix) * envRing;
            procL = procL * (1.0f - mix) + (procL * cL) * mix;
            procR = procR * (1.0f - mix) + (procR * cR) * mix;
        }

        // 5. Hilbert Bode Frequency Shifter Lane (click-free 4ms envelope!)
        const bool doFreqShift = seqActive && seq.isLaneEffectivelyEnabled (EffectLane::FreqShift)
                              && step.freqShiftActive.load (std::memory_order_relaxed);
        envFreqShift = smoothEnvelope (envFreqShift, doFreqShift ? 1.0f : 0.0f);
        if (envFreqShift > 0.002f && params.freqShiftMix > 0.001f)
        {
            const double sweepHz = static_cast<double> (params.freqShiftSweep) * 280.0 * stepPhase;
            const double shiftL = juce::jlimit (-1000.0, 1000.0, static_cast<double> (params.freqShiftHz) + sweepHz);
            const double stereoBlend = static_cast<double> (clamp01 (params.freqShiftStereo));
            const double shiftR = shiftL * (1.0 - 2.0 * stereoBlend);

            freqShiftPhaseL = std::fmod (freqShiftPhaseL + shiftL / sampleRate, 1.0);
            if (freqShiftPhaseL < 0.0) freqShiftPhaseL += 1.0;

            freqShiftPhaseR = std::fmod (freqShiftPhaseR + shiftR / sampleRate, 1.0);
            if (freqShiftPhaseR < 0.0) freqShiftPhaseR += 1.0;

            const float fb = juce::jlimit (0.0f, 0.80f, params.freqShiftFeedback) * envFreqShift;
            float iL = 0.0f, qL = 0.0f, iR = 0.0f, qR = 0.0f;
            hilbertL.process (std::tanh (procL + freqShiftFbL * fb), iL, qL);
            hilbertR.process (std::tanh (procR + freqShiftFbR * fb), iR, qR);

            const float cosL = static_cast<float> (std::cos (freqShiftPhaseL * juce::MathConstants<double>::twoPi));
            const float sinL = static_cast<float> (std::sin (freqShiftPhaseL * juce::MathConstants<double>::twoPi));
            const float cosR = static_cast<float> (std::cos (freqShiftPhaseR * juce::MathConstants<double>::twoPi));
            const float sinR = static_cast<float> (std::sin (freqShiftPhaseR * juce::MathConstants<double>::twoPi));

            const float fsL = iL * cosL + qL * sinL;
            const float fsR = iR * cosR + qR * sinR;

            freqShiftFbL = fsL;
            freqShiftFbR = fsR;

            const float mix = clamp01 (params.freqShiftMix) * envFreqShift;
            procL = procL * (1.0f - mix) + fsL * mix;
            procR = procR * (1.0f - mix) + fsR * mix;
        }
        else
        {
            freqShiftFbL *= 0.94f;
            freqShiftFbR *= 0.94f;
        }

        // 6. Bitcrusher & Sample-Rate Decimator Lane (click-free 4ms envelope!)
        const bool crushLaneOn = seq.isLaneEffectivelyEnabled (EffectLane::Bitcrush);
        const bool stepCrush = seqActive && crushLaneOn && step.crushActive.load (std::memory_order_relaxed);
        const bool crushActiveNow = (params.crushGlobalOn && crushLaneOn) || stepCrush;
        envCrush = smoothEnvelope (envCrush, crushActiveNow ? 1.0f : 0.0f);
        if (envCrush > 0.002f && params.crushMix > 0.001f)
        {
            float effDownsample = params.crushDownsample;
            float effBits       = params.crushBitDepth;

            if (params.crushGlobalOn && stepCrush)
            {
                effDownsample = juce::jmin (48.0f, effDownsample * 1.8f);
                effBits       = juce::jmax (3.0f, effBits - 2.0f);
            }

            if (params.crushJitter > 0.01f)
            {
                const float rnd = nextRand01();
                effDownsample = juce::jmax (1.0f, effDownsample * (1.0f + params.crushJitter * (rnd - 0.5f) * 1.2f));
            }

            effDownsample = juce::jmax (1.0f, effDownsample * srAboveBase); // same crunch at 96 / 192 kHz
            downsampleCounter += 1.0f;
            if (downsampleCounter >= effDownsample)
            {
                downsampleCounter -= effDownsample;
                const float levels = std::pow (2.0f, juce::jlimit (2.0f, 16.0f, effBits) - 1.0f);
                heldSampleL = std::round (procL * levels) / levels;
                heldSampleR = std::round (procR * levels) / levels;
            }

            const float cMix = clamp01 (params.crushMix) * envCrush;
            procL = procL * (1.0f - cMix) + heldSampleL * cMix;
            procR = procR * (1.0f - cMix) + heldSampleR * cMix;
        }

        // 7. Multi-Mode Distortion Stage (optional ALWAYS ON — default step-triggered only, click-free!)
        const bool distLaneOn    = seq.isLaneEffectivelyEnabled (EffectLane::Distortion);
        const bool stepDrive     = seqActive && distLaneOn && step.driveActive.load (std::memory_order_relaxed);
        const bool distActiveNow = distLaneOn && (params.distGlobalOn || stepDrive);
        envDist = smoothEnvelope (envDist, distActiveNow ? 1.0f : 0.0f);

        if (envDist > 0.002f && params.distMix > 0.001f)
        {
            const float totalDriveDb = params.distDriveDb + (stepDrive ? params.distStepBoostDb : 0.0f);
            const float driveGain = juce::Decibels::decibelsToGain (totalDriveDb);
            const float compGain  = 1.0f / std::pow (driveGain, 0.42f);

            float dL = distortSample (procL * driveGain, params.distMode, params.distAsym) * compGain;
            float dR = distortSample (procR * driveGain, params.distMode, params.distAsym) * compGain;

            const float dcR_coeff = dcBlockR;
            const float outDcL = dL - dcX1L + dcR_coeff * dcY1L;
            dcX1L = dL;
            dcY1L = outDcL;

            const float outDcR = dR - dcX1R + dcR_coeff * dcY1R;
            dcX1R = dR;
            dcY1R = outDcR;

            const float dMix = clamp01 (params.distMix) * envDist;
            procL = procL * (1.0f - dMix) + outDcL * dMix;
            procR = procR * (1.0f - dMix) + outDcR * dMix;
        }

        // 8. Tone Filter & Step Filter Wobble Lane (click-free blend!)
        const bool stepFilterMod = seqActive && seq.isLaneEffectivelyEnabled (EffectLane::FilterMod)
                                && step.filterModActive.load (std::memory_order_relaxed);
        envFilter = smoothEnvelope (envFilter, stepFilterMod ? 1.0f : 0.0f);

        if (envFilter > 0.002f)
        {
            if (params.wobbleFilterType == 1)
                svfFilter.setType (juce::dsp::StateVariableTPTFilterType::bandpass);
            else if (params.wobbleFilterType == 2)
                svfFilter.setType (juce::dsp::StateVariableTPTFilterType::highpass);
            else
                svfFilter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);

            static constexpr double kWobbleMult[4] = { 0.5, 1.0, 2.0, 4.0 };
            const double wPhase = std::fmod (stepPhase * kWobbleMult[juce::jlimit (0, 3, params.filterWobbleRate)], 1.0);

            float lfo = 0.0f;
            if (params.filterWobbleShape == 1)
                lfo = static_cast<float> (1.0 - wPhase);
            else if (params.filterWobbleShape == 2)
                lfo = static_cast<float> (wPhase);
            else
                lfo = static_cast<float> (std::sin (wPhase * juce::MathConstants<double>::pi));

            const float depth = juce::jlimit (0.05f, 1.0f, params.filterWobbleDepth);
            const float cutoff = 160.0f * std::pow (42.0f, lfo * depth);
            svfFilter.setCutoffFrequency (juce::jlimit (100.0f, static_cast<float> (sampleRate * 0.44), cutoff));
            svfFilter.setResonance (juce::jlimit (0.7f, 4.2f, params.filterReso + 1.1f * depth));

            const float fL = svfFilter.processSample (0, procL);
            const float fR = svfFilter.processSample (1, procR);
            procL = procL * (1.0f - envFilter) + fL * envFilter;
            procR = procR * (1.0f - envFilter) + fR * envFilter;
        }

        // DJ tone filter: own filter state and always active, also on wobble steps
        if (std::abs (params.toneFilter) > 0.02f)
        {
            if (params.toneFilter < 0.0f)
            {
                toneSvf.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
                const float norm = 1.0f + params.toneFilter;
                const float cutoff = 180.0f * std::pow (100.0f, norm);
                toneSvf.setCutoffFrequency (juce::jlimit (80.0f, static_cast<float> (sampleRate * 0.45), cutoff));
                toneSvf.setResonance (juce::jlimit (0.5f, 3.2f, params.filterReso));
                procL = toneSvf.processSample (0, procL);
                procR = toneSvf.processSample (1, procR);
            }
            else
            {
                toneSvf.setType (juce::dsp::StateVariableTPTFilterType::highpass);
                const float norm = params.toneFilter;
                const float cutoff = 30.0f * std::pow (150.0f, norm);
                toneSvf.setCutoffFrequency (juce::jlimit (20.0f, static_cast<float> (sampleRate * 0.45), cutoff));
                toneSvf.setResonance (juce::jlimit (0.5f, 3.2f, params.filterReso));
                procL = toneSvf.processSample (0, procL);
                procR = toneSvf.processSample (1, procR);
            }
        }

        // 9. Metallic Comb Resonator / Micro-Delay Lane (click-free tail!)
        if (maxCombSamples > 16)
        {
            const bool stepComb = seqActive && seq.isLaneEffectivelyEnabled (EffectLane::CombDelay)
                               && step.combDelayActive.load (std::memory_order_relaxed);
            envComb = smoothEnvelope (envComb, stepComb ? 1.0f : 0.0f);

            const double delaySamplesL = juce::jlimit (16.0, static_cast<double> (maxCombSamples - 4),
                                                       params.combDelayMs * 0.001 * sampleRate);
            const double spreadMult = 1.0 + static_cast<double> (juce::jlimit (0.0f, 0.5f, params.combStereoSpread));
            const double delaySamplesR = juce::jlimit (16.0, static_cast<double> (maxCombSamples - 4),
                                                       delaySamplesL * spreadMult);

            float delayedL = readCombInterpolated (0, static_cast<double> (combWritePos) - delaySamplesL);
            float delayedR = readCombInterpolated (channels > 1 ? 1 : 0, static_cast<double> (combWritePos) - delaySamplesR);

            const float damp = juce::jlimit (0.0f, 0.90f, params.combDamp);
            combDampStateL = delayedL * (1.0f - damp) + combDampStateL * damp;
            combDampStateR = delayedR * (1.0f - damp) + combDampStateR * damp;
            delayedL = combDampStateL;
            delayedR = combDampStateR;

            const float fb = stepComb ? juce::jlimit (0.0f, 0.88f, params.combFeedback) : 0.35f;
            const float inFeed = envComb;

            combBuffer.setSample (0, combWritePos, std::tanh (procL * inFeed + delayedL * fb));
            if (channels > 1)
                combBuffer.setSample (1, combWritePos, std::tanh (procR * inFeed + delayedR * fb));

            if (++combWritePos >= maxCombSamples)
                combWritePos = 0;

            if (params.combMix > 0.001f)
            {
                const float cMix = clamp01 (params.combMix) * (0.35f + 0.65f * envComb);
                procL = procL * (1.0f - envComb * cMix * 0.35f) + delayedL * cMix * 0.72f;
                procR = procR * (1.0f - envComb * cMix * 0.35f) + delayedR * cMix * 0.72f;
            }
        }

        // 10. True Trance Gate & Glitch Sub-Chopper (Separate Attack/Release + Synced LP Filter Env!)
        float targetGateL = 1.0f;
        float targetGateR = 1.0f;
        const bool gateLaneActive = seqActive && seq.isLaneEffectivelyEnabled (EffectLane::Gate) && params.gateDepth > 0.001f;

        if (gateLaneActive)
        {
            const bool gateOpen   = step.gateActive.load (std::memory_order_relaxed);
            const float stepLevel = clamp01 (step.gateLevel.load (std::memory_order_relaxed));
            const int subdiv      = juce::jlimit (1, 4, step.gateSubdiv.load (std::memory_order_relaxed));

            const double scaledPhase = stepPhase * static_cast<double> (subdiv);
            const int subIndex = static_cast<int> (scaledPhase);
            const double subPhase = scaledPhase - static_cast<double> (subIndex);
            const double width = juce::jmax (0.04, static_cast<double> (params.gateWidth));
            const bool pulseOpen = gateOpen && (subPhase < width);

            const float rawGate = pulseOpen ? stepLevel : 0.0f;
            const float baseGate = (1.0f - params.gateDepth) + params.gateDepth * rawGate;

            const bool panLeft = ((stepIndex + subIndex) % 2) == 0;
            const float panAmt = channels > 1 ? clamp01 (params.gateStereoPan) : 0.0f; // nothing to pan on a mono track
            targetGateL = baseGate * (panLeft ? 1.0f : (1.0f - panAmt * 0.80f));
            targetGateR = baseGate * (panLeft ? (1.0f - panAmt * 0.80f) : 1.0f);
        }

        // Separate Attack & Release smoothing for classic pumping Trance Gate envelope!
        const float atkSec = juce::jmax (0.0004f, params.gateAttackMs * 0.001f);
        const float relSec = juce::jmax (0.0015f, params.gateReleaseMs * 0.001f);
        const float atkAlpha = std::exp (-1.0f / static_cast<float> (sampleRate * atkSec));
        const float relAlpha = std::exp (-1.0f / static_cast<float> (sampleRate * relSec));

        gateEnvL = (targetGateL > gateEnvL ? atkAlpha : relAlpha) * gateEnvL
                 + (1.0f - (targetGateL > gateEnvL ? atkAlpha : relAlpha)) * targetGateL;
        gateEnvR = (targetGateR > gateEnvR ? atkAlpha : relAlpha) * gateEnvR
                 + (1.0f - (targetGateR > gateEnvR ? atkAlpha : relAlpha)) * targetGateR;

        const float avgGateEnv = 0.5f * (gateEnvL + gateEnvR);
        currentStepEnvForUI.store (avgGateEnv, std::memory_order_relaxed);

        // Optional Trance Gate Filter Envelope (classic Access Virus / JP-8000 sweeping pad gate!)
        if (gateLaneActive && params.gateFilterEnv > 0.01f)
        {
            const float fAmt = clamp01 (params.gateFilterEnv);
            const float minCut = 260.0f;
            const float maxCut = 16500.0f;
            const float envCut = minCut * std::pow (maxCut / minCut, avgGateEnv);
            const float cutoff = maxCut * (1.0f - fAmt) + envCut * fAmt;
            gateFilter.setCutoffFrequency (juce::jlimit (150.0f, static_cast<float> (sampleRate * 0.45), cutoff));
            gateFilter.setResonance (0.707f + fAmt * 1.45f);
            procL = gateFilter.processSample (0, procL);
            procR = gateFilter.processSample (1, procR);
        }

        procL *= gateEnvL;
        procR *= gateEnvR;

        // 11. Master Output Gain, Soft Safety Limiter & Dry/Wet Mix
        const float outGainT = juce::Decibels::decibelsToGain (params.outputGainDb);
        const float wetT     = clamp01 (params.dryWetMix);
        outGainSmooth = outGainSmooth < 0.0f ? outGainT : smoothEnvelope (outGainSmooth, outGainT);
        wetSmooth     = wetSmooth     < 0.0f ? wetT     : smoothEnvelope (wetSmooth, wetT);
        const float outGain = outGainSmooth;
        const float wet     = wetSmooth;
        procL = softLimit (procL * outGain);
        procR = softLimit (procR * outGain);

        left  = dryL * (1.0f - wet) + procL * wet;
        right = dryR * (1.0f - wet) + procR * wet;
    }

private:
    static float clamp01 (float v) noexcept { return juce::jlimit (0.0f, 1.0f, v); }

    float smoothEnvelope (float current, float target) const noexcept
    {
        return fxSmoothAlpha * current + (1.0f - fxSmoothAlpha) * target;
    }

    // Transparent musical soft ceiling above 0.85 so stacked effects never harshly clip
    static float softLimit (float x) noexcept
    {
        const float ax = std::abs (x);
        if (ax <= 0.85f)
            return x;
        const float excess = (ax - 0.85f) / 0.15f;
        const float limited = 0.85f + 0.15f * std::tanh (excess);
        return (x >= 0.0f) ? limited : -limited;
    }

    float nextRand01() noexcept
    {
        jitterRng = jitterRng * 1664525u + 1013904223u;
        return static_cast<float> ((jitterRng >> 8) & 0xFFFFu) / 65535.0f;
    }

    void spawnGranularVoice (const GlitchParameters& params) noexcept
    {
        GranularVoice* target = &granVoices[0];
        double oldestAge = -1.0;
        for (auto& v : granVoices)
        {
            if (! v.active)
            {
                target = &v;
                break;
            }
            if (v.ageSamples > oldestAge)
            {
                oldestAge = v.ageSamples;
                target = &v;
            }
        }

        const double grainSizeSamples = juce::jlimit (256.0, sampleRate * 0.22,
                                                      static_cast<double> (params.granularSizeMs) * 0.001 * sampleRate);
        // Tighter, more musical spray range (0..380 ms) so clouds stay locked to the current musical phrase!
        const double maxSpraySamples  = sampleRate * 0.38 * static_cast<double> (clamp01 (params.granularSpray));
        const double sprayOffset      = nextRand01() * maxSpraySamples;

        double semi = static_cast<double> (params.granularPitchSt);
        bool reverseGrain = false;

        if (params.granularMode == 1)
        {
            reverseGrain = (nextRand01() < 0.70f);
        }
        else if (params.granularMode == 2) // Musical Octave & Fifth Shimmer
        {
            const float r = nextRand01();
            if (r > 0.62f) semi += 12.0;
            else if (r > 0.42f) semi += 7.0;
            else if (r > 0.28f) semi += 24.0;
        }

        const double speedMag = std::pow (2.0, semi / 12.0);
        const double signedSpeed = reverseGrain ? -speedMag : speedMag;

        const double safetyBackoff = grainSizeSamples * juce::jmax (1.0, speedMag) + 64.0;
        const double anchorPos = (params.granularMode == 3)
                               ? static_cast<double> (stepStartWritePos)
                               : static_cast<double> (writePos);

        target->active      = true;
        target->ageSamples  = 0.0;
        target->lifeSamples = grainSizeSamples * (0.85 + 0.30 * nextRand01());
        target->speed       = signedSpeed;
        target->readPos     = anchorPos - safetyBackoff - sprayOffset;

        const float pan = 0.15f + 0.70f * nextRand01();
        target->panL = std::cos (pan * juce::MathConstants<float>::halfPi);
        target->panR = std::sin (pan * juce::MathConstants<float>::halfPi);
    }

    static float evaluateWave (double phase, int waveType) noexcept
    {
        switch (waveType)
        {
            case 1: return static_cast<float> (1.0 - 4.0 * std::abs (std::fmod (phase + 0.25, 1.0) - 0.5));
            case 2: return (phase < 0.5) ? 1.0f : -1.0f;
            case 3: return static_cast<float> (2.0 * phase - 1.0);
            default: return static_cast<float> (std::sin (phase * juce::MathConstants<double>::twoPi));
        }
    }

    float readBufferInterpolated (int channel, double readPos) const noexcept
    {
        if (maxBufferSamples <= 0)
            return 0.0f;

        double wrapped = std::fmod (readPos, static_cast<double> (maxBufferSamples));
        if (wrapped < 0.0)
            wrapped += static_cast<double> (maxBufferSamples);
        if (! (wrapped < static_cast<double> (maxBufferSamples)))
            wrapped = 0.0; // a tiny negative position rounds up to the full length, one past the end

        const int idx0 = static_cast<int> (wrapped);
        const int idx1 = (idx0 + 1) % maxBufferSamples;
        const float frac = static_cast<float> (wrapped - static_cast<double> (idx0));

        const float s0 = captureBuffer.getSample (channel, idx0);
        const float s1 = captureBuffer.getSample (channel, idx1);
        return s0 + frac * (s1 - s0);
    }

    float readCombInterpolated (int channel, double readPos) const noexcept
    {
        if (maxCombSamples <= 0)
            return 0.0f;

        double wrapped = std::fmod (readPos, static_cast<double> (maxCombSamples));
        if (wrapped < 0.0)
            wrapped += static_cast<double> (maxCombSamples);
        if (! (wrapped < static_cast<double> (maxCombSamples)))
            wrapped = 0.0; // a tiny negative position rounds up to the full length, one past the end

        const int idx0 = static_cast<int> (wrapped);
        const int idx1 = (idx0 + 1) % maxCombSamples;
        const float frac = static_cast<float> (wrapped - static_cast<double> (idx0));

        const float s0 = combBuffer.getSample (channel, idx0);
        const float s1 = combBuffer.getSample (channel, idx1);
        return s0 + frac * (s1 - s0);
    }

    static float distortSample (float x, int mode, float asym) noexcept
    {
        const float bias = asym * 0.40f;
        switch (mode)
        {
            case 0: return std::tanh (x + bias * x * x / (1.0f + x * x)) - bias * 0.25f;
            case 1: return juce::jlimit (-0.90f, 0.90f, (x + bias * 0.22f) * 1.2f);
            case 2: return std::tanh (std::sin ((x + bias * 0.45f) * 1.5f) * 1.35f);
            case 3: return std::tanh ((std::abs (x) * (1.20f + bias) - 0.35f * x) * 1.4f);
            default: return std::tanh (x);
        }
    }

    double sampleRate = 44100.0;
    int channels = 2;
    int maxBufferSamples = 0;
    int maxCombSamples = 0;
    juce::AudioBuffer<float> captureBuffer;
    juce::AudioBuffer<float> combBuffer;

    int writePos = 0;
    int combWritePos = 0;
    int stepStartWritePos = 0;
    juce::int64 lastAbsoluteStep = -1;
    double tapeReadOffset = 0.0;
    double stutterReadOffset = 0.0;
    double pitchGrainPhase = 0.0;
    double ringModPhaseL = 0.0;
    double ringModPhaseR = 0.0;
    double freqShiftPhaseL = 0.0;
    double freqShiftPhaseR = 0.0;
    float  freqShiftFbL = 0.0f;
    float  freqShiftFbR = 0.0f;
    HilbertChannel hilbertL, hilbertR;

    static constexpr int kNumGranVoices = 16;
    std::array<GranularVoice, kNumGranVoices> granVoices {};
    double granSpawnAccum = 0.0;
    float envGran = 0.0f;
    bool granDucking = false;

    float fxSmoothAlpha = 0.99f;
    float outGainSmooth = -1.0f, wetSmooth = -1.0f;
    float dcBlockR = 0.995f, srAboveBase = 1.0f;
    float envPitch = 0.0f, envRing = 0.0f, envFreqShift = 0.0f;
    float envCrush = 0.0f, envDist = 0.0f, envFilter = 0.0f, envComb = 0.0f;

    float gateEnvL = 1.0f;
    float gateEnvR = 1.0f;
    float combDampStateL = 0.0f;
    float combDampStateR = 0.0f;
    std::atomic<float> currentStepEnvForUI { 1.0f };

    float downsampleCounter = 0.0f;
    float heldSampleL = 0.0f;
    float heldSampleR = 0.0f;
    float dcX1L = 0.0f, dcY1L = 0.0f, dcX1R = 0.0f, dcY1R = 0.0f;
    uint32_t jitterRng = 123456789u;

    juce::dsp::StateVariableTPTFilter<float> svfFilter;
    juce::dsp::StateVariableTPTFilter<float> toneSvf;
    juce::dsp::StateVariableTPTFilter<float> gateFilter;
};

} // namespace Antigravity
