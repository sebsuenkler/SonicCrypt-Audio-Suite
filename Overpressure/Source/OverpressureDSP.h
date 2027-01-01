#pragma once

#include <bit>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace Overpressure
{

static constexpr int kNumBands = 4;
static constexpr int kNumAlgos = 20;

enum DistortionAlgo : int
{
    kTubeTriode = 0,
    kAnalogTape,
    kSoftSaturate,
    kWarmConsole,
    kAsymmetricValve,
    kDiodeClip,
    kHardClip,
    kTransistorFuzz,
    kScreamingOD,
    kIndustrialBurn,
    kSchranzGrind,
    kWavefolder,
    kSineFold,
    kRectifyOctave,
    kPhaseDistort,
    kBrokenAmp,
    kChaosShaper,
    kBitcrusher,
    kRateCrush,
    kHarmonicExciter
};

inline const juce::StringArray& getAlgoNames()
{
    static const juce::StringArray names {
        "Tube Triode",
        "Analog Tape",
        "Soft Saturate",
        "Warm Console",
        "Asymmetric Valve",
        "Diode Clip",
        "Hard Clip",
        "Transistor Fuzz",
        "Screaming OD",
        "Industrial Burn",
        "Schranz Grind",
        "Wavefolder",
        "Sine Fold",
        "Rectify Octave",
        "Phase Distort",
        "Broken Amp",
        "Chaos Shaper",
        "Bitcrusher",
        "Rate Crush",
        "Harmonic Exciter"
    };
    return names;
}

inline const char* getBandName (int b) noexcept
{
    static constexpr const char* kNames[kNumBands] = { "LOWS", "LOW-MIDS", "MIDS", "HIGHS" };
    return kNames[juce::jlimit (0, kNumBands - 1, b)];
}

inline float sanitizeSample (float x) noexcept
{
    if (! std::isfinite (x)) return 0.0f;
    if (std::abs (x) < 1.0e-20f) return 0.0f;
    return juce::jlimit (-16.0f, 16.0f, x);
}

//==============================================================================
// Single-Channel DC Blocker (5 Hz 1-pole HPF, zero-alloc)
//==============================================================================
struct DcBlocker
{
    float x1 = 0.0f, y1 = 0.0f, coeff = 0.9993f;
    void prepare (double sr) noexcept
    {
        coeff = static_cast<float> (std::exp (-2.0 * juce::MathConstants<double>::pi * 12.0 / std::max (8000.0, sr)));
        reset();
    }
    void reset() noexcept { x1 = y1 = 0.0f; }
    inline float process (float x) noexcept
    {
        const float y = x - x1 + coeff * y1;
        x1 = x;
        y1 = sanitizeSample (y);
        return y1;
    }
};

//==============================================================================
// Simple Smooth Tilt Tone Filter (pre/post band tonal balance, -1 = dark, +1 = bright)
//==============================================================================
struct BandTiltFilter
{
    float lp = 0.0f;
    float alpha = 0.1f;

    void prepare (double sr, float pivotHz) noexcept
    {
        const double w = 2.0 * juce::MathConstants<double>::pi * static_cast<double> (pivotHz) / std::max (8000.0, sr);
        alpha = static_cast<float> (juce::jlimit (0.001, 0.95, w / (1.0 + w)));
        lp = 0.0f;
    }
    void reset() noexcept { lp = 0.0f; }
    inline float process (float x, float tilt) noexcept
    {
        lp += alpha * (x - lp);
        const float hp = x - lp;
        const float lowGain  = std::pow (10.0f, (-tilt * 6.0f) * 0.05f);
        const float highGain = std::pow (10.0f, ( tilt * 6.0f) * 0.05f);
        return lp * lowGain + hp * highGain;
    }
};

//==============================================================================
// Per-Band Distortion Shaper (All 20 Clean-Room Algorithms + Analytical Gain Comp)
//==============================================================================
struct BandShaper
{
    DcBlocker dc[2];
    BandTiltFilter tone[2];
    float holdSample[2] = { 0.0f, 0.0f };
    float holdCounter[2] = { 0.0f, 0.0f };
    float prevIn[2] = { 0.0f, 0.0f };
    double sampleRate = 48000.0;

    void prepare (double sr, float pivotHz) noexcept
    {
        sampleRate = std::max (8000.0, sr);
        for (int c = 0; c < 2; ++c)
        {
            dc[c].prepare (sampleRate);
            tone[c].prepare (sampleRate, pivotHz);
            holdSample[c] = 0.0f;
            holdCounter[c] = 0.0f;
            prevIn[c] = 0.0f;
        }
    }

    void reset() noexcept
    {
        for (int c = 0; c < 2; ++c)
        {
            dc[c].reset();
            tone[c].reset();
            holdSample[c] = 0.0f;
            holdCounter[c] = 0.0f;
            prevIn[c] = 0.0f;
        }
    }

    inline float shapeSample (float x, int ch, int algo, float drive01, float crush01) noexcept
    {
        const float d = juce::jlimit (0.0f, 1.0f, drive01);
        const float c = juce::jlimit (0.0f, 1.0f, crush01);
        if (d < 1.0e-4f && c < 1.0e-4f)
            return x;

        const float preGain = 1.0f + d * (10.0f + c * 14.0f);
        const float in = x * preGain;
        float y = in;

        switch (algo)
        {
            case kTubeTriode:
            {
                const float bias = 0.12f + 0.28f * c;
                const float shifted = in + bias * d;
                y = (shifted >= 0.0f) ? std::tanh (shifted * 1.15f)
                                      : std::tanh (shifted * 0.78f) * 1.05f;
                y -= std::tanh (bias * d * 1.15f);
                break;
            }
            case kAnalogTape:
            {
                const float hyst = 0.15f * c * prevIn[ch];
                const float v = in * 0.85f + hyst;
                y = v / (1.0f + std::abs (v) * (0.65f + 0.55f * c));
                y = std::tanh (y * 1.35f);
                break;
            }
            case kSoftSaturate:
            {
                y = std::tanh (in * (0.9f + 0.6f * c));
                break;
            }
            case kWarmConsole:
            {
                const float v = juce::jlimit (-2.5f, 2.5f, in * 0.65f);
                y = v - (0.14f + 0.14f * c) * v * v * v + 0.06f * c * v * v;
                y = std::tanh (y);
                break;
            }
            case kAsymmetricValve:
            {
                const float kPos = 1.6f + 2.2f * c;
                const float kNeg = 0.75f + 0.5f * c;
                y = (in >= 0.0f) ? (1.0f - std::exp (-in * kPos))
                                 : (-1.0f + std::exp (in * kNeg));
                break;
            }
            case kDiodeClip:
            {
                const float thresh = 0.55f - 0.35f * c;
                const float ax = std::abs (in);
                const float sgn = in >= 0.0f ? 1.0f : -1.0f;
                if (ax <= thresh) y = in;
                else y = sgn * (thresh + std::tanh ((ax - thresh) * 3.5f) * (1.0f - thresh));
                break;
            }
            case kHardClip:
            {
                const float ceil = 0.95f - 0.55f * c;
                y = juce::jlimit (-ceil, ceil, in) / std::max (0.25f, ceil);
                break;
            }
            case kTransistorFuzz:
            {
                const float k = 2.5f + 8.0f * c;
                y = std::tanh (in * k) * 0.75f + juce::jlimit (-0.85f, 0.85f, in * 1.8f) * 0.35f;
                break;
            }
            case kScreamingOD:
            {
                const float s = in + 0.35f * c * std::sin (in * 2.2f);
                y = (2.0f / juce::MathConstants<float>::pi) * std::atan (s * (1.8f + 3.0f * c));
                break;
            }
            case kIndustrialBurn:
            {
                const float v = in * (1.2f + 1.8f * c);
                const float f = std::sin (juce::jlimit (-6.0f, 6.0f, v));
                y = std::tanh (v * 0.75f + f * (0.45f + 0.45f * c));
                break;
            }
            case kSchranzGrind:
            {
                const float g = 1.6f + 2.8f * c;
                const float bias = 0.25f * c;
                const float clipped = juce::jlimit (-0.75f, 0.75f, (in + bias) * g)
                                    - juce::jlimit (-0.75f, 0.75f, bias * g);
                const float edge = std::tanh ((in - prevIn[ch]) * (2.0f + 5.0f * c));
                y = juce::jlimit (-1.0f, 1.0f, clipped * 1.15f + edge * (0.28f + 0.25f * c));
                break;
            }
            case kWavefolder:
            {
                float v = in * (0.75f + 1.65f * c);
                for (int k = 0; k < 3; ++k)
                {
                    if (v > 1.0f)  v = 2.0f - v;
                    if (v < -1.0f) v = -2.0f - v;
                }
                y = std::tanh (v * 1.2f);
                break;
            }
            case kSineFold:
            {
                const float gain = 1.2f + 3.6f * c;
                y = std::sin (juce::jlimit (-9.0f, 9.0f, in * gain));
                break;
            }
            case kRectifyOctave:
            {
                const float rect = std::abs (std::tanh (in)) * 1.35f;
                y = juce::jlimit (-1.0f, 1.0f, rect * (0.5f + 0.5f * c) + std::tanh (in) * (0.5f - 0.25f * c));
                break;
            }
            case kPhaseDistort:
            {
                const float ph = in * (1.0f + 2.5f * c);
                y = std::tanh (in + std::sin (ph * 3.14159f) * (0.35f + 0.55f * c));
                break;
            }
            case kBrokenAmp:
            {
                const float gate = 0.03f + 0.14f * c;
                const float ax = std::abs (in);
                if (ax < gate) y = 0.0f;
                else
                {
                    const float sgn = in >= 0.0f ? 1.0f : -1.0f;
                    y = sgn * std::tanh ((ax - gate) * (2.5f + 4.0f * c));
                }
                break;
            }
            case kChaosShaper:
            {
                const float v = std::tanh (in * (1.1f + 2.4f * c));
                const float cheb3 = 4.0f * v * v * v - 3.0f * v;
                const float cheb5 = 16.0f * v * v * v * v * v - 20.0f * v * v * v + 5.0f * v;
                y = std::tanh (v * 0.65f + cheb3 * 0.35f + cheb5 * (0.25f * c));
                break;
            }
            case kBitcrusher:
            {
                const float bits = juce::jlimit (2.0f, 16.0f, 14.0f - d * 9.5f - c * 2.5f);
                const float steps = std::pow (2.0f, bits);
                const float lim = std::tanh (x * (1.0f + d * 2.5f));
                y = std::round (lim * steps) / steps;
                break;
            }
            case kRateCrush:
            {
                // Scale step by oversampling factor (sampleRate / 48000) so character stays consistent at 4x/8x!
                const float osScale = static_cast<float> (sampleRate / 48000.0);
                const float holdPeriod = (1.0f + (d * 18.0f + c * 32.0f)) * osScale;
                holdCounter[ch] += 1.0f;
                if (holdCounter[ch] >= holdPeriod)
                {
                    holdCounter[ch] -= holdPeriod;
                    holdSample[ch] = std::tanh (x * (1.0f + d * 3.0f));
                }
                y = holdSample[ch];
                break;
            }
            case kHarmonicExciter:
            default:
            {
                const float v = std::tanh (x * (1.0f + d * 4.5f));
                const float even = v * v - 0.25f * v * v * v * v;
                const float odd  = v * v * v;
                y = std::tanh (x + (even * 0.55f + odd * (0.45f + 0.55f * c)) * (0.5f + d));
                break;
            }
        }

        prevIn[ch] = x;

        // Analytical drive gain compensation so cranking Drive keeps perceived loudness controlled!
        const float comp = 1.0f / std::pow (preGain, 0.42f);
        y = dc[ch].process (y * (0.85f + 0.45f * comp));
        return sanitizeSample (y);
    }
};

//==============================================================================
// 4-Band Phase-Coherent Linkwitz-Riley LR4 Crossover
// Flat 0 dB summation guaranteed by complementary All-Pass phase matching!
//==============================================================================
struct FourBandLR4Crossover
{
    // Main split at f2: LowHalf (LP@f2) + HighHalf (HP@f2)
    juce::dsp::LinkwitzRileyFilter<float> lpMid, hpMid;
    // Sub-split LowHalf at f1: Band0 (LP@f1) + Band1 (HP@f1), match HighHalf with AP@f1
    juce::dsp::LinkwitzRileyFilter<float> lpLow, hpLow, apLowOnHigh;
    // Sub-split HighHalf at f3: Band2 (LP@f3) + Band3 (HP@f3), match Band0 & Band1 with AP@f3
    juce::dsp::LinkwitzRileyFilter<float> lpHigh, hpHigh, apHighOnB0, apHighOnB1;

    float f1 = 120.0f, f2 = 650.0f, f3 = 3500.0f;
    double sr = 48000.0;

    void prepare (double sampleRate, int maxBlockSize)
    {
        sr = std::max (8000.0, sampleRate);
        juce::dsp::ProcessSpec spec { sr, static_cast<juce::uint32> (std::max (64, maxBlockSize)), 2 };
        auto init = [&] (auto& flt, juce::dsp::LinkwitzRileyFilterType type, float freq)
        {
            flt.prepare (spec);
            flt.setType (type);
            flt.setCutoffFrequency (freq);
        };
        init (lpMid,       juce::dsp::LinkwitzRileyFilterType::lowpass,  f2);
        init (hpMid,       juce::dsp::LinkwitzRileyFilterType::highpass, f2);
        init (lpLow,       juce::dsp::LinkwitzRileyFilterType::lowpass,  f1);
        init (hpLow,       juce::dsp::LinkwitzRileyFilterType::highpass, f1);
        init (apLowOnHigh, juce::dsp::LinkwitzRileyFilterType::allpass,  f1);
        init (lpHigh,      juce::dsp::LinkwitzRileyFilterType::lowpass,  f3);
        init (hpHigh,      juce::dsp::LinkwitzRileyFilterType::highpass, f3);
        init (apHighOnB0,  juce::dsp::LinkwitzRileyFilterType::allpass,  f3);
        init (apHighOnB1,  juce::dsp::LinkwitzRileyFilterType::allpass,  f3);
    }

    void reset() noexcept
    {
        lpMid.reset(); hpMid.reset();
        lpLow.reset(); hpLow.reset(); apLowOnHigh.reset();
        lpHigh.reset(); hpHigh.reset(); apHighOnB0.reset(); apHighOnB1.reset();
    }

    void setCutoffs (float lowHz, float midHz, float highHz) noexcept
    {
        const float maxF = static_cast<float> (sr * 0.42);
        const float c1 = juce::jlimit (35.0f, std::min (600.0f, maxF), lowHz);
        const float c2 = juce::jlimit (c1 + 40.0f, std::min (4000.0f, maxF), midHz);
        const float c3 = juce::jlimit (c2 + 120.0f, std::min (15000.0f, maxF), highHz);
        if (std::abs (c1 - f1) > 0.25f)
        {
            f1 = c1;
            lpLow.setCutoffFrequency (f1);
            hpLow.setCutoffFrequency (f1);
            apLowOnHigh.setCutoffFrequency (f1);
        }
        if (std::abs (c2 - f2) > 0.25f)
        {
            f2 = c2;
            lpMid.setCutoffFrequency (f2);
            hpMid.setCutoffFrequency (f2);
        }
        if (std::abs (c3 - f3) > 0.5f)
        {
            f3 = c3;
            lpHigh.setCutoffFrequency (f3);
            hpHigh.setCutoffFrequency (f3);
            apHighOnB0.setCutoffFrequency (f3);
            apHighOnB1.setCutoffFrequency (f3);
        }
    }

    inline void splitSample (int ch, float in, float& b0, float& b1, float& b2, float& b3) noexcept
    {
        const float lowHalf  = lpMid.processSample (ch, in);
        const float highHalf = apLowOnHigh.processSample (ch, hpMid.processSample (ch, in));

        b0 = apHighOnB0.processSample (ch, lpLow.processSample (ch, lowHalf));
        b1 = apHighOnB1.processSample (ch, hpLow.processSample (ch, lowHalf));
        b2 = lpHigh.processSample (ch, highHalf);
        b3 = hpHigh.processSample (ch, highHalf);
    }
};

//==============================================================================
// 5-Module Integrated Drum Rack: Exciter, 6-Band EQ, Transient, Glue Comp, Clip+Limit
//==============================================================================
struct RackParams
{
    // Module 1: Harmonic Exciter
    bool  excOn    = false;
    bool  excPre   = true;
    float excDrive = 0.35f;
    float excFreq  = 2800.0f;
    float excMix   = 0.35f;

    // Module 2: 6-Band Parametric EQ
    bool  eqOn     = false;
    float eqHpfHz  = 28.0f;
    float eqLowDb  = 0.0f;   // 80 Hz shelf
    float eqLoMidDb= 0.0f;   // 280 Hz bell
    float eqMidDb  = 0.0f;   // 1200 Hz bell
    float eqHiMidDb= 0.0f;   // 4200 Hz bell
    float eqHighDb = 0.0f;   // 10000 Hz shelf

    // Module 3: Transient Shaper
    bool  trOn     = false;
    float trAttack = 0.0f;   // -1..+1
    float trSustain= 0.0f;   // -1..+1

    // Module 4: Glue Compressor
    bool  compOn   = false;
    float compThreshDb = -14.0f;
    float compRatio    = 4.0f;
    float compAttackMs = 10.0f;
    float compRelMs    = 90.0f;
    float compMix      = 0.75f;

    // Module 5: Clipper & Safety Limiter
    bool  clipOn     = true;
    float clipDriveDb= 0.0f;
    bool  clipHard   = false;
    bool  limOn      = true;
    float limCeilDb  = -0.3f;
};

struct BandParams
{
    int   algo   = kSoftSaturate;
    float drive  = 0.35f;
    float crush  = 0.25f;
    float tone   = 0.0f;   // -1..+1
    float mix    = 0.70f;  // 0..1 parallel per-band dry/wet
    float gainDb = 0.0f;   // -18..+18
    float width  = 1.0f;   // 0..2 (0 = mono)
    bool  bypass = false;
    bool  solo   = false;
    bool  mute   = false;
};

struct EngineParams
{
    float inputGainDb  = 0.0f;
    float outputGainDb = 0.0f;
    float globalMix    = 1.0f;
    bool  autoGainOn   = true;
    bool  os8xHQ       = false; // false = fixed 4x Polyphase OS (default), true = 8x HQ Polyphase OS
    float xover1Hz     = 120.0f;
    float xover2Hz     = 650.0f;
    float xover3Hz     = 3500.0f;
    std::array<BandParams, kNumBands> bands;
    RackParams rack;
};

//==============================================================================
// Master Overpressure DSP Engine (Zero-Alloc ProcessBlock, 100% Portable C++20)
//==============================================================================
class OverpressureEngine
{
public:
    OverpressureEngine()
        : os4x (2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true),
          os8x (2, 3, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true)
    {
    }

    void prepare (double sampleRate, int maxBlockSize)
    {
        sr = std::max (8000.0, sampleRate);
        maxBlock = std::max (64, maxBlockSize);

        os4x.initProcessing (static_cast<size_t> (maxBlock));
        os8x.initProcessing (static_cast<size_t> (maxBlock));
        os4x.reset();
        os8x.reset();

        xover4x.prepare (sr * 4.0, maxBlock * 4);
        xover8x.prepare (sr * 8.0, maxBlock * 8);

        static constexpr float kPivots[kNumBands] = { 90.0f, 380.0f, 1600.0f, 6500.0f };
        for (int b = 0; b < kNumBands; ++b)
        {
            shapers4x[b].prepare (sr * 4.0, kPivots[b]);
            shapers8x[b].prepare (sr * 8.0, kPivots[b]);
        }

        // Dry latency compensation ring buffer: a whole block is written before it is read back,
        // so it has to hold one block + max. latency (256 samples > max IIR oversampling latency)
        dryDelayBuf.setSize (2, juce::nextPowerOfTwo (maxBlock + 256), false, true, false);
        dryDelayWrite = 0;

        // Exciter HPF
        excHpf.prepare ({ sr, static_cast<juce::uint32> (maxBlock), 2 });
        excHpf.setType (juce::dsp::StateVariableTPTFilterType::highpass);
        excHpf.setCutoffFrequency (2800.0f);
        excDc[0].prepare (sr);
        excDc[1].prepare (sr);

        // 6-Band EQ biquads (per channel)
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 6; ++i)
                eqFilters[c][i].reset();
        lastEqHpf = -1.0f; // the sample rate may have changed: always recalculate
        updateEqCoeffs (RackParams {});

        // Glue compressor sidechain HPF
        compScHpf.prepare ({ sr, static_cast<juce::uint32> (maxBlock), 2 });
        compScHpf.setType (juce::dsp::StateVariableTPTFilterType::highpass);
        compScHpf.setCutoffFrequency (90.0f);

        // Reset envelopes & Auto-Gain trackers
        resetState();
    }

    void resetState() noexcept
    {
        os4x.reset(); os8x.reset();
        xover4x.reset(); xover8x.reset();
        for (int b = 0; b < kNumBands; ++b)
        {
            shapers4x[b].reset();
            shapers8x[b].reset();
            bandPeaks[b] = 0.0f;
        }
        dryDelayBuf.clear();
        dryDelayWrite = 0;
        gainsSmoothed[0] = -1.0f; // start at the current settings
        trFastEnv = trSlowEnv = 0.0f;
        compEnvDb = -90.0f;
        compGrDb  = 0.0f;
        limGain   = 1.0f;
        limGrDb   = 0.0f;
        outLimGain = 1.0f;
        agDryMs   = 0.0f;
        agWetMs   = 0.0f;
        agPeakMs  = 0.0f;
        // A host may reset the plugin on every start, and while playing when the latency changes: a gain that was learned
        // stays, and if the sound was changed just before, it follows slowly as it does without a reset.
        if (agLearnSec < kLearnSec) agLearnSec = 0.0f;
        afterReset = true;
        agGainLin = agHoldLin;
        agCurrentDb = juce::Decibels::gainToDecibels (agGainLin);
        for (int c = 0; c < 2; ++c)
        {
            excDc[c].reset();
            for (int i = 0; i < 6; ++i) eqFilters[c][i].reset();
        }
    }

    /** Level of the bands that can be heard, from their gain and mix knobs only */
    static float bandLoudness (const EngineParams& p) noexcept
    {
        bool anySolo = false;
        for (const auto& b : p.bands) anySolo = anySolo || b.solo;
        float sum = 0.0f;
        int   num = 0;
        for (const auto& b : p.bands)
        {
            if (b.mute || (anySolo && ! b.solo)) continue;
            const float mix = b.bypass ? 0.0f : juce::jlimit (0.0f, 1.0f, b.mix);
            const float g   = 1.0f - mix + mix * juce::Decibels::decibelsToGain (juce::jlimit (-18.0f, 18.0f, b.gainDb));
            sum += g * g;
            ++num;
        }
        return num > 0 ? std::sqrt (sum / static_cast<float> (num)) : 1.0f;
    }

    /** How far two settings are apart, 1 is a knob turned from one end to the other */
    static float settingsDistance (const EngineParams& a, const EngineParams& b) noexcept
    {
        float d = 0.0f;
        const auto add = [&d] (float x, float y, float range) { d += std::abs (x - y) / range; };
        const auto flag = [&d] (bool x, bool y) { if (x != y) d += 1.0f; };
        flag (a.autoGainOn, b.autoGainOn);
        add (a.inputGainDb, b.inputGainDb, 24.0f); add (a.xover1Hz, b.xover1Hz, 400.0f); add (a.xover2Hz, b.xover2Hz, 2000.0f); add (a.xover3Hz, b.xover3Hz, 8000.0f);
        for (size_t i = 0; i < a.bands.size(); ++i)
        {
            const auto& x = a.bands[i]; const auto& y = b.bands[i];
            flag (x.algo == y.algo, true); flag (x.bypass, y.bypass); flag (x.solo, y.solo); flag (x.mute, y.mute);
            add (x.drive, y.drive, 1.0f); add (x.crush, y.crush, 1.0f); add (x.tone, y.tone, 2.0f); add (x.mix, y.mix, 1.0f);
            add (x.gainDb, y.gainDb, 18.0f); add (x.width, y.width, 2.0f);
        }
        const auto& r = a.rack; const auto& s = b.rack;
        flag (r.excOn, s.excOn); flag (r.excPre, s.excPre); flag (r.eqOn, s.eqOn); flag (r.trOn, s.trOn); flag (r.compOn, s.compOn); flag (r.clipOn, s.clipOn); flag (r.limOn, s.limOn);
        add (r.excDrive, s.excDrive, 1.0f); add (r.excMix, s.excMix, 1.0f); add (r.compThreshDb, s.compThreshDb, 30.0f); add (r.clipDriveDb, s.clipDriveDb, 18.0f);
        add (r.trAttack, s.trAttack, 2.0f); add (r.trSustain, s.trSustain, 2.0f); add (r.limCeilDb, s.limCeilDb, 12.0f);
        return d;
    }

    /** Changes with everything that changes how loud the distorted signal is */
    static uint64_t autoGainKey (const EngineParams& p) noexcept
    {
        uint64_t k = p.autoGainOn ? 1469598103934665603ull : 1099511628211ull; // FNV-1a over the bits of all values
        const auto add = [&k] (float v) { k = (k ^ std::bit_cast<uint32_t> (v)) * 1099511628211ull; };
        add (p.inputGainDb); add (p.xover1Hz * 0.01f); add (p.xover2Hz * 0.01f); add (p.xover3Hz * 0.001f);
        for (const auto& b : p.bands)
        {
            add (static_cast<float> (b.algo)); add (b.drive); add (b.crush); add (b.tone); add (b.mix); add (b.gainDb); add (b.width);
            add ((b.bypass ? 1.0f : 0.0f) + (b.solo ? 2.0f : 0.0f) + (b.mute ? 4.0f : 0.0f));
        }
        const auto& r = p.rack;
        add ((r.excOn ? 1.0f : 0.0f) + (r.excPre ? 2.0f : 0.0f) + (r.eqOn ? 4.0f : 0.0f) + (r.trOn ? 8.0f : 0.0f) + (r.compOn ? 16.0f : 0.0f) + (r.clipOn ? 32.0f : 0.0f) + (r.limOn ? 64.0f : 0.0f));
        add (r.excDrive); add (r.excMix); add (r.compThreshDb); add (r.clipDriveDb); add (r.trAttack); add (r.trSustain); add (r.limCeilDb);
        return k | 1ull; // never 0, that means: no key yet
    }

    /** Largest block process() may be called with (longer ones have to be split) */
    int getMaxBlockSize() const noexcept { return maxBlock; }

    int getLatencySamples (bool os8xHQ) const noexcept
    {
        const float lat = os8xHQ ? os8x.getLatencyInSamples() : os4x.getLatencyInSamples();
        return juce::jlimit (0, 250, static_cast<int> (std::lround (lat)));
    }

    void process (juce::AudioBuffer<float>& buffer, const EngineParams& p) noexcept
    {
        juce::ScopedNoDenormals noDenormals;
        const int numCh = std::min (2, buffer.getNumChannels());
        const int numSamples = buffer.getNumSamples();
        if (numCh <= 0 || numSamples <= 0) return;

        // If mono host, mirror ch 0 into internal stereo processing safely
        const bool isStereo = (numCh == 2);
        const float inGainLin  = juce::Decibels::decibelsToGain (juce::jlimit (-24.0f, 24.0f, p.inputGainDb));
        const float outGainLin = juce::Decibels::decibelsToGain (juce::jlimit (-24.0f, 24.0f, p.outputGainDb));
        const int latencySamp  = getLatencySamples (p.os8xHQ);
        if (gainsSmoothed[0] < 0.0f) { gainsSmoothed[0] = inGainLin; gainsSmoothed[1] = outGainLin; gainsSmoothed[2] = juce::jlimit (0.0f, 1.0f, p.globalMix); }
        const float inStart = gainsSmoothed[0], inStep = (inGainLin - inStart) / static_cast<float> (numSamples);
        gainsSmoothed[0] = inGainLin;

        // The other oversampler still holds audio from its last use
        if (p.os8xHQ != lastOs8x)
        {
            lastOs8x = p.os8xHQ;
            if (lastOs8x) { os8x.reset(); xover8x.reset(); for (auto& s : shapers8x) s.reset(); }
            else          { os4x.reset(); xover4x.reset(); for (auto& s : shapers4x) s.reset(); }
        }
        const int delayMask    = dryDelayBuf.getNumSamples() - 1;

        // Apply input gain & write latency-compensated dry buffer
        float* chL = buffer.getWritePointer (0);
        float* chR = isStereo ? buffer.getWritePointer (1) : nullptr;
        float* dL  = dryDelayBuf.getWritePointer (0);
        float* dR  = dryDelayBuf.getWritePointer (1);

        const int writeStart = dryDelayWrite;
        float dryPeak = 0.0f;
        for (int n = 0; n < numSamples; ++n)
        {
            const float inG = inStart + inStep * static_cast<float> (n + 1); // ramp over the block: no zipper noise
            const float xL = sanitizeSample (chL[n] * inG);
            const float xR = isStereo ? sanitizeSample (chR[n] * inG) : xL;
            dryPeak = std::max (dryPeak, std::max (std::abs (xL), std::abs (xR)));
            chL[n] = xL;
            if (isStereo) chR[n] = xR;
            const int wi = (writeStart + n) & delayMask;
            dL[wi] = xL;
            dR[wi] = xR;
        }
        dryDelayWrite = (writeStart + numSamples) & delayMask;

        // Optional Pre-Exciter
        if (p.rack.excOn && p.rack.excPre)
            processExciter (buffer, p.rack);

        // 4x Fixed (default) or 8x HQ Polyphase Oversampled 4-Band Parallel Distortion!
        if (p.os8xHQ)
            processOversampledDistortion (buffer, p, os8x, xover8x, shapers8x);
        else
            processOversampledDistortion (buffer, p, os4x, xover4x, shapers4x);

        // Optional Post-Exciter
        if (p.rack.excOn && ! p.rack.excPre)
            processExciter (buffer, p.rack);

        // 5-Module Drum Finish Rack
        if (p.rack.eqOn)   processEQ (buffer, p.rack);
        if (p.rack.trOn)   processTransient (buffer, p.rack);
        if (p.rack.compOn) processGlueComp (buffer, p.rack);
        else               compGrDb = 0.0f;
        if (p.rack.clipOn || p.rack.limOn) processClipAndLimit (buffer, p.rack);
        else limGrDb = 0.0f;

        // Two-Stage Silence-Gated Dual-RMS Auto-Gain + Latency-Aligned Global Dry/Wet Mix + Output Trim
        constexpr float kGatePow  = 4.0e-6f; // ~ -54 dBFS RMS gate (never boosts noise floor!)
        const float rmsAlpha  = 1.0f - std::exp (-1.0f / static_cast<float> (sr * 0.25));
        const float gainAlpha = 1.0f - std::exp (-1.0f / static_cast<float> (sr * 0.28));
        const float peakRel   = std::exp (-1.0f / static_cast<float> (sr * 2.0));
        const float sampleSec = static_cast<float> (1.0 / sr);

        // After loading, and when the sound was changed during a pause (preset, knobs, auto gain switched on), the right
        // gain is not known yet: it is learned within the first milliseconds of the next note. In all other cases the
        // gain follows slowly, and a pause keeps it, so that every note starts at the level of the one before.
        const uint64_t agKey = autoGainKey (p);
        bool relearn = false;
        if (agKey != lastAgKey && lastAgKey != 0)
            agMoved += settingsDistance (p, lastAgParams);
        if (agKey != lastAgKey)
            lastAgParams = p;
        if (agKey != lastAgKey && lastAgKey != 0 && agMoved < 0.12f)
        {
            lastAgKey = agKey; // only nudged: the gain is still about right and follows slowly
        }
        if (agKey != lastAgKey)
        {
            agMoved = 0.0f;
            relearn = afterReset && lastAgKey != 0; // changed while the host was stopped
            agChanged = lastAgKey != 0; // nothing to forget in the very first block
            agChangedSec = 0.0f;
            lastAgKey = agKey;
        }
        const bool quiet = dryPeak < 0.0005f; // -66 dBFS: nothing is playing
        if (agChanged && ! quiet && (agChangedSec += static_cast<float> (numSamples) * sampleSec) > 1.5f)
            agChanged = false; // the gain has followed the new sound while it was playing
        if (relearn || (agChanged && (quiet || wasQuiet))) // some hosts do not call the plugin at all in a pause
        {
            agChanged = false;
            agLearnSec = agDryMs = agWetMs = agPeakMs = 0.0f;
        }
        // Nothing learned yet: start with what the band levels tell, so that the first milliseconds are not too loud
        const float agStart = 1.0f / std::max (1.0f, bandLoudness (p));
        if (p.autoGainOn && agLearnSec <= 0.0f && (quiet || wasQuiet || afterReset))
            agGainLin = agHoldLin = agCap = std::min (agStart, agHoldLin); // never louder than the sound before
        wasQuiet = quiet;
        afterReset = false;
        const float mixTarget = juce::jlimit (0.0f, 1.0f, p.globalMix);
        const float outStart  = gainsSmoothed[1], outStep = (outGainLin - outStart) / static_cast<float> (numSamples);
        const float mixStart  = gainsSmoothed[2], mixStep = (mixTarget - mixStart) / static_cast<float> (numSamples);
        gainsSmoothed[1] = outGainLin;
        gainsSmoothed[2] = mixTarget;

        // Auto-gain, dry mix and output trim come after the rack limiter and can push the signal
        // over its ceiling again, so the same ceiling guards the plugin output as well
        const float ceilLin  = juce::Decibels::decibelsToGain (juce::jlimit (-12.0f, 0.0f, p.rack.limCeilDb));
        const float limRel   = 1.0f - std::exp (-1.0f / static_cast<float> (sr * 0.06));
        float minOutLimGain  = 1.0f;
        if (! p.rack.limOn) outLimGain = 1.0f;

        for (int n = 0; n < numSamples; ++n)
        {
            const int ri = (writeStart + n - latencySamp + dryDelayBuf.getNumSamples()) & delayMask;
            const float dryL = dL[ri];
            const float dryR = dR[ri];
            float wetL = sanitizeSample (chL[n]);
            float wetR = isStereo ? sanitizeSample (chR[n]) : wetL;

            const float dryPow = 0.5f * (dryL * dryL + dryR * dryR);
            const float wetPow = 0.5f * (wetL * wetL + wetR * wetR);
            // While learning, a short average that grows: a quiet note would otherwise need some ms to pass the gate
            const bool  learning = agLearnSec < kLearnSec;
            const float msAlpha  = learning ? std::max (rmsAlpha, sampleSec / (0.003f + agLearnSec)) : rmsAlpha;
            agDryMs += msAlpha * (dryPow - agDryMs);
            agWetMs += msAlpha * (wetPow - agWetMs);
            if (quiet && learning) agDryMs = agWetMs = 0.0f; // nothing to learn from filters that are still ringing

            if (! p.autoGainOn)
            {
                agGainLin += gainAlpha * (1.0f - agGainLin);
            }
            else if (agDryMs > kGatePow && agWetMs > kGatePow)
            {
                const float ratio = std::sqrt (agDryMs / agWetMs);
                float targetAg = juce::jlimit (0.125f, 7.943f, ratio); // clamp -18 dB .. +18 dB
                // The crossover delays the lows by some ms, so the first ratios are too high: a gain above the start value
                // is only allowed step by step, 6 dB more every 40 ms. Better a little too quiet than too loud
                if (agLearnSec < 0.3f)
                    targetAg = std::min (targetAg, agCap * std::exp2 (std::max (0.0f, agLearnSec - 0.01f) * 25.0f));

                float alpha = gainAlpha;
                if (learning) // within 0.5 ms at first, slower with every sample
                {
                    alpha = std::max (gainAlpha, sampleSec / (0.0001f + 0.12f * agLearnSec));
                    agLearnSec += sampleSec;
                }
                agGainLin += alpha * (targetAg - agGainLin);

                // What to keep in a pause: the gain of the loud part of the notes, not of their last quiet milliseconds
                agPeakMs = std::max (agDryMs, agPeakMs * peakRel);
                if (agDryMs > 0.25f * agPeakMs)
                    agHoldLin += alpha * (targetAg - agHoldLin);
            }
            else
            {
                agGainLin += gainAlpha * (agHoldLin - agGainLin);
            }

            wetL *= agGainLin;
            wetR *= agGainLin;

            const float gMix = mixStart + mixStep * static_cast<float> (n + 1);
            const float outG = outStart + outStep * static_cast<float> (n + 1);
            float outL = sanitizeSample ((dryL * (1.0f - gMix) + wetL * gMix) * outG);
            float outR = sanitizeSample ((dryR * (1.0f - gMix) + wetR * gMix) * outG);

            if (p.rack.limOn)
            {
                const float pk = std::max (std::abs (outL), std::abs (outR));
                const float targetG = pk > ceilLin ? (ceilLin / pk) : 1.0f;
                if (targetG < outLimGain) outLimGain = targetG;
                else                      outLimGain += limRel * (1.0f - outLimGain);
                minOutLimGain = std::min (minOutLimGain, outLimGain);
                outL = juce::jlimit (-ceilLin, ceilLin, outL * outLimGain);
                outR = juce::jlimit (-ceilLin, ceilLin, outR * outLimGain);
            }

            chL[n] = outL;
            if (isStereo) chR[n] = outR;
        }
        agCurrentDb = juce::Decibels::gainToDecibels (std::max (1.0e-4f, agGainLin));
        limGrDb = std::max (limGrDb, -juce::Decibels::gainToDecibels (std::max (1.0e-4f, minOutLimGain)));
    }

    float getAutoGainDb() const noexcept { return agCurrentDb; }
    float getCompGrDb()   const noexcept { return compGrDb; }
    float getLimGrDb()    const noexcept { return limGrDb; }
    float getBandPeak (int b) const noexcept { return bandPeaks[static_cast<size_t> (juce::jlimit (0, kNumBands - 1, b))]; }

private:
    template <typename OsType>
    void processOversampledDistortion (juce::AudioBuffer<float>& buffer,
                                       const EngineParams& p,
                                       OsType& os,
                                       FourBandLR4Crossover& xover,
                                       std::array<BandShaper, kNumBands>& shapers) noexcept
    {
        xover.setCutoffs (p.xover1Hz, p.xover2Hz, p.xover3Hz);

        bool anySolo = false;
        for (int b = 0; b < kNumBands; ++b)
            if (p.bands[static_cast<size_t> (b)].solo) { anySolo = true; break; }

        float bandGainLin[kNumBands];
        for (int b = 0; b < kNumBands; ++b)
            bandGainLin[b] = juce::Decibels::decibelsToGain (juce::jlimit (-18.0f, 18.0f, p.bands[static_cast<size_t> (b)].gainDb));

        // Handle mono buffers cleanly by building a 2-channel view if stereo, or running ch 0
        const int numCh = std::min (2, buffer.getNumChannels());
        juce::dsp::AudioBlock<float> baseBlock (buffer.getArrayOfWritePointers(),
                                                static_cast<size_t> (numCh),
                                                static_cast<size_t> (buffer.getNumSamples()));
        auto osBlock = os.processSamplesUp (baseBlock);
        const size_t osN = osBlock.getNumSamples();
        const bool stereo = (numCh >= 2); // osBlock always has 2 channels, in mono the 2nd one is stale
        float* osL = osBlock.getChannelPointer (0);
        float* osR = stereo ? osBlock.getChannelPointer (1) : nullptr;

        float localPeak[kNumBands] = { 0.0f, 0.0f, 0.0f, 0.0f };

        for (size_t i = 0; i < osN; ++i)
        {
            float bL[kNumBands], bR[kNumBands];
            xover.splitSample (0, osL[i], bL[0], bL[1], bL[2], bL[3]);
            if (stereo)
                xover.splitSample (1, osR[i], bR[0], bR[1], bR[2], bR[3]);
            else
                for (int b = 0; b < kNumBands; ++b) bR[b] = bL[b];

            float sumL = 0.0f, sumR = 0.0f;
            for (int b = 0; b < kNumBands; ++b)
            {
                const auto& bp = p.bands[static_cast<size_t> (b)];
                const bool audible = (! bp.mute) && (! anySolo || bp.solo);
                if (! audible) continue;

                float dryL = bL[b], dryR = bR[b];
                float outL = dryL, outR = dryR;

                if (! bp.bypass)
                {
                    float wL = shapers[static_cast<size_t> (b)].shapeSample (dryL, 0, bp.algo, bp.drive, bp.crush);
                    float wR = stereo ? shapers[static_cast<size_t> (b)].shapeSample (dryR, 1, bp.algo, bp.drive, bp.crush) : wL;

                    if (std::abs (bp.tone) > 0.002f)
                    {
                        wL = shapers[static_cast<size_t> (b)].tone[0].process (wL, bp.tone);
                        wR = stereo ? shapers[static_cast<size_t> (b)].tone[1].process (wR, bp.tone) : wL;
                    }

                    const float mix = juce::jlimit (0.0f, 1.0f, bp.mix);
                    outL = dryL * (1.0f - mix) + wL * mix;
                    outR = dryR * (1.0f - mix) + wR * mix;

                    // Stereo Width / Mono-Maker per band (Mid/Side matrix)
                    if (stereo && std::abs (bp.width - 1.0f) > 0.002f)
                    {
                        const float mid  = 0.5f * (outL + outR);
                        const float side = 0.5f * (outL - outR) * juce::jlimit (0.0f, 2.0f, bp.width);
                        outL = mid + side;
                        outR = mid - side;
                    }
                    outL *= bandGainLin[b];
                    outR *= bandGainLin[b];
                }

                localPeak[b] = std::max (localPeak[b], std::max (std::abs (outL), std::abs (outR)));
                sumL += outL;
                sumR += outR;
            }

            osL[i] = sanitizeSample (sumL);
            if (stereo) osR[i] = sanitizeSample (sumR);
        }

        os.processSamplesDown (baseBlock);

        for (int b = 0; b < kNumBands; ++b)
            bandPeaks[static_cast<size_t> (b)] = bandPeaks[static_cast<size_t> (b)] * 0.72f + localPeak[b] * 0.28f;
    }

    void processExciter (juce::AudioBuffer<float>& buffer, const RackParams& r) noexcept
    {
        excHpf.setCutoffFrequency (juce::jlimit (800.0f, 10000.0f, r.excFreq));
        const int numCh = std::min (2, buffer.getNumChannels());
        const int N = buffer.getNumSamples();
        const float drv = 1.0f + r.excDrive * 8.0f;
        const float mix = juce::jlimit (0.0f, 1.0f, r.excMix);
        for (int c = 0; c < numCh; ++c)
        {
            float* ptr = buffer.getWritePointer (c);
            for (int n = 0; n < N; ++n)
            {
                const float x = ptr[n];
                const float hi = excHpf.processSample (c, x);
                const float sat = std::tanh (hi * drv);
                const float harm = excDc[c].process ((sat * sat * 0.6f + sat * 0.5f) - hi * 0.4f);
                ptr[n] = sanitizeSample (x + harm * mix * 0.65f);
            }
        }
    }

    void updateEqCoeffs (const RackParams& r) noexcept
    {
        if (std::abs (r.eqHpfHz - lastEqHpf) < 0.2f
            && std::abs (r.eqLowDb - lastEq[0]) < 0.05f
            && std::abs (r.eqLoMidDb - lastEq[1]) < 0.05f
            && std::abs (r.eqMidDb - lastEq[2]) < 0.05f
            && std::abs (r.eqHiMidDb - lastEq[3]) < 0.05f
            && std::abs (r.eqHighDb - lastEq[4]) < 0.05f)
            return;

        lastEqHpf = r.eqHpfHz;
        lastEq[0] = r.eqLowDb; lastEq[1] = r.eqLoMidDb; lastEq[2] = r.eqMidDb;
        lastEq[3] = r.eqHiMidDb; lastEq[4] = r.eqHighDb;

        const auto c0 = juce::dsp::IIR::Coefficients<float>::makeHighPass (sr, juce::jlimit (20.0f, 200.0f, r.eqHpfHz), 0.707f);
        const auto c1 = juce::dsp::IIR::Coefficients<float>::makeLowShelf (sr, 85.0f, 0.707f, juce::Decibels::decibelsToGain (r.eqLowDb));
        const auto c2 = juce::dsp::IIR::Coefficients<float>::makePeakFilter (sr, 280.0f, 0.9f, juce::Decibels::decibelsToGain (r.eqLoMidDb));
        const auto c3 = juce::dsp::IIR::Coefficients<float>::makePeakFilter (sr, 1200.0f, 0.9f, juce::Decibels::decibelsToGain (r.eqMidDb));
        const auto c4 = juce::dsp::IIR::Coefficients<float>::makePeakFilter (sr, 4200.0f, 0.9f, juce::Decibels::decibelsToGain (r.eqHiMidDb));
        const auto c5 = juce::dsp::IIR::Coefficients<float>::makeHighShelf (sr, 10000.0f, 0.707f, juce::Decibels::decibelsToGain (r.eqHighDb));
        for (int c = 0; c < 2; ++c)
        {
            eqFilters[c][0].coefficients = c0;
            eqFilters[c][1].coefficients = c1;
            eqFilters[c][2].coefficients = c2;
            eqFilters[c][3].coefficients = c3;
            eqFilters[c][4].coefficients = c4;
            eqFilters[c][5].coefficients = c5;
        }
    }

    void processEQ (juce::AudioBuffer<float>& buffer, const RackParams& r) noexcept
    {
        updateEqCoeffs (r);
        const int numCh = std::min (2, buffer.getNumChannels());
        const int N = buffer.getNumSamples();
        for (int c = 0; c < numCh; ++c)
        {
            float* ptr = buffer.getWritePointer (c);
            for (int n = 0; n < N; ++n)
            {
                float x = ptr[n];
                for (int i = 0; i < 6; ++i)
                    x = eqFilters[c][i].processSample (x);
                ptr[n] = sanitizeSample (x);
            }
        }
    }

    void processTransient (juce::AudioBuffer<float>& buffer, const RackParams& r) noexcept
    {
        const int numCh = std::min (2, buffer.getNumChannels());
        const int N = buffer.getNumSamples();
        const float fastAtt = 1.0f - std::exp (-1.0f / static_cast<float> (sr * 0.0012));
        const float fastRel = 1.0f - std::exp (-1.0f / static_cast<float> (sr * 0.018));
        const float slowAtt = 1.0f - std::exp (-1.0f / static_cast<float> (sr * 0.032));
        const float slowRel = 1.0f - std::exp (-1.0f / static_cast<float> (sr * 0.140));
        float* chL = buffer.getWritePointer (0);
        float* chR = numCh > 1 ? buffer.getWritePointer (1) : nullptr;
        for (int n = 0; n < N; ++n)
        {
            const float det = chR ? std::max (std::abs (chL[n]), std::abs (chR[n])) : std::abs (chL[n]);
            trFastEnv += (det > trFastEnv ? fastAtt : fastRel) * (det - trFastEnv);
            trSlowEnv += (det > trSlowEnv ? slowAtt : slowRel) * (det - trSlowEnv);
            const float diff = trFastEnv - trSlowEnv;
            float gainDb = 0.0f;
            if (diff > 0.0f) gainDb += r.trAttack  * std::min (1.0f, diff * 10.0f) * 10.0f;
            else             gainDb += r.trSustain * std::min (1.0f, (-diff) * 10.0f) * 10.0f;
            const float g = juce::Decibels::decibelsToGain (juce::jlimit (-12.0f, 12.0f, gainDb));
            chL[n] = sanitizeSample (chL[n] * g);
            if (chR) chR[n] = sanitizeSample (chR[n] * g);
        }
    }

    void processGlueComp (juce::AudioBuffer<float>& buffer, const RackParams& r) noexcept
    {
        const int numCh = std::min (2, buffer.getNumChannels());
        const int N = buffer.getNumSamples();
        const float attC = std::exp (-1.0f / static_cast<float> (sr * std::max (0.0005, r.compAttackMs * 0.001)));
        const float relC = std::exp (-1.0f / static_cast<float> (sr * std::max (0.01,   r.compRelMs * 0.001)));
        const float thresh = r.compThreshDb;
        const float ratio  = std::max (1.0f, r.compRatio);
        const float mix    = juce::jlimit (0.0f, 1.0f, r.compMix);
        float* chL = buffer.getWritePointer (0);
        float* chR = numCh > 1 ? buffer.getWritePointer (1) : nullptr;
        float maxGr = 0.0f;

        for (int n = 0; n < N; ++n)
        {
            const float scL = compScHpf.processSample (0, chL[n]);
            const float scR = chR ? compScHpf.processSample (1, chR[n]) : scL;
            const float pk = std::max (1.0e-5f, std::max (std::abs (scL), std::abs (scR)));
            const float pkDb = juce::Decibels::gainToDecibels (pk);
            const float c = pkDb > compEnvDb ? attC : relC;
            compEnvDb = c * compEnvDb + (1.0f - c) * pkDb;

            float grDb = 0.0f;
            if (compEnvDb > thresh)
                grDb = (compEnvDb - thresh) * (1.0f - 1.0f / ratio);
            maxGr = std::max (maxGr, grDb);
            const float g = juce::Decibels::decibelsToGain (-grDb);
            chL[n] = sanitizeSample (chL[n] * (1.0f - mix + mix * g));
            if (chR) chR[n] = sanitizeSample (chR[n] * (1.0f - mix + mix * g));
        }
        compGrDb = maxGr;
    }

    void processClipAndLimit (juce::AudioBuffer<float>& buffer, const RackParams& r) noexcept
    {
        const int numCh = std::min (2, buffer.getNumChannels());
        const int N = buffer.getNumSamples();
        const float clipDrive = juce::Decibels::decibelsToGain (juce::jlimit (0.0f, 18.0f, r.clipDriveDb));
        const float ceilLin   = juce::Decibels::decibelsToGain (juce::jlimit (-12.0f, 0.0f, r.limCeilDb));
        const float limRel    = 1.0f - std::exp (-1.0f / static_cast<float> (sr * 0.06));
        float* chL = buffer.getWritePointer (0);
        float* chR = numCh > 1 ? buffer.getWritePointer (1) : nullptr;
        float minLimGain = 1.0f;

        for (int n = 0; n < N; ++n)
        {
            float l = chL[n];
            float rS = chR ? chR[n] : l;
            if (r.clipOn)
            {
                l *= clipDrive;
                rS *= clipDrive;
                if (r.clipHard)
                {
                    l  = juce::jlimit (-1.0f, 1.0f, l);
                    rS = juce::jlimit (-1.0f, 1.0f, rS);
                }
                else
                {
                    l  = std::tanh (l);
                    rS = std::tanh (rS);
                }
            }
            if (r.limOn)
            {
                const float pk = std::max (std::abs (l), std::abs (rS));
                const float targetG = pk > ceilLin ? (ceilLin / pk) : 1.0f;
                if (targetG < limGain) limGain = targetG;
                else                   limGain += limRel * (1.0f - limGain);
                minLimGain = std::min (minLimGain, limGain);
                l  = juce::jlimit (-ceilLin, ceilLin, l * limGain);
                rS = juce::jlimit (-ceilLin, ceilLin, rS * limGain);
            }
            chL[n] = sanitizeSample (l);
            if (chR) chR[n] = sanitizeSample (rS);
        }
        limGrDb = -juce::Decibels::gainToDecibels (std::max (1.0e-4f, minLimGain));
    }

    double sr = 48000.0;
    int maxBlock = 512;

    juce::dsp::Oversampling<float> os4x;
    juce::dsp::Oversampling<float> os8x;
    FourBandLR4Crossover xover4x, xover8x;
    std::array<BandShaper, kNumBands> shapers4x, shapers8x;
    std::array<float, kNumBands> bandPeaks { 0.0f, 0.0f, 0.0f, 0.0f };

    juce::AudioBuffer<float> dryDelayBuf;
    int dryDelayWrite = 0;
    float gainsSmoothed[3] = { -1.0f, 1.0f, 1.0f }; // input gain, output gain, mix at the end of the last block
    bool  lastOs8x = false;

    juce::dsp::StateVariableTPTFilter<float> excHpf, compScHpf;
    DcBlocker excDc[2];
    juce::dsp::IIR::Filter<float> eqFilters[2][6];
    float lastEqHpf = -1.0f;
    float lastEq[5] = { 99.f, 99.f, 99.f, 99.f, 99.f };

    float trFastEnv = 0.0f, trSlowEnv = 0.0f;
    float compEnvDb = -90.0f, compGrDb = 0.0f;
    float limGain   = 1.0f,   limGrDb  = 0.0f;
    float outLimGain = 1.0f;

    float agDryMs = 0.0f, agWetMs = 0.0f, agGainLin = 1.0f, agCurrentDb = 0.0f;
    float agHoldLin = 1.0f, agPeakMs = 0.0f;       // gain to keep in pauses, loudest part of the last notes
    static constexpr float kLearnSec = 0.6f;
    float agLearnSec = 0.0f;                       // how long the gain has been learned since the start or the last change
    uint64_t lastAgKey = 0;
    EngineParams lastAgParams;
    float agMoved = 0.0f;                          // small changes since the last one that counted
    float agChangedSec = 0.0f;                     // how long the changed sound has been playing
    float agCap = 1.0f;                            // limit for the first milliseconds of learning
    bool  wasQuiet  = true, afterReset = true;
    bool  agChanged = false;                       // the sound was changed since the last pause
};

} // namespace Overpressure
