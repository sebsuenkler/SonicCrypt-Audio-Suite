#pragma once

#include "HellgateWavetable.h"
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <random>
#include <vector>

namespace Hellgate
{

static constexpr int kNumDrumPads = 8;
static constexpr int kNumSeqSteps = 16;

// Files written by earlier versions can hold several generations of the same element: the last one is the newest.
inline juce::XmlElement* getLastChildByName (const juce::XmlElement& parent, juce::StringRef tag) noexcept
{
    auto* found = parent.getChildByName (tag);
    for (auto* e = found; e != nullptr; e = e->getNextElementWithTagName (tag)) found = e;
    return found;
}

// Only the parameters belong into the APVTS tree; anything else would be saved again as a stale duplicate.
inline juce::ValueTree getParameterState (const juce::XmlElement& xml)
{
    auto vt = juce::ValueTree::fromXml (xml);
    for (int i = vt.getNumChildren(); --i >= 0;)
        if (! vt.getChild (i).hasType ("PARAM")) vt.removeChild (i, nullptr);
    return vt;
}

inline const juce::StringArray& getDrumPadNames()
{
    static const juce::StringArray names {
        "AGG KICK", "NOISE SNARE", "HARSH CLAP", "CL HAT",
        "OP HAT",   "ZAP / RIM",   "DIST TOM",   "NOISE FX"
    };
    return names;
}

inline const juce::StringArray& getDrumNoteLabels()
{
    static const juce::StringArray notes { "C2", "C#2", "D2", "D#2", "E2", "F2", "F#2", "G2" };
    return notes;
}

inline const juce::StringArray& getDrumModelNames (int padIdx)
{
    static const std::array<juce::StringArray, kNumDrumPads> kNames = []()
    {
        std::array<juce::StringArray, kNumDrumPads> arr;
        static const char* const kTopos[8][10] = {
            { "909 Club Punch", "Hardstyle Tok+Tail", "Gabber Overload", "Industrial Stomp", "EBM Sub Thump", "Dark Psy-Punch", "Metallic Anvil", "Rawstep Crunch", "Cyber Piezo Kick", "Nuclear Dist Kick" },
            { "Gated White-Noise", "Long Cyber-Hiss", "Harsh EBM Crack", "Clap-Snare", "Metal Industrial", "909 Tight Snare", "Bitcrush Snare", "Acid Pitched Snare", "Noise Blast Snare", "Laser Rim Snare" },
            { "909 Dist Clap", "Multi-Snap Ind", "Metallic Slap", "Noise Burst", "Long Hall Clap", "Tight Club Clap", "Bitcrush Clap", "Cyber Static Clap", "Double Whip Clap", "Harsh Pre-Clap" },
            { "TR-909 Crisp", "808 Metallic", "Sharp Noise", "Harsh Cymbal", "Dark Closed", "Cyber Tick", "Bitcrush Hat", "Airy Shimmer", "Laser Hat", "Industrial Choke" },
            { "TR-909 Open", "808 Metal Open", "White-Noise Open", "Harsh Club Open", "Dark Open Hat", "Cyber Wash", "Bitcrush Open", "Airy Long Open", "Sizzle Ride Hat", "Gated Open Hat" },
            { "FM Laser Zap", "Acid Blip", "Industrial Pipe", "Hard Rimshot", "Cyber Ping", "Metallic Clank", "Sub Zap", "Glitch Rim", "Sonar Ring", "Anvil Rim" },
            { "Dist EBM Tom", "Low Ind Boom", "Acid Tom", "Metallic Tom", "Noisy Floor Tom", "Hard Punch Tom", "Cyber High Tom", "Dark Cavern Tom", "FM Ring Tom", "Gabber Tom" },
            { "Harsh Crash", "Noise Sweep", "Tight Glitch", "Dark Gong", "Metallic Shimmer", "Reverse Riser", "Bitcrush Crash", "Cyber Static FX", "Plasma Burst", "Sub Impact FX" }
        };
        static const char* const kFlavors[5] = { "", " [Sub/Dark]", " [Tight]", " [Overdrive]", " [Harsh/Bright]" };
        for (int p = 0; p < kNumDrumPads; ++p)
        {
            for (int m = 0; m < 50; ++m)
            {
                const juce::String num = (m + 1 < 10 ? "0" : "") + juce::String (m + 1) + ": ";
                arr[static_cast<size_t> (p)].add (num + kTopos[p][m % 10] + kFlavors[m / 10]);
            }
        }
        return arr;
    }();
    return kNames[static_cast<size_t> (juce::jlimit (0, kNumDrumPads - 1, padIdx))];
}

inline const juce::StringArray& getOscWaveNames()
{
    return getWavetableNames();
}

inline const juce::StringArray& getFilterModeNames()
{
    static const juce::StringArray m {
        "Warm Analog LP 24dB",
        "Crisp Silk LP 12dB",
        "TB-303 Diode 18dB",
        "Clean HP 12dB",
        "Smooth Bandpass",
        "K35 Scream LP",
        "Gothic Formant",
        "Soft Comb +/-"
    };
    return m;
}

inline const juce::StringArray& getSeqScaleNames()
{
    static const juce::StringArray sc {
        "Dark Phrygian",
        "Harmonic Minor",
        "EBM Octave / 5th",
        "Locrian Tritone",
        "Natural Minor"
    };
    return sc;
}

inline const juce::StringArray& getDistModeNames()
{
    static const juce::StringArray d { "Tube Warm", "Analog Overdrive", "Hard Clip", "Wavefolder", "Cold Bitcrush", "Diode Fuzz" };
    return d;
}

inline const juce::StringArray& getLfoWaveNames()
{
    static const juce::StringArray w { "Sine", "Triangle", "Saw Down", "Saw Up", "Square", "S&H Random" };
    return w;
}

inline const juce::StringArray& getModDestNames()
{
    static const juce::StringArray m {
        "Off", "Filter Cutoff", "Filter Reso", "Pitch (Both)",
        "OSC 2 Pitch", "OSC 1 WT Pos", "OSC 2 WT Pos", "OSC 1 Warp",
        "Amp (Tremolo)", "Stereo Pan", "FM / RingMod", "Unison Detune"
    };
    return m;
}

inline const juce::StringArray& getModWheelDestNames()
{
    static const juce::StringArray m { "Filter Cutoff", "Pitch Vibrato", "LFO 1 Depth", "WT Pos 1", "FM / Grit" };
    return m;
}

inline const juce::StringArray& getChordModeNames()
{
    static const juce::StringArray c { "Off (Single)", "Power 5th", "Dark Minor", "Gothic m7", "Octave Stack", "Dark Sus2" };
    return c;
}

inline const juce::StringArray& getGlitchStepShortNames()
{
    static const juce::StringArray g { "-", "R16", "R32", "R64", "REV", "CRS", "TAP", "GAT" };
    return g;
}

inline float evalLfoWave (double phase01, int wave, float shVal) noexcept
{
    const float ph = static_cast<float> (phase01 - std::floor (phase01));
    if (wave == 0) return std::sin (ph * juce::MathConstants<float>::twoPi);
    if (wave == 1) return (ph < 0.25f) ? (ph * 4.0f) : ((ph < 0.75f) ? (2.0f - ph * 4.0f) : (ph * 4.0f - 4.0f));
    if (wave == 2) return 1.0f - 2.0f * ph;
    if (wave == 3) return 2.0f * ph - 1.0f;
    if (wave == 4) return (ph < 0.5f) ? 1.0f : -1.0f;
    return shVal;
}

inline double divisionToBeats (int divIdx) noexcept
{
    static constexpr double kDiv[8] = { 0.125, 0.25, 1.0 / 3.0, 0.5, 0.75, 1.0, 2.0, 4.0 };
    return kDiv[juce::jlimit (0, 7, divIdx)];
}

//==============================================================================
// Bandlimited Mipmapped Wavetable Oscillator with 1-7 Voice Logarithmic Unison,
// Serum-Style Real-Time Warp Modes & Organic Analog Pitch Drift!
//==============================================================================
class HellgateWtOscillator
{
public:
    void prepare (double sr, uint32_t seed)
    {
        sampleRate = (sr > 1000.0) ? sr : 44100.0;
        rng = seed | 1u;
        for (int v = 0; v < 7; ++v)
        {
            phases[static_cast<size_t> (v)] = nextRand01();
            driftPh[static_cast<size_t> (v)] = nextRand01();
            driftFreq[static_cast<size_t> (v)] = 0.18 + nextRand01() * 0.45;
        }
        (void) WavetableBank::getInstance();
    }

    void resetPhases (bool randomStart) noexcept
    {
        for (int v = 0; v < 7; ++v)
            phases[static_cast<size_t> (v)] = (v == 0 && ! randomStart) ? 0.0 : nextRand01();
    }

    static inline float polyBlep (double t, double dt) noexcept
    {
        if (t < dt)
        {
            const double x = t / dt;
            return static_cast<float> (x + x - x * x - 1.0);
        }
        if (t > 1.0 - dt)
        {
            const double x = (t - 1.0) / dt;
            return static_cast<float> (x * x + x + x + 1.0);
        }
        return 0.0f;
    }

    static inline bool isTrueVaMode (int wtIdx) noexcept
    {
        return (wtIdx >= 0 && wtIdx <= 4) || wtIdx == 7 || wtIdx == 11 || wtIdx == 13 || wtIdx == 14 || wtIdx == 19;
    }

    // Pure, Silky Bandlimited PolyBLEP Virtual-Analog Core (Sylenth1 / Classic Virus quality!)
    // Zero aliasing, zero harshness, constant ~0.60 RMS across every waveform!
    static inline float evalTrueVA (int wtIdx, float wtPos01, double ph, double dt) noexcept
    {
        ph -= std::floor (ph);
        dt = juce::jlimit (1e-5, 0.44, dt);

        auto blepSaw = [&] (double p, double d) noexcept -> float
        {
            return static_cast<float> (2.0 * p - 1.0) - polyBlep (p, d);
        };
        auto blepPulse = [&] (double p, double d, double pw) noexcept -> float
        {
            float sq = (p < pw) ? 1.0f : -1.0f;
            sq += polyBlep (p, d);
            double p2 = p - pw; if (p2 < 0.0) p2 += 1.0;
            sq -= polyBlep (p2, d);
            const float dc = static_cast<float> (2.0 * pw - 1.0);
            const float norm = 0.60f / std::sqrt (juce::jmax (0.16f, 4.0f * static_cast<float> (pw * (1.0 - pw))));
            return (sq - dc) * norm;
        };

        if (wtIdx == 0) // 01: [VA] Analog Saw
        {
            const float saw = blepSaw (ph, dt) * 1.04f;
            const float warm = std::tanh (saw * 1.15f) * 0.98f;
            return saw * (1.0f - wtPos01 * 0.45f) + warm * (wtPos01 * 0.45f);
        }
        if (wtIdx == 1) // 02: [VA] Analog PWM Pulse (50% -> 12% smooth pulse width, zero DC, constant RMS!)
            return blepPulse (ph, dt, 0.50 - static_cast<double> (wtPos01) * 0.38);
        if (wtIdx == 2) // 03: [VA] Warm Tri -> Saw
        {
            const float tri = static_cast<float> ((ph < 0.5) ? (4.0 * ph - 1.0) : (3.0 - 4.0 * ph));
            const float saw = blepSaw (ph, dt);
            return (tri * (1.0f - wtPos01) + saw * wtPos01) * 1.04f;
        }
        if (wtIdx == 3) // 04: [VA] JP-8000 Hypersaw Core (100% pure, razor-sharp PolyBLEP Saw — zero comb cancellation!)
        {
            const float s1 = blepSaw (ph, dt) * 1.05f;
            if (wtPos01 < 0.05f) return s1;
            const double phOct = std::fmod (ph * 2.0, 1.0);
            const float sOct = blepSaw (phOct, juce::jmin (0.44, dt * 2.0));
            return s1 * (1.0f - 0.14f * wtPos01) + sOct * (0.28f * wtPos01);
        }
        if (wtIdx == 4) // 05: [VA] Acid 303 Saw -> Hollow Asymmetric Transistor Square
        {
            const float saw = blepSaw (ph, dt) * 1.04f;
            const float sq  = blepPulse (ph, dt, 0.38);
            return saw * (1.0f - wtPos01) + sq * wtPos01;
        }
        if (wtIdx == 7) // 08: [VA] Classic Bandlimited Hard-Sync (smooth 1.0x -> 4.5x)
        {
            const double ratio = 1.0 + static_cast<double> (wtPos01) * 3.5;
            const double sPh = std::fmod (ph * ratio, 1.0);
            const double sDt = juce::jmin (0.44, dt * ratio);
            float s = blepSaw (sPh, sDt);
            const double fracRatio = ratio - std::floor (ratio);
            if (fracRatio > 0.01) s -= static_cast<float> (fracRatio) * polyBlep (ph, dt);
            return s * 1.02f;
        }
        if (wtIdx == 11) // 12: [VA] Hollow Square (pure 50% square -> subtle 36% hollow pulse)
            return blepPulse (ph, dt, 0.50 - static_cast<double> (wtPos01) * 0.14);
        if (wtIdx == 13) // 14: [VA] Hollow Dark Bass (50% square + warm fundamental sine)
        {
            const float sq = blepPulse (ph, dt, 0.50);
            const float sub = static_cast<float> (std::sin (ph * juce::MathConstants<double>::twoPi)) * 0.55f;
            return (sq * (0.65f + 0.20f * wtPos01) + sub * 0.45f) * 0.95f;
        }
        if (wtIdx == 14) // 15: [VA] Deep Reese Saw
        {
            const float s1 = blepSaw (ph, dt);
            const float s2 = blepSaw (std::fmod (ph * 2.0, 1.0), juce::jmin (0.44, dt * 2.0));
            return s1 * 0.86f + s2 * (0.20f + 0.22f * wtPos01);
        }
        // 20 (idx 19): [VA] Sub-Monster Pulse
        return blepPulse (ph, dt, 0.30) * 0.72f + static_cast<float> (std::sin (ph * juce::MathConstants<double>::twoPi)) * 0.48f;
    }

    static void renderPreviewWave (int wtIdx, float wtPos01, int warpMode, float warpAmt01, std::array<float, 96>& out) noexcept
    {
        const auto& bank = WavetableBank::getInstance();
        const bool va = isTrueVaMode (wtIdx);
        for (int i = 0; i < 96; ++i)
        {
            double p = static_cast<double> (i) / 96.0;
            if (warpMode == 1)      p = std::fmod (p * (1.0 + static_cast<double> (warpAmt01) * 4.0), 1.0);
            else if (warpMode == 2) p = std::pow (p, 1.0 + static_cast<double> (warpAmt01) * 3.0);
            else if (warpMode == 3) p = std::pow (p, 1.0 / (1.0 + static_cast<double> (warpAmt01) * 2.8));
            else if (warpMode == 4)
            {
                const double x = p * (1.0 + static_cast<double> (warpAmt01) * 2.5);
                const int seg = static_cast<int> (std::floor (x));
                const double f = x - std::floor (x);
                p = (seg & 1) ? (1.0 - f) : f;
            }
            else if (warpMode == 5)
            {
                const double split = 0.50 - static_cast<double> (warpAmt01) * 0.38;
                p = (p < split) ? ((p / split) * 0.5) : (0.5 + ((p - split) / (1.0 - split)) * 0.5);
            }
            out[static_cast<size_t> (i)] = va ? juce::jlimit (-1.0f, 1.0f, evalTrueVA (wtIdx, wtPos01, p, 0.008) * 0.85f)
                                              : bank.lookup (wtIdx, wtPos01, p, 0.005);
        }
    }

    inline double applyWarp (double ph, int warpMode, float warp01, double fmMod, double& incScale) const noexcept
    {
        incScale = 1.0;
        if (warpMode == 0 && std::abs (fmMod) < 1e-6) return ph;

        double p = ph + fmMod * 0.35;
        p -= std::floor (p);

        if (warpMode == 1) // Sync (Serum-style phase compression 1x -> 5x)
        {
            const double ratio = 1.0 + static_cast<double> (warp01) * 4.0;
            incScale = ratio;
            p = std::fmod (p * ratio, 1.0);
        }
        else if (warpMode == 2) // Bend + (pinch toward start - hollow dark vocal edge)
        {
            const double k = 1.0 + static_cast<double> (warp01) * 3.0;
            p = std::pow (juce::jlimit (0.0, 1.0, p), k);
            incScale = 1.0 + static_cast<double> (warp01) * 1.4;
        }
        else if (warpMode == 3) // Bend - (stretch toward center - fat harmonic bite)
        {
            const double k = 1.0 / (1.0 + static_cast<double> (warp01) * 2.8);
            p = std::pow (juce::jlimit (0.0, 1.0, p), k);
            incScale = 1.0 + static_cast<double> (warp01) * 1.4;
        }
        else if (warpMode == 4) // Mirror (symmetrical foldback)
        {
            const double m = 1.0 + static_cast<double> (warp01) * 2.5;
            double x = p * m;
            const int seg = static_cast<int> (std::floor (x));
            double f = x - std::floor (x);
            p = (seg & 1) ? (1.0 - f) : f;
            incScale = m;
        }
        else if (warpMode == 5) // Asym / PWM phase warp on ANY wavetable!
        {
            const double split = 0.50 - static_cast<double> (warp01) * 0.38;
            if (p < split) p = (p / split) * 0.5;
            else           p = 0.5 + ((p - split) / (1.0 - split)) * 0.5;
            incScale = 1.0 + static_cast<double> (warp01) * 1.6;
        }
        else if (warpMode == 6) // FM (OSC2 -> OSC1 extra depth)
        {
            p = ph + fmMod * (0.35 + static_cast<double> (warp01) * 1.45);
            p -= std::floor (p);
            incScale = 1.0 + static_cast<double> (warp01) * 1.5;
        }
        return p;
    }

