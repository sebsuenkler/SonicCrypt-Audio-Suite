#pragma once

#include <JuceHeader.h>
#include "DarkWavetables.h"
#include "SamplePool.h"
#include <array>
#include <atomic>
#include <cmath>
#include <random>

namespace Noctilith
{

enum class LayerEngineType : int
{
    Wavetable = 0,
    SampleGranular,
    NoiseFoley,
    SubFM
};

enum class SamplePlayMode : int
{
    CrossfadeLoop = 0,
    GranularCloud,
    OneShot
};

struct LayerParams
{
    bool  enabled        = true;
    int   engineType     = 0;     // 0=WT, 1=Sample, 2=Noise, 3=SubFM
    int   wavetableIdx   = 0;     // 0..99
    int   noiseModeIdx   = 0;     // 0..9
    int   samplePlayMode = 0;     // 0=Loop, 1=Granular, 2=OneShot
    float level          = 0.85f; // 0..1
    float morph          = 0.35f; // 0..1 (WT morph / Sample start & spray / Noise character / Sub FM index)
    float semi           = 0.0f;  // -24..+24 semitones
    float detuneCents    = 0.0f;  // -50..+50 cents
    float pan            = 0.0f;  // -1..+1
    bool  reverse        = false;
    bool  keytrack       = true;  // false = fixed C3 pitch (ideal for field recordings!)
    bool  solo           = false;
    float sampleStart    = 0.0f;  // 0..0.95 visual trim start
    float sampleEnd      = 1.0f;  // 0.05..1.0 visual trim end
};

struct SynthVoiceParams
{
    std::array<LayerParams, kNumLayers> layers;
    bool anySolo = false;

    // X/Y Ritual Morph Pad (after Orbit/Chaos modulation)
    float morphX         = 0.5f;  // 0..1
    float morphY         = 0.5f;  // 0..1
    float xyDepth        = 0.85f; // 0 = equal 4-layer mix, 1 = full X/Y corner morph

    // Global Amp ADSR
    float attackSec      = 0.45f;
    float decaySec       = 1.2f;
    float sustain        = 0.85f;
    float releaseSec     = 2.6f;

    // Global Drift / Uncanny pitch warble
    float uncannyDetune  = 0.0f;  // 0..1 slow unsettling pitch drift
    float morphModOffset = 0.0f;  // -0.5..+0.5 from LFO/Chaos
    float pitchBendSemi  = 0.0f;  // pitch wheel, played notes with keytrack only
};

//==============================================================================
// 16-Step Ritual Dark Sequencer & Arpeggiator Data (Lock-Free)
//==============================================================================
struct RitualStep
{
    std::atomic<bool>  active      { true };
    std::atomic<int>   pitchOffset { 0 };     // -12 .. +12 scale degrees / semitones
    std::atomic<float> probability { 1.0f };  // 0.0 .. 1.0
    std::atomic<bool>  accent      { false };
    std::atomic<int>   ratchet     { 1 };     // 1..3 rapid re-triggers within the step!
};

class RitualSeqData
{
public:
    static constexpr int kNumSeqSteps = 16;

    RitualSeqData()
    {
        loadDarkPattern (0);
    }

    RitualStep& getStep (int i) noexcept { return steps[static_cast<size_t> (juce::jlimit (0, kNumSeqSteps - 1, i))]; }
    const RitualStep& getStep (int i) const noexcept { return steps[static_cast<size_t> (juce::jlimit (0, kNumSeqSteps - 1, i))]; }

