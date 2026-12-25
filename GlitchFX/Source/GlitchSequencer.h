#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <random>

namespace Antigravity
{

static constexpr int kNumSteps = 16;
static constexpr int kNumLanes = 12;

enum class EffectLane : int
{
    Gate = 0,
    Stutter,
    TapeStop,
    Reverse,
    PitchShift,
    RingMod,
    Bitcrush,
    Distortion,
    FilterMod,
    CombDelay,
    Granular,
    FreqShift,
    NumLanes
};

struct StepState
{
    std::atomic<bool>  gateActive       { true };
    std::atomic<float> gateLevel        { 1.0f };  // 0.0 .. 1.0 step volume/gate height
    std::atomic<int>   gateSubdiv       { 1 };     // 1 = single gate, 2 = 2x chop, 3 = 3x, 4 = 4x ratchet
    std::atomic<bool>  stutterActive    { false };
    std::atomic<bool>  tapeStopActive   { false };
    std::atomic<bool>  reverseActive    { false };
    std::atomic<bool>  pitchShiftActive { false };
    std::atomic<bool>  ringModActive    { false };
    std::atomic<bool>  crushActive      { false };
    std::atomic<bool>  driveActive      { false };
    std::atomic<bool>  filterModActive  { false };
    std::atomic<bool>  combDelayActive  { false };
    std::atomic<bool>  granularActive   { false };
    std::atomic<bool>  freqShiftActive  { false };
};

class GlitchSequencerData
{
public:
    GlitchSequencerData()
    {
        for (auto& en : laneEnabled)
            en.store (true, std::memory_order_relaxed);
        for (auto& sl : laneSolo)
            sl.store (false, std::memory_order_relaxed);

        loadPreset (1);
    }

    StepState& getStep (int index) noexcept
    {
        jassert (index >= 0 && index < kNumSteps);
        return steps[static_cast<size_t> (juce::jlimit (0, kNumSteps - 1, index))];
    }

    const StepState& getStep (int index) const noexcept
    {
        jassert (index >= 0 && index < kNumSteps);
        return steps[static_cast<size_t> (juce::jlimit (0, kNumSteps - 1, index))];
    }

    bool isLaneEnabled (EffectLane lane) const noexcept
    {
        const int idx = static_cast<int> (lane);
        if (idx < 0 || idx >= kNumLanes)
            return false;
        return laneEnabled[static_cast<size_t> (idx)].load (std::memory_order_relaxed);
    }

    void setLaneEnabled (EffectLane lane, bool enabled) noexcept
    {
        const int idx = static_cast<int> (lane);
        if (idx >= 0 && idx < kNumLanes)
            laneEnabled[static_cast<size_t> (idx)].store (enabled, std::memory_order_relaxed);
    }

    bool isLaneSolo (EffectLane lane) const noexcept
    {
        const int idx = static_cast<int> (lane);
        if (idx < 0 || idx >= kNumLanes)
            return false;
        return laneSolo[static_cast<size_t> (idx)].load (std::memory_order_relaxed);
    }

    void setLaneSolo (EffectLane lane, bool solo) noexcept
    {
        const int idx = static_cast<int> (lane);
        if (idx >= 0 && idx < kNumLanes)
            laneSolo[static_cast<size_t> (idx)].store (solo, std::memory_order_relaxed);
    }

    bool anyLaneSoloed() const noexcept
    {
        for (int i = 0; i < kNumLanes; ++i)
            if (laneSolo[static_cast<size_t> (i)].load (std::memory_order_relaxed))
                return true;
        return false;
    }

    bool isLaneEffectivelyEnabled (EffectLane lane) const noexcept
    {
        if (anyLaneSoloed())
            return isLaneSolo (lane);
        return isLaneEnabled (lane);
    }

