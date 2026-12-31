#pragma once

#include "HellgateVoxDSP.h"
#include "HellgateVoxPresets.h"
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <vector>

class HellgateVoxAudioProcessor : public juce::AudioProcessor
{
public:
    HellgateVoxAudioProcessor();
    ~HellgateVoxAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "HellgateVox"; }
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

    void pushUndoSnapshot();
    bool undoLastChange();
    bool canUndo() const noexcept { return ! undoStack.empty(); }
    void toggleABSlot();
    void copyToOtherABSlot();
    bool isSlotBActive() const noexcept { return slotBActive; }

    void rndVox();
    void mutatePatch();
    void loadFactoryPreset (int idx);
    void stepPreset (int delta);
    bool saveUserPreset (const juce::String& name, const juce::String& cat);
    bool loadUserPresetFile (const juce::File& file);

    juce::String getCurrentPresetName() const     { const juce::ScopedLock sl (metaLock); return currentPresetName; }
    juce::String getCurrentPresetCategory() const { const juce::ScopedLock sl (metaLock); return currentPresetCategory; }

    void startMidiLearn (const juce::String& pid);
    void cancelMidiLearn() noexcept;
    bool isMidiLearnActive() const noexcept { return learningParam.load (std::memory_order_acquire) != nullptr; }
    bool isLearningParam (const juce::String& pid) const noexcept;
    juce::String getMidiLearnParamName() const;
    int  getMidiCcForParam (const juce::String& pid) const noexcept;
    void clearMidiLearnForParam (const juce::String& pid) noexcept;

    float getOutputPeakL() const noexcept { return outputPeakL.load (std::memory_order_relaxed); }
    float getOutputPeakR() const noexcept { return outputPeakR.load (std::memory_order_relaxed); }
    float getGainReduction() const noexcept { return gainReduction.load (std::memory_order_relaxed); }

    static constexpr int kScopeSize = 160;
    void copyScope (std::array<float, kScopeSize>& dest) const noexcept
    {
        const int h = scopeWriteIdx.load (std::memory_order_relaxed);
        for (int i = 0; i < kScopeSize; ++i) dest[static_cast<size_t> (i)] = scopeRing[static_cast<size_t> ((h + i) % kScopeSize)];
    }

    juce::AudioProcessorValueTreeState apvts;
    HellgateVox::PresetManager         presetManager;

private:
    void setParamPlain (const juce::String& pid, float plainVal);
    void applyState (const void* data, int sizeInBytes, bool restoreMidiLearn);
    void writeMidiLearnToXml (juce::XmlElement& parent) const;
    void readMidiLearnFromXml (const juce::XmlElement& parent);

    HellgateVox::HellgateVoxEngine engine;
    float activeMidiNote = -1.0f;

    std::atomic<float> outputPeakL { 0.0f }, outputPeakR { 0.0f }, gainReduction { 0.0f };
    std::array<float, kScopeSize> scopeRing {};
    std::atomic<int> scopeWriteIdx { 0 };
    int scopeDecim = 0;

    mutable juce::CriticalSection metaLock;
    juce::String currentPresetName { "Suicide Whisper Crusher" };
    juce::String currentPresetCategory { "Whisper Crushers" };
    int          currentFactoryIdx = -1; // Identity of the loaded preset (names are not unique)
    juce::File   currentPresetFile;

    std::vector<juce::MemoryBlock> undoStack;
    juce::MemoryBlock slotAState, slotBState;
    bool slotBActive = false;

    std::atomic<juce::RangedAudioParameter*> learningParam { nullptr };
    std::array<std::atomic<juce::RangedAudioParameter*>, 128> ccParamMap {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HellgateVoxAudioProcessor)
};