    void loadDarkPattern (int idx) noexcept
    {
        static constexpr int kAct[3][16] = {
            { 1, 0, 1, 0,  1, 0, 0, 1,  1, 0, 1, 0,  0, 1, 0, 1 },
            { 1, 1, 0, 1,  0, 1, 1, 0,  1, 0, 1, 1,  0, 1, 0, 0 },
            { 1, 0, 0, 1,  0, 0, 1, 0,  1, 0, 0, 1,  0, 1, 1, 0 }
        };
        static constexpr int kPitch[3][16] = {
            { 0, 0, 1, 0,  6, 0, 0, 7,  0, 0, 3, 0,  0, 6, 0, -1 },
            { 0, 1, 0, 6,  0, 7, 12, 0, 0, 0, 3, 1,  0, -5, 0, 0 },
            { 0, 0, 0, 6,  0, 0, 1, 0,  -12, 0, 0, 6, 0, 7, 1, 0 }
        };
        const int p = juce::jlimit (0, 2, idx);
        for (int i = 0; i < kNumSeqSteps; ++i)
        {
            auto& s = steps[static_cast<size_t> (i)];
            s.active.store (kAct[p][i] != 0, std::memory_order_relaxed);
            s.pitchOffset.store (kPitch[p][i], std::memory_order_relaxed);
            s.probability.store ((i % 4 == 0) ? 1.0f : 0.80f, std::memory_order_relaxed);
            s.accent.store (i == 0 || i == 6 || i == 13, std::memory_order_relaxed);
            s.ratchet.store ((i == 13 || i == 15) ? 2 : 1, std::memory_order_relaxed);
        }
    }

    void randomize() noexcept
    {
        std::mt19937 rng (std::random_device{}());
        std::uniform_real_distribution<float> prob (0.0f, 1.0f);
        static constexpr int kDarkOffsets[] = { -12, -6, -5, -1, 0, 0, 1, 3, 6, 7, 12 };

        for (int i = 0; i < kNumSeqSteps; ++i)
        {
            auto& s = steps[static_cast<size_t> (i)];
            s.active.store (i == 0 ? true : (prob (rng) < 0.56f), std::memory_order_relaxed);
            s.pitchOffset.store (kDarkOffsets[std::uniform_int_distribution<int> (0, 10) (rng)], std::memory_order_relaxed);
            s.probability.store (0.55f + 0.45f * prob (rng), std::memory_order_relaxed);
            s.accent.store (prob (rng) < 0.25f, std::memory_order_relaxed);
            const float rr = prob (rng);
            s.ratchet.store (rr > 0.88f ? 3 : (rr > 0.75f ? 2 : 1), std::memory_order_relaxed);
        }
    }

    static int quantizeToDarkScale (int semitoneOffset, int scaleIdx) noexcept
    {
        // 0=Chromatic, 1=Phrygian, 2=Locrian, 3=Diminished, 4=Whole-Tone, 5=Tritone Ritual
        static const int kScales[6][12] = {
            { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 }, // Chromatic Horror
            { 0, 1, 1, 3, 3, 5, 5, 7, 8, 8, 10, 10 }, // Phrygian
            { 0, 1, 1, 3, 3, 5, 6, 6, 8, 8, 10, 10 }, // Locrian
            { 0, 1, 1, 3, 4, 4, 6, 7, 7, 9, 10, 10 }, // Diminished
            { 0, 0, 2, 2, 4, 4, 6, 6, 8, 8, 10, 10 }, // Whole-Tone
            { 0, 1, 1, 3, 3, 6, 6, 7, 7, 7, 11, 11 }  // Tritone Ritual (0, b2, b3, #4, 5, 7)
        };
        const int sc = juce::jlimit (0, 5, scaleIdx);
        int oct = 0;
        int rem = semitoneOffset;
        while (rem < 0)  { rem += 12; --oct; }
        while (rem >= 12){ rem -= 12; ++oct; }
        return oct * 12 + kScales[sc][rem];
    }

    void writeToXml (juce::XmlElement& parent) const
    {
        auto* seqXml = parent.createNewChildElement ("RitualSeq");
        for (int i = 0; i < kNumSeqSteps; ++i)
        {
            const auto& s = steps[static_cast<size_t> (i)];
            auto* st = seqXml->createNewChildElement ("Step");
            st->setAttribute ("i", i);
            st->setAttribute ("on", s.active.load() ? 1 : 0);
            st->setAttribute ("p", s.pitchOffset.load());
            st->setAttribute ("prob", static_cast<double> (s.probability.load()));
            st->setAttribute ("acc", s.accent.load() ? 1 : 0);
            st->setAttribute ("rat", s.ratchet.load());
        }
    }

