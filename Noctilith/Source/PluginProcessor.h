#pragma once

#include <JuceHeader.h>
#include "DarkWavetables.h"
#include "SamplePool.h"
#include "NoctilithSynth.h"
#include "NoctilithFX.h"
#include "PresetGrimoire.h"
#include <array>
#include <atomic>

class NoctilithAudioProcessor : public juce::AudioProcessor
{
public:
    NoctilithAudioProcessor();
    ~NoctilithAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // --- HG Fortune "LAZY" Randomizers + Undo Stack + A/B Compare ---
    void pushUndoSnapshot();
    bool undoLastChange();
    bool canUndo() const noexcept { return ! undoStack.empty(); }

    void toggleABSlot();
    void copyToOtherABSlot();
    bool isSlotBActive() const noexcept { return slotBActive; }

    void lazySources (bool includeSamplesIfAvailable = true);
    void lazySampleLayers();
    void lazyDarkCorrupt();
    void lazyMotion();
    void lazySpace();
    void lazyAll();

    // --- Layer Lock (Protects a layer from LAZY overwriting!) ---
    bool isLayerLocked (int idx) const noexcept
    {
        return layerLocked[static_cast<size_t> (juce::jlimit (0, Noctilith::kNumLayers - 1, idx))].load (std::memory_order_relaxed);
    }
    void setLayerLocked (int idx, bool locked) noexcept
    {
        if (idx >= 0 && idx < Noctilith::kNumLayers)
            layerLocked[static_cast<size_t> (idx)].store (locked, std::memory_order_relaxed);
    }

    bool isLayerSoloed (int idx) const noexcept
    {
        return layerSoloed[static_cast<size_t> (juce::jlimit (0, Noctilith::kNumLayers - 1, idx))].load (std::memory_order_relaxed);
    }
    void setLayerSoloed (int idx, bool solo) noexcept
    {
        if (idx >= 0 && idx < Noctilith::kNumLayers)
            layerSoloed[static_cast<size_t> (idx)].store (solo, std::memory_order_relaxed);
    }

    const Noctilith::DarkWavetableBank& getWavetableBank() const noexcept { return wavetableBank; }
    Noctilith::DarkWavetableBank&       getWavetableBank() noexcept       { return wavetableBank; }

    // --- Lock-Free Right-Click MIDI Learn ---
    void startMidiLearn (const juce::String& paramId);
    void cancelMidiLearn() noexcept;
    bool isMidiLearnActive() const noexcept { return learningParam.load (std::memory_order_acquire) != nullptr; }
    bool isLearningParam (const juce::String& paramId) const noexcept;
    juce::String getMidiLearnParamName() const;
    int  getMidiCcForParam (const juce::String& paramId) const noexcept;
    void clearMidiLearnForParam (const juce::String& paramId) noexcept;
    void clearAllMidiLearn() noexcept;

    // --- Lock-Free On-Screen Mini-Keyboard MIDI Input & Live Note Activity ---
    void pushUiMidiNote (int midiNote, bool isNoteOn, float velocity = 0.85f) noexcept;
    void requestPanic() noexcept { panicRequested.store (true, std::memory_order_release); }
    bool isMidiNoteActive (int midiNote) const noexcept
    {
        if (midiNote < 0 || midiNote >= 128) return false;
        return liveActiveNotes[static_cast<size_t> (midiNote)].load (std::memory_order_relaxed);
    }

    // --- Preset Grimoire Save / Load ---
    void loadFactoryPreset (int factoryIdx);
    void stepPreset (int delta);
    bool saveGrimoirePreset (const juce::String& name, const juce::String& category,
                             const juce::StringArray& tags, bool favorite);
    bool quickSaveCurrentPreset();
    bool loadGrimoirePresetFile (const juce::File& file);

    void setBrowseCategory (const juce::String& cat)
    {
        const juce::ScopedLock sl (metaLock);
        activeBrowseCategory = cat.isEmpty() ? "All" : cat;
    }