    void renderSample (double freqHz, int wtIdx, float wtPos01, int warpMode, float warpAmt01,
                       int unisonVoices, float detune01, float spread01, float drift01,
                       double fmMod, float& outL, float& outR) noexcept
    {
        const auto& bank = WavetableBank::getInstance();
        const bool useVA = isTrueVaMode (wtIdx);
        const int uv = juce::jlimit (1, 7, unisonVoices);
        const double baseDt = juce::jlimit (1e-5, 0.44, freqHz / sampleRate);

        if (uv == 1)
        {
            double driftMul = 1.0;
            if (drift01 > 0.005f)
            {
                driftPh[0] += driftFreq[0] / sampleRate;
                if (driftPh[0] >= 1.0) driftPh[0] -= 1.0;
                const double cents = std::sin (driftPh[0] * juce::MathConstants<double>::twoPi) * static_cast<double> (drift01) * 9.0;
                driftMul = std::pow (2.0, cents / 1200.0);
            }
            const double dt = juce::jlimit (1e-5, 0.44, baseDt * driftMul);
            double incScale = 1.0;
            const double wp = applyWarp (phases[0], warpMode, warpAmt01, fmMod, incScale);
            const float s = useVA ? evalTrueVA (wtIdx, wtPos01, wp, dt * incScale)
                                  : bank.lookup (wtIdx, wtPos01, wp, dt * incScale);
            phases[0] += dt;
            if (phases[0] >= 1.0) phases[0] -= 1.0;
            // Subtle hi-fi JP-8000 / Virus top-end sheen (+1.4 dB > 4.2 kHz)
            const float cfA = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 4200.0f / static_cast<float> (sampleRate));
            charLpL += cfA * (s - charLpL);
            const float crisp = s + (s - charLpL) * 0.18f;
            outL = crisp;
            outR = crisp;
            return;
        }

        // Authentic Roland JP-8000 / Access Virus TI Asymmetric Supersaw Detune Curve (Szabo ratios!)
        // Non-uniform +/- offsets prevent periodic chorus wobbling and create the iconic icy Aggrotech shimmer!
        static constexpr double kSzaboDet[7]  = { 0.0, -0.01952356, 0.01991221, -0.06288439, 0.06216538, -0.11002313, 0.10745242 };
        static constexpr float  kPanL[7]      = { 0.707f, 0.88f, 0.46f, 0.96f, 0.24f, 1.00f, 0.10f };
        static constexpr float  kPanR[7]      = { 0.707f, 0.46f, 0.88f, 0.24f, 0.96f, 0.10f, 1.00f };
        static constexpr float  kWeight[7]    = { 1.00f, 0.84f, 0.84f, 0.78f, 0.78f, 0.74f, 0.74f };

        const double detScale = 0.05 + std::pow (static_cast<double> (detune01), 1.85) * 0.85;

        // Exact power-preserving stereo RMS normalization: 1..7 unison voices ALWAYS match 0.0 dB!
        float sumPow = 0.0f;
        for (int v = 0; v < uv; ++v)
        {
            const float pL = 0.707f + (kPanL[v] - 0.707f) * spread01;
            const float pR = 0.707f + (kPanR[v] - 0.707f) * spread01;
            sumPow += kWeight[v] * kWeight[v] * 0.5f * (pL * pL + pR * pR);
        }
        const float normG = 1.02f / std::sqrt (juce::jmax (0.1f, sumPow));

        float sumL = 0.0f, sumR = 0.0f;
        for (int v = 0; v < uv; ++v)
        {
            double driftMul = 1.0;
            if (drift01 > 0.005f)
            {
                driftPh[static_cast<size_t> (v)] += driftFreq[static_cast<size_t> (v)] / sampleRate;
                if (driftPh[static_cast<size_t> (v)] >= 1.0) driftPh[static_cast<size_t> (v)] -= 1.0;
                const double cents = std::sin (driftPh[static_cast<size_t> (v)] * juce::MathConstants<double>::twoPi) * static_cast<double> (drift01) * 11.0;
                driftMul = std::pow (2.0, cents / 1200.0);
            }

            const double vdt = juce::jlimit (1e-5, 0.44, baseDt * (1.0 + kSzaboDet[v] * detScale) * driftMul);
            double& ph = phases[static_cast<size_t> (v)];
            double incScale = 1.0;
            const double wp = applyWarp (ph, warpMode, warpAmt01, fmMod, incScale);
            const float s = useVA ? evalTrueVA (wtIdx, wtPos01, wp, vdt * incScale)
                                  : bank.lookup (wtIdx, wtPos01, wp, vdt * incScale);

            ph += vdt;
            if (ph >= 1.0) ph -= 1.0;

            const float g = kWeight[v] * normG;
            const float pL = 0.707f + (kPanL[v] - 0.707f) * spread01;
            const float pR = 0.707f + (kPanR[v] - 0.707f) * spread01;
            sumL += s * g * pL;
            sumR += s * g * pR;
        }

        // Authentic JP-8000 Key-Tracked High-Pass Filter right below the fundamental on Hypersaws!
        // Removes muddy inter-voice sub-beating so the Supersaw cuts through ice-cold and razor-sharp!
        if ((wtIdx == 3 && uv >= 3) || (wtIdx == 0 && uv >= 5 && detune01 > 0.35f))
        {
            const float hpFc = juce::jlimit (35.0f, static_cast<float> (sampleRate * 0.25), static_cast<float> (freqHz * 0.86));
            const float a = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * hpFc / static_cast<float> (sampleRate));
            hp1L += a * (sumL - hp1L); const float tL = sumL - hp1L;
            hp2L += a * (tL   - hp2L); sumL = (tL - hp2L) * 1.12f;
            hp1R += a * (sumR - hp1R); const float tR = sumR - hp1R;
            hp2R += a * (tR   - hp2R); sumR = (tR - hp2R) * 1.12f;
        }

        // Subtle hi-fi JP-8000 / Virus top-end sheen (+1.4 dB > 4.2 kHz)
        const float cfA = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 4200.0f / static_cast<float> (sampleRate));
        charLpL += cfA * (sumL - charLpL);
        charLpR += cfA * (sumR - charLpR);
        outL = sumL + (sumL - charLpL) * 0.18f;
        outR = sumR + (sumR - charLpR) * 0.18f;
    }

private:
    double nextRand01() noexcept
    {
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        return static_cast<double> (rng & 0x00ffffffu) / static_cast<double> (0x01000000u);
    }

    double sampleRate = 44100.0;
    uint32_t rng = 12345u;
    std::array<double, 7> phases {};
    std::array<double, 7> driftPh {};
    std::array<double, 7> driftFreq {};
    float hp1L = 0.0f, hp2L = 0.0f, hp1R = 0.0f, hp2R = 0.0f;
    float charLpL = 0.0f, charLpR = 0.0f;
};

//==============================================================================
// 8-Mode Studio Filter Bank:
// 0: Analog Ladder 24dB (Huovilainen/Sylenth1 per-stage tanh transistor ladder!)
// 1: Virus Silk LP 24dB (2x OS ZDF Dual SVF)
// 2: TB-303 Diode 18dB  (4x OS ZDF Coupled 4-Stage Diode Ladder)
// 3: Cold HP 12dB  4: Cyber Bandpass  5: Dual Notch
// 6: Gothic Formant (3-Band Vocal Vowel A-E-I-O-U)
// 7: Cold Comb +/-  (Surge XT / Serum Pitched Comb Resonator)
//==============================================================================
class HellgateFilter
{
public:
    void prepare (double sr)
    {
        sampleRate = (sr > 1000.0) ? sr : 44100.0;
        osRate = sampleRate * 2.0;
        os4Rate = sampleRate * 4.0;
        combBuf.assign (2048, 0.0f);
        combW = 0;
        reset();
    }

    void reset()
    {
        s1 = s2 = s3 = s4 = s5 = s6 = 0.0f;
        d1 = d2 = d3 = d4 = fbHp = 0.0f;
        l1 = l2 = l3 = l4 = 0.0f;
        std::fill (combBuf.begin(), combBuf.end(), 0.0f);
    }

    float processSample (float x, float cutoffHz, float res, int mode, float drive01) noexcept
    {
        const float maxHz = static_cast<float> (sampleRate * 0.43);
        const float fc = juce::jlimit (28.0f, maxHz, cutoffHz);
        const float q  = juce::jlimit (0.55f, 4.8f, res);
        const float res01 = juce::jlimit (0.0f, 1.0f, (q - 0.55f) / 4.25f);

        // Mode 0: Warm Analog LP 24dB & Mode 1: Crisp Silk LP 12dB (2x OS Cytomic TPT ZDF SVF — 100% stable, warm, silky, 0 dB bass drop!)
        if (mode == 0 || mode == 1)
        {
            const float effQ = juce::jlimit (0.58f, 4.2f, q);
            const float k1 = 1.0f / effQ;
            const float svfFc = juce::jmin (maxHz, fc);
            const float g = std::tan (juce::MathConstants<float>::pi * svfFc / static_cast<float> (osRate));
            const float a1 = 1.0f / (1.0f + g * (g + k1));
            const float a2 = g * a1;
            const float a3 = g * a2;

            // Pure linear razor-sharp filter below 20% drive (Sylenth1/Serum clarity!); warm saturation above 20%
            const float effDrv01 = juce::jmax (0.0f, (drive01 - 0.20f) / 0.80f);
            const float drv = 1.0f + effDrv01 * 1.45f;
            const float drvComp = 1.0f / (1.0f + effDrv01 * 0.32f);
            const float resComp = 1.0f / (1.0f + juce::jmax (0.0f, effQ - 1.35f) * 0.12f);

            const float k2 = 1.0f / (0.72f + juce::jmax (0.0f, effQ - 0.72f) * 0.22f);
            const float b1 = 1.0f / (1.0f + g * (g + k2));
            const float b2 = g * b1;
            const float b3 = g * b2;

            float out = 0.0f;
            for (int os = 0; os < 2; ++os)
            {
                const float in = (effDrv01 > 0.01f) ? (std::tanh (x * drv) * drvComp) : x;
                const float v3 = in - s2;
                const float v1 = a1 * s1 + a2 * v3;
                const float v2 = s2 + a2 * s1 + a3 * v3;
                s1 = 2.0f * v1 - s1;
                s2 = 2.0f * v2 - s2;

                if (mode == 0) // 24dB/oct Warm Analog LP (cascaded 2x12dB ZDF)
                {
                    const float w3 = v2 - s4;
                    const float w1 = b1 * s3 + b2 * w3;
                    const float w2 = s4 + b2 * s3 + b3 * w3;
                    s3 = 2.0f * w1 - s3;
                    s4 = 2.0f * w2 - s4;
                    out = w2 * resComp;
                }
                else // 12dB/oct Crisp Silk LP (open, airy, super clean!)
                {
                    out = v2 * resComp;
                }
            }
            if (! std::isfinite (out)) { reset(); return 0.0f; }
            return out;
        }

        // Mode 2: 4x Oversampled ZDF 4-Stage Coupled TB-303 Diode-Ladder Filter (18dB/oct)!
        if (mode == 2)
        {
            const float k = res01 * res01 * 15.2f;
            const float g = std::tan (juce::MathConstants<float>::pi * juce::jlimit (24.0f, maxHz, fc) / static_cast<float> (os4Rate));
            const float g1 = juce::jmin (0.95f, g * 2.0f);

            const float a4 = g / (1.0f + g);
            const float den3 = 1.0f + 1.5f * g - 0.5f * g * a4;
            const float a3 = g / den3;
            const float den2 = 1.0f + 1.5f * g - 0.5f * g * a3;
            const float a2 = g / den2;
            const float den1 = 1.0f + 1.5f * g1 - 0.5f * g1 * a2;
            const float a1 = g1 / den1;
            const float Gtot = a1 * a2 * a3 * a4;

            const float preDrv = 1.15f + drive01 * 2.6f;
            const float hpAlpha = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 55.0f / static_cast<float> (os4Rate));
            float out = 0.0f;

            for (int os = 0; os < 4; ++os)
            {
                const float S4 = d4 / (1.0f + g);
                const float S3 = (d3 + 0.5f * g * S4) / den3;
                const float S2 = (d2 + 0.5f * g * S3) / den2;
                const float S1 = (d1 + 0.5f * g1 * S2) / den1;
                const float Stot = S4 + a4 * (S3 + a3 * (S2 + a2 * S1));

                fbHp += hpAlpha * (Stot - fbHp);
                const float fbSig = Stot - fbHp * 0.45f;

                const float inSat = std::tanh (x * preDrv);
                const float y4Lin = (Gtot * inSat + fbSig) / (1.0f + k * Gtot);
                const float u0 = std::tanh (inSat - k * std::tanh (y4Lin * 1.15f));

                const float y1 = a1 * u0 + S1;
                const float y2 = a2 * y1 + S2;
                const float y3 = a3 * y2 + S3;
                const float y4 = a4 * y3 + S4;

                d1 = 2.0f * y1 - d1; d2 = 2.0f * y2 - d2; d3 = 2.0f * y3 - d3; d4 = 2.0f * y4 - d4;
                out = y4;
            }
            if (! std::isfinite (out)) { reset(); return 0.0f; }
            return std::tanh (out * (2.35f + res01 * 1.15f)) * 1.18f;
        }

        // Mode 7: Cold Comb +/- Resonator (Surge XT / Serum metallic icy resonator!)
        if (mode == 7)
        {
            const float delaySmp = juce::jlimit (4.0f, 1800.0f, static_cast<float> (sampleRate) / juce::jlimit (40.0f, 8000.0f, fc));
            const int d0 = static_cast<int> (delaySmp);
            const float frac = delaySmp - static_cast<float> (d0);
            const int sz = static_cast<int> (combBuf.size());
            const float r0 = combBuf[static_cast<size_t> ((combW - d0 + sz) & (sz - 1))];
            const float r1 = combBuf[static_cast<size_t> ((combW - d0 - 1 + sz) & (sz - 1))];
            const float del = r0 + frac * (r1 - r0);
            const float fb = 0.25f + res01 * 0.68f;
            const float sign = (drive01 > 0.5f) ? -1.0f : 1.0f; // Positive metallic comb or hollow negative comb!
            // Gentle 1-pole damping in comb feedback for icy yet controlled dark tone
            s1 += 0.45f * (del - s1);
            const float y = std::tanh ((x + sign * fb * s1) * (1.0f + drive01 * 0.6f));
            combBuf[static_cast<size_t> (combW)] = y;
            combW = (combW + 1) & (sz - 1);
            return y * 0.85f;
        }

        // Mode 6: 3-Band Parallel Gothic Vocal Formant Filter (morphs OO -> OH -> AH -> EH -> EE!)
        if (mode == 6)
        {
            const float morph = juce::jlimit (0.0f, 1.0f, std::log2 (fc / 120.0f) / 6.5f);
            static constexpr float kF1[5] = { 300, 480, 720, 540, 290 };
            static constexpr float kF2[5] = { 780, 920, 1220, 1880, 2320 };
            static constexpr float kF3[5] = { 2250, 2480, 2680, 2600, 3050 };
            const float pos = morph * 4.0f;
            const int i0 = juce::jlimit (0, 3, static_cast<int> (pos));
            const float fr = pos - static_cast<float> (i0);
            const float f1 = juce::jlimit (80.0f, maxHz, kF1[i0] + fr * (kF1[i0 + 1] - kF1[i0]));
            const float f2 = juce::jlimit (120.0f, maxHz, kF2[i0] + fr * (kF2[i0 + 1] - kF2[i0]));
            const float f3 = juce::jlimit (200.0f, maxHz, kF3[i0] + fr * (kF3[i0 + 1] - kF3[i0]));
            const float fq = 2.4f + res01 * 4.5f;

            auto runBp = [&] (float in, float hz, float& st1, float& st2) noexcept -> float
            {
                const float g = std::tan (juce::MathConstants<float>::pi * hz / static_cast<float> (osRate));
                const float k = 1.0f / fq;
                const float a1 = 1.0f / (1.0f + g * (g + k));
                const float a2 = g * a1;
                const float a3 = g * a2;
                const float v3 = in - st2;
                const float v1 = a1 * st1 + a2 * v3;
                const float v2 = st2 + a2 * st1 + a3 * v3;
                st1 = 2.0f * v1 - st1;
                st2 = 2.0f * v2 - st2;
                return v1;
            };
            const float in = std::tanh (x * (1.0f + drive01 * 1.4f));
            float out = 0.0f;
            for (int os = 0; os < 2; ++os)
                out = runBp (in, f1, s1, s2) * 0.72f + runBp (in, f2, s3, s4) * 0.62f + runBp (in, f3, s5, s6) * 0.38f;
            if (! std::isfinite (out)) { reset(); return 0.0f; }
            return out * 1.35f;
        }

        // Mode 5: K35 Scream LP (Odin 2 / Surge sst-filters 2x OS Nonlinear Korg-35 Sallen-Key Scream Lowpass!)
        if (mode == 5)
        {
            const float g = std::tan (juce::MathConstants<float>::pi * juce::jlimit (30.0f, maxHz, fc) / static_cast<float> (osRate));
            const float G = g / (1.0f + g);
            const float k35K = res01 * 1.93f;
            const float drv = 1.0f + drive01 * 2.2f;
            const float norm = 1.0f / (1.0f + drive01 * 0.55f);
            float out = 0.0f;
            for (int os = 0; os < 2; ++os)
            {
                const float S35 = G * s2 + s3 - s2; // Sallen-Key feedback state: lp1 - hp2
                const float u = std::tanh ((x * drv + k35K * std::tanh (S35 * 1.35f)) / juce::jmax (0.12f, 1.0f - k35K * G * (1.0f - G)));
                const float y1 = G * (u - s1) + s1; s1 = 2.0f * y1 - s1;
                const float y2 = G * (y1 - s2) + s2; s2 = 2.0f * y2 - s2;
                const float hp2 = y1 - y2;
                s3 = y1 + hp2 * 0.35f;
                out = y2;
            }
            if (! std::isfinite (out)) { reset(); return 0.0f; }
            return out * norm * 1.08f;
        }

        // Modes 3 (Clean HP 12dB), 4 (Smooth Bandpass): 2x OS ZDF SVF
        const float k  = 1.0f / q;
        const float svfFc = (mode == 1) ? juce::jmin (maxHz, fc * 1.15f) : fc;
        const float g  = std::tan (juce::MathConstants<float>::pi * svfFc / static_cast<float> (osRate));
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        const float a3 = g * a2;