    void readFromXml (const juce::XmlElement& parent)
    {
        if (const auto* seqXml = getLastChildByName (parent, "RitualSeq"))
        {
            for (const auto* st : seqXml->getChildWithTagNameIterator ("Step"))
            {
                const int i = st->getIntAttribute ("i", -1);
                if (i >= 0 && i < kNumSeqSteps)
                {
                    auto& s = steps[static_cast<size_t> (i)];
                    s.active.store (st->getIntAttribute ("on", 1) != 0);
                    s.pitchOffset.store (juce::jlimit (-12, 12, st->getIntAttribute ("p", 0)));
                    s.probability.store (static_cast<float> (st->getDoubleAttribute ("prob", 1.0)));
                    s.accent.store (st->getIntAttribute ("acc", 0) != 0);
                    s.ratchet.store (juce::jlimit (1, 3, st->getIntAttribute ("rat", 1)));
                }
            }
        }
    }

private:
    std::array<RitualStep, kNumSeqSteps> steps;
};

//==============================================================================
// True Exponential Analog RC-Capacitor ADSR (replaces flat linear juce::ADSR!)
//==============================================================================
class AnalogADSR
{
public:
    struct Parameters { float attack = 0.05f, decay = 0.5f, sustain = 0.8f, release = 1.2f; };

    void setSampleRate (double sr) noexcept { sampleRate = (sr > 1000.0) ? static_cast<float> (sr) : 44100.0f; }
    void setParameters (const Parameters& p) noexcept
    {
        atkCoeff = 1.0f - std::exp (-2.6f / (juce::jmax (0.002f, p.attack)  * sampleRate));
        decCoeff = std::exp (-3.8f / (juce::jmax (0.01f, p.decay)   * sampleRate));
        relCoeff = std::exp (-4.2f / (juce::jmax (0.01f, p.release) * sampleRate));
        sustain  = juce::jlimit (0.0f, 1.0f, p.sustain);
    }

    void reset() noexcept { state = Idle; env = 0.0f; }
    void noteOn() noexcept { state = Attack; }
    void noteOff() noexcept { if (state != Idle) state = Release; }
    bool isActive() const noexcept { return state != Idle; }
    bool isReleasing() const noexcept { return state == Release; }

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
        if (state == Sustain)
        {
            env += (sustain - env) * 0.002f; // follow the knob, so release starts from the audible level
            return env;
        }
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

//==============================================================================
// Single Polyphonic 4-Layer Voice (WT / Sample-Granular / Horror Noise / Sub-FM)
//==============================================================================
class NoctilithVoice
{
public:
    void prepare (double sr, uint32_t voiceId)
    {
        sampleRate = (sr > 1000.0) ? sr : 44100.0;
        ampEnv.setSampleRate (sampleRate);
        rng = 0x517CC1B7u ^ (voiceId * 747796405u);
        for (int l = 0; l < kNumLayers; ++l)
            noiseGens[static_cast<size_t> (l)].prepare (sampleRate, voiceId * 17u + static_cast<uint32_t> (l));
        reset();
    }

    void reset()
    {
        active = false;
        isDroneVoice = false;
        midiNote = -1;
        velocity = 0.0f;
        ageCounter = 0;
        ampEnv.reset();
        stealPending = false;
        lastL = lastR = bridgeL = bridgeR = 0.0f;
        for (int l = 0; l < kNumLayers; ++l)
        {
            oscPhase[static_cast<size_t> (l)] = 0.0;
            fmPhase[static_cast<size_t> (l)]  = 0.0;
            samplePos[static_cast<size_t> (l)] = 0.0;
            sampleDone[static_cast<size_t> (l)] = false;
            granSpawn[static_cast<size_t> (l)] = 0.0;
            for (auto& g : layerGrains[static_cast<size_t> (l)])
                g.active = false;
        }
    }

