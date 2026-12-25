#pragma once
#include <JuceHeader.h>
#include "KickForgeDSP.h"
#include "KickForgePresets.h"
#include <atomic>
#include <array>
#include <map>

class KickForgeAudioProcessor : public juce::AudioProcessor
{
public:
    KickForgeAudioProcessor();
    ~KickForgeAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.5; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPresetIndex; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    juce::AudioProcessorValueTreeState apvts;

    // Audition trigger from UI button or Spacebar
    void triggerAudition() noexcept { pendingAudition.store (true, std::memory_order_release); }

    // Creative Kick Randomizer (Musical / Hard Techno / Clean Psy / Click & Punch Only)
    enum class KickRandomMode { FullKick = 0, HardTechnoRumble, CleanPsyClub, ClickAndPunchOnly };
    void randomizeKick (KickRandomMode mode = KickRandomMode::FullKick);

    // Presets & User Library
    void loadFactoryPreset (int index);
    bool saveUserPreset (const juce::String& name, const juce::String& category = "User");
    bool loadUserPreset (const juce::File& file);
    bool deleteUserPreset (const juce::File& file);
    juce::File getUserPresetsDirectory() const;
    juce::String getCurrentPresetName() const { return currentPresetName; }

    // A/B state comparison
    void setABSlot (bool slotB);
    void copyAtoB();
    bool isSlotB() const noexcept { return activeSlotB; }

    // MIDI CC Learn
    void startMidiLearn (const juce::String& paramID);
    void cancelMidiLearn();
    void clearMidiMapping (const juce::String& paramID);
    juce::String getMidiLearnTarget() const;
    int getMappedCC (const juce::String& paramID) const;

    // Live UI telemetry (thread-safe snapshots)
    struct UiSnapshot
    {
        float coreFreqHz    = 49.0f;
        float subFreqHz     = 49.0f;
        float clickFreqHz   = 3400.0f;
        float coreEnv       = 0.0f;
        float totalEnv      = 0.0f;
        float outputPeak    = 0.0f;
        float inlineGrDb    = 0.0f;
        bool  linkAttached  = false;
        int   linkChannel   = 0;
        bool  voiceActive   = false;
    };

    UiSnapshot getUiSnapshot() const noexcept;
    void getWaveDisplay (std::array<float, SonicCrypt::KickForgeEngine::kWaveCaptureLen>& dst) const noexcept;
    void getPitchDisplay (std::array<float, SonicCrypt::KickForgeEngine::kPitchCaptureLen>& dst) const noexcept;

private:
    SonicCrypt::KickForgeParams readParams (double bpm) const noexcept;
    void handleMidiLearn (const juce::MidiBuffer& midi);

    SonicCrypt::KickForgeEngine engine;
    SonicCrypt::KickLinkBus     linkBus;
    std::vector<SonicCrypt::KickForgePreset> factoryPresets;

    int currentPresetIndex = 0;
    int randomRollCount = 0;
    juce::String currentPresetName { "Warehouse Rumble G1" };

    std::atomic<bool> pendingAudition { false };

    // A/B Slots
    juce::ValueTree slotAState, slotBState;
    bool activeSlotB = false;

    // MIDI CC Learn
    mutable juce::SpinLock midiMapLock;
    std::map<int, juce::String> ccToParam;
    juce::String midiLearnParamID;

    // Live UI atomics & display buffers
    std::atomic<float> uiCoreFreqHz   { 49.0f };
    std::atomic<float> uiSubFreqHz    { 49.0f };
    std::atomic<float> uiClickFreqHz  { 3400.0f };
    std::atomic<float> uiCoreEnv      { 0.0f };
    std::atomic<float> uiTotalEnv     { 0.0f };
    std::atomic<float> uiOutPeak      { 0.0f };
    std::atomic<float> uiInlineGrDb   { 0.0f };
    std::atomic<int>   uiLinkChannel  { 0 };
    std::atomic<bool>  uiVoiceActive  { false };

    mutable juce::SpinLock displayLock;
    std::array<float, SonicCrypt::KickForgeEngine::kWaveCaptureLen>  waveCopy {};
    std::array<float, SonicCrypt::KickForgeEngine::kPitchCaptureLen> pitchCopy {};

    int lastPublishedChannel = 0;
    juce::MidiBuffer chunkMidi; // only used when a block has to be split

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KickForgeAudioProcessor)
};
