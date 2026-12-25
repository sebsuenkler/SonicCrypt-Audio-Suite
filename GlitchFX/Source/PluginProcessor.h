#pragma once

#include <JuceHeader.h>
#include "GlitchSequencer.h"
#include "GlitchDSP.h"
#include <array>
#include <atomic>

class AntigravityGlitchFXAudioProcessor : public juce::AudioProcessor
{
public:
    AntigravityGlitchFXAudioProcessor();
    ~AntigravityGlitchFXAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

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

    // --- User Preset Save / Load System (.agfx XML files) ---
    static juce::File getUserPresetsDirectory();
    bool savePresetToFile (const juce::File& file);
    bool loadPresetFromFile (const juce::File& file);
    juce::Array<juce::File> getAvailableUserPresets() const;

    // --- Musical Parameter Randomizers ---
    void randomizeLaneParameters (Antigravity::EffectLane lane);
    void randomizeAllEffectParameters();
    juce::String generateUniqueRandomPresetName();

    juce::String getCurrentPresetName() const
    {
        const juce::ScopedLock sl (presetNameLock);
        return currentPresetName;
    }

    void setCurrentPresetName (const juce::String& name)
    {
        const juce::ScopedLock sl (presetNameLock);
        currentPresetName = name;
    }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState apvts;
    Antigravity::GlitchSequencerData sequencerData;

    // UI readouts (thread-safe atomics)
    int   getCurrentStep() const noexcept        { return currentStepAtomic.load (std::memory_order_relaxed); }
    float getCurrentStepPhase() const noexcept   { return currentStepPhaseAtomic.load (std::memory_order_relaxed); }
    float getCurrentBpm() const noexcept         { return currentBpmAtomic.load (std::memory_order_relaxed); }
    bool  isHostSynced() const noexcept          { return hostSyncedAtomic.load (std::memory_order_relaxed); }
    bool  isTransportRunning() const noexcept    { return transportRunningAtomic.load (std::memory_order_relaxed); }
    bool  isAudioTriggered() const noexcept      { return audioTriggeredAtomic.load (std::memory_order_relaxed); }
    bool  isStandaloneMode() const noexcept      { return wrapperType == wrapperType_Standalone; }
    float getInputLevel() const noexcept         { return inputLevelAtomic.load (std::memory_order_relaxed); }
    float getOutputLevel() const noexcept        { return outputLevelAtomic.load (std::memory_order_relaxed); }

    void setTestToneActive (bool active) noexcept { testLoopEnabled.store (active, std::memory_order_relaxed); }
    bool isTestToneActive() const noexcept        { return testLoopEnabled.load (std::memory_order_relaxed); }

    // Scope history for real-time waveform & gate visualization
    static constexpr int kScopeSize = 256;
    struct ScopePoint
    {
        float outPeak = 0.0f;
        float gateEnv = 1.0f;
    };

    void copyScopeData (std::array<ScopePoint, kScopeSize>& dest) const noexcept
    {
        const int head = scopeWriteIdx.load (std::memory_order_relaxed);
        for (int i = 0; i < kScopeSize; ++i)
        {
            const int idx = (head + i) % kScopeSize;
            dest[static_cast<size_t> (i)] = scopeRing[static_cast<size_t> (idx)];
        }
    }

private:
    Antigravity::GlitchDSPEngine dspEngine;

    double currentSampleRate = 44100.0;
    double internalPpqPosition = 0.0;
    int    heldStepIndex = 0;     // last step / phase, kept while the clock is stopped
    double heldStepPhase = 0.0;

    std::atomic<int>   currentStepAtomic      { 0 };
    std::atomic<float> currentStepPhaseAtomic { 0.0f };
    std::atomic<float> currentBpmAtomic       { 125.0f };
    std::atomic<bool>  hostSyncedAtomic       { false };
    std::atomic<bool>  transportRunningAtomic { false };
    std::atomic<bool>  audioTriggeredAtomic   { false };
    std::atomic<float> inputLevelAtomic       { 0.0f };
    std::atomic<float> outputLevelAtomic      { 0.0f };

    // Audio & MIDI note-on trigger detector state (for live jamming e.g. in Renoise)
    bool audioGateTriggered = false;
    int  audioSilenceSamples = 0;

    // Optional built-in synth/drum loop generator for quick auditioning
    std::atomic<bool> testLoopEnabled { false };
    double testOscPhase1 = 0.0;
    double testOscPhase2 = 0.0;
    uint32_t noiseState  = 22222u;

    std::array<ScopePoint, kScopeSize> scopeRing {};
    std::atomic<int> scopeWriteIdx { 0 };
    int scopeSubsampleCounter = 0;

    mutable juce::CriticalSection presetNameLock;
    juce::String currentPresetName { "Musical Glitch & Trance Gate" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AntigravityGlitchFXAudioProcessor)
};