    void startNote (int noteNum, float vel, bool droneFlag, const SynthVoiceParams& p,
                    const std::array<std::shared_ptr<const SampleAsset>, kNumLayers>& samples,
                    float microDetuneCents = 0.0f)
    {
        stealPending = active; // voice taken from a sounding note: bridge the jump in renderSample
        midiNote = noteNum;
        velocity = juce::jlimit (0.1f, 1.0f, vel);
        isDroneVoice = droneFlag;
        voiceDetuneCents = microDetuneCents;
        active = true;
        ageCounter = 0;

        updateEnvelopeParams (p);
        ampEnv.noteOn();

        for (int l = 0; l < kNumLayers; ++l)
        {
            const size_t ul = static_cast<size_t> (l);
            oscPhase[ul] = static_cast<double> (nextRand01()) * 0.25;
            fmPhase[ul]  = 0.0;
            sampleDone[ul] = false;
            granSpawn[ul]  = 0.0;

            if (samples[ul] != nullptr && samples[ul]->getNumSamples() > 16)
            {
                const double len = static_cast<double> (samples[ul]->getNumSamples());
                const double s0  = juce::jlimit (0.0, 0.96, static_cast<double> (p.layers[ul].sampleStart));
                const double s1  = juce::jlimit (s0 + 0.02, 1.0, static_cast<double> (p.layers[ul].sampleEnd));
                const double regionStart = s0 * len;
                const double regionEnd   = juce::jmin (len - 2.0, s1 * len);
                const double regionLen   = juce::jmax (16.0, regionEnd - regionStart);
                const double startOffset = juce::jlimit (0.0, 0.80, static_cast<double> (p.layers[ul].morph) * 0.55) * regionLen;
                samplePos[ul] = p.layers[ul].reverse ? regionEnd : (regionStart + startOffset);
            }
            else
            {
                samplePos[ul] = 0.0;
            }

            for (auto& g : layerGrains[ul])
                g.active = false;
        }
    }

    void stopNote (bool allowTailOff)
    {
        if (allowTailOff)
        {
            ampEnv.noteOff();
        }
        else
        {
            ampEnv.reset();
            active = false;
        }
    }

    bool isActive() const noexcept       { return active; }
    bool isReleasing() const noexcept    { return active && ampEnv.isReleasing(); }
    bool isDrone() const noexcept        { return isDroneVoice; }
    int  getMidiNote() const noexcept    { return midiNote; }
    uint64_t getAge() const noexcept     { return ageCounter; }

