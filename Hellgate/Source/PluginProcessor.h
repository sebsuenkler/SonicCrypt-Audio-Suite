#pragma once

#include "HellgateDSP.h"
#include "HellgatePresets.h"
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <vector>

class HellgateAudioProcessor : public juce::AudioProcessor
{
public:
    HellgateAudioProcessor();
    ~HellgateAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Hellgate"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // --- Undo / A-B Compare ---
    void pushUndoSnapshot();
    bool undoLastChange();
    bool canUndo() const noexcept { return ! undoStack.empty(); }
    void toggleABSlot();
    void copyToOtherABSlot();
    bool isSlotBActive() const noexcept { return slotBActive; }

    // --- Randomizers ---
    void rndLead();
    void rndMysticalLead();
    void rndReverseBass();
    void rndBass();
    void rndAcid();
    void rndCyberPad();
    void rndDarkPad();
    void rndGatePad();
    void rndArpSeq();
    void rndCyberFx();
    void rndDrumKit();
    void rndDrumKitSoundsOnly();
    void rndDrumPad (int padIdx);
    void rndDrumSeq();
    void mutatePatch();

    // --- Preset Manager ---
    void loadFactoryPreset (int factoryIdx);
    void stepPreset (int delta);
    bool saveHellgatePreset (const juce::String& name, const juce::String& category,
                             const juce::StringArray& tags, bool favorite);
    bool quickSaveCurrentPreset();
    bool loadHellgatePresetFile (const juce::File& file);

    void setBrowseCategory (const juce::String& cat) { const juce::ScopedLock sl (metaLock); activeBrowseCategory = cat.isEmpty() ? "All" : cat; }
    juce::String getBrowseCategory() const           { const juce::ScopedLock sl (metaLock); return activeBrowseCategory; }
    juce::String getCurrentPresetName() const        { const juce::ScopedLock sl (metaLock); return currentPresetName; }
    juce::String getCurrentPresetCategory() const    { const juce::ScopedLock sl (metaLock); return currentPresetCategory; }
    juce::StringArray getCurrentPresetTags() const   { const juce::ScopedLock sl (metaLock); return currentPresetTags; }
    void setCurrentPresetMeta (const juce::String& name, const juce::String& cat, const juce::StringArray& tags)
    {
        const juce::ScopedLock sl (metaLock);
        currentPresetName = name; currentPresetCategory = cat; currentPresetTags = tags;
    }

    // --- Right-Click MIDI Learn ---
    void startMidiLearn (const juce::String& paramId);
    void cancelMidiLearn() noexcept;
    bool isMidiLearnActive() const noexcept { return learningParam.load (std::memory_order_acquire) != nullptr; }
    bool isLearningParam (const juce::String& paramId) const noexcept;
    juce::String getMidiLearnParamName() const;
    int  getMidiCcForParam (const juce::String& paramId) const noexcept;
    void clearMidiLearnForParam (const juce::String& paramId) noexcept;

    // --- UI MIDI & Pad Triggers ---
    void pushUiMidiNote (int midiNote, bool isNoteOn, float velocity = 0.90f) noexcept;
    void triggerDrumPadFromUi (int padIdx, float velocity = 0.95f) noexcept;
    void requestPanic() noexcept { panicRequested.store (true, std::memory_order_release); }
    bool isMidiNoteActive (int midiNote) const noexcept
    {
        return (midiNote >= 0 && midiNote < 128) && liveActiveNotes[static_cast<size_t> (midiNote)].load (std::memory_order_relaxed);
    }
    bool isDrumPadActive (int padIdx) const noexcept
    {
        return (padIdx >= 0 && padIdx < Hellgate::kNumDrumPads) && livePadFlash[static_cast<size_t> (padIdx)].load (std::memory_order_relaxed) > 0.08f;
    }

    // --- Live Telemetry ---
    int    getLiveGateStep() const noexcept    { return liveGateStep.load (std::memory_order_relaxed); }
    int    getLiveSeqStep() const noexcept     { return liveSeqStep.load (std::memory_order_relaxed); }
    int    getLiveDrumStep() const noexcept    { return liveDrumStep.load (std::memory_order_relaxed); }
    int    getLiveGlitchStep() const noexcept  { return liveGlitchStep.load (std::memory_order_relaxed); }
    double getLiveDawBpm() const noexcept      { return liveDawBpm.load (std::memory_order_relaxed); }
    int    getActiveVoiceCount() const noexcept { return activeVoiceCount.load (std::memory_order_relaxed); }
    float  getOutputPeakL() const noexcept     { return outputPeakL.load (std::memory_order_relaxed); }
    float  getOutputPeakR() const noexcept     { return outputPeakR.load (std::memory_order_relaxed); }
    float  getLiveLfo1() const noexcept        { return liveLfo1.load (std::memory_order_relaxed); }
    float  getLiveLfo2() const noexcept        { return liveLfo2.load (std::memory_order_relaxed); }

    static constexpr int kScopeSize = 180;
    void copyScope (std::array<float, kScopeSize>& dest) const noexcept
    {
        const int h = scopeWriteIdx.load (std::memory_order_relaxed);
        for (int i = 0; i < kScopeSize; ++i)
            dest[static_cast<size_t> (i)] = scopeRing[static_cast<size_t> ((h + i) % kScopeSize)];
    }