    bool getLaneActive (int stepIdx, EffectLane lane) const noexcept
    {
        const auto& s = getStep (stepIdx);
        switch (lane)
        {
            case EffectLane::Gate:       return s.gateActive.load (std::memory_order_relaxed);
            case EffectLane::Stutter:    return s.stutterActive.load (std::memory_order_relaxed);
            case EffectLane::TapeStop:   return s.tapeStopActive.load (std::memory_order_relaxed);
            case EffectLane::Reverse:    return s.reverseActive.load (std::memory_order_relaxed);
            case EffectLane::PitchShift: return s.pitchShiftActive.load (std::memory_order_relaxed);
            case EffectLane::RingMod:    return s.ringModActive.load (std::memory_order_relaxed);
            case EffectLane::Bitcrush:   return s.crushActive.load (std::memory_order_relaxed);
            case EffectLane::Distortion: return s.driveActive.load (std::memory_order_relaxed);
            case EffectLane::FilterMod:  return s.filterModActive.load (std::memory_order_relaxed);
            case EffectLane::CombDelay:  return s.combDelayActive.load (std::memory_order_relaxed);
            case EffectLane::Granular:   return s.granularActive.load (std::memory_order_relaxed);
            case EffectLane::FreqShift:  return s.freqShiftActive.load (std::memory_order_relaxed);
            default:                     return false;
        }
    }

    void setLaneActive (int stepIdx, EffectLane lane, bool active) noexcept
    {
        auto& s = getStep (stepIdx);
        switch (lane)
        {
            case EffectLane::Gate:       s.gateActive.store (active, std::memory_order_relaxed); break;
            case EffectLane::Stutter:    s.stutterActive.store (active, std::memory_order_relaxed); break;
            case EffectLane::TapeStop:   s.tapeStopActive.store (active, std::memory_order_relaxed); break;
            case EffectLane::Reverse:    s.reverseActive.store (active, std::memory_order_relaxed); break;
            case EffectLane::PitchShift: s.pitchShiftActive.store (active, std::memory_order_relaxed); break;
            case EffectLane::RingMod:    s.ringModActive.store (active, std::memory_order_relaxed); break;
            case EffectLane::Bitcrush:   s.crushActive.store (active, std::memory_order_relaxed); break;
            case EffectLane::Distortion: s.driveActive.store (active, std::memory_order_relaxed); break;
            case EffectLane::FilterMod:  s.filterModActive.store (active, std::memory_order_relaxed); break;
            case EffectLane::CombDelay:  s.combDelayActive.store (active, std::memory_order_relaxed); break;
            case EffectLane::Granular:   s.granularActive.store (active, std::memory_order_relaxed); break;
            case EffectLane::FreqShift:  s.freqShiftActive.store (active, std::memory_order_relaxed); break;
            default: break;
        }
    }

    void clearLane (EffectLane lane) noexcept
    {
        for (int i = 0; i < kNumSteps; ++i)
        {
            auto& s = steps[static_cast<size_t> (i)];
            if (lane == EffectLane::Gate)
            {
                s.gateActive.store (true, std::memory_order_relaxed);
                s.gateLevel.store (1.0f, std::memory_order_relaxed);
                s.gateSubdiv.store (1, std::memory_order_relaxed);
            }
            else
            {
                setLaneActive (i, lane, false);
            }
        }
    }

    void clearAll() noexcept
    {
        for (int l = 0; l < kNumLanes; ++l)
            clearLane (static_cast<EffectLane> (l));
    }