    void renderSample (float& outL, float& outR,
                       const SynthVoiceParams& p,
                       const DarkWavetableBank& wtBank,
                       const std::array<std::shared_ptr<const CustomWavetableAsset>, kNumLayers>& customWts,
                       const std::array<std::shared_ptr<const SampleAsset>, kNumLayers>& samples,
                       float globalDriftWave) noexcept
    {
        if (! active)
            return;

        ++ageCounter;
        updateEnvelopeParams (p);
        const float env = ampEnv.getNextSample();
        if (! ampEnv.isActive())
        {
            active = false;
            return;
        }

        // Bilinear corner weights for X/Y Ritual Morph Pad:
        // A = Top-Left, B = Top-Right, C = Bottom-Left, D = Bottom-Right
        const float x = juce::jlimit (0.0f, 1.0f, p.morphX);
        const float y = juce::jlimit (0.0f, 1.0f, p.morphY);
        const float rawW[4] = {
            (1.0f - x) * (1.0f - y),
            x          * (1.0f - y),
            (1.0f - x) * y,
            x          * y
        };

        float sumL = 0.0f;
        float sumR = 0.0f;

        for (int l = 0; l < kNumLayers; ++l)
        {
            const size_t ul = static_cast<size_t> (l);
            const auto& lp = p.layers[ul];
            if (p.anySolo)
            {
                if (! lp.solo) continue;
            }
            else if (! lp.enabled)
            {
                continue;
            }
            if (lp.level <= 0.001f)
                continue;

            const float xyWeight = p.anySolo
                ? 0.90f
                : ((1.0f - p.xyDepth) * 0.55f + p.xyDepth * (rawW[l] * 1.85f));
            const float layerGain = lp.level * xyWeight;
            if (layerGain <= 0.0005f)
                continue;

            // Pitch calculation (MIDI note if keytrack ON, or fixed C3=60 if keytrack OFF for field recordings!)
            const double baseNote = lp.keytrack ? static_cast<double> (midiNote) : 60.0;
            const float driftSemi = p.uncannyDetune * 0.45f * globalDriftWave * (l % 2 == 0 ? 1.0f : -1.25f);
            const double noteSemi = baseNote + static_cast<double> (lp.semi)
                                  + static_cast<double> (lp.detuneCents + voiceDetuneCents) * 0.01 + static_cast<double> (driftSemi)
                                  + static_cast<double> (lp.keytrack && ! isDroneVoice ? p.pitchBendSemi : 0.0f);
            const double freqHz   = 440.0 * std::pow (2.0, (noteSemi - 69.0) / 12.0);
            const float effMorph  = juce::jlimit (0.0f, 1.0f, lp.morph + p.morphModOffset);

            float sL = 0.0f;
            float sR = 0.0f;

            switch (static_cast<LayerEngineType> (juce::jlimit (0, 3, lp.engineType)))
            {
                case LayerEngineType::Wavetable:
                {
                    oscPhase[ul] += freqHz / sampleRate;
                    if (oscPhase[ul] >= 1.0) oscPhase[ul] -= std::floor (oscPhase[ul]);

                    // Subtle stereo micro-detune pair for wide dark ambient pads
                    fmPhase[ul] += (freqHz * 1.0028) / sampleRate;
                    if (fmPhase[ul] >= 1.0) fmPhase[ul] -= std::floor (fmPhase[ul]);

                    if (const auto& cwt = customWts[ul])
                    {
                        sL = DarkWavetableBank::sampleCustom (*cwt, effMorph, oscPhase[ul]);
                        sR = DarkWavetableBank::sampleCustom (*cwt, effMorph, fmPhase[ul]);
                    }
                    else
                    {
                        sL = wtBank.sample (lp.wavetableIdx, effMorph, oscPhase[ul]);
                        sR = wtBank.sample (lp.wavetableIdx, effMorph, fmPhase[ul]);
                    }
                    break;
                }

                case LayerEngineType::SampleGranular:
                {
                    if (const auto& smp = samples[ul])
                    {
                        renderSampleLayer (ul, *smp, lp, effMorph, noteSemi, sL, sR);
                    }
                    else
                    {
                        // Graceful fallback to dark noise/wind if no WAV loaded into this layer yet
                        noiseGens[ul].process (0, effMorph, sL, sR);
                        sL *= 0.45f;
                        sR *= 0.45f;
                    }
                    break;
                }

                case LayerEngineType::NoiseFoley:
                {
                    noiseGens[ul].process (lp.noiseModeIdx, effMorph, sL, sR);
                    break;
                }

                case LayerEngineType::SubFM:
                {
                    // Deep subterranean sub-drone (1 octave down) + FM growl
                    const double subFreq = freqHz * 0.5;
                    oscPhase[ul] += subFreq / sampleRate;
                    if (oscPhase[ul] >= 1.0) oscPhase[ul] -= std::floor (oscPhase[ul]);

                    fmPhase[ul] += (subFreq * (1.5 + effMorph * 1.5)) / sampleRate;
                    if (fmPhase[ul] >= 1.0) fmPhase[ul] -= std::floor (fmPhase[ul]);

                    const float mod = static_cast<float> (std::sin (fmPhase[ul] * juce::MathConstants<double>::twoPi)) * (effMorph * 2.2f);
                    const float sub = std::tanh (static_cast<float> (std::sin (oscPhase[ul] * juce::MathConstants<double>::twoPi + mod)) * (1.1f + effMorph * 0.9f));
                    sL = sub;
                    sR = sub;
                    break;
                }
            }

            // Equal-power stereo pan
            const float pan01 = 0.5f * (juce::jlimit (-1.0f, 1.0f, lp.pan) + 1.0f);
            const float pL = std::cos (pan01 * juce::MathConstants<float>::halfPi);
            const float pR = std::sin (pan01 * juce::MathConstants<float>::halfPi);

            sumL += sL * layerGain * pL;
            sumR += sR * layerGain * pR;
        }

        // Surge XT-style silky Character Filter right at the voice output (3D sheen & open dark clarity!)
        const float cfA = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 3500.0f / static_cast<float> (sampleRate));
        charLpL += cfA * (sumL - charLpL);
        charLpR += cfA * (sumR - charLpR);
        sumL += (sumL - charLpL) * 0.22f;
        sumR += (sumR - charLpR) * 0.22f;

