#pragma once
#include <JuceHeader.h>
#include "SonicCryptKickLink.h"
#include "FrequencyDuckerDSP.h"
#include "KickForgeDuckerPresets.h"
#include <atomic>
#include <array>
#include <map>

class KickForgeDuckerAudioProcessor : public juce::AudioProcessor
{
public:
    KickForgeDuckerAudioProcessor();
    ~KickForgeDuckerAudioProcessor() override = default;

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
    double getTailLengthSeconds() const override { return 0.2; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPresetIndex; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    juce::AudioProcessorValueTreeState apvts;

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

    // Live UI telemetry + 1024-pt bass FFT spectrum
    static constexpr int kFftOrder = 10;
    static constexpr int kFftSize  = 1 << kFftOrder;

    struct UiSnapshot
    {
        SonicCrypt::FrequencyDuckerTelemetry tel;
        float coreQ       = 1.8f;
        float subQ        = 1.5f;
        float clickQ      = 2.0f;
        int   linkChannel = 0;
        float inPeak      = 0.0f;
        float outPeak     = 0.0f;
        double sampleRate = 48000.0;
    };

    UiSnapshot getUiSnapshot() const noexcept;
    bool popFftData (std::array<float, kFftSize * 2>& dst) noexcept;

private:
    SonicCrypt::FrequencyDuckerParams readParams() const noexcept;
    void handleMidiLearn (const juce::MidiBuffer& midi);

    SonicCrypt::FrequencyDuckerEngine ducker;
    SonicCrypt::KickLinkBus           linkBus;
    std::vector<SonicCrypt::KickForgeDuckerPreset> factoryPresets;

    int currentPresetIndex = 0;
    juce::String currentPresetName { "Surgical Sweep Carve" };

    juce::ValueTree slotAState, slotBState;
    bool activeSlotB = false;

    mutable juce::SpinLock midiMapLock;
    std::map<int, juce::String> ccToParam;
    juce::String midiLearnParamID;

    // FFT capture ring
    std::array<float, kFftSize>     fftFifo {};
    std::array<float, kFftSize * 2> fftWork {};
    int fftFifoIndex = 0;
    std::atomic<bool> fftReady { false };

    // Live UI telemetry atomics
    mutable juce::SpinLock uiLock;
    UiSnapshot uiSnapshot;
    double currentSampleRate = 48000.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KickForgeDuckerAudioProcessor)
};