    // 1-Click Pro Trance Gate Patterns (affects ONLY the Gate lane!)
    void loadTranceGatePattern (int patternIdx) noexcept
    {
        static constexpr int kGateOn[6][16] = {
            // 0: Classic Euro Trance (pumping 16th syncopation)
            { 1, 0, 1, 1,  0, 1, 1, 0,  1, 0, 1, 1,  0, 1, 1, 0 },
            // 1: Psytrance Rolling 16ths (accented triplet-feel drive)
            { 1, 1, 1, 0,  1, 1, 1, 0,  1, 1, 1, 0,  1, 1, 1, 1 },
            // 2: Offbeat Sidechain Pump
            { 0, 0, 1, 1,  0, 0, 1, 1,  0, 0, 1, 1,  0, 1, 1, 1 },
            // 3: Glitch Ratchet Trance (with 2x/4x rolls on bar ends)
            { 1, 0, 1, 1,  1, 0, 1, 1,  1, 0, 1, 1,  0, 1, 1, 1 },
            // 4: Syncopated Future Bass / UK Garage Chop
            { 1, 0, 0, 1,  0, 1, 1, 0,  1, 0, 1, 0,  0, 1, 0, 1 },
            // 5: All Open (Clean Pass)
            { 1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1 }
        };

        static constexpr float kGateLvl[6][16] = {
            { 1.0f, 0.0f, 0.72f, 0.95f, 0.0f, 0.80f, 1.0f, 0.0f, 1.0f, 0.0f, 0.75f, 0.95f, 0.0f, 0.82f, 1.0f, 0.0f },
            { 1.0f, 0.65f, 0.85f, 0.0f, 1.0f, 0.65f, 0.85f, 0.0f, 1.0f, 0.65f, 0.85f, 0.0f, 1.0f, 0.72f, 0.88f, 0.95f },
            { 0.0f, 0.0f, 0.90f, 1.0f,  0.0f, 0.0f, 0.90f, 1.0f,  0.0f, 0.0f, 0.90f, 1.0f,  0.0f, 0.75f, 0.92f, 1.0f },
            { 1.0f, 0.0f, 0.80f, 0.95f, 1.0f, 0.0f, 0.80f, 0.90f, 1.0f, 0.0f, 0.80f, 0.95f, 0.0f, 0.85f, 1.0f, 0.95f },
            { 1.0f, 0.0f, 0.0f, 0.92f,  0.0f, 0.80f, 1.0f, 0.0f,  1.0f, 0.0f, 0.85f, 0.0f,  0.0f, 0.90f, 0.0f, 0.82f },
            { 1.0f, 1.0f, 1.0f, 1.0f,   1.0f, 1.0f, 1.0f, 1.0f,   1.0f, 1.0f, 1.0f, 1.0f,   1.0f, 1.0f, 1.0f, 1.0f }
        };

        static constexpr int kGateSub[6][16] = {
            { 1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1 },
            { 1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 2, 2 },
            { 1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 2 },
            { 1, 1, 1, 2,  1, 1, 1, 2,  1, 1, 1, 2,  1, 1, 2, 4 },
            { 1, 1, 1, 1,  1, 1, 2, 1,  1, 1, 1, 1,  1, 1, 1, 2 },
            { 1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1,  1, 1, 1, 1 }
        };

        const int p = juce::jlimit (0, 5, patternIdx);
        for (int i = 0; i < kNumSteps; ++i)
        {
            auto& s = steps[static_cast<size_t> (i)];
            s.gateActive.store (kGateOn[p][i] != 0, std::memory_order_relaxed);
            s.gateLevel.store (kGateLvl[p][i], std::memory_order_relaxed);
            s.gateSubdiv.store (kGateSub[p][i], std::memory_order_relaxed);
        }
    }