        const float q2 = 0.707f + juce::jmax (0.0f, q - 0.55f) * 0.28f;
        const float k2 = 1.0f / q2;
        const float b1 = 1.0f / (1.0f + g * (g + k2));
        const float b2 = g * b1;
        const float b3 = g * b2;

        const float preDrv  = 1.0f + drive01 * 1.5f;
        const float preNorm = 1.0f / (1.0f + drive01 * 0.55f);
        const float resComp = 1.0f / (1.0f + juce::jmax (0.0f, q - 1.2f) * 0.22f);

        float out = 0.0f;
        for (int os = 0; os < 2; ++os)
        {
            const float in = std::tanh (x * preDrv) * preNorm;
            const float v3 = in - s2;
            const float v1 = a1 * s1 + a2 * v3;
            const float v2 = s2 + a2 * s1 + a3 * v3;
            s1 = std::tanh ((2.0f * v1 - s1) * 1.05f) / 1.05f;
            s2 = 2.0f * v2 - s2;

            if (mode == 1) // Virus Silk LP 24dB
            {
                const float w3 = v2 - s4;
                const float w1 = b1 * s3 + b2 * w3;
                const float w2 = s4 + b2 * s3 + b3 * w3;
                s3 = std::tanh ((2.0f * w1 - s3) * 1.05f) / 1.05f;
                s4 = 2.0f * w2 - s4;
                out = w2 * resComp;
            }
            else if (mode == 3) out = (in - k * v1 - v2) * resComp; // Cold HP 12dB
            else if (mode == 4) out = v1 * resComp;                 // Cyber Bandpass
            else                out = in - k * v1;                  // Dual Notch
        }
        if (! std::isfinite (out)) { reset(); return 0.0f; }
        return out;
    }

private:
    double sampleRate = 44100.0, osRate = 88200.0, os4Rate = 176400.0;
    float s1 = 0.0f, s2 = 0.0f, s3 = 0.0f, s4 = 0.0f, s5 = 0.0f, s6 = 0.0f;
    float d1 = 0.0f, d2 = 0.0f, d3 = 0.0f, d4 = 0.0f, fbHp = 0.0f;
    float l1 = 0.0f, l2 = 0.0f, l3 = 0.0f, l4 = 0.0f;
    std::vector<float> combBuf;
    int combW = 0;
};

//==============================================================================
// 16-Step Rhythmic Trance Gate (with Accent, Smooth & Stereo Pan)
//==============================================================================
class HellgateTranceGate
{
public:
    HellgateTranceGate() { loadPreset (0); }

    void setStep (int idx, int val) noexcept
    {
        if (idx >= 0 && idx < kNumSeqSteps)
            steps[static_cast<size_t> (idx)].store (juce::jlimit (0, 2, val), std::memory_order_relaxed);
    }

    int getStep (int idx) const noexcept
    {
        if (idx < 0 || idx >= kNumSeqSteps) return 0;
        return steps[static_cast<size_t> (idx)].load (std::memory_order_relaxed);
    }

    void loadPreset (int presetIdx) noexcept
    {
        static constexpr int kPresets[6][16] = {
            { 2,0,1,0, 2,0,1,1, 2,0,1,0, 2,1,0,1 }, // 0: Classic 16
            { 2,1,2,1, 0,1,2,1, 2,0,2,1, 2,1,2,0 }, // 1: Stutter 16
            { 0,0,2,0, 0,0,2,0, 0,0,2,0, 0,1,2,1 }, // 2: Offbeat Pump
            { 2,0,0,2, 0,0,2,0, 2,0,0,2, 0,2,0,1 }, // 3: Syncopated
            { 2,1,0,2, 1,0,2,1, 0,2,1,0, 2,1,2,1 }, // 4: Triplet Pulse
            { 2,2,0,1, 2,0,1,2, 0,1,2,2, 1,0,2,2 }  // 5: Brutal Chop
        };
        const int p = ((presetIdx % 6) + 6) % 6;
        for (int i = 0; i < 16; ++i) setStep (i, kPresets[p][i]);
    }

    void randomize (uint32_t seed = 0) // 0 = a new pattern every time
    {
        std::mt19937 r (seed != 0 ? seed : std::random_device{}());
        std::uniform_int_distribution<int> d (0, 9);
        for (int i = 0; i < 16; ++i)
        {
            const int v = d (r);
            setStep (i, (i % 4 == 0 && v < 7) ? 2 : (v < 4 ? 0 : (v < 8 ? 1 : 2)));
        }
    }

    void prepare (double sr) { sampleRate = (sr > 1000.0) ? sr : 44100.0; env = 1.0f; panLSm = panRSm = -1.0f; }
    void resetEnv() noexcept { env = (getStep (0) > 0) ? 1.0f : 0.0f; }

    void processSample (double stepPos, float depth01, float gateLen01, float smooth01, float stereoPan01,
                        float& l, float& r, int& outStep, int numSteps = 16) noexcept
    {
        const int nSt = juce::jlimit (2, 16, numSteps);
        const int st = static_cast<int> (std::floor (stepPos)) % nSt;
        const double frac = stepPos - std::floor (stepPos);
        outStep = st;

        const int mode = getStep (st);
        const float target = (mode == 0 || frac > static_cast<double> (juce::jlimit (0.10f, 0.98f, gateLen01)))
                                ? 0.0f
                                : (mode == 2 ? 1.0f : 0.72f);

        const float atkMs = 1.0f + smooth01 * 28.0f;
        const float relMs = 2.5f + smooth01 * 55.0f;
        const float coeff = std::exp (-1000.0f / (static_cast<float> (sampleRate) * (target > env ? atkMs : relMs)));
        env = target + coeff * (env - target);

        const float g = 1.0f - depth01 * (1.0f - env);
        const float panSign = (st % 2 == 0) ? -1.0f : 1.0f;
        const float panL = 1.0f - juce::jmax (0.0f,  panSign * stereoPan01 * 0.65f);
        const float panR = 1.0f - juce::jmax (0.0f, -panSign * stereoPan01 * 0.65f);

        // The side changes at every step: 2 ms ramp, a jump clicks as soon as the gate is not fully closed there
        if (panLSm < 0.0f) { panLSm = panL; panRSm = panR; }
        const float panA = 1.0f - std::exp (-1.0f / (0.002f * static_cast<float> (sampleRate)));
        panLSm += panA * (panL - panLSm);
        panRSm += panA * (panR - panRSm);

        l *= g * panLSm;
        r *= g * panRSm;
    }

    void writeToXml (juce::XmlElement& parent) const
    {
        auto* el = parent.createNewChildElement ("HellgateTranceGate");
        juce::String s;
        for (int i = 0; i < 16; ++i) s << getStep (i);
        el->setAttribute ("steps", s);
    }

    void readFromXml (const juce::XmlElement& parent)
    {
        if (const auto* el = getLastChildByName (parent, "HellgateTranceGate"))
        {
            const auto s = el->getStringAttribute ("steps");
            if (s.length() == 16)
                for (int i = 0; i < 16; ++i)
                    setStep (i, s[i] - '0');
        }
    }

private:
    std::array<std::atomic<int>, kNumSeqSteps> steps {};
    double sampleRate = 44100.0;
    float env = 1.0f;
    float panLSm = -1.0f, panRSm = -1.0f; // negative = take over the first value directly
};

//==============================================================================
// 16-Step Note-Triggered Pitch Sequencer
//==============================================================================
class HellgateSynthSeq
{
public:
    HellgateSynthSeq() { loadPreset (0); }

    void setStep (int i, bool on, int semi, bool acc) noexcept
    {
        if (i < 0 || i >= 16) return;
        gate[static_cast<size_t> (i)].store (on, std::memory_order_relaxed);
        pitch[static_cast<size_t> (i)].store (juce::jlimit (-12, 24, semi), std::memory_order_relaxed);
        accent[static_cast<size_t> (i)].store (acc, std::memory_order_relaxed);
    }

    bool getGate (int i) const noexcept   { return (i >= 0 && i < 16) && gate[static_cast<size_t> (i)].load (std::memory_order_relaxed); }
    int  getPitch (int i) const noexcept  { return (i >= 0 && i < 16) ? pitch[static_cast<size_t> (i)].load (std::memory_order_relaxed) : 0; }
    bool getAccent (int i) const noexcept { return (i >= 0 && i < 16) && accent[static_cast<size_t> (i)].load (std::memory_order_relaxed); }

    void loadPreset (int idx) noexcept
    {
        static constexpr int kP[6][16] = {
            { 0, 0, 1, 0,   3, 0, 12, 0,  7, 0, 8, 0,   12, 8, 3, 1 },  // 0: Dark Phrygian Riff (+1 evil half-step!)
            { 0, 12, 0, 12, 3, 15, 0, 12, 7, 19, 8, 12, 11, 12, 7, 3 }, // 1: Harmonic Minor Gothic Hook (+11 leading tone!)
            { 0, 12, 0, 12, 0, 12, 7, 12, 0, 12, 0, 12, 1, 12, 7, 12 }, // 2: EBM Octave Hammer
            { 0, 0, 0, 3,   0, 0, 7, 0,   0, 0, 10, 0,  12, 10, 7, 3 }, // 3: Acid 303 Line
            { 0, 1, 6, 7,   0, 1, 6, 12,  0, 3, 6, 8,   12, 8, 6, 1 },  // 4: Locrian Tritone Assault
            { 0, 7, 12, 15, 12, 7, 3, 7,  0, 7, 12, 19, 15, 12, 8, 7 }  // 5: Nocturnal Minor Arp
        };
        static constexpr int kG[6][16] = {
            { 1,1,1,1, 1,1,1,1, 1,1,1,1, 1,1,1,1 },
            { 1,1,1,0, 1,1,1,1, 1,1,1,0, 1,1,1,1 },
            { 1,1,1,1, 1,1,1,1, 1,1,1,1, 1,1,1,1 },
            { 1,0,1,1, 1,0,1,0, 1,0,1,1, 1,1,1,0 },
            { 1,1,0,1, 1,1,0,1, 1,1,0,1, 1,1,1,1 },
            { 1,1,1,1, 1,1,1,1, 1,1,1,1, 1,1,1,1 }
        };
        const int p = ((idx % 6) + 6) % 6;
        for (int i = 0; i < 16; ++i) setStep (i, kG[p][i] != 0, kP[p][i], (i % 4 == 0));
    }

    void randomize (int scaleIdx = 0, int numSteps = 16, uint32_t seed = 0)
    {
        // 0:Dark Phrygian, 1:Harmonic Minor, 2:EBM Octave/5th, 3:Locrian Tritone, 4:Natural Minor
        static constexpr int kScales[5][8] = {
            { 0, 1, 3, 5, 7, 8, 12, 13 },  // Dark Phrygian (+1 flat-2nd & +8 flat-6th!)
            { 0, 2, 3, 7, 8, 11, 12, 15 }, // Harmonic Minor (gothic +11 major-7th!)
            { 0, 0, 7, 12, 0, 12, -12, 7 },// EBM Octave / 5th Hammer
            { 0, 1, 3, 6, 8, 10, 12, 6 },  // Locrian Tritone (+1 & +6 evil tritone!)
            { 0, 2, 3, 5, 7, 8, 10, 12 }   // Natural Minor
        };
        const int sc = juce::jlimit (0, 4, scaleIdx);
        const int nSt = juce::jlimit (2, 16, numSteps);
        std::mt19937 r (seed != 0 ? seed : std::random_device{}());
        std::uniform_int_distribution<int> sD (0, 7), gD (0, 9);
        for (int i = 0; i < 16; ++i)
        {
            const int src = i % nSt;
            const bool isAnchor = (src == 0) || (nSt >= 8 && src % 4 == 0 && gD (r) < 5);
            setStep (i, (src == 0) || gD (r) < 8, isAnchor ? 0 : kScales[sc][sD (r)], (src % 4 == 0) || gD (r) == 0);
        }
    }

    bool exportMidiFile (const juce::File& file, double bpm, int rootNote = 36, int numSteps = 16,
                         double stepBeats = 0.25, float gateLen01 = 0.62f) const
    {
        juce::MidiMessageSequence seq;
        constexpr int tpq = 960;
        const int stepTicks = juce::jmax (60, static_cast<int> (std::round (stepBeats * static_cast<double> (tpq))));
        const int gateTicks = juce::jlimit (24, stepTicks - 12, static_cast<int> (std::round (stepTicks * juce::jlimit (0.15f, 0.98f, gateLen01))));
        const int mpqn = juce::jlimit (200000, 2000000, static_cast<int> (std::round (60000000.0 / juce::jmax (30.0, bpm))));
        seq.addEvent (juce::MidiMessage::tempoMetaEvent (mpqn), 0.0);

        const int nSt = juce::jlimit (2, 16, numSteps);
        const int totalSteps = juce::jmax (16, nSt * (32 / nSt));
        for (int s = 0; s < totalSteps; ++s)
        {
            const int st = s % nSt;
            if (getGate (st))
            {
                const int note = juce::jlimit (0, 127, rootNote + getPitch (st));
                const juce::uint8 vel = static_cast<juce::uint8> (getAccent (st) ? 124 : 100);
                const double t0 = static_cast<double> (s * stepTicks);
                seq.addEvent (juce::MidiMessage::noteOn  (1, note, vel), t0);
                seq.addEvent (juce::MidiMessage::noteOff (1, note), t0 + gateTicks);
            }
        }
        seq.updateMatchedPairs();
        juce::MidiFile mf; mf.setTicksPerQuarterNote (tpq); mf.addTrack (seq);
        juce::FileOutputStream fos (file);
        return fos.openedOk() && mf.writeTo (fos);
    }

    void writeToXml (juce::XmlElement& parent) const
    {
        auto* el = parent.createNewChildElement ("HellgateSynthSeq");
        for (int i = 0; i < 16; ++i)
        {
            auto* st = el->createNewChildElement ("S");
            st->setAttribute ("i", i);
            st->setAttribute ("g", getGate (i) ? 1 : 0);
            st->setAttribute ("p", getPitch (i));
            st->setAttribute ("a", getAccent (i) ? 1 : 0);
        }
    }

    void readFromXml (const juce::XmlElement& parent)
    {
        if (const auto* el = getLastChildByName (parent, "HellgateSynthSeq"))
            for (const auto* st : el->getChildWithTagNameIterator ("S"))
                setStep (st->getIntAttribute ("i", -1), st->getIntAttribute ("g", 1) != 0,
                         st->getIntAttribute ("p", 0), st->getIntAttribute ("a", 0) != 0);
    }

private:
    std::array<std::atomic<bool>, 16> gate {};
    std::array<std::atomic<int>,  16> pitch {};
    std::array<std::atomic<bool>, 16> accent {};
};

//==============================================================================
// Polyphonic Dual-Wavetable + Unison + Analog Ladder / 303 / Comb Voice
//==============================================================================
struct SynthParams
{
    int   osc1Wave = 0, osc2Wave = 0;
    int   osc1Unison = 5, osc2Unison = 3;
    int   osc1WarpMode = 0;
    float osc1WtPos = 0.25f, osc1WarpAmt = 0.0f, osc1Detune = 0.45f, osc1Spread = 0.78f, osc1Mix = 0.92f;
    float osc2WtPos = 0.25f, osc2Semi = 0.0f, osc2Fine = 0.08f, osc2Detune = 0.32f, osc2Mix = 0.65f;
    float fmAmt = 0.0f, ringModAmt = 0.0f, subMix = 0.30f, noiseMix = 0.0f, analogDrift = 0.25f;

    int   fltMode = 0; // 0:Analog Ladder, 1:Crisp Silk, 2:TB-303 Diode, 3:HP, 4:BP, 5:K35 Scream, 6:Formant, 7:Comb
    float fltCut = 3800.0f, fltRes = 1.4f, fltDrive = 0.25f, fltEnvAmt = 0.45f, fltKeyTrack = 0.40f;
    bool  oscRetrig = false;
    float pitchEnvAmt = 0.0f;
    float ampA = 0.005f, ampD = 0.35f, ampS = 0.78f, ampR = 0.32f;
    float fltA = 0.004f, fltD = 0.28f, fltS = 0.25f, fltR = 0.28f;

    // Modulation Matrix, Mod Envelope, Glide & Pitch Bend
    float glideMs = 0.0f;
    float pitchBendSemi = 0.0f;
    float velToFlt = 0.25f;
    int   modEnvDest = 0;
    float modEnvAmt = 0.0f, modEnvA = 0.004f, modEnvD = 0.25f;

    float modLpfOct = 0.0f, modResAdd = 0.0f, modPitchSemi = 0.0f, modOsc2Semi = 0.0f;
    float modWt1Add = 0.0f, modWt2Add = 0.0f, modWarpAdd = 0.0f, modDetuneAdd = 0.0f;
    float modAmpMul = 1.0f, modPanAdd = 0.0f, modFmAdd = 0.0f;
    float modWheel = 0.0f;
};

//==============================================================================
// True Exponential Analog RC-Capacitor ADSR (Sylenth1 / Classic Virus Snap!)
// Replaces flat linear envelopes with snappy, musical analog decay & release!
//==============================================================================
class AnalogADSR
{
public:
    struct Parameters { float attack = 0.005f, decay = 0.25f, sustain = 0.8f, release = 0.25f; };

    void setSampleRate (double sr) noexcept { sampleRate = (sr > 1000.0) ? static_cast<float> (sr) : 44100.0f; }
    void setParameters (const Parameters& p) noexcept
    {
        atkCoeff = 1.0f - std::exp (-2.6f / (juce::jmax (0.0015f, p.attack)  * sampleRate));
        decCoeff = std::exp (-3.8f / (juce::jmax (0.008f, p.decay)   * sampleRate));
        relCoeff = std::exp (-4.2f / (juce::jmax (0.008f, p.release) * sampleRate));
        sustain  = juce::jlimit (0.0f, 1.0f, p.sustain);
    }

    void reset() noexcept { state = Idle; env = 0.0f; }
    void noteOn() noexcept { state = Attack; }
    void noteOff() noexcept { if (state != Idle) state = Release; }
    bool  isActive() const noexcept { return state != Idle; }
    bool  isReleasing() const noexcept { return state == Release; }
    float getLevel() const noexcept { return (state == Idle) ? 0.0f : env; }