        // Clean, full-bodied polyphonic headroom so chords & drones stay rich without clipping
        const float vGain = env * velocity * 0.25f;
        float vL = sumL * vGain, vR = sumR * vGain;
        if (stealPending)
        {
            bridgeL = lastL - vL; bridgeR = lastR - vR; // starts at the last output value and fades within a few ms
            stealPending = false;
        }
        if (bridgeL != 0.0f || bridgeR != 0.0f)
        {
            vL += bridgeL; vR += bridgeR;
            const float fade = std::exp (-1.0f / (0.004f * static_cast<float> (sampleRate)));
            bridgeL = std::abs (bridgeL) > 1.0e-5f ? bridgeL * fade : 0.0f;
            bridgeR = std::abs (bridgeR) > 1.0e-5f ? bridgeR * fade : 0.0f;
        }
        lastL = vL; lastR = vR;
        outL += vL;
        outR += vR;
    }

private:
    struct SampleGrain
    {
        bool   active = false;
        double pos    = 0.0;
        double speed  = 1.0;
        double age    = 0.0;
        double life   = 4000.0;
        float  panL   = 0.707f;
        float  panR   = 0.707f;
    };

    void updateEnvelopeParams (const SynthVoiceParams& p) noexcept
    {
        AnalogADSR::Parameters ep;
        ep.attack  = juce::jlimit (0.004f, 8.0f, p.attackSec);
        ep.decay   = juce::jlimit (0.02f, 8.0f, p.decaySec);
        ep.sustain = juce::jlimit (0.0f, 1.0f, p.sustain);
        ep.release = juce::jlimit (0.02f, 12.0f, p.releaseSec);
        ampEnv.setParameters (ep);
    }