    void randomizeLane (EffectLane lane, uint32_t seed = 0) noexcept
    {
        std::mt19937 rng (seed == 0 ? std::random_device{}() : seed);
        std::uniform_real_distribution<float> prob (0.0f, 1.0f);

        for (int i = 0; i < kNumSteps; ++i)
        {
            auto& s = steps[static_cast<size_t> (i)];
            const bool isDownbeat = (i % 4 == 0);
            const bool isFillZone = (i == 6 || i == 7 || i >= 12);

            switch (lane)
            {
                case EffectLane::Gate:
                {
                    const bool open = isDownbeat ? (prob (rng) < 0.90f) : (prob (rng) < 0.65f);
                    s.gateActive.store (open, std::memory_order_relaxed);
                    s.gateLevel.store (open ? (isDownbeat ? 1.0f : (0.55f + 0.45f * prob (rng))) : 0.0f, std::memory_order_relaxed);
                    int subdiv = 1;
                    if (isFillZone && prob (rng) > 0.72f)
                        subdiv = (prob (rng) > 0.6f) ? 2 : 4;
                    s.gateSubdiv.store (subdiv, std::memory_order_relaxed);
                    break;
                }
                case EffectLane::Stutter:    s.stutterActive.store (prob (rng) < (isFillZone ? 0.30f : 0.08f), std::memory_order_relaxed); break;
                case EffectLane::TapeStop:   s.tapeStopActive.store (prob (rng) < (isFillZone ? 0.20f : 0.04f), std::memory_order_relaxed); break;
                case EffectLane::Reverse:    s.reverseActive.store (prob (rng) < (isFillZone ? 0.25f : 0.08f), std::memory_order_relaxed); break;
                case EffectLane::PitchShift: s.pitchShiftActive.store (prob (rng) < (isFillZone ? 0.25f : 0.10f), std::memory_order_relaxed); break;
                case EffectLane::RingMod:    s.ringModActive.store (prob (rng) < (isFillZone ? 0.16f : 0.05f), std::memory_order_relaxed); break;
                case EffectLane::Bitcrush:   s.crushActive.store (prob (rng) < (isFillZone ? 0.25f : 0.10f), std::memory_order_relaxed); break;
                case EffectLane::Distortion: s.driveActive.store (prob (rng) < (isDownbeat ? 0.35f : 0.14f), std::memory_order_relaxed); break;
                case EffectLane::FilterMod:  s.filterModActive.store (prob (rng) < 0.22f, std::memory_order_relaxed); break;
                case EffectLane::CombDelay:  s.combDelayActive.store (prob (rng) < (isFillZone ? 0.22f : 0.06f), std::memory_order_relaxed); break;
                case EffectLane::Granular:   s.granularActive.store (prob (rng) < (isFillZone ? 0.26f : 0.08f), std::memory_order_relaxed); break;
                case EffectLane::FreqShift:  s.freqShiftActive.store (prob (rng) < (isFillZone ? 0.18f : 0.05f), std::memory_order_relaxed); break;
                default: break;
            }
        }
    }

    // Musical groove-aware pattern randomizer: avoids chaotic mud by keeping ~55% of steps clean
    // and allowing at most ONE primary time/pitch glitch per accented step!
    void randomizePattern (uint32_t seed = 0) noexcept
    {
        clearAll();
        std::mt19937 rng (seed == 0 ? std::random_device{}() : seed);
        std::uniform_real_distribution<float> prob (0.0f, 1.0f);
        std::uniform_int_distribution<int> pickTimeFx (0, 4);
        std::uniform_int_distribution<int> pickColorFx (0, 5);

        // 1. Musical Gate groove (either pick a Trance Gate pattern or generate a rhythmic one)
        if (prob (rng) < 0.55f)
            loadTranceGatePattern (std::uniform_int_distribution<int> (0, 4) (rng));
        else
            randomizeLane (EffectLane::Gate, rng());

        // 2. Place sparse, musical glitch accents (mostly on offbeats & bar-end fills)
        for (int i = 0; i < kNumSteps; ++i)
        {
            auto& s = steps[static_cast<size_t> (i)];
            const bool isFill = (i == 3 || i == 7 || i == 11 || i >= 13);
            const float fxChance = isFill ? 0.58f : 0.20f;

            if (prob (rng) < fxChance)
            {
                // Pick at most ONE time/granular effect so they never fight each other
                switch (pickTimeFx (rng))
                {
                    case 0: s.stutterActive.store (true);    break;
                    case 1: s.tapeStopActive.store (true);   break;
                    case 2: s.reverseActive.store (true);    break;
                    case 3: s.pitchShiftActive.store (true); break;
                    case 4: s.granularActive.store (true);   break;
                    default: break;
                }
            }

            if (prob (rng) < (isFill ? 0.45f : 0.22f))
            {
                // Pick at most ONE coloration/filter/drive accent
                switch (pickColorFx (rng))
                {
                    case 0: s.driveActive.store (true);     break;
                    case 1: s.filterModActive.store (true); break;
                    case 2: s.crushActive.store (true);     break;
                    case 3: s.combDelayActive.store (true); break;
                    case 4: s.freqShiftActive.store (true); break;
                    case 5: s.ringModActive.store (true);   break;
                    default: break;
                }
            }
        }
    }