    inline float getNextSample() noexcept
    {
        if (state == Idle) return 0.0f;
        if (state == Attack)
        {
            env += (1.12f - env) * atkCoeff;
            if (env >= 1.0f) { env = 1.0f; state = Decay; }
            return env;
        }
        if (state == Decay)
        {
            env = sustain + (env - sustain) * decCoeff;
            if (std::abs (env - sustain) < 1e-4f) { env = sustain; state = Sustain; }
            return env;
        }
        if (state == Sustain) { env = sustain; return env; }
        // Release
        env *= relCoeff;
        if (env < 1.5e-4f) { env = 0.0f; state = Idle; }
        return env;
    }

private:
    enum State { Idle, Attack, Decay, Sustain, Release };
    State state = Idle;
    float sampleRate = 44100.0f;
    float env = 0.0f, sustain = 0.8f;
    float atkCoeff = 0.01f, decCoeff = 0.999f, relCoeff = 0.999f;
};

class HellgateVoice
{
public:
    void prepare (double sr, uint32_t seed)
    {
        sampleRate = (sr > 1000.0) ? sr : 44100.0;
        osc1.prepare (sampleRate, seed);
        osc2.prepare (sampleRate, seed + 997u);
        fltL.prepare (sampleRate);
        fltR.prepare (sampleRate);
        ampEnv.setSampleRate (sampleRate);
        fltEnv.setSampleRate (sampleRate);
        modEnv.setSampleRate (sampleRate);
        rngState = seed | 1u;
        reset();
    }

    void reset()
    {
        active = false; midiNote = -1; currentNote = 60.0; age = 0; subPh = 0.0; acidEnv = 0.0f; acidAccent = 0.0f;
        ampEnv.reset(); fltEnv.reset(); modEnv.reset(); fltL.reset(); fltR.reset();
    }

    void startNote (int note, float vel, const SynthParams& p, int glideFromNote = -1, bool legato = false)
    {
        if (! active) // a used voice starts like a fresh one: its filter / mod envelope stopped somewhere in the release
        {
            ampEnv.reset(); fltEnv.reset(); modEnv.reset();
            fltL.reset(); fltR.reset();
        }
        midiNote = note;
        if (glideFromNote >= 0 && p.glideMs > 1.0f)
            currentNote = static_cast<double> (glideFromNote);
        else if (! legato || ! active)
            currentNote = static_cast<double> (note);

        velocity = juce::jlimit (0.15f, 1.0f, vel);
        active = true;
        age = 0;
        updateEnv (p);
        if (! legato)
        {
            acidEnv = 1.0f;
            acidAccent = (velocity > 0.86f) ? 1.0f : 0.0f;
            if (p.oscRetrig)
            {
                osc1.resetPhases (false);
                osc2.resetPhases (false);
                subPh = 0.0;
            }
            ampEnv.noteOn();
            fltEnv.noteOn();
            modEnv.noteOn();
        }
    }

    void stopNote (bool allowTail)
    {
        if (allowTail) { ampEnv.noteOff(); fltEnv.noteOff(); modEnv.noteOff(); }
        else           { ampEnv.reset(); fltEnv.reset(); modEnv.reset(); active = false; }
    }

    bool     isActive() const noexcept    { return active; }
    bool     isReleasing() const noexcept { return active && ampEnv.isReleasing(); }
    float    getEnvLevel() const noexcept { return active ? ampEnv.getLevel() : 0.0f; }
    int      getMidiNote() const noexcept { return midiNote; }
    float    getVelocity() const noexcept { return velocity; }
    uint64_t getAge() const noexcept      { return age; }

    void renderSample (float& outL, float& outR, const SynthParams& p) noexcept
    {
        if (! active) return;
        ++age;
        updateEnv (p);
        const float aEnv = ampEnv.getNextSample();
        const float fEnv = fltEnv.getNextSample();
        const float mEnv = modEnv.getNextSample();
        if (! ampEnv.isActive()) { active = false; return; }

        if (p.glideMs > 1.0f)
        {
            const double glideCoeff = std::exp (-1.0 / (static_cast<double> (p.glideMs) * 0.001 * sampleRate));
            currentNote = static_cast<double> (midiNote) + glideCoeff * (currentNote - static_cast<double> (midiNote));
        }
        else currentNote = static_cast<double> (midiNote);

        // Dedicated Mod Envelope routing (12 targets!)
        float meCut = 0.0f, meRes = 0.0f, mePit = 0.0f, meOsc2Pit = 0.0f;
        float meWt1 = 0.0f, meWt2 = 0.0f, meWarp = 0.0f, mePan = 0.0f, meFm = 0.0f, meDet = 0.0f, meAmp = 1.0f;
        const float meVal = mEnv * p.modEnvAmt;
        if      (p.modEnvDest == 1)  meCut     = meVal * 4.2f;
        else if (p.modEnvDest == 2)  meRes     = meVal * 2.2f;
        else if (p.modEnvDest == 3)  mePit     = meVal * 24.0f;
        else if (p.modEnvDest == 4)  meOsc2Pit = meVal * 24.0f;
        else if (p.modEnvDest == 5)  meWt1     = meVal * 0.85f;
        else if (p.modEnvDest == 6)  meWt2     = meVal * 0.85f;
        else if (p.modEnvDest == 7)  meWarp    = meVal * 0.85f;
        else if (p.modEnvDest == 8)  meAmp     = juce::jlimit (0.0f, 2.0f, 1.0f + meVal);
        else if (p.modEnvDest == 9)  mePan     = meVal * 0.85f;
        else if (p.modEnvDest == 10) meFm      = meVal * 0.65f;
        else if (p.modEnvDest == 11) meDet     = meVal * 0.55f;

        const double baseNote = currentNote
                              + static_cast<double> (p.pitchBendSemi)
                              + static_cast<double> (p.modPitchSemi)
                              + static_cast<double> (mePit)
                              + static_cast<double> (p.pitchEnvAmt * fEnv);
        const double f1 = 440.0 * std::pow (2.0, (baseNote - 69.0) / 12.0);
        const double f2 = 440.0 * std::pow (2.0, (baseNote + static_cast<double> (p.osc2Semi + p.modOsc2Semi + meOsc2Pit) + static_cast<double> (p.osc2Fine) * 0.5 - 69.0) / 12.0);

        const float effWt1  = juce::jlimit (0.0f, 1.0f, p.osc1WtPos + p.modWt1Add + meWt1);
        const float effWt2  = juce::jlimit (0.0f, 1.0f, p.osc2WtPos + p.modWt2Add + meWt2);
        const float effWarp = juce::jlimit (0.0f, 1.0f, p.osc1WarpAmt + p.modWarpAdd + meWarp);
        const float effDet1 = juce::jlimit (0.0f, 1.0f, p.osc1Detune + p.modDetuneAdd + meDet);
        const float effDet2 = juce::jlimit (0.0f, 1.0f, p.osc2Detune + p.modDetuneAdd + meDet);
        const float effFm   = juce::jlimit (0.0f, 1.0f, p.fmAmt + p.modFmAdd + meFm);

        float o2L = 0.0f, o2R = 0.0f;
        if (p.osc2Mix > 0.005f || effFm > 0.005f || p.ringModAmt > 0.005f || p.osc1WarpMode == 6)
            osc2.renderSample (f2, p.osc2Wave, effWt2, 0, 0.0f, p.osc2Unison, effDet2, p.osc1Spread, p.analogDrift, 0.0, o2L, o2R);

        float o1L = 0.0f, o1R = 0.0f;
        const double fmSig = static_cast<double> ((o2L + o2R) * 0.5f * (effFm + (p.osc1WarpMode == 6 ? effWarp * 0.75f : 0.0f)));
        osc1.renderSample (f1, p.osc1Wave, effWt1, p.osc1WarpMode, effWarp, p.osc1Unison, effDet1, p.osc1Spread, p.analogDrift, fmSig, o1L, o1R);

        // Beefy Virus / SH-101 Sub Oscillator (-1 octave Sine + Bandlimited PolyBLEP Sub-Square for massive 80-160 Hz EBM chest punch!)
        const double subDt = juce::jlimit (1e-5, 0.44, (f1 * 0.5) / sampleRate);
        subPh += subDt;
        if (subPh >= 1.0) subPh -= 1.0;
        const float subSin = static_cast<float> (std::sin (subPh * juce::MathConstants<double>::twoPi));
        float subSq = (subPh < 0.5) ? 1.0f : -1.0f;
        subSq += HellgateWtOscillator::polyBlep (subPh, subDt);
        subSq -= HellgateWtOscillator::polyBlep (std::fmod (subPh + 0.5, 1.0), subDt);
        const float sub = (subSin * 0.62f + subSq * 0.38f) * p.subMix * 0.72f;

        // Crisp air noise
        rngState ^= rngState << 13; rngState ^= rngState >> 17; rngState ^= rngState << 5;
        const float n = (static_cast<float> (rngState & 0xffffu) / 32767.5f - 1.0f) * p.noiseMix * 0.42f;

        // Ring modulation
        const float effRm = juce::jlimit (0.0f, 1.0f, p.ringModAmt + p.modFmAdd * 0.35f);
        const float rmL = o1L * o2L * 1.45f;
        const float rmR = o1R * o2R * 1.45f;

        // RMS-normalized oscillator mixer: blending OSC1 + OSC2 + Sub changes TONE & WEIGHT, never random volume jumps!
        const float rawL = (o1L * p.osc1Mix + o2L * p.osc2Mix) * (1.0f - effRm * 0.55f) + rmL * effRm + sub + n;
        const float rawR = (o1R * p.osc1Mix + o2R * p.osc2Mix) * (1.0f - effRm * 0.55f) + rmR * effRm + sub + n;
        const float mixEnergy = std::sqrt (juce::jmax (0.68f, p.osc1Mix * p.osc1Mix + p.osc2Mix * p.osc2Mix + p.subMix * p.subMix * 0.45f));
        const float mixL = rawL / mixEnergy;
        const float mixR = rawR / mixEnergy;

        const bool is303 = (p.fltMode == 2);
        float effFltEnv = fEnv;
        if (is303)
        {
            const float tau = juce::jmax (0.018f, p.fltD * (acidAccent > 0.5f ? 0.52f : 0.78f));
            acidEnv *= std::exp (-1.0f / (tau * static_cast<float> (sampleRate)));
            effFltEnv = p.fltS + (1.0f - p.fltS) * acidEnv;
        }
        const float velOct = (velocity - 0.5f) * p.velToFlt * 2.4f;
        const float keyOct = static_cast<float> ((currentNote - 60.0) / 12.0) * p.fltKeyTrack;
        const float cutOct = p.fltEnvAmt * effFltEnv * (is303 ? (5.0f + acidAccent * 1.1f) : 4.2f) + p.modLpfOct + meCut + velOct + keyOct;
        const float effCut = juce::jlimit (28.0f, 18500.0f, p.fltCut * std::pow (2.0f, cutOct));
        const float effRes = juce::jlimit (0.58f, 4.2f, p.fltRes + p.modResAdd + meRes);

        float fL = fltL.processSample (mixL, effCut, effRes, p.fltMode, p.fltDrive);
        float fR = fltR.processSample (mixR, effCut, effRes, p.fltMode, p.fltDrive);

        // Surge XT Per-Voice Post-Filter Asymmetric Waveshaper (only engages above 22% drive so clean saws stay glassy & razor-sharp!)
        if (p.fltDrive > 0.22f)
        {
            const float drvNorm = (p.fltDrive - 0.22f) / 0.78f;
            const float wsDrv = 1.0f + drvNorm * 2.4f;
            const float wsComp = 1.0f / (1.0f + (wsDrv - 1.0f) * 0.36f);
            auto voiceShape = [&] (float x) noexcept -> float
            {
                const float g = x * wsDrv;
                return std::tanh (g + 0.14f * g * g) * wsComp;
            };
            const float wsMix = juce::jlimit (0.0f, 0.72f, drvNorm * 0.80f);
            fL = fL * (1.0f - wsMix) + voiceShape (fL) * wsMix;
            fR = fR * (1.0f - wsMix) + voiceShape (fR) * wsMix;
        }

        const float pan = juce::jlimit (-1.0f, 1.0f, p.modPanAdd + mePan);
        const float pL = 1.0f - juce::jmax (0.0f,  pan * 0.7f);
        const float pR = 1.0f - juce::jmax (0.0f, -pan * 0.7f);
        // Commercial Sylenth1 / Serum 2 studio level (~ -10 dBFS single note, clean headroom on held notes & chords!)
        const float g = aEnv * velocity * p.modAmpMul * meAmp * (is303 ? (0.66f + acidAccent * 0.10f) : 0.54f);
        outL += fL * g * pL;
        outR += fR * g * pR;
    }

private:
    void updateEnv (const SynthParams& p) noexcept
    {
        ampEnv.setParameters ({ juce::jmax (0.0015f, p.ampA), juce::jmax (0.01f, p.ampD), p.ampS, juce::jmax (0.01f, p.ampR) });
        fltEnv.setParameters ({ juce::jmax (0.0015f, p.fltA), juce::jmax (0.01f, p.fltD), p.fltS, juce::jmax (0.01f, p.fltR) });
        modEnv.setParameters ({ juce::jmax (0.0015f, p.modEnvA), juce::jmax (0.01f, p.modEnvD), 0.0f, juce::jmax (0.01f, p.modEnvD) });
    }

    double sampleRate = 44100.0;
    bool active = false;
    int midiNote = -1;
    double currentNote = 60.0;
    float velocity = 0.85f;
    uint64_t age = 0;
    double subPh = 0.0;
    float acidEnv = 0.0f, acidAccent = 0.0f;
    uint32_t rngState = 12345u;
    HellgateWtOscillator osc1, osc2;
    HellgateFilter fltL, fltR;
    AnalogADSR ampEnv, fltEnv, modEnv;
};

//==============================================================================
// 8-Part Aggrotech Drum Synthesizer (incl. White-Noise Snare & Gabber Kick!)
//==============================================================================
struct AggroDrumParams
{
    int   model = 0; // 0..3 models per drum pad
    float pitch = 0.5f, decay = 0.5f, tone = 0.6f, drive = 0.35f, level = 0.85f, pan = 0.0f;
};

class AggroDrumVoice
{
public:
    void prepare (double sr, int padIndex)
    {
        sampleRate = (sr > 1000.0) ? sr : 44100.0;
        pad = padIndex;
        rng = 0x9e3779b9u ^ static_cast<uint32_t> (padIndex * 7919 + 17);
        reset();
    }

    void reset() { active = false; t = 0.0; ph1 = ph2 = 0.0; lpState = hpState = prevIn = 0.0f; }

    void trigger (float velocity)
    {
        active = true;
        vel = juce::jlimit (0.15f, 1.0f, velocity);
        t = 0.0;
        ph1 = ph2 = 0.0;
    }

    void choke() { active = false; }