    juce::String getBrowseCategory() const
    {
        const juce::ScopedLock sl (metaLock);
        return activeBrowseCategory;
    }

    juce::String getCurrentPresetName() const
    {
        const juce::ScopedLock sl (metaLock);
        return currentPresetName;
    }

    juce::String getCurrentPresetCategory() const
    {
        const juce::ScopedLock sl (metaLock);
        return currentPresetCategory;
    }

    juce::StringArray getCurrentPresetTags() const
    {
        const juce::ScopedLock sl (metaLock);
        return currentPresetTags;
    }

    void setCurrentPresetMeta (const juce::String& name, const juce::String& cat, const juce::StringArray& tags)
    {
        const juce::ScopedLock sl (metaLock);
        currentPresetName = name;
        currentPresetCategory = cat;
        currentPresetTags = tags;
    }

    // --- Public Subsystems ---
    juce::AudioProcessorValueTreeState apvts;
    Noctilith::SamplePoolManager       samplePool;
    Noctilith::RitualSeqData           ritualSeq;
    Noctilith::PresetGrimoire          grimoire;

    // --- Live Visual Readouts for Magic Eyes, X/Y Orb & Scope ---
    float getLiveMorphX() const noexcept       { return liveMorphX.load (std::memory_order_relaxed); }
    float getLiveMorphY() const noexcept       { return liveMorphY.load (std::memory_order_relaxed); }
    float getMagicEyeLevel (int idx) const noexcept
    {
        return magicEyeLevels[static_cast<size_t> (juce::jlimit (0, 3, idx))].load (std::memory_order_relaxed);
    }
    int   getLiveSeqStep() const noexcept      { return liveSeqStep.load (std::memory_order_relaxed); }
    int   getActiveVoiceCount() const noexcept { return activeVoiceCount.load (std::memory_order_relaxed); }
    float getOutputPeakL() const noexcept      { return outputPeakL.load (std::memory_order_relaxed); }
    float getOutputPeakR() const noexcept      { return outputPeakR.load (std::memory_order_relaxed); }

    static constexpr int kScopeSize = 200;
    void copyScope (std::array<float, kScopeSize>& dest) const noexcept
    {
        const int h = scopeWriteIdx.load (std::memory_order_relaxed);
        for (int i = 0; i < kScopeSize; ++i)
            dest[static_cast<size_t> (i)] = scopeRing[static_cast<size_t> ((h + i) % kScopeSize)];
    }

private:
    void triggerNoteOn  (int midiNote, float velocity, bool isDrone,
                         const Noctilith::SynthVoiceParams& vp,
                         const std::array<std::shared_ptr<const Noctilith::SampleAsset>, Noctilith::kNumLayers>& samples,
                         float microDetuneCents = 0.0f);
    void triggerNoteOff (int midiNote, bool isDrone);
    void setParamPlain  (const juce::String& paramId, float plainVal);
    void restoreSnapshot (const juce::MemoryBlock& snap);

    Noctilith::DarkWavetableBank wavetableBank;
    Noctilith::NoctilithFXChain  fxChain;

    static constexpr int kMaxVoices = 10; // 8 poly + 2 drone voices
    std::array<Noctilith::NoctilithVoice, kMaxVoices> voices;

    double currentSampleRate = 44100.0;

    // Parameter pointers with composed IDs, looked up once so processBlock builds no strings
    struct LayerParamPtrs
    {
        std::atomic<float> *on = nullptr, *engine = nullptr, *wt = nullptr, *noise = nullptr, *smpMode = nullptr,
                           *level = nullptr, *morph = nullptr, *semi = nullptr, *detune = nullptr, *pan = nullptr,
                           *rev = nullptr, *key = nullptr, *smpStart = nullptr, *smpEnd = nullptr;
    };
    struct ModParamPtrs { std::atomic<float> *src = nullptr, *dst = nullptr, *amt = nullptr; };
    std::array<LayerParamPtrs, Noctilith::kNumLayers> layerParams;
    std::array<ModParamPtrs, 6> modParams;