    void loadPreset (int presetIndex) noexcept
    {
        clearAll();
        for (auto& en : laneEnabled)
            en.store (true, std::memory_order_relaxed);
        for (auto& sl : laneSolo)
            sl.store (false, std::memory_order_relaxed);

        switch (presetIndex)
        {
            case 0: // Clean Open Pass (Init)
                break;

            case 1: // Musical Glitch Groove & Trance Gate (Clean, punchy, no mud!)
            {
                loadTranceGatePattern (3); // Rhythmic Trance Gate with crisp fills
                // Sparse, non-colliding accents on musical beat positions
                steps[3].stutterActive.store (true);
                steps[7].reverseActive.store (true);
                steps[11].tapeStopActive.store (true);
                steps[14].stutterActive.store (true);
                steps[15].granularActive.store (true);

                steps[0].driveActive.store (true);
                steps[4].filterModActive.store (true);
                steps[8].driveActive.store (true);
                steps[12].filterModActive.store (true);
                steps[14].crushActive.store (true);
                steps[15].combDelayActive.store (true);
                break;
            }

            case 2: // Pure Euro Trance Gate & Shimmer Cloud
            {
                loadTranceGatePattern (0); // Classic Euro Trance Gate
                steps[6].granularActive.store (true);
                steps[14].granularActive.store (true);
                steps[3].filterModActive.store (true);
                steps[11].filterModActive.store (true);
                steps[15].combDelayActive.store (true);
                break;
            }

            case 3: // Renoise Breakbeat / IDM Chopper
            {
                loadTranceGatePattern (5); // Keep full drum transients open!
                steps[3].stutterActive.store (true);
                steps[6].reverseActive.store (true);
                steps[7].tapeStopActive.store (true);
                steps[10].pitchShiftActive.store (true);
                steps[13].reverseActive.store (true);
                steps[14].stutterActive.store (true);
                steps[15].stutterActive.store (true);

                steps[4].driveActive.store (true);
                steps[12].driveActive.store (true);
                steps[11].crushActive.store (true);
                steps[15].freqShiftActive.store (true);
                break;
            }

            case 4: // Ambient Granular & Reverse Shimmer
            {
                loadTranceGatePattern (5); // Smooth open pass
                steps[2].granularActive.store (true);
                steps[3].granularActive.store (true);
                steps[7].reverseActive.store (true);
                steps[10].granularActive.store (true);
                steps[11].granularActive.store (true);
                steps[14].pitchShiftActive.store (true);
                steps[15].reverseActive.store (true);
                steps[6].combDelayActive.store (true);
                steps[15].combDelayActive.store (true);
                break;
            }

            default:
                break;
        }
    }