    void renderSample (float& outL, float& outR, const AggroDrumParams& p) noexcept
    {
        if (! active) return;
        const double dt = 1.0 / sampleRate;
        const float pitchMul = std::pow (2.0f, (p.pitch - 0.5f) * 2.0f);
        const float decSec   = 0.04f + p.decay * (pad == 7 ? 1.40f : (pad == 0 || pad == 4 ? 0.65f : 0.38f));
        const float env      = std::exp (static_cast<float> (-t / static_cast<double> (decSec)));
        if (env < 0.0008f && t > 0.015) { active = false; return; }

        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        const float white = static_cast<float> (rng & 0xffffu) / 32767.5f - 1.0f;
        float s = 0.0f;

        const int m = juce::jlimit (0, 49, p.model);
        const int topo = m % 10;
        const int flv  = m / 10; // 0:Standard, 1:Sub/Dark, 2:Tight, 3:Overdrive, 4:Harsh/Bright
        static constexpr float kFlvPitch[5] = { 1.00f, 0.86f, 1.08f, 0.96f, 1.18f };
        static constexpr float kFlvDec[5]   = { 1.00f, 1.22f, 0.68f, 1.08f, 0.92f };
        static constexpr float kFlvDrv[5]   = { 1.00f, 0.92f, 1.05f, 1.48f, 1.32f };
        static constexpr float kFlvTone[5]  = { 0.00f, -0.18f, 0.08f, 0.12f, 0.25f };

        const float effPitchMul = pitchMul * kFlvPitch[flv];
        const float effDecay    = juce::jlimit (0.04f, 1.0f, p.decay * kFlvDec[flv]);
        const float effTone     = juce::jlimit (0.05f, 1.0f, p.tone + kFlvTone[flv]);
        const float effDrive    = juce::jlimit (0.0f,  1.2f, p.drive * kFlvDrv[flv] + (flv == 3 ? 0.25f : 0.0f));

        if (pad == 0) // AGG KICK (50 Models: 10 Synthesis Topologies x 5 Sonic Flavors)
        {
            static constexpr float kFStart[10] = { 185, 390, 290, 220, 150, 320, 480, 250, 560, 340 };
            static constexpr float kFEnd[10]   = {  50,  46,  48,  52,  40,  55,  58,  45,  49,  44 };
            static constexpr float kPDec[10]   = { 0.022f, 0.011f, 0.019f, 0.026f, 0.032f, 0.012f, 0.015f, 0.017f, 0.009f, 0.024f };
            static constexpr float kDrv[10]    = { 1.15f, 3.2f, 3.8f, 2.0f, 1.05f, 1.35f, 2.5f, 3.4f, 2.8f, 4.2f };

            const float fStart = kFStart[topo] * effPitchMul;
            const float fEnd   = kFEnd[topo] * effPitchMul;
            const float pEnv   = std::exp (static_cast<float> (-t / static_cast<double> (kPDec[topo] + (1.0f - effTone) * 0.014f)));
            const float f      = fEnd + (fStart - fEnd) * pEnv;
            ph1 += static_cast<double> (f) * dt; if (ph1 >= 1.0) ph1 -= 1.0;

            float body = std::sin (static_cast<float> (ph1 * juce::MathConstants<double>::twoPi));
            if (topo == 1) // Hardstyle Tok + Distorted Reverse-Bass Tail
            {
                const float tok = std::sin (static_cast<float> (ph1 * juce::MathConstants<double>::twoPi * (3.2 + flv * 0.3))) * std::exp (static_cast<float> (-t / 0.016)) * 0.85f;
                const float tail = (t > 0.032) ? std::tanh (std::sin (static_cast<float> (ph1 * juce::MathConstants<double>::twoPi)) * 3.4f) * 0.85f : 0.0f;
                body = body * 0.55f + tok + tail * 0.55f;
            }
            else if (topo == 6) // Metallic Anvil Kick
            {
                ph2 += static_cast<double> (f * (3.17f + flv * 0.25f)) * dt; if (ph2 >= 1.0) ph2 -= 1.0;
                body += std::sin (static_cast<float> (ph2 * juce::MathConstants<double>::twoPi)) * std::exp (static_cast<float> (-t / 0.035)) * 0.55f;
            }
            else if (topo == 7) // Rawstep Crunch (wavefolded sub)
            {
                body = std::sin (body * (2.6f + flv * 0.25f));
            }
            else if (topo == 8) // Cyber Piezo Kick (sharp high-freq piezo knock)
            {
                ph2 += static_cast<double> ((1100.0f + flv * 220.0f) * effPitchMul) * dt; if (ph2 >= 1.0) ph2 -= 1.0;
                body = body * 0.72f + std::sin (static_cast<float> (ph2 * juce::MathConstants<double>::twoPi)) * std::exp (static_cast<float> (-t / 0.008)) * 0.85f;
            }
            else if (topo == 9) // Nuclear Dist Kick (hard-clipped square-sine blend)
            {
                body = juce::jlimit (-0.75f, 0.75f, body * 2.4f) * 1.15f;
            }

            const float click = white * std::exp (static_cast<float> (-t / (0.0025 + flv * 0.0006))) * (0.20f + effTone * 0.45f);
            const float kEnv  = std::exp (static_cast<float> (-t / (0.12 + effDecay * (topo == 1 || topo == 2 || topo == 9 ? 0.36 : 0.25))));
            s = std::tanh ((body + click) * (kDrv[topo] + effDrive * 2.5f)) * kEnv * 0.90f;
        }
        else if (pad == 1) // NOISE SNARE (50 Models)
        {
            static constexpr float kSnBody[10] = { 195, 185, 210, 190, 245, 175, 205, 310, 165, 275 };
            const float fBody = kSnBody[topo] * effPitchMul;
            const float pEnv  = std::exp (static_cast<float> (-t / (topo == 7 || topo == 9 ? 0.042 : 0.018)));
            ph1 += static_cast<double> (fBody * (1.0f + pEnv * (topo == 7 || topo == 9 ? 2.4f : 1.1f))) * dt;
            if (ph1 >= 1.0) ph1 -= 1.0;
            const float body = std::sin (static_cast<float> (ph1 * juce::MathConstants<double>::twoPi)) * std::exp (static_cast<float> (-t / (topo == 5 ? 0.032 : 0.052)));

            const float hpCut = (topo == 1 || topo == 8 ? 0.045f : 0.09f) + effTone * 0.32f;
            hpState += hpCut * (white - hpState);
            const float crispNoise = (white - hpState);
            const float gateDur = (topo == 1 ? 0.22f : (topo == 8 ? 0.16f : 0.11f)) + effDecay * (topo == 1 ? 0.28f : 0.20f);
            const float noiseEnv = (topo == 0 || topo == 1 || topo == 8)
                ? (t < gateDur ? (0.85f + 0.15f * std::exp (static_cast<float> (-t / 0.03))) : std::exp (static_cast<float> (-(t - gateDur) / 0.016)))
                : std::exp (static_cast<float> (-t / (topo == 5 ? (0.055 + effDecay * 0.14) : (0.095 + effDecay * 0.24))));

            if (topo == 0 || topo == 1) s = body * 0.50f + crispNoise * noiseEnv * (0.88f + effTone * 0.35f);
            else if (topo == 2 || topo == 5) s = body * 0.72f + crispNoise * noiseEnv * 0.78f;
            else if (topo == 3)
            {
                const float burst = (t < 0.026) ? (0.35f + 0.65f * std::abs (std::sin (static_cast<float> (t * 280.0)))) : 1.0f;
                s = body * 0.48f + crispNoise * noiseEnv * burst * 0.88f;
            }
            else if (topo == 4 || topo == 9)
            {
                ph2 += static_cast<double> (fBody * (2.73f + flv * 0.31f)) * dt; if (ph2 >= 1.0) ph2 -= 1.0;
                s = body * 0.42f + std::sin (static_cast<float> (ph2 * juce::MathConstants<double>::twoPi)) * noiseEnv * 0.46f + crispNoise * noiseEnv * 0.74f;
            }
            else if (topo == 6)
            {
                const float raw = body * 0.55f + crispNoise * noiseEnv * 0.85f;
                const float steps = 6.0f + static_cast<float> (flv) * 2.0f;
                s = std::round (raw * steps) / steps;
            }
            else if (topo == 8) // Pure Aggrotech Noise Blast Snare
            {
                s = body * 0.28f + crispNoise * noiseEnv * 1.15f;
            }
            else // Acid Pitched Snare
            {
                s = std::tanh (body * 2.4f) * 0.65f + crispNoise * noiseEnv * 0.72f;
            }
            s = std::tanh (s * (1.25f + effDrive * 2.2f)) * 0.88f;
        }
        else if (pad == 2) // HARSH CLAP (50 Models)
        {
            hpState += (0.12f + effTone * 0.36f + (topo % 5) * 0.035f) * (white - hpState);
            const float n = white - hpState;
            const double spacing = 0.0065 + (topo % 5) * 0.0028 + flv * 0.0008;
            const float multi = (t < spacing * (topo == 8 ? 2.5 : 3.5))
                ? (std::fmod (t, spacing) < spacing * 0.45 ? 1.0f : 0.12f)
                : std::exp (static_cast<float> (-(t - spacing * 3.5) / (0.042 + effDecay * (topo == 4 || topo == 9 ? 0.34 : 0.20))));
            s = std::tanh (n * multi * (1.55f + effDrive * 3.0f)) * 0.85f;
            if (topo == 2) { ph1 += static_cast<double> (1350.0f * effPitchMul) * dt; if (ph1 >= 1.0) ph1 -= 1.0; s += std::sin (static_cast<float> (ph1 * juce::MathConstants<double>::twoPi)) * multi * 0.28f; }
            if (topo == 6 || topo == 7) s = std::round (s * (7.0f + flv * 2.0f)) / (7.0f + flv * 2.0f);
        }
        else if (pad == 3 || pad == 4) // CL HAT / OP HAT (50 Models each: Authentic 6-Osc TR-909 + 808 + Crisp Metal)
        {
            const float hatDec = (pad == 3) ? (0.013f + effDecay * (0.042f + (topo % 4) * 0.015f))
                                            : (0.10f  + effDecay * (0.26f  + (topo % 4) * 0.085f));
            const float hEnv = std::exp (static_cast<float> (-t / static_cast<double> (hatDec)));
            if (hEnv < 0.001f) { active = false; return; }

            static constexpr double kHatFreqs[6] = { 263.0, 400.0, 421.0, 474.0, 587.0, 845.0 };
            const double scale = (0.88 + (topo % 5) * 0.15 + flv * 0.07) * (1.0 + static_cast<double> (effPitchMul) * 0.72);
            float metalSum = 0.0f;
            for (int k = 0; k < 6; ++k)
            {
                hatPh[static_cast<size_t> (k)] += kHatFreqs[k] * scale * dt;
                if (hatPh[static_cast<size_t> (k)] >= 1.0) hatPh[static_cast<size_t> (k)] -= 1.0;
                metalSum += (hatPh[static_cast<size_t> (k)] < 0.5 ? 1.0f : -1.0f);
            }
            const float metal = metalSum * 0.17f;
            const float src = (topo == 1 || topo == 3 || topo == 8) ? (metal * 0.74f + white * 0.40f)
                            : (topo == 2 || topo == 7)              ? (white * 0.85f + metal * 0.24f)
                            : (white * 0.62f + metal * 0.55f);

            const float hpCutHz = juce::jlimit (3200.0f, 12500.0f, (topo == 4 ? 4200.0f : 5600.0f) + effTone * 5600.0f);
            const float a = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * hpCutHz / static_cast<float> (sampleRate));
            hpState += a * (src - hpState); const float hp1 = src - hpState;
            lpState += a * (hp1 - lpState); const float hp2 = hp1 - lpState;

            const float snap = std::exp (static_cast<float> (-t / 0.003)) * 0.32f;
            s = std::tanh (hp2 * (1.5f + effDrive * 2.0f)) * (hEnv + snap * hEnv) * 0.76f;
            if (topo == 6) s = std::round (s * (8.0f + flv * 2.0f)) / (8.0f + flv * 2.0f);
        }
        else if (pad == 5) // ZAP / RIM (50 Models)
        {
            const float fStart = (850.0f + static_cast<float> (topo) * 240.0f + flv * 140.0f) * effPitchMul;
            const float fEnd   = (80.0f  + static_cast<float> (topo % 5) * 85.0f) * effPitchMul;
            const float f = fEnd + (fStart - fEnd) * std::exp (static_cast<float> (-t / (0.018 + (topo % 4) * 0.014)));
            ph1 += static_cast<double> (f) * dt; if (ph1 >= 1.0) ph1 -= 1.0;
            ph2 += static_cast<double> (f * (1.65f + (topo % 5) * 0.48f)) * dt; if (ph2 >= 1.0) ph2 -= 1.0;
            const float z = std::sin (static_cast<float> (ph1 * juce::MathConstants<double>::twoPi + std::sin (ph2 * juce::MathConstants<double>::twoPi) * (1.1f + effTone * 3.8f)));
            s = std::tanh (z * (1.4f + effDrive * 3.0f)) * env * 0.85f;
        }
        else if (pad == 6) // DIST TOM (50 Models)
        {
            const float f = (62.0f + static_cast<float> (topo % 5) * 22.0f + (100.0f + topo * 18.0f) * std::exp (static_cast<float> (-t / (0.032 + flv * 0.008)))) * effPitchMul;
            ph1 += static_cast<double> (f) * dt; if (ph1 >= 1.0) ph1 -= 1.0;
            float raw = std::sin (static_cast<float> (ph1 * juce::MathConstants<double>::twoPi));
            if (topo == 4 || topo == 7) raw += white * 0.16f;
            if (topo == 8) { ph2 += static_cast<double> (f * 2.41f) * dt; if (ph2 >= 1.0) ph2 -= 1.0; raw += std::sin (static_cast<float> (ph2 * juce::MathConstants<double>::twoPi)) * 0.42f; }
            s = std::tanh (raw * (1.5f + effDrive * 3.2f)) * env * 0.85f;
        }
        else // NOISE FX / CRASH / SWEEP (50 Models)
        {
            hpState += (0.06f + effTone * 0.42f + (topo % 5) * 0.045f) * (white - hpState);
            const float n = (topo % 2 == 1) ? white : (white - hpState);
            const float sweepEnv = (topo == 1 || topo == 5) ? (1.0f - env) * env * 3.2f : env;
            float raw = n * sweepEnv;
            if (topo == 3 || topo == 8 || topo == 9)
            {
                const float f = (topo == 9 ? 55.0f : 320.0f + topo * 75.0f) * effPitchMul;
                ph1 += static_cast<double> (f * (1.0f + env * 1.5f)) * dt; if (ph1 >= 1.0) ph1 -= 1.0;
                raw = raw * 0.65f + std::sin (static_cast<float> (ph1 * juce::MathConstants<double>::twoPi)) * env * 0.65f;
            }
            s = std::tanh (raw * (1.3f + effDrive * 2.8f)) * 0.72f;
            if (topo == 6 || topo == 7) s = std::round (s * (6.0f + flv * 2.0f)) / (6.0f + flv * 2.0f);
        }

        const float g = s * vel * p.level * 0.78f;
        const float p01 = 0.5f * (juce::jlimit (-1.0f, 1.0f, p.pan) + 1.0f);
        outL += g * (1.25f - p01 * 0.5f);
        outR += g * (0.75f + p01 * 0.5f);
        t += dt;
    }

private:
    double sampleRate = 44100.0;
    int pad = 0;
    bool active = false;
    float vel = 1.0f;
    double t = 0.0, ph1 = 0.0, ph2 = 0.0;
    std::array<double, 6> hatPh {};
    float lpState = 0.0f, hpState = 0.0f, prevIn = 0.0f;
    uint32_t rng = 1u;
};

//==============================================================================
// DS Thorn-Style 16-Step Rhythmic Glitch Sequencer (Repeat, Reverse, Crush, Tape, Gate!)
//==============================================================================
class HellgateGlitchSeq
{
public:
    HellgateGlitchSeq() { loadPreset (0); }

    // 0:Off, 1:Rep 1/16, 2:Rep 1/32, 3:Rep 1/64, 4:Reverse, 5:Bitcrush, 6:Tape-Stop, 7:Hard Gate
    void setStep (int idx, int mode) noexcept
    {
        if (idx >= 0 && idx < 16)
            steps[static_cast<size_t> (idx)].store (juce::jlimit (0, 7, mode), std::memory_order_relaxed);
    }

    int getStep (int idx) const noexcept
    {
        if (idx < 0 || idx >= 16) return 0;
        return steps[static_cast<size_t> (idx)].load (std::memory_order_relaxed);
    }

    void loadPreset (int idx) noexcept
    {
        static constexpr int kP[4][16] = {
            { 0,0,0,2, 0,0,7,0, 0,0,0,3, 0,4,0,6 }, // 0: Cyber Stutter
            { 0,0,2,2, 0,5,0,0, 0,0,3,3, 0,5,6,7 }, // 1: Brutal Glitch
            { 0,0,0,0, 4,0,0,2, 0,0,0,0, 4,0,6,0 }, // 2: Reverse & Tape
            { 0,7,0,2, 0,7,5,0, 0,7,0,3, 0,4,5,6 }  // 3: Industrial Chop
        };
        const int p = ((idx % 4) + 4) % 4;
        for (int i = 0; i < 16; ++i) setStep (i, kP[p][i]);
    }

    void randomize()
    {
        std::mt19937 r (std::random_device{}());
        std::uniform_int_distribution<int> d (0, 15);
        for (int i = 0; i < 16; ++i)
        {
            const int v = d (r);
            // Keep groove musical: ~55% clean, ~45% glitch bursts (especially on off-beats & turnarounds)
            setStep (i, (i % 4 == 0 && v < 12) ? 0 : (v < 8 ? 0 : (1 + (v % 7))));
        }
    }

    void prepare (double sr)
    {
        sampleRate = (sr > 1000.0) ? sr : 44100.0;
        bufL.assign (kBufSize, 0.0f);
        bufR.assign (kBufSize, 0.0f);
        writePos = 0; lastStep = -1; stepSampleCount = 0;
        sliceStart = 0; tapeReadOffset = 0.0; tapeSpeed = 1.0;
        crushHoldL = crushHoldR = 0.0f; crushCnt = 0.0f;
    }

    void processSample (double stepPos, double stepSamples, float mix01, float& l, float& r, int& outStep, int numSteps = 16) noexcept
    {
        bufL[static_cast<size_t> (writePos)] = l;
        bufR[static_cast<size_t> (writePos)] = r;

        const int st = static_cast<int> (std::floor (stepPos)) % juce::jlimit (2, 16, numSteps);
        outStep = st;
        const int mode = getStep (st);

        if (st != lastStep)
        {
            lastStep = st;
            stepSampleCount = 0;
            sliceStart = writePos;
            tapeReadOffset = 0.0;
            tapeSpeed = 1.0;
        }

        float gl = l, gr = r;
        const int stLen = juce::jmax (64, static_cast<int> (stepSamples));

        if (mode == 1 || mode == 2 || mode == 3) // Repeat 1/16, 1/32, 1/64
        {
            const int div = (mode == 1) ? 1 : (mode == 2 ? 2 : 4);
            const int repLen = juce::jmax (32, stLen / div);
            const int posInRep = stepSampleCount % repLen;
            // 1/16 fills the whole step, so it repeats the previous step; the shorter ones loop the start of this step
            const int rIdx = (sliceStart - (mode == 1 ? repLen : 0) + posInRep) & kBufMask;
            // Smooth 32-sample edge fade to prevent clicks
            const float fade = (posInRep < 32) ? (static_cast<float> (posInRep) / 32.0f)
                             : ((repLen - posInRep < 32) ? (static_cast<float> (repLen - posInRep) / 32.0f) : 1.0f);
            gl = bufL[static_cast<size_t> (rIdx)] * (0.25f + 0.75f * fade);
            gr = bufR[static_cast<size_t> (rIdx)] * (0.25f + 0.75f * fade);
        }
        else if (mode == 4) // Reverse previous step slice!
        {
            const int back = juce::jlimit (1, kBufSize - 2, stepSampleCount + 1);
            const int rIdx = (sliceStart - back + kBufSize) & kBufMask;
            const float fade = (stepSampleCount < 48) ? (static_cast<float> (stepSampleCount) / 48.0f) : 1.0f;
            gl = bufL[static_cast<size_t> (rIdx)] * fade;
            gr = bufR[static_cast<size_t> (rIdx)] * fade;
        }
        else if (mode == 5) // Bitcrush / SRR Glitch Burst
        {
            crushCnt += 1.0f;
            if (crushCnt >= 7.0f)
            {
                crushCnt -= 7.0f;
                crushHoldL = std::round (l * 10.0f) / 10.0f;
                crushHoldR = std::round (r * 10.0f) / 10.0f;
            }
            gl = crushHoldL; gr = crushHoldR;
        }
        else if (mode == 6) // Tape-Stop Pitch-Down Brake!
        {
            tapeSpeed = juce::jmax (0.08, 1.0 - static_cast<double> (stepSampleCount) / static_cast<double> (stLen) * 0.92);
            const int r0 = (sliceStart + static_cast<int> (tapeReadOffset)) & kBufMask;
            const int r1 = (r0 + 1) & kBufMask;
            const float fr = static_cast<float> (tapeReadOffset - std::floor (tapeReadOffset));
            gl = bufL[static_cast<size_t> (r0)] + fr * (bufL[static_cast<size_t> (r1)] - bufL[static_cast<size_t> (r0)]);
            gr = bufR[static_cast<size_t> (r0)] + fr * (bufR[static_cast<size_t> (r1)] - bufR[static_cast<size_t> (r0)]);
            tapeReadOffset += tapeSpeed; // after reading, so the tape never runs ahead of the recording
        }
        else if (mode == 7) // Sharp Hard Gate / Mute Chop
        {
            const float env = (stepSampleCount < 64) ? (1.0f - static_cast<float> (stepSampleCount) / 64.0f) : 0.0f;
            gl = l * env; gr = r * env;
        }

        if (mode > 0)
        {
            l = l * (1.0f - mix01) + gl * mix01;
            r = r * (1.0f - mix01) + gr * mix01;
        }

        writePos = (writePos + 1) & kBufMask;
        ++stepSampleCount;
    }

