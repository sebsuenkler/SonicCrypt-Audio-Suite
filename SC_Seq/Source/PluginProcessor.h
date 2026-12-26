/*
  ==============================================================================

    SonicCrypt Seq
    Copyright (C) 2025-2026 Sebastian Sünkler

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU Affero General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU Affero General Public License for more details.

    You should have received a copy of the GNU Affero General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include "SequencerData.h"

struct ActiveNote {
    int noteNumber;
    int samplesRemaining;
    bool justStarted; // note-on sent at the current sample
};

struct LayerRuntime {
    int currentStep = 0;
    int currentOctave = 0;
    int samplesProcessed = 0;
    bool isMovingForward = true;

    // Timing in quarter notes (live playback only)
    bool stepPending = true;   // the current step has not been played yet
    int swingCounter = 0;      // running step count: every second step is the short one
    double gridPos = 0.0;      // start of the current step without swing
    int lastRateIndex = -1;
};

class NewProjectAudioProcessor : public juce::AudioProcessor
{
public:
    NewProjectAudioProcessor();
    ~NewProjectAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::File getPresetFolder() const;
    void savePreset(const juce::String& name);
    void loadPresetFile(const juce::File& file);

    SequencerData& getSequencerData() { return mySequencer; }

    int getCurrentStepForLayer(int layerIndex) const {
        if (layerIndex >= 0 && layerIndex < 3) return layerRuntime[layerIndex].currentStep;
        return 0;
    }

    // Export Function
    juce::File createMidiFileForExport(int numBars = 4);

    // The sequence is not made of parameters: tell the host about edits, and the editor about loaded states
    void notifyStateChanged();
    bool consumeStateLoadedFlag() { return stateLoaded.exchange(false); }

    // --- UI SIZE PERSISTENCE ---
    int lastUIWidth = 1180;
    int lastUIHeight = 720;

private:
    SequencerData mySequencer;
    std::array<LayerRuntime, 3> layerRuntime;
    int activeInputNote = -1;
    std::vector<ActiveNote> activeNotes;

    // Held input notes, newest last
    std::array<int, 128> heldNotes{};
    int numHeldNotes = 0;
    juce::MidiBuffer incomingMidi;
    std::atomic<bool> stateLoaded{ false };

    // Playback clock in quarter notes: follows the host position while it plays, runs free otherwise
    double clockBeats = 0.0;
    bool followsHost = false;

    void handleIncomingMidi(const juce::MidiMessage& msg);
    void removeHeldNote(int note);
    void startNote(int note, float velocity, int lengthInSamples, juce::MidiBuffer& output, int samplePos);
    void advanceStep(LayerRuntime& rt, const LayerSettings& settings);
    static double getStepLengthInBeats(int rateIndex);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NewProjectAudioProcessor)
};