    void writeToXml (juce::XmlElement& parent) const
    {
        auto* seqXml = parent.createNewChildElement ("GlitchSequence");

        auto* lanesXml = seqXml->createNewChildElement ("LaneStates");
        for (int l = 0; l < kNumLanes; ++l)
        {
            lanesXml->setAttribute ("lane" + juce::String (l), laneEnabled[static_cast<size_t> (l)].load() ? 1 : 0);
            lanesXml->setAttribute ("solo" + juce::String (l), laneSolo[static_cast<size_t> (l)].load() ? 1 : 0);
        }

        for (int i = 0; i < kNumSteps; ++i)
        {
            const auto& s = steps[static_cast<size_t> (i)];
            auto* stepXml = seqXml->createNewChildElement ("Step");
            stepXml->setAttribute ("index", i);
            stepXml->setAttribute ("gate", s.gateActive.load() ? 1 : 0);
            stepXml->setAttribute ("level", static_cast<double> (s.gateLevel.load()));
            stepXml->setAttribute ("subdiv", s.gateSubdiv.load());
            stepXml->setAttribute ("stutter", s.stutterActive.load() ? 1 : 0);
            stepXml->setAttribute ("tapestop", s.tapeStopActive.load() ? 1 : 0);
            stepXml->setAttribute ("reverse", s.reverseActive.load() ? 1 : 0);
            stepXml->setAttribute ("pitch", s.pitchShiftActive.load() ? 1 : 0);
            stepXml->setAttribute ("ringmod", s.ringModActive.load() ? 1 : 0);
            stepXml->setAttribute ("crush", s.crushActive.load() ? 1 : 0);
            stepXml->setAttribute ("drive", s.driveActive.load() ? 1 : 0);
            stepXml->setAttribute ("filtermod", s.filterModActive.load() ? 1 : 0);
            stepXml->setAttribute ("combdelay", s.combDelayActive.load() ? 1 : 0);
            stepXml->setAttribute ("granular", s.granularActive.load() ? 1 : 0);
            stepXml->setAttribute ("freqshift", s.freqShiftActive.load() ? 1 : 0);
        }
    }

    void readFromXml (const juce::XmlElement& parent)
    {
        // Older versions could store several copies: the last one is the most recent
        const auto* seqXml = parent.getChildByName ("GlitchSequence");
        for (const auto* next = seqXml; next != nullptr; next = next->getNextElementWithTagName ("GlitchSequence"))
            seqXml = next;

        if (seqXml != nullptr)
        {
            if (const auto* lanesXml = seqXml->getChildByName ("LaneStates"))
            {
                for (int l = 0; l < kNumLanes; ++l)
                {
                    laneEnabled[static_cast<size_t> (l)].store (lanesXml->getIntAttribute ("lane" + juce::String (l), 1) != 0);
                    laneSolo[static_cast<size_t> (l)].store (lanesXml->getIntAttribute ("solo" + juce::String (l), 0) != 0);
                }
            }

            for (const auto* stepXml : seqXml->getChildWithTagNameIterator ("Step"))
            {
                const int idx = stepXml->getIntAttribute ("index", -1);
                if (idx >= 0 && idx < kNumSteps)
                {
                    auto& s = steps[static_cast<size_t> (idx)];
                    s.gateActive.store (stepXml->getIntAttribute ("gate", 1) != 0);
                    s.gateLevel.store (static_cast<float> (stepXml->getDoubleAttribute ("level", 1.0)));
                    s.gateSubdiv.store (juce::jlimit (1, 4, stepXml->getIntAttribute ("subdiv", 1)));
                    s.stutterActive.store (stepXml->getIntAttribute ("stutter", 0) != 0);
                    s.tapeStopActive.store (stepXml->getIntAttribute ("tapestop", 0) != 0);
                    s.reverseActive.store (stepXml->getIntAttribute ("reverse", 0) != 0);
                    s.pitchShiftActive.store (stepXml->getIntAttribute ("pitch", 0) != 0);
                    s.ringModActive.store (stepXml->getIntAttribute ("ringmod", 0) != 0);
                    s.crushActive.store (stepXml->getIntAttribute ("crush", 0) != 0);
                    s.driveActive.store (stepXml->getIntAttribute ("drive", 0) != 0);
                    s.filterModActive.store (stepXml->getIntAttribute ("filtermod", 0) != 0);
                    s.combDelayActive.store (stepXml->getIntAttribute ("combdelay", 0) != 0);
                    s.granularActive.store (stepXml->getIntAttribute ("granular", 0) != 0);
                    s.freqShiftActive.store (stepXml->getIntAttribute ("freqshift", 0) != 0);
                }
            }
        }
    }

private:
    std::array<StepState, kNumSteps> steps;
    std::array<std::atomic<bool>, kNumLanes> laneEnabled;
    std::array<std::atomic<bool>, kNumLanes> laneSolo;
};

} // namespace Antigravity