    void writeToXml (juce::XmlElement& parent) const
    {
        auto* el = parent.createNewChildElement ("HellgateGlitchSeq");
        juce::String s;
        for (int i = 0; i < 16; ++i) s << getStep (i);
        el->setAttribute ("steps", s);
    }

    void readFromXml (const juce::XmlElement& parent)
    {
        if (const auto* el = getLastChildByName (parent, "HellgateGlitchSeq"))
        {
            const auto s = el->getStringAttribute ("steps");
            if (s.length() == 16)
                for (int i = 0; i < 16; ++i) setStep (i, s[i] - '0');
        }
    }

private:
    static constexpr int kBufSize = 131072;
    static constexpr int kBufMask = kBufSize - 1;
    std::array<std::atomic<int>, 16> steps {};
    double sampleRate = 44100.0;
    std::vector<float> bufL, bufR;
    int writePos = 0, lastStep = -1, stepSampleCount = 0, sliceStart = 0;
    double tapeReadOffset = 0.0, tapeSpeed = 1.0;
    float crushHoldL = 0.0f, crushHoldR = 0.0f, crushCnt = 0.0f;
};

//==============================================================================
// 8x16 Aggrotech Drum Sequencer + MIDI File Export
//==============================================================================
class AggroDrumSeq
{
public:
    AggroDrumSeq() { loadPattern (0); }

    void setHit (int pad, int step, bool on) noexcept
    {
        if (pad >= 0 && pad < kNumDrumPads && step >= 0 && step < kNumSeqSteps)
            grid[static_cast<size_t> (pad)][static_cast<size_t> (step)].store (on, std::memory_order_relaxed);
    }
    bool getHit (int pad, int step) const noexcept
    {
        if (pad < 0 || pad >= kNumDrumPads || step < 0 || step >= kNumSeqSteps) return false;
        return grid[static_cast<size_t> (pad)][static_cast<size_t> (step)].load (std::memory_order_relaxed);
    }

    void clearAll() noexcept
    {
        for (int p = 0; p < kNumDrumPads; ++p)
            for (int s = 0; s < kNumSeqSteps; ++s) setHit (p, s, false);
    }

    void setMask (int pad, uint16_t mask) noexcept
    {
        for (int s = 0; s < 16; ++s) setHit (pad, s, ((mask >> (15 - s)) & 1u) != 0);
    }

    void loadPattern (int idx) noexcept
    {
        clearAll();
        const int p = ((idx % 4) + 4) % 4;
        if (p == 0) // 0: Classic Aggrotech 4/4 Club Stomp
        {
            setMask (0, 0x8888); // 4-on-the-floor Kick (1, 5, 9, 13)
            setMask (1, 0x0808); // Gated White-Noise Snare on 2 & 4 (5, 13)
            setMask (4, 0x2222); // Classic driving offbeat Open Hat (3, 7, 11, 15)
        }
        else if (p == 1) // 1: Dark EBM 4/4 Drive
        {
            setMask (0, 0x8888); // Solid 4/4 Kick
            setMask (1, 0x0808); // White-Noise Snare on 2 & 4
            setMask (2, 0x0808); // Subtle Clap layer on 2 & 4
            setMask (3, 0xAAAA); // Tight 8th Closed Hats
            setMask (4, 0x2222); // Offbeat Open Hats
        }
        else if (p == 2) // 2: Industrial 4/4 + 16th Kick Turnaround
        {
            setMask (0, 0x8889); // 4/4 Kick + 16th pickup on step 16
            setMask (1, 0x0808); // White-Noise Snare on 2 & 4
            setMask (3, 0x5555); // Crisp off-16th Closed Hat drive
            setMask (4, 0x2222); // Offbeat Open Hat
        }
        else // 3: Hard 4/4 Club Assault (Heavy Kick + Double Snare Fill)
        {
            setMask (0, 0x8888); // Relentless 4/4 Kick
            setMask (1, 0x080A); // White-Noise Snare on 2 & 4 + 15th snap
            setMask (2, 0x0808); // Clap reinforce on 2 & 4
            setMask (4, 0x2222); // Offbeat Open Hat
        }
    }

    void randomize (uint32_t seed = 0)
    {
        // Always stay tight, clean, 4/4 Aggrotech club-focused (Kick & White-Noise Snare first!)
        static constexpr uint16_t kKick[4]  = { 0x8888, 0x8888, 0x8889, 0x888A };
        static constexpr uint16_t kSnare[4] = { 0x0808, 0x0808, 0x080A, 0x0809 };
        static constexpr uint16_t kClap[4]  = { 0x0000, 0x0808, 0x0008, 0x0000 };
        static constexpr uint16_t kCH[4]    = { 0x0000, 0xAAAA, 0x5555, 0x8888 };
        static constexpr uint16_t kOH[4]    = { 0x2222, 0x2222, 0x2222, 0x2020 };
        std::mt19937 r (seed != 0 ? seed : std::random_device{}());
        std::uniform_int_distribution<int> d (0, 3);
        clearAll();
        setMask (0, kKick[d (r)]);
        setMask (1, kSnare[d (r)]);
        setMask (2, kClap[d (r)]);
        setMask (3, kCH[d (r)]);
        setMask (4, kOH[d (r)]);
    }

    bool exportMidiFile (const juce::File& file, double bpm) const
    {
        juce::MidiMessageSequence seq;
        constexpr int tpq = 960;
        constexpr int stepTicks = tpq / 4;
        const int mpqn = juce::jlimit (200000, 2000000, static_cast<int> (std::round (60000000.0 / juce::jmax (30.0, bpm))));
        seq.addEvent (juce::MidiMessage::tempoMetaEvent (mpqn), 0.0);
        for (int p = 0; p < kNumDrumPads; ++p)
        {
            const int note = 36 + p;
            for (int s = 0; s < 32; ++s)
                if (getHit (p, s & 15))
                {
                    const double t0 = static_cast<double> (s * stepTicks);
                    seq.addEvent (juce::MidiMessage::noteOn  (1, note, static_cast<juce::uint8> (s % 4 == 0 ? 122 : 102)), t0);
                    seq.addEvent (juce::MidiMessage::noteOff (1, note), t0 + stepTicks - 30);
                }
        }
        seq.updateMatchedPairs();
        juce::MidiFile mf; mf.setTicksPerQuarterNote (tpq); mf.addTrack (seq);
        juce::FileOutputStream fos (file);
        return fos.openedOk() && mf.writeTo (fos);
    }

    void writeToXml (juce::XmlElement& parent) const
    {
        auto* el = parent.createNewChildElement ("HellgateDrumSeq");
        for (int p = 0; p < kNumDrumPads; ++p)
        {
            juce::String bits;
            for (int s = 0; s < 16; ++s) bits << (getHit (p, s) ? '1' : '0');
            el->setAttribute ("p" + juce::String (p), bits);
        }
    }

    void readFromXml (const juce::XmlElement& parent)
    {
        if (const auto* el = getLastChildByName (parent, "HellgateDrumSeq"))
            for (int p = 0; p < kNumDrumPads; ++p)
            {
                const auto bits = el->getStringAttribute ("p" + juce::String (p));
                if (bits.length() == 16)
                    for (int s = 0; s < 16; ++s) setHit (p, s, bits[s] == '1');
            }
    }

private:
    std::array<std::array<std::atomic<bool>, 16>, kNumDrumPads> grid {};
};

//==============================================================================
// Studio Master FX Chain:
// 1) Pre-HPF 6-Mode Saturation   2) 3-Phase Interpolated Hyper-Chorus / Ensemble
// 3) Dark Filtered Ping-Pong Delay  4) Cathedral Hall Reverb + +12ST Shimmer
// 5) Analog Warmth / Cold Air Character + Bass Mono + Club Pump + Limiter
//==============================================================================
class HellgateMasterFX
{
public:
    // Surge XT / HIIR 3+3 Polyphase Allpass 2:1 Halfband Downsampler (0.000 dB flat to 19.5 kHz, -75 dB stopband!)
    struct HalfbandDown2
    {
        static constexpr float kEven[3] = { 0.0565134f, 0.3715150f, 0.7453129f };
        static constexpr float kOdd[3]  = { 0.1932325f, 0.5637269f, 0.9032844f };
        float zE[3] {}, zO[3] {};

        void reset() noexcept { for (int i = 0; i < 3; ++i) { zE[i] = 0.0f; zO[i] = 0.0f; } }

        inline float process2 (float x0, float x1) noexcept
        {
            // CRITICAL HIIR polyphase alignment: A_even gets newer sample x1, z^-1 * A_odd gets earlier sample x0!
            // Yields 0.000 dB flat passband to 19.5 kHz and -75 dB alias rejection!
            float e = x1, o = x0;
            for (int i = 0; i < 3; ++i)
            {
                const float ye = kEven[i] * e + zE[i]; zE[i] = e - kEven[i] * ye; e = ye;
                const float yo = kOdd[i]  * o + zO[i]; zO[i] = o - kOdd[i]  * yo; o = yo;
            }
            return 0.5f * (e + o);
        }
    };

    // Surge XT Pre-EQ Biquad Peaking Filter (pushes upper-mids into distortion for open Aggrotech bite!)
    struct PeakBiquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;

        void reset() noexcept { z1 = z2 = 0.0f; }

        void setPeak (double sr, float freqHz, float q, float gainDb) noexcept
        {
            const float A = std::pow (10.0f, gainDb / 40.0f);
            const float w0 = juce::MathConstants<float>::twoPi * juce::jlimit (40.0f, static_cast<float> (sr * 0.42), freqHz) / static_cast<float> (sr);
            const float sn = std::sin (w0), cs = std::cos (w0);
            const float alpha = sn / (2.0f * q);
            const float invA0 = 1.0f / (1.0f + alpha / A);
            b0 = (1.0f + alpha * A) * invA0;
            b1 = (-2.0f * cs) * invA0;
            b2 = (1.0f - alpha * A) * invA0;
            a1 = (-2.0f * cs) * invA0;
            a2 = (1.0f - alpha / A) * invA0;
        }

        inline float process (float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };

    // Vital-Style 4th-Order Linkwitz-Riley (LR4, 24 dB/oct) Phase-Coherent Crossover!
    // Cascaded 2nd-order Butterworth LP & HP -> exact 0-degree phase match, 0.000 dB flat sum!
    struct LinkwitzRiley4
    {
        float lpB0 = 0.0f, lpB1 = 0.0f, lpB2 = 0.0f, hpB0 = 0.0f, hpB1 = 0.0f, hpB2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float lp1z1 = 0.0f, lp1z2 = 0.0f, lp2z1 = 0.0f, lp2z2 = 0.0f;
        float hp1z1 = 0.0f, hp1z2 = 0.0f, hp2z1 = 0.0f, hp2z2 = 0.0f;

        void reset() noexcept
        {
            lp1z1 = lp1z2 = lp2z1 = lp2z2 = 0.0f;
            hp1z1 = hp1z2 = hp2z1 = hp2z2 = 0.0f;
        }

        void setCutoff (double sr, float freqHz) noexcept
        {
            const float w0 = juce::MathConstants<float>::twoPi * juce::jlimit (30.0f, static_cast<float> (sr * 0.42), freqHz) / static_cast<float> (sr);
            const float cs = std::cos (w0), sn = std::sin (w0);
            const float alpha = sn * 0.70710678f; // Butterworth Q = 1 / sqrt(2)
            const float invA0 = 1.0f / (1.0f + alpha);
            lpB0 = (1.0f - cs) * 0.5f * invA0;
            lpB1 = (1.0f - cs) * invA0;
            lpB2 = lpB0;
            hpB0 = (1.0f + cs) * 0.5f * invA0;
            hpB1 = -(1.0f + cs) * invA0;
            hpB2 = hpB0;
            a1 = (-2.0f * cs) * invA0;
            a2 = (1.0f - alpha) * invA0;
        }

        inline void process (float x, float& outLow, float& outHigh) noexcept
        {
            // Cascade 2x Butterworth LP -> LR4 Lowpass
            const float l1 = lpB0 * x + lp1z1;
            lp1z1 = lpB1 * x - a1 * l1 + lp1z2;
            lp1z2 = lpB2 * x - a2 * l1;
            outLow = lpB0 * l1 + lp2z1;
            lp2z1 = lpB1 * l1 - a1 * outLow + lp2z2;
            lp2z2 = lpB2 * l1 - a2 * outLow;

            // Cascade 2x Butterworth HP -> LR4 Highpass (exact same phase at fc -> outLow + outHigh = 0.000 dB flat!)
            const float h1 = hpB0 * x + hp1z1;
            hp1z1 = hpB1 * x - a1 * h1 + hp1z2;
            hp1z2 = hpB2 * x - a2 * h1;
            outHigh = hpB0 * h1 + hp2z1;
            hp2z1 = hpB1 * h1 - a1 * outHigh + hp2z2;
            hp2z2 = hpB2 * h1 - a2 * outHigh;
        }
    };

    //==========================================================================
    // Jon Dattorro (1997 AES) / Vital-Style Modulated Figure-8 Cathedral Reverb
    // Replaces 1990s unmodulated Freeverb (juce::Reverb) with:
    // - Musical Pre-Delay (18-28 ms) so dry Aggrotech transients stay upfront
    // - 4 Series Prime Input Allpass Diffusers (zero flutter on sharp saws/snares)
    // - Figure-8 Cross-Coupled Stereo Tank with Quadrature Chorus LFO Modulation
    // - Tank HF Damping + 85 Hz Sub/DC Blocker + Multi-Tap Stereo Extraction
    //==========================================================================
    struct DattorroCathedralReverb
    {
        struct DelayRing
        {
            std::vector<float> buf;
            int mask = 0, w = 0;

            void init (int minSamples)
            {
                int p2 = 64;
                while (p2 < minSamples + 64) p2 <<= 1;
                buf.assign (static_cast<size_t> (p2), 0.0f);
                mask = p2 - 1;
                w = 0;
            }
            void reset() noexcept { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; }
            inline void push (float x) noexcept { buf[static_cast<size_t> (w)] = x; w = (w + 1) & mask; }
            inline float readInt (int d) const noexcept { return buf[static_cast<size_t> ((w - d) & mask)]; }
            inline float readFrac (float d) const noexcept
            {
                const int d0 = static_cast<int> (d);
                const float fr = d - static_cast<float> (d0);
                const float a = buf[static_cast<size_t> ((w - d0) & mask)];
                const float b = buf[static_cast<size_t> ((w - d0 - 1) & mask)];
                return a + fr * (b - a);
            }
            inline float processAllpass (float x, int d, float g) noexcept
            {
                const float z = buf[static_cast<size_t> ((w - d) & mask)];
                const float v = x - g * z;
                buf[static_cast<size_t> (w)] = v;
                w = (w + 1) & mask;
                return z + g * v;
            }
            inline float processModAllpass (float x, float d, float g) noexcept
            {
                const float z = readFrac (d);
                const float v = x - g * z;
                buf[static_cast<size_t> (w)] = v;
                w = (w + 1) & mask;
                return z + g * v;
            }
        };

        double sr = 44100.0;
        DelayRing preDelay;
        DelayRing inAp[4];
        DelayRing modApL, modApR, ap2L, ap2R;
        DelayRing dly1L, dly2L, dly1R, dly2R;
        int lenInAp[4] {};
        float baseModL = 100.0f, baseModR = 135.0f;
        int baseAp2L = 200, baseAp2R = 300;
        int baseD1L = 600, baseD2L = 500, baseD1R = 580, baseD2R = 450;
        int tapL[6] {}, tapR[6] {};
        float inLp = 0.0f, dampL = 0.0f, dampR = 0.0f, hpL = 0.0f, hpR = 0.0f;
        float tankFbL = 0.0f, tankFbR = 0.0f;
        double lfoPh1 = 0.0, lfoPh2 = 0.25;

        void prepare (double sampleRate)
        {
            sr = (sampleRate > 1000.0) ? sampleRate : 44100.0;
            const auto ms2s = [this] (double ms) { return juce::jmax (8, static_cast<int> (std::round (ms * 0.001 * sr))); };

            preDelay.init (ms2s (45.0));
            // Exact Dattorro 1997 prime input diffuser times (ms)
            static constexpr double kInMs[4] = { 4.771, 3.595, 12.734, 9.307 };
            for (int i = 0; i < 4; ++i)
            {
                lenInAp[i] = ms2s (kInMs[i]);
                inAp[i].init (lenInAp[i] + 16);
            }

            baseModL = static_cast<float> (ms2s (22.580));
            baseModR = static_cast<float> (ms2s (30.510));
            modApL.init (static_cast<int> (baseModL) + ms2s (4.0));
            modApR.init (static_cast<int> (baseModR) + ms2s (4.0));

            baseD1L  = ms2s (149.625); baseD1R  = ms2s (141.695);
            baseAp2L = ms2s (60.481);  baseAp2R = ms2s (89.244);
            baseD2L  = ms2s (125.000); baseD2R  = ms2s (106.280);

            dly1L.init ( static_cast<int> (baseD1L  * 1.35) ); dly1R.init ( static_cast<int> (baseD1R  * 1.35) );
            ap2L.init  ( static_cast<int> (baseAp2L * 1.35) ); ap2R.init  ( static_cast<int> (baseAp2R * 1.35) );
            dly2L.init ( static_cast<int> (baseD2L  * 1.35) ); dly2R.init ( static_cast<int> (baseD2R  * 1.35) );

            // Decorrelated Dattorro stereo output taps
            tapL[0] = ms2s (8.9);   tapL[1] = ms2s (99.8);  tapL[2] = ms2s (64.2);
            tapL[3] = ms2s (67.0);  tapL[4] = ms2s (66.8);  tapL[5] = ms2s (35.8);
            tapR[0] = ms2s (11.8);  tapR[1] = ms2s (121.7); tapR[2] = ms2s (41.2);
            tapR[3] = ms2s (89.7);  tapR[4] = ms2s (70.8);  tapR[5] = ms2s (11.2);
            reset();
        }