    // Drone state
    bool prevDroneOn = false;
    int  activeDroneNote1 = -1;
    int  activeDroneNote2 = -1;

    // Chaos & Ultra-Slow LFO Modulators
    double lfo1Phase = 0.0;
    double lfo2Phase = 0.0;
    double orbitPhase = 0.0;
    double orbitPhaseY = 0.0;
    float  chaosValue = 0.0f;
    float  chaosTarget = 0.0f;
    int    chaosCounter = 0;
    uint32_t modRng = 0x1337BEEFu;

    // Ritual Sequencer / Arpeggiator clock & Chord tracking
    double seqPpqAccum = 0.0;
    juce::int64 lastSeqSubTrigger = -1;
    bool   prevSeqOn = false;
    std::atomic<bool> panicRequested { false };
    std::vector<int> activeSeqNotes;
    std::vector<int> heldMidiNotes;
    int    arpChordIndex = 0;
    int    heldMidiRootNote = 48;
    float  midiModWheel = 0.0f;
    float  pitchBendSemi = 0.0f;              // +/-2 semitones
    bool   sustainDown = false;               // CC64
    std::array<bool, 128> sustainedKeys {};   // released while the pedal is down
    float  rampMorphX = -1.0f, rampMorphY = 0.0f, rampMorphMod = 0.0f; // negative = take over the first value directly
    float  lastMidiVelocity = 0.8f;

    // Live UI Atomics
    std::atomic<float> liveMorphX { 0.5f };
    std::atomic<float> liveMorphY { 0.5f };
    std::array<std::atomic<float>, 4> magicEyeLevels;
    std::atomic<int>   liveSeqStep { -1 };
    std::atomic<int>   activeVoiceCount { 0 };
    std::atomic<float> outputPeakL { 0.0f };
    std::atomic<float> outputPeakR { 0.0f };

    std::array<float, kScopeSize> scopeRing {};
    std::atomic<int> scopeWriteIdx { 0 };
    int scopeDecim = 0;

    mutable juce::CriticalSection metaLock;
    juce::String      currentPresetName     { "Sunken Cathedral of R'lyeh" };
    juce::String      currentPresetCategory { "Drone" };
    juce::StringArray currentPresetTags     { "Lovecraft", "Subterranean", "Evolving" };
    juce::String      activeBrowseCategory  { "All" };

    std::array<std::atomic<bool>, Noctilith::kNumLayers> layerLocked {};
    std::array<std::atomic<bool>, Noctilith::kNumLayers> layerSoloed {};
    std::vector<juce::MemoryBlock> undoStack;
    bool undoSuspended = false; // while one click runs several randomizers
    int  currentFactoryIdx = -1; // identity of the loaded preset (names are not unique)
    juce::File currentPresetFile;
    juce::MemoryBlock slotAState, slotBState;
    bool slotBActive = false;

    // Lock-Free MIDI Learn CC Map (0..127 -> RangedAudioParameter*)
    std::array<std::atomic<juce::RangedAudioParameter*>, 128> ccParamMap {};
    std::atomic<juce::RangedAudioParameter*> learningParam { nullptr };

    // Lock-Free SPSC Ring Buffer for On-Screen Mini-Keyboard Events
    struct UiMidiEvent { uint8_t note = 0; uint8_t vel = 100; uint8_t isOn = 0; };
    static constexpr uint32_t kUiMidiQueueSize = 128;
    std::array<UiMidiEvent, kUiMidiQueueSize> uiMidiQueue {};
    std::atomic<uint32_t> uiMidiWrite { 0 };
    std::atomic<uint32_t> uiMidiRead  { 0 };
    std::array<std::atomic<bool>, 128> liveActiveNotes {};

    void writeMidiLearnToXml (juce::XmlElement& parent) const;
    void readMidiLearnFromXml (const juce::XmlElement& parent);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NoctilithAudioProcessor)
};