    void renderSampleLayer (size_t ul, const SampleAsset& smp, const LayerParams& lp,
                            float effMorph, double noteSemi, float& sL, float& sR) noexcept
    {
        const int len = smp.getNumSamples();
        if (len <= 32)
        {
            sL = sR = 0.0f;
            return;
        }

        // Reference C3 (MIDI 60) = 1.0x original sample speed
        const double pitchRatio = std::pow (2.0, (noteSemi - 60.0) / 12.0) * (smp.sampleRate / sampleRate);
        const double signedSpeed = lp.reverse ? -pitchRatio : pitchRatio;

        const double totalLen = static_cast<double> (len);
        const double s0Norm   = juce::jlimit (0.0, 0.96, static_cast<double> (lp.sampleStart));
        const double s1Norm   = juce::jlimit (s0Norm + 0.02, 1.0, static_cast<double> (lp.sampleEnd));
        const double regStart = s0Norm * totalLen;
        const double regEnd   = juce::jmin (totalLen - 1.0, s1Norm * totalLen);
        const double regLen   = juce::jmax (32.0, regEnd - regStart);

        const auto playMode = static_cast<SamplePlayMode> (juce::jlimit (0, 2, lp.samplePlayMode));

        if (playMode == SamplePlayMode::OneShot)
        {
            if (sampleDone[ul])
            {
                sL = sR = 0.0f;
                return;
            }
            smp.readInterpolated (juce::jlimit (regStart, regEnd, samplePos[ul]), sL, sR);
            samplePos[ul] += signedSpeed;
            if (samplePos[ul] < regStart || samplePos[ul] >= regEnd)
                sampleDone[ul] = true;
        }
        else if (playMode == SamplePlayMode::CrossfadeLoop)
        {
            // Seamless equal-power crossfade loop across the trimmed [regStart, regEnd] region!
            double relA = std::fmod (samplePos[ul] - regStart, regLen);
            if (relA < 0.0) relA += regLen;
            double relB = std::fmod (relA + regLen * 0.5, regLen);

            const double normA = relA / regLen;
            const double normB = relB / regLen;
            // Raised cosine crossfade windows (sum to 1.0 everywhere -> ZERO loop clicks!)
            const float wA = static_cast<float> (0.5 * (1.0 - std::cos (juce::MathConstants<double>::twoPi * normA)));
            const float wB = static_cast<float> (0.5 * (1.0 - std::cos (juce::MathConstants<double>::twoPi * normB)));

            float aL = 0.0f, aR = 0.0f, bL = 0.0f, bR = 0.0f;
            smp.readInterpolated (regStart + relA, aL, aR);
            smp.readInterpolated (regStart + relB, bL, bR);

            sL = aL * wA + bL * wB;
            sR = aR * wA + bR * wB;

            samplePos[ul] += signedSpeed;
        }
        else // Granular Cloud Playback (3-4 overlapping Hann micro-grains inside the trimmed WAV region!)
        {
            const double grainLife = juce::jlimit (800.0, sampleRate * 0.45,
                                                   sampleRate * (0.065 + 0.22 * static_cast<double> (effMorph)));
            const double spawnPeriod = grainLife * 0.30;

            granSpawn[ul] += 1.0;
            if (granSpawn[ul] >= spawnPeriod)
            {
                granSpawn[ul] -= spawnPeriod;
                auto& gv = layerGrains[ul][0];
                SampleGrain* target = &gv;
                double oldest = -1.0;
                for (auto& g : layerGrains[ul])
                {
                    if (! g.active) { target = &g; break; }
                    if (g.age > oldest) { oldest = g.age; target = &g; }
                }
                const double anchor = juce::jlimit (0.05, 0.92, static_cast<double> (effMorph)) * regLen;
                const double jitter = (static_cast<double> (nextRand01()) - 0.5) * regLen * 0.40;
                double relPos = std::fmod (anchor + jitter + regLen * 2.0, regLen);
                if (relPos < 0.0) relPos += regLen;

                target->active = true;
                target->age    = 0.0;
                target->life   = grainLife * (0.8 + 0.4 * nextRand01());
                target->pos    = regStart + relPos;
                target->speed  = signedSpeed;
                const float pan = 0.15f + 0.70f * nextRand01();
                target->panL = std::cos (pan * juce::MathConstants<float>::halfPi);
                target->panR = std::sin (pan * juce::MathConstants<float>::halfPi);
            }

            float gSumL = 0.0f, gSumR = 0.0f;
            for (auto& g : layerGrains[ul])
            {
                if (! g.active) continue;
                const double nAge = g.age / g.life;
                if (nAge >= 1.0) { g.active = false; continue; }

                const float win = static_cast<float> (0.5 * (1.0 - std::cos (juce::MathConstants<double>::twoPi * nAge)));
                // Wrap grain smoothly within trimmed [regStart, regEnd]
                double gp = regStart + std::fmod (g.pos - regStart + regLen * 4.0, regLen);
                float gl = 0.0f, gr = 0.0f;
                smp.readInterpolated (gp, gl, gr);
                gSumL += gl * win * g.panL;
                gSumR += gr * win * g.panR;
                g.pos += g.speed;
                g.age += 1.0;
            }
            // Constant gain for the average overlap (1 / 0.30 grains), a grain count would step at every grain edge
            constexpr float norm = 0.52f;
            sL = gSumL * norm;
            sR = gSumR * norm;
        }
    }

    float nextRand01() noexcept
    {
        rng = rng * 1664525u + 1013904223u;
        return static_cast<float> ((rng >> 8) & 0xFFFFu) / 65535.0f;
    }

    double sampleRate = 44100.0;
    bool active = false;
    bool isDroneVoice = false;
    int midiNote = -1;
    float velocity = 0.0f;
    float voiceDetuneCents = 0.0f;
    uint64_t ageCounter = 0;
    uint32_t rng = 12345u;

    AnalogADSR ampEnv;
    float charLpL = 0.0f, charLpR = 0.0f;
    bool  stealPending = false;
    float lastL = 0.0f, lastR = 0.0f, bridgeL = 0.0f, bridgeR = 0.0f;

    std::array<double, kNumLayers> oscPhase {};
    std::array<double, kNumLayers> fmPhase {};
    std::array<double, kNumLayers> samplePos {};
    std::array<bool,   kNumLayers> sampleDone {};
    std::array<double, kNumLayers> granSpawn {};
    std::array<std::array<SampleGrain, 6>, kNumLayers> layerGrains {};
    std::array<HorrorNoiseGenerator, kNumLayers> noiseGens;
};

} // namespace Noctilith