        void reset() noexcept
        {
            preDelay.reset();
            for (auto& a : inAp) a.reset();
            modApL.reset(); modApR.reset(); ap2L.reset(); ap2R.reset();
            dly1L.reset(); dly2L.reset(); dly1R.reset(); dly2R.reset();
            inLp = dampL = dampR = hpL = hpR = tankFbL = tankFbR = 0.0f;
            lfoPh1 = 0.0; lfoPh2 = 0.25;
        }

        void processStereo (float* L, float* R, int n, float size01, float damp01) noexcept
        {
            const float srF = static_cast<float> (sr);
            const float sz = juce::jlimit (0.05f, 0.98f, size01);
            const float decay = 0.36f + 0.535f * std::pow (sz, 0.78f); // Smooth RT60 up to lush dark cathedral!
            const float scale = 0.62f + 0.56f * sz;
            const int preSmp = juce::jmax (4, static_cast<int> ((14.0f + 14.0f * sz) * 0.001f * srF));

            const float inLpA   = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 8800.0f / srF);
            const float hfCutHz = 9500.0f * std::pow (0.14f, juce::jlimit (0.0f, 1.0f, damp01));
            const float dampA   = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * hfCutHz / srF);
            const float tankHpA = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 85.0f / srF);
            const float modExc  = 1.15f * 0.001f * srF;

            const int d1L = juce::jmax (16, static_cast<int> (baseD1L * scale));
            const int d1R = juce::jmax (16, static_cast<int> (baseD1R * scale));
            const int a2L = juce::jmax (16, static_cast<int> (baseAp2L * scale));
            const int a2R = juce::jmax (16, static_cast<int> (baseAp2R * scale));
            const int d2L = juce::jmax (16, static_cast<int> (baseD2L * scale));
            const int d2R = juce::jmax (16, static_cast<int> (baseD2R * scale));

            for (int i = 0; i < n; ++i)
            {
                const float monoIn = (L[i] + R[i]) * 0.5f + 1e-20f;
                preDelay.push (monoIn);
                const float pd = preDelay.readInt (preSmp);
                inLp += inLpA * (pd - inLp);

                // 4-Stage Input Allpass Diffusion Cloud
                float diff = inAp[0].processAllpass (inLp, lenInAp[0], 0.75f);
                diff       = inAp[1].processAllpass (diff, lenInAp[1], 0.75f);
                diff       = inAp[2].processAllpass (diff, lenInAp[2], 0.625f);
                diff       = inAp[3].processAllpass (diff, lenInAp[3], 0.625f);

                // Quadrature Tank Chorus LFOs (eliminates metallic ringing!)
                lfoPh1 += 0.64 / sr; if (lfoPh1 >= 1.0) lfoPh1 -= 1.0;
                lfoPh2 += 0.43 / sr; if (lfoPh2 >= 1.0) lfoPh2 -= 1.0;
                const float mL = std::sin (static_cast<float> (lfoPh1 * juce::MathConstants<double>::twoPi)) * modExc;
                const float mR = std::cos (static_cast<float> (lfoPh2 * juce::MathConstants<double>::twoPi)) * modExc;

                // Left Tank Half (receives Right Tank cross-feedback!)
                float tL = diff + tankFbR * decay;
                tL = modApL.processModAllpass (tL, baseModL + mL, -0.70f);
                dly1L.push (tL);
                tL = dly1L.readInt (d1L);
                dampL += dampA * (tL - dampL);
                hpL   += tankHpA * (dampL - hpL);
                tL = (dampL - hpL) * decay;
                tL = ap2L.processAllpass (tL, a2L, 0.50f);
                dly2L.push (tL);

                // Right Tank Half (receives Left Tank cross-feedback!)
                float tR = diff + tankFbL * decay;
                tR = modApR.processModAllpass (tR, baseModR + mR, -0.70f);
                dly1R.push (tR);
                tR = dly1R.readInt (d1R);
                dampR += dampA * (tR - dampR);
                hpR   += tankHpA * (dampR - hpR);
                tR = (dampR - hpR) * decay;
                tR = ap2R.processAllpass (tR, a2R, 0.50f);
                dly2R.push (tR);

                tankFbL = std::tanh (dly2L.readInt (d2L) * 0.90f) / 0.90f;
                tankFbR = std::tanh (dly2R.readInt (d2R) * 0.90f) / 0.90f;

                // Decorrelated Multi-Tap Stereo Output Sum (unity-calibrated so sustained notes never swell!)
                const float outL = (  dly1R.readInt (juce::jmin (d1R, tapL[0]))
                                    + dly1R.readInt (juce::jmin (d1R, tapL[1]))
                                    - ap2R.readInt  (juce::jmin (a2R, tapL[2]))
                                    + dly2R.readInt (juce::jmin (d2R, tapL[3]))
                                    - dly1L.readInt (juce::jmin (d1L, tapL[4]))
                                    - dly2L.readInt (juce::jmin (d2L, tapL[5]))) * 0.36f;

                const float outR = (  dly1L.readInt (juce::jmin (d1L, tapR[0]))
                                    + dly1L.readInt (juce::jmin (d1L, tapR[1]))
                                    - ap2L.readInt  (juce::jmin (a2L, tapR[2]))
                                    + dly2L.readInt (juce::jmin (d2L, tapR[3]))
                                    - dly1R.readInt (juce::jmin (d1R, tapR[4]))
                                    - dly2R.readInt (juce::jmin (d2R, tapR[5]))) * 0.36f;

                L[i] = std::isfinite (outL) ? outL : 0.0f;
                R[i] = std::isfinite (outR) ? outR : 0.0f;
            }
        }
    };

    void prepare (double sr, int maxBlock)
    {
        sampleRate = (sr > 1000.0) ? sr : 44100.0;
        int dlySize = 262144; // 5.4 s or more at every sample rate (1/1 down to 44 BPM)
        while (dlySize < static_cast<int> (sampleRate * 5.4)) dlySize <<= 1;
        dlyMask = dlySize - 1;
        dlyL.assign (static_cast<size_t> (dlySize), 0.0f);
        dlyR.assign (static_cast<size_t> (dlySize), 0.0f);
        chBufL.assign (8192, 0.0f);
        chBufR.assign (8192, 0.0f);
        shimBufL.assign (8192, 0.0f);
        shimBufR.assign (8192, 0.0f);
        revTmpL.assign (static_cast<size_t> (juce::jmax (2048, maxBlock)), 0.0f);
        revTmpR.assign (static_cast<size_t> (juce::jmax (2048, maxBlock)), 0.0f);
        dlyW = chW = shimW = 0;
        chPh = shimPh = dlyModPh = 0.0;
        dlyTimeSmp = 0.0f; dlyDuckEnv = 0.0f;
        shimLpL = shimLpR = 0.0f;
        srrHoldL = srrHoldR = 0.0f; srrCnt = 0.0f;
        distHpL = distHpR = dlyLpL = dlyLpR = dlyHpL = dlyHpR = revHpL = revHpR = 0.0f;
        distPrevL = distPrevR = distAa1L = distAa2L = distAa1R = distAa2R = 0.0f;
        warmLpL = warmLpR = airLpL = airLpR = bassLpL = bassLpR = envPump = limEnv = 0.0f;
        presLpL = presLpR = 0.0f;
        mbLoL = mbLoR = mbHiL = mbHiR = mbEnvLo = mbEnvMid = mbEnvHi = 0.0f;
        lc1L = lc2L = lc1R = lc2R = eqLoL = eqLoR = eqHiL = eqHiR = 0.0f;
        preEqL.setPeak (sampleRate, 2800.0f, 0.85f, 4.2f); preEqL.reset();
        preEqR.setPeak (sampleRate, 2800.0f, 0.85f, 4.2f); preEqR.reset();
        hb1L.reset(); hb2L.reset(); hb1R.reset(); hb2R.reset();
        // Vital LR4 3-Band Crossovers at exact Vital frequencies (120 Hz & 2500 Hz) + phase-matching allpass on High!
        lrHiL.setCutoff (sampleRate, 2500.0f); lrHiL.reset();
        lrHiR.setCutoff (sampleRate, 2500.0f); lrHiR.reset();
        lrLoL.setCutoff (sampleRate, 120.0f);  lrLoL.reset();
        lrLoR.setCutoff (sampleRate, 120.0f);  lrLoR.reset();
        lrApL.setCutoff (sampleRate, 120.0f);  lrApL.reset();
        lrApR.setCutoff (sampleRate, 120.0f);  lrApR.reset();
        ottPowLo = ottPowMid = ottPowHi = 0.0f;
        phPhase = 0.0; phFbL = phFbR = 0.0f;
        phStL.fill (0.0f); phStR.fill (0.0f);
        reverb.prepare (sampleRate);
        masterGSm = -1.0f;
    }

    void processBlock (float* L, float* R, int n,
                       bool distOn, int distMode, float distDriveDb, float distMix,
                       float phaserMix, float chorusMix,
                       float delayMs, float delayFb, float delayMix,
                       float revSize, float revDamp, float revShimmer, float revMix,
                       float analogWarmth, float coldAir,
                       float lowCutHz, float eqLowDb, float eqMidDb, float eqHighDb,
                       float duckAmt, double beatPhase01, double ppqPerSample,
                       bool bassMono, float pumpAmt, float masterGainDb) noexcept
    {
        if (static_cast<int> (revTmpL.size()) < n)
        {
            revTmpL.resize (static_cast<size_t> (n), 0.0f);
            revTmpR.resize (static_cast<size_t> (n), 0.0f);
        }

        const float srF = static_cast<float> (sampleRate);
        const float distGain = std::pow (10.0f, distDriveDb / 20.0f);
        const float masterG  = std::pow (10.0f, masterGainDb / 20.0f);
        const float targetDlySmp = juce::jlimit (32.0f, static_cast<float> (dlyMask - 63), delayMs * 0.001f * srF);
        if (dlyTimeSmp < 1.0f) dlyTimeSmp = targetDlySmp;

        const float dlyTimeA = 1.0f - std::exp (-1.0f / (0.032f * srF));
        const float dlyAtkA  = 1.0f - std::exp (-1.0f / (0.003f * srF));
        const float dlyRelA  = 1.0f - std::exp (-1.0f / (0.140f * srF));
        const float distHpA  = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 105.0f / srF);
        const float dlyHpA   = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 220.0f / srF);
        const float dlyLpA   = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 5200.0f / srF);
        const float revHpA   = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 170.0f / srF);
        const float shimLpA  = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 5000.0f / srF);
        const float warmA    = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 110.0f / srF);
        const float airA     = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 5000.0f / srF);
        const float bassA    = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 120.0f / srF);
        const float shimWin  = juce::jlimit (1024.0f, 4000.0f, 0.046f * srF);
        const float dlyFbClamped = juce::jlimit (0.0f, 0.90f, delayFb);

        auto readInterp = [] (const std::vector<float>& buf, int w, float delaySamples) noexcept -> float
        {
            const int mask = static_cast<int> (buf.size()) - 1;
            const int d0 = static_cast<int> (delaySamples);
            const float fr = delaySamples - static_cast<float> (d0);
            const float a = buf[static_cast<size_t> ((w - d0) & mask)];
            const float b = buf[static_cast<size_t> ((w - d0 - 1) & mask)];
            return a + fr * (b - a);
        };

        // 4-Point Cubic Hermite Fractional Delay Reader (preserves crisp highs during tape modulation!)
        auto readCubic = [] (const std::vector<float>& buf, int w, float delaySamples) noexcept -> float
        {
            const int mask = static_cast<int> (buf.size()) - 1;
            const int d0 = static_cast<int> (delaySamples);
            const float t = delaySamples - static_cast<float> (d0);
            const float ym1 = buf[static_cast<size_t> ((w - d0 + 1) & mask)];
            const float y0  = buf[static_cast<size_t> ((w - d0)     & mask)];
            const float y1  = buf[static_cast<size_t> ((w - d0 - 1) & mask)];
            const float y2  = buf[static_cast<size_t> ((w - d0 - 2) & mask)];
            const float c0 = y0;
            const float c1 = 0.5f * (y1 - ym1);
            const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
            const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
            return ((c3 * t + c2) * t + c1) * t + c0;
        };

        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R[i];

            // 1. Clean 4x Interpolated Oversampled Waveshaper -> Polyphase Halfband Downsample!
            // Linear 4x upsampling (no ZOH staircase aliasing!) + flat transparent pre-stage = silky, zero-fizz drive!
            if (distOn && distMix > 0.005f)
            {
                distHpL += distHpA * (l - distHpL);
                distHpR += distHpA * (r - distHpR);
                const float hiL = l - distHpL * 0.65f;
                const float hiR = r - distHpR * 0.65f;
                const float comp = 1.0f / (1.0f + (distGain - 1.0f) * 0.48f);

                auto shape = [&] (float x) noexcept -> float
                {
                    const float g = x * distGain;
                    if (distMode == 0) return std::tanh (g * 0.95f + 0.06f * g * g) * comp;                   // Tube Warm
                    if (distMode == 1) return std::tanh (g * 1.18f + 0.04f * g * g) * comp;                   // Analog Overdrive
                    if (distMode == 2) return juce::jlimit (-0.92f, 0.92f, g) * comp;                         // Hard Clip
                    if (distMode == 3) // Vital LinearFold Wavefolder
                    {
                        const float adj = g * 0.25f + 0.75f;
                        const float rng = adj - std::floor (adj);
                        return (std::abs (rng * -4.0f + 2.0f) - 1.0f) * comp;
                    }
                    if (distMode == 5) return std::tanh (g * (1.0f + std::abs (g) * 0.80f)) * comp;           // Diode Fuzz
                    return std::tanh (g) * comp;
                };

                // True 4x linearly-interpolated upsampling (prev -> cur) -> shape -> 2-stage HIIR Polyphase Downsample!
                float osL[4], osR[4];
                for (int s = 0; s < 4; ++s)
                {
                    const float t = 0.25f * static_cast<float> (s + 1);
                    osL[s] = shape (distPrevL + t * (hiL - distPrevL));
                    osR[s] = shape (distPrevR + t * (hiR - distPrevR));
                }
                distPrevL = hiL;
                distPrevR = hiR;
                const float d2L0 = hb1L.process2 (osL[0], osL[1]);
                const float d2L1 = hb1L.process2 (osL[2], osL[3]);
                const float d2R0 = hb1R.process2 (osR[0], osR[1]);
                const float d2R1 = hb1R.process2 (osR[2], osR[3]);
                float wl = hb2L.process2 (d2L0, d2L1) + distHpL * 0.65f;
                float wr = hb2R.process2 (d2R0, d2R1) + distHpR * 0.65f;

                if (distMode == 4) // Cold Bitcrush / SRR
                {
                    const float step = 1.0f + (distDriveDb / 24.0f) * 10.0f;
                    srrCnt += 1.0f;
                    if (srrCnt >= step)
                    {
                        srrCnt -= step;
                        const float bits = juce::jmax (4.0f, 12.0f - (distDriveDb / 24.0f) * 7.0f);
                        const float q = std::pow (2.0f, bits);
                        srrHoldL = std::round (wl * q) / q;
                        srrHoldR = std::round (wr * q) / q;
                    }
                    wl = srrHoldL; wr = srrHoldR;
                }
                l = l * (1.0f - distMix) + wl * distMix;
                r = r * (1.0f - distMix) + wr * distMix;
            }
            else
            {
                distPrevL = l; distPrevR = r;
            }

            // 1b. Access Virus TI-Style 6-Stage Dark Stereo Jet Phaser (slow gothic hollow swirl!)
            if (phaserMix > 0.005f)
            {
                phPhase += 0.24 / sampleRate;
                if (phPhase >= 1.0) phPhase -= 1.0;
                const float modL = 0.5f + 0.5f * std::sin (static_cast<float> (phPhase * juce::MathConstants<double>::twoPi));
                const float modR = 0.5f + 0.5f * std::cos (static_cast<float> (phPhase * juce::MathConstants<double>::twoPi));
                const float fPhL = 220.0f * std::pow (11.5f, modL);
                const float fPhR = 220.0f * std::pow (11.5f, modR);
                const float tL = std::tan (juce::MathConstants<float>::pi * juce::jlimit (60.0f, srF * 0.40f, fPhL) / srF);
                const float tR = std::tan (juce::MathConstants<float>::pi * juce::jlimit (60.0f, srF * 0.40f, fPhR) / srF);
                const float aPhL = (1.0f - tL) / (1.0f + tL);
                const float aPhR = (1.0f - tR) / (1.0f + tR);

                float pL = l + std::tanh (phFbL * 0.58f);
                float pR = r + std::tanh (phFbR * 0.58f);
                for (size_t st = 0; st < 6; ++st)
                {
                    const float yL = -aPhL * pL + phStL[st]; phStL[st] = pL + aPhL * yL; pL = yL;
                    const float yR = -aPhR * pR + phStR[st]; phStR[st] = pR + aPhR * yR; pR = yR;
                }
                phFbL = pL; phFbR = pR;
                l = l * (1.0f - phaserMix * 0.38f) + pL * (phaserMix * 0.62f);
                r = r * (1.0f - phaserMix * 0.38f) + pR * (phaserMix * 0.62f);
            }

            // 2. True 3-Phase Interpolated Hyper-Chorus / Ensemble (0, 120, 240 deg - lush gothic width!)
            chBufL[static_cast<size_t> (chW)] = l;
            chBufR[static_cast<size_t> (chW)] = r;
            if (chorusMix > 0.005f)
            {
                chPh += 0.42 / sampleRate; if (chPh >= 1.0) chPh -= 1.0;
                const float a0 = static_cast<float> (chPh * juce::MathConstants<double>::twoPi);
                const float a1 = a0 + 2.0943951f; // +120 deg
                const float a2 = a0 + 4.1887902f; // +240 deg
                const float d1 = (11.0f + 5.5f * std::sin (a0)) * 0.001f * srF;
                const float d2 = (16.5f + 6.5f * std::sin (a1)) * 0.001f * srF;
                const float d3 = (22.0f + 5.0f * std::sin (a2)) * 0.001f * srF;
                const float cL = (readInterp (chBufL, chW, d1) + readInterp (chBufR, chW, d2) * 0.85f + readInterp (chBufL, chW, d3) * 0.7f) * 0.45f;
                const float cR = (readInterp (chBufR, chW, d1) + readInterp (chBufL, chW, d2) * 0.85f + readInterp (chBufR, chW, d3) * 0.7f) * 0.45f;
                const float chDry = std::sqrt (juce::jmax (0.15f, 1.0f - chorusMix * 0.48f));
                const float chWet = std::sqrt (chorusMix) * 0.68f;
                l = l * chDry + cL * chWet;
                r = r * chDry + cR * chWet;
            }
            chW = (chW + 1) & 8191;

            // 3. Beat-Locked Modulated Tape Ping-Pong Delay (Cubic Hermite + Soft Saturation + Dynamic Ducking!)
            dlyTimeSmp += dlyTimeA * (targetDlySmp - dlyTimeSmp);
            if (delayMix > 0.005f)
            {
                dlyModPh += 0.52 / sampleRate;
                if (dlyModPh >= 1.0) dlyModPh -= 1.0;
                const float modSmpL = std::sin (static_cast<float> (dlyModPh * juce::MathConstants<double>::twoPi)) * (0.00036f * srF);
                const float modSmpR = std::cos (static_cast<float> (dlyModPh * juce::MathConstants<double>::twoPi)) * (0.00036f * srF);

                float tapL = readCubic (dlyL, dlyW, dlyTimeSmp + modSmpL);
                float tapR = readCubic (dlyR, dlyW, dlyTimeSmp + modSmpR);
                dlyHpL += dlyHpA * (tapL - dlyHpL); tapL -= dlyHpL;
                dlyHpR += dlyHpA * (tapR - dlyHpR); tapR -= dlyHpR;
                dlyLpL += dlyLpA * (tapL - dlyLpL); tapL = dlyLpL;
                dlyLpR += dlyLpA * (tapR - dlyLpR); tapR = dlyLpR;

                // True 4/4 Beat-Locked Stereo Ping-Pong (1x T Left -> 2x T Right -> 3x T Left -> 4x T Right!)
                const float inMono = 0.55f * l + 0.45f * r;
                const float inSide = (r - l) * 0.22f;
                const float crossG = juce::jmax (0.48f, dlyFbClamped);
                dlyL[static_cast<size_t> (dlyW)] = std::tanh ((inMono + tapR * dlyFbClamped) * 0.85f) * 1.15f;
                dlyR[static_cast<size_t> (dlyW)] = std::tanh ((inSide + tapL * crossG)       * 0.85f) * 1.15f;

                // Subtle Virus-TI-Style Dynamic Transient Ducking + smooth ~60% Stereo Ping-Pong width (wide, never dizzying!)
                const float dryLvl = 0.5f * (std::abs (l) + std::abs (r));
                dlyDuckEnv += (dryLvl > dlyDuckEnv ? dlyAtkA : dlyRelA) * (dryLvl - dlyDuckEnv);
                const float duckGain = 1.0f / (1.0f + dlyDuckEnv * 0.42f);
                const float wetL = tapL * 0.78f + tapR * 0.22f;
                const float wetR = tapR * 0.78f + tapL * 0.22f;

                const float dlyDry = 1.0f - delayMix * 0.22f;
                l = l * dlyDry + wetL * delayMix * 0.68f * duckGain;
                r = r * dlyDry + wetR * delayMix * 0.68f * duckGain;
            }
            else
            {
                dlyL[static_cast<size_t> (dlyW)] = 0.0f;
                dlyR[static_cast<size_t> (dlyW)] = 0.0f;
                dlyDuckEnv *= 0.995f;
            }
            dlyW = (dlyW + 1) & dlyMask;

            L[i] = l; R[i] = r;

            // Feed HPF-cleaned signal + silk-filtered +12 ST Octave Shimmer into Dattorro Cathedral Reverb!
            if (revMix > 0.005f)
            {
                revHpL += revHpA * (l - revHpL);
                revHpR += revHpA * (r - revHpR);
                float rInL = l - revHpL;
                float rInR = r - revHpR;

                shimBufL[static_cast<size_t> (shimW)] = rInL;
                shimBufR[static_cast<size_t> (shimW)] = rInR;
                if (revShimmer > 0.005f)
                {
                    // Dual-head +12 semitone (2x speed) Hann-windowed pitch shimmer + 5 kHz anti-grain silk LPF!
                    shimPh += 1.0 / static_cast<double> (shimWin);
                    if (shimPh >= 1.0) shimPh -= 1.0;
                    const float p1 = static_cast<float> (shimPh);
                    const float p2 = p1 + 0.5f - (p1 >= 0.5f ? 1.0f : 0.0f);
                    const float w1 = 0.5f * (1.0f - std::cos (p1 * juce::MathConstants<float>::twoPi));
                    const float w2 = 0.5f * (1.0f - std::cos (p2 * juce::MathConstants<float>::twoPi));
                    const float shL = readInterp (shimBufL, shimW, (1.0f - p1) * shimWin + 16.0f) * w1
                                    + readInterp (shimBufL, shimW, (1.0f - p2) * shimWin + 16.0f) * w2;
                    const float shR = readInterp (shimBufR, shimW, (1.0f - p1) * shimWin + 16.0f) * w1
                                    + readInterp (shimBufR, shimW, (1.0f - p2) * shimWin + 16.0f) * w2;
                    shimLpL += shimLpA * (shL - shimLpL);
                    shimLpR += shimLpA * (shR - shimLpR);
                    rInL += shimLpR * revShimmer * 0.72f;
                    rInR += shimLpL * revShimmer * 0.72f;
                }
                shimW = (shimW + 1) & 8191;
                revTmpL[static_cast<size_t> (i)] = rInL;
                revTmpR[static_cast<size_t> (i)] = rInR;
            }
        }

        // 4. Dattorro / Vital Modulated Figure-8 Cathedral Reverb (constant-loudness dry/wet balance!)
        if (revMix <= 0.005f && reverbRunning)
        {
            reverb.reset(); // otherwise the old tail is heard when the mix is turned up again
            std::fill (shimBufL.begin(), shimBufL.end(), 0.0f);
            std::fill (shimBufR.begin(), shimBufR.end(), 0.0f);
        }
        reverbRunning = revMix > 0.005f;
        if (revMix > 0.005f)
        {
            reverb.processStereo (revTmpL.data(), revTmpR.data(), n, revSize, revDamp);
            const float dryG = 1.0f - revMix * 0.32f;
            const float wetG = revMix * 0.56f;
            for (int i = 0; i < n; ++i)
            {
                L[i] = L[i] * dryG + revTmpL[static_cast<size_t> (i)] * wetG;
                R[i] = R[i] * dryG + revTmpR[static_cast<size_t> (i)] * wetG;
            }
        }

        // 5. Tone Character + 3-Band Club EQ + Low-Cut + 4/4 Sidechain Ducker + Bass Mono + Studio Glue + Limiter
        const float lcAlpha   = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * juce::jlimit (20.0f, 320.0f, lowCutHz) / srF);
        const float eqLoAlpha = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 240.0f / srF);
        const float eqHiAlpha = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 3400.0f / srF);
        const float gLo  = std::pow (10.0f, eqLowDb  / 20.0f);
        const float gMid = std::pow (10.0f, eqMidDb  / 20.0f);
        const float gHi  = std::pow (10.0f, eqHighDb / 20.0f);

        if (masterGSm < 0.0f) masterGSm = masterG;
        const float masterA = 1.0f - std::exp (-1.0f / (0.005f * srF));
        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R[i];

            // Surgical 12dB/oct Low-Cut (cleans sub mud on leads, pads & choirs!)
            if (lowCutHz > 24.0f)
            {
                lc1L += lcAlpha * (l - lc1L); const float h1L = l - lc1L;
                lc2L += lcAlpha * (h1L - lc2L); l = h1L - lc2L;
                lc1R += lcAlpha * (r - lc1R); const float h1R = r - lc1R;
                lc2R += lcAlpha * (h1R - lc2R); r = h1R - lc2R;
            }

            // Subtle Post-FX Hi-Fi Air Shelf (+0.9 dB silky top-end air > 6.5 kHz — zero 3-4 kHz harshness!)
            const float presAlpha = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 6500.0f / srF);
            presLpL += presAlpha * (l - presLpL);
            presLpR += presAlpha * (r - presLpR);
            l += (l - presLpL) * 0.11f;
            r += (r - presLpR) * 0.11f;

            // 3-Band Musical Club EQ (Low <240Hz, Mid, High >3.4kHz)
            if (std::abs (eqLowDb) > 0.05f || std::abs (eqMidDb) > 0.05f || std::abs (eqHighDb) > 0.05f)
            {
                eqLoL += eqLoAlpha * (l - eqLoL); eqHiL += eqHiAlpha * (l - eqHiL);
                l = eqLoL * gLo + (eqHiL - eqLoL) * gMid + (l - eqHiL) * gHi;
                eqLoR += eqLoAlpha * (r - eqLoR); eqHiR += eqHiAlpha * (r - eqHiR);
                r = eqLoR * gLo + (eqHiR - eqLoR) * gMid + (r - eqHiR) * gHi;
            }

            if (analogWarmth > 0.005f)
            {
                warmLpL += warmA * (l - warmLpL);
                warmLpR += warmA * (r - warmLpR);
                // Subtle, clean analog low-body trim
                l += warmLpL * analogWarmth * 0.12f;
                r += warmLpR * analogWarmth * 0.12f;
            }
            if (coldAir > 0.005f)
            {
                airLpL += airA * (l - airLpL);
                airLpR += airA * (r - airLpR);
                // Silky, open top-end sheen (>5 kHz, never harsh!)
                l += (l - airLpL) * coldAir * 0.22f;
                r += (r - airLpR) * coldAir * 0.22f;
            }

            // DAW-Synced 4/4 Sidechain Club Ducker (Kickstart-style quarter-note pump!)
            if (duckAmt > 0.005f)
            {
                const double ph = std::fmod (beatPhase01 + static_cast<double> (i) * ppqPerSample, 1.0);
                // Smooth exponential rise from 0 -> 1 over the quarter note (with 2% micro-fade at beat start)
                const float duckEnv = (ph < 0.015) ? static_cast<float> (1.0 - ph / 0.015)
                                                   : static_cast<float> (1.0 - std::exp (-ph * 5.2));
                const float dg = 1.0f - duckAmt * (1.0f - duckEnv);
                l *= dg; r *= dg;
            }

            if (bassMono)
            {
                bassLpL += bassA * (l - bassLpL);
                bassLpR += bassA * (r - bassLpR);
                const float monoLow = 0.5f * (bassLpL + bassLpR);
                l = (l - bassLpL) + monoLow;
                r = (r - bassLpR) + monoLow;
            }
            if (pumpAmt > 0.01f)
            {
                // Vital-Style 3-Band LR4 (24 dB/oct) Phase-Coherent OTT Multiband Compressor (120 Hz & 2500 Hz!)
                // Exact 0-deg phase match -> 0.000 dB flat sum, ZERO intermodulation harshness, huge commercial density!
                float lmL, hiRawL, loL, midL, apLoL, apHiL;
                float lmR, hiRawR, loR, midR, apLoR, apHiR;
                lrHiL.process (l, lmL, hiRawL);
                lrHiR.process (r, lmR, hiRawR);
                lrLoL.process (lmL, loL, midL);
                lrLoR.process (lmR, loR, midR);
                lrApL.process (hiRawL, apLoL, apHiL);
                lrApR.process (hiRawR, apLoR, apHiR);
                const float hiL = apLoL + apHiL; // All-pass phase-aligned with 120 Hz LR4 split!
                const float hiR = apLoR + apHiR;

                // Vital exact band attack/release times in power domain (sample^2):
                // Low: 2.8ms / 40ms | Mid: 1.4ms / 28ms | High: 0.7ms / 15ms
                const float aLo  = 1.0f / (juce::jmax (5.0f, 0.0028f * srF) + 1.0f), rLo  = 1.0f / (juce::jmax (5.0f, 0.040f * srF) + 1.0f);
                const float aMid = 1.0f / (juce::jmax (5.0f, 0.0014f * srF) + 1.0f), rMid = 1.0f / (juce::jmax (5.0f, 0.028f * srF) + 1.0f);
                const float aHi  = 1.0f / (juce::jmax (5.0f, 0.0007f * srF) + 1.0f), rHi  = 1.0f / (juce::jmax (5.0f, 0.015f * srF) + 1.0f);

                auto vitalBand = [] (float bL, float bR, float& powEnv, float atk, float rel,
                                     float upThreshSq, float loThreshSq, float upExp, float dnExp) noexcept -> float
                {
                    const float pwr = 0.5f * (bL * bL + bR * bR);
                    const float sc = (pwr > powEnv) ? atk : rel;
                    powEnv += sc * (pwr - powEnv);
                    if (powEnv < 4e-6f) return 1.0f; // Gate silence (< -54 dBFS) so noise floor is never lifted!
                    float g = 1.0f;
                    if (powEnv > upThreshSq)
                        g = std::pow (upThreshSq / powEnv, dnExp);
                    else if (powEnv < loThreshSq)
                        g = juce::jmin (2.2f, std::pow (loThreshSq / powEnv, upExp));
                    return g;
                };

                const float ottLo  = vitalBand (loL,  loR,  ottPowLo,  aLo,  rLo,  0.055f, 0.012f, 0.18f, 0.34f);
                const float ottMid = vitalBand (midL, midR, ottPowMid, aMid, rMid, 0.065f, 0.014f, 0.20f, 0.36f);
                const float ottHi  = vitalBand (hiL,  hiR,  ottPowHi,  aHi,  rHi,  0.045f, 0.008f, 0.16f, 0.38f) * 1.05f;

                const float ottL = (loL * ottLo + midL * ottMid + hiL * ottHi) * 1.06f;
                const float ottR = (loR * ottLo + midR * ottMid + hiR * ottHi) * 1.06f;
                // Blend against the band sum, which has the same phase: the raw input would cancel at 120 Hz & 2.5 kHz
                const float dryL = loL + midL + hiL;
                const float dryR = loR + midR + hiR;
                l = dryL + (ottL - dryL) * pumpAmt;
                r = dryR + (ottR - dryR) * pumpAmt;
            }
            // 100% Transparent Linear Studio Output + Zero-Overshoot Brickwall Safety Limiter (0% digital clipping!)
            masterGSm += masterA * (masterG - masterGSm);
            l *= masterGSm;
            r *= masterGSm;
            const float absPk = juce::jmax (std::abs (l), std::abs (r));
            limEnv = (absPk > limEnv) ? absPk : (limEnv * 0.9988f);
            if (limEnv > 0.86f)
            {
                const float limGain = 0.86f / limEnv;
                l *= limGain;
                r *= limGain;
            }
            L[i] = juce::jlimit (-0.96f, 0.96f, l);
            R[i] = juce::jlimit (-0.96f, 0.96f, r);
        }
    }

