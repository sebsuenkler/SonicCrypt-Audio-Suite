#pragma once

#include "OverpressureDSP.h"
#include "OverpressurePresets.h"
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <vector>

class OverpressureAudioProcessor : public juce::AudioProcessor
{
public:
    OverpressureAudioProcessor();
    ~OverpressureAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Overpressure"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Presets, A/B & Creative Randomizer
    enum class RandomMode { AllAlchemy = 0, BandsOnly, RackOnly, ExtremeChaos };
    void randomizeParameters (RandomMode mode = RandomMode::AllAlchemy);

    void loadFactoryPreset (int idx);
    void stepPreset (int delta);
    bool saveUserPreset (const juce::String& name);
    bool loadUserPresetFile (const juce::File& file);
    void toggleABSlot();
    void copyToOtherABSlot();
    bool isSlotBActive() const noexcept { return slotBActive; }
    juce::String getCurrentPresetName() const     { const juce::ScopedLock sl (metaLock); return currentPresetName; }
    juce::String getCurrentPresetCategory() const { const juce::ScopedLock sl (metaLock); return currentPresetCategory; }

    // MIDI CC Learn (Right-click any knob)
    void startMidiLearn (const juce::String& pid);
    void cancelMidiLearn() noexcept;
    bool isMidiLearnActive() const noexcept { return learningParam.load (std::memory_order_acquire) != nullptr; }
    bool isLearningParam (const juce::String& pid) const noexcept;
    int  getMidiCcForParam (const juce::String& pid) const noexcept;
    void clearMidiLearnForParam (const juce::String& pid) noexcept;

    // Live Telemetry for UI
    float getInputPeakL()  const noexcept { return inPeakL.load  (std::memory_order_relaxed); }
    float getInputPeakR()  const noexcept { return inPeakR.load  (std::memory_order_relaxed); }
    float getOutputPeakL() const noexcept { return outPeakL.load (std::memory_order_relaxed); }
    float getOutputPeakR() const noexcept { return outPeakR.load (std::memory_order_relaxed); }
    float getAutoGainDb()  const noexcept { return autoGainDb.load (std::memory_order_relaxed); }
    float getCompGrDb()    const noexcept { return compGrDb.load   (std::memory_order_relaxed); }
    float getLimGrDb()     const noexcept { return limGrDb.load    (std::memory_order_relaxed); }
    float getBandPeak (int b) const noexcept { return bandPeaks[static_cast<size_t> (juce::jlimit (0, 3, b))].load (std::memory_order_relaxed); }

    static constexpr int kFftOrder = 10; // 1024-point FFT for crisp low-end resolution
    static constexpr int kFftSize  = 1 << kFftOrder;
    void copyFftSamples (std::array<float, kFftSize>& dest) const noexcept
    {
        const int w = fftWriteIdx.load (std::memory_order_relaxed);
        for (int i = 0; i < kFftSize; ++i)
            dest[static_cast<size_t> (i)] = fftRing[static_cast<size_t> ((w + i) & (kFftSize - 1))];
    }

    juce::AudioProcessorValueTreeState apvts;
    Overpressure::PresetManager        presetManager;

private:
    void setParamPlain (const juce::String& pid, float plainVal);
    void readEngineParams (Overpressure::EngineParams& out) const noexcept;

    Overpressure::OverpressureEngine engine;
    int lastReportedLatency = -1;

    // Cached atomic parameter pointers (zero string lookup in processBlock!)
    std::atomic<float>* pInGain = nullptr;
    std::atomic<float>* pOutGain = nullptr;
    std::atomic<float>* pGlobalMix = nullptr;
    std::atomic<float>* pAutoGain = nullptr;
    std::atomic<float>* pOs8x = nullptr;
    std::atomic<float>* pX1 = nullptr;
    std::atomic<float>* pX2 = nullptr;
    std::atomic<float>* pX3 = nullptr;

    struct BandPtrs
    {
        std::atomic<float>* algo   = nullptr;
        std::atomic<float>* drive  = nullptr;
        std::atomic<float>* crush  = nullptr;
        std::atomic<float>* tone   = nullptr;
        std::atomic<float>* mix    = nullptr;
        std::atomic<float>* gain   = nullptr;
        std::atomic<float>* width  = nullptr;
        std::atomic<float>* bypass = nullptr;
        std::atomic<float>* solo   = nullptr;
        std::atomic<float>* mute   = nullptr;
    };
    std::array<BandPtrs, Overpressure::kNumBands> pBands {};

    std::atomic<float>* pExcOn = nullptr, *pExcPre = nullptr, *pExcDrive = nullptr, *pExcFreq = nullptr, *pExcMix = nullptr;
    std::atomic<float>* pEqOn = nullptr, *pEqHpf = nullptr, *pEqLow = nullptr, *pEqLoMid = nullptr, *pEqMid = nullptr, *pEqHiMid = nullptr, *pEqHigh = nullptr;
    std::atomic<float>* pTrOn = nullptr, *pTrAtt = nullptr, *pTrSus = nullptr;
    std::atomic<float>* pCompOn = nullptr, *pCompThr = nullptr, *pCompRat = nullptr, *pCompAtt = nullptr, *pCompRel = nullptr, *pCompMix = nullptr;
    std::atomic<float>* pClipOn = nullptr, *pClipDrv = nullptr, *pClipHard = nullptr, *pLimOn = nullptr, *pLimCeil = nullptr;

    // Live UI meters & FFT ring
    std::atomic<float> inPeakL { 0.0f }, inPeakR { 0.0f }, outPeakL { 0.0f }, outPeakR { 0.0f };
    std::atomic<float> autoGainDb { 0.0f }, compGrDb { 0.0f }, limGrDb { 0.0f };
    std::array<std::atomic<float>, Overpressure::kNumBands> bandPeaks {};
    std::array<float, kFftSize> fftRing {};
    std::atomic<int> fftWriteIdx { 0 };

    // A/B & Preset metadata
    juce::CriticalSection metaLock;
    juce::String currentPresetName     { "Init Clean 4-Band" };
    juce::String currentPresetCategory { "Hard Techno Kicks" };
    int currentFactoryIdx = 0;
    int randomRollCount = 0;
    bool slotBActive = false;
    juce::ValueTree slotAState, slotBState;

    // MIDI Learn table (128 CCs -> RangedAudioParameter*)
    std::array<std::atomic<juce::RangedAudioParameter*>, 128> ccMap {};
    std::atomic<juce::RangedAudioParameter*> learningParam { nullptr };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OverpressureAudioProcessor)
};