    // --- Public Subsystems ---
    juce::AudioProcessorValueTreeState apvts;
    Hellgate::HellgateTranceGate       tranceGate;
    Hellgate::HellgateSynthSeq         synthSeq;
    Hellgate::HellgateGlitchSeq        glitchSeq;
    Hellgate::AggroDrumSeq             drumSeq;
    Hellgate::PresetManager            presetManager;

private:
    void triggerSynthNoteOn (int note, float vel, const Hellgate::SynthParams& sp, bool monoMode = false, bool isLegato = false);
    void triggerSynthNoteOff (int note);
    void handleDrumHit (int padIdx, float vel);
    void applyState (const void* data, int sizeInBytes, bool restoreMidiLearn);
    void setParamPlain (const juce::String& paramId, float plainVal);
    void writeMidiLearnToXml (juce::XmlElement& parent) const;
    void readMidiLearnFromXml (const juce::XmlElement& parent);

    static constexpr int kMaxVoices = 10;
    std::array<Hellgate::HellgateVoice, kMaxVoices> voices;
    std::array<Hellgate::AggroDrumVoice, Hellgate::kNumDrumPads> drumVoices;
    Hellgate::HellgateMasterFX masterFx;

    double currentSampleRate = 44100.0;
    double lfoPhase = 0.0, lfo2Phase = 0.0;
    float  lfo1Sh = 0.0f, lfo2Sh = 0.0f;
    uint32_t lfoRng = 0x51a7c3u;
    float  modWheelVal = 0.0f;
    float  pitchBendNorm = 0.0f;
    float  polyScaleSmooth = 1.0f;
    int    lastPlayedMidiNote = -1;

    // Sequencer / Arp / Gate state
    double gatePpqAccum = 0.0;
    double seqPpqAccum = 0.0;
    double drumPpqAccum = 0.0;
    double glitchPpqAccum = 0.0;
    double duckPpqAccum = 0.0;
    int64_t lastSeqStep = -1, lastDrumStep = -1;
    double lastSeqStepBeats = 0.0;
    uint64_t samplesSinceLastNoteOn = 1000000;
    int activeSeqNote = -1, arpIndex = 0;
    int lastNoteMode = -1; // Kit / Seq+Arp / Chord routing the sounding notes were started with
    std::vector<int> heldMidiNotes;
    bool sustainDown = false;                 // CC64
    std::array<bool, 128> sustainedKeys {};   // released while the pedal is down
    std::atomic<bool> panicRequested { false };

    // Smoothed LFO tremolo / pan (negative gain = take over the first value directly)
    float modAmpSmooth = -1.0f, modPanSmooth = 0.0f;

    // Raw drum parameter values, looked up once (building the IDs allocates)
    struct DrumRaw { std::atomic<float> *model = nullptr, *mute = nullptr, *solo = nullptr, *pitch = nullptr, *decay = nullptr,
                                        *tone = nullptr, *drive = nullptr, *level = nullptr, *pan = nullptr; };
    std::array<DrumRaw, Hellgate::kNumDrumPads> drumRaw {};

    std::atomic<int>    liveGateStep { -1 }, liveSeqStep { -1 }, liveDrumStep { -1 }, liveGlitchStep { -1 };
    std::atomic<double> liveDawBpm { 0.0 };
    std::atomic<int>    activeVoiceCount { 0 };
    std::atomic<float>  outputPeakL { 0.0f }, outputPeakR { 0.0f };
    std::atomic<float>  liveLfo1 { 0.0f }, liveLfo2 { 0.0f };
    std::array<float, kScopeSize> scopeRing {};
    std::atomic<int> scopeWriteIdx { 0 };
    int scopeDecim = 0;

    mutable juce::CriticalSection metaLock;
    juce::String      currentPresetName     { "Crimson Flagship Hypersaw" };
    juce::String      currentPresetCategory { "Brutal Leads & Saws" };
    juce::StringArray currentPresetTags     { "Brutal", "Hypersaw", "Cold" };
    juce::String      activeBrowseCategory  { "All" };
    int               currentFactoryIdx = -1; // Identity of the loaded preset (names are not unique)
    juce::File        currentPresetFile;

    std::vector<juce::MemoryBlock> undoStack;
    juce::MemoryBlock slotAState, slotBState;
    bool slotBActive = false;

    std::atomic<juce::RangedAudioParameter*> learningParam { nullptr };
    std::array<std::atomic<juce::RangedAudioParameter*>, 128> ccParamMap {};

    struct UiMidiEvent { uint8_t note = 0, vel = 100, isOn = 0; };
    juce::AbstractFifo uiMidiFifo { 64 };
    std::array<UiMidiEvent, 64> uiMidiBuf {};
    juce::AbstractFifo uiPadFifo { 64 };
    std::array<UiMidiEvent, 64> uiPadBuf {};

    std::array<std::atomic<bool>, 128> liveActiveNotes {};
    std::array<std::atomic<float>, Hellgate::kNumDrumPads> livePadFlash {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HellgateAudioProcessor)
};