private:
    int dlyMask = 262143;
    double sampleRate = 44100.0;
    std::vector<float> dlyL, dlyR, chBufL, chBufR, shimBufL, shimBufR, revTmpL, revTmpR;
    int dlyW = 0, chW = 0, shimW = 0;
    double chPh = 0.0, shimPh = 0.0, dlyModPh = 0.0;
    float dlyTimeSmp = 0.0f, dlyDuckEnv = 0.0f, shimLpL = 0.0f, shimLpR = 0.0f;
    float srrHoldL = 0.0f, srrHoldR = 0.0f, srrCnt = 0.0f;
    float distHpL = 0.0f, distHpR = 0.0f, dlyLpL = 0.0f, dlyLpR = 0.0f, dlyHpL = 0.0f, dlyHpR = 0.0f, revHpL = 0.0f, revHpR = 0.0f;
    float distPrevL = 0.0f, distPrevR = 0.0f, distAa1L = 0.0f, distAa2L = 0.0f, distAa1R = 0.0f, distAa2R = 0.0f;
    float warmLpL = 0.0f, warmLpR = 0.0f, airLpL = 0.0f, airLpR = 0.0f, presLpL = 0.0f, presLpR = 0.0f;
    float lc1L = 0.0f, lc2L = 0.0f, lc1R = 0.0f, lc2R = 0.0f, eqLoL = 0.0f, eqLoR = 0.0f, eqHiL = 0.0f, eqHiR = 0.0f;
    float bassLpL = 0.0f, bassLpR = 0.0f, envPump = 0.0f, limEnv = 0.0f;
    float mbLoL = 0.0f, mbLoR = 0.0f, mbHiL = 0.0f, mbHiR = 0.0f, mbEnvLo = 0.0f, mbEnvMid = 0.0f, mbEnvHi = 0.0f;
    PeakBiquad preEqL, preEqR;
    HalfbandDown2 hb1L, hb2L, hb1R, hb2R;
    LinkwitzRiley4 lrHiL, lrHiR, lrLoL, lrLoR, lrApL, lrApR;
    float ottPowLo = 0.0f, ottPowMid = 0.0f, ottPowHi = 0.0f;
    double phPhase = 0.0;
    float phFbL = 0.0f, phFbR = 0.0f;
    std::array<float, 6> phStL {}, phStR {};
    DattorroCathedralReverb reverb;
    bool reverbRunning = false;
    float masterGSm = -1.0f; // negative = take over the first value directly
};

} // namespace Hellgate
