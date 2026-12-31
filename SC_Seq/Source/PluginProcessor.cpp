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

#include "PluginProcessor.h"
#include "PluginEditor.h"

NewProjectAudioProcessor::NewProjectAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)
    )
{
    auto folder = getPresetFolder();
    if (!folder.exists()) folder.createDirectory();
}

NewProjectAudioProcessor::~NewProjectAudioProcessor() {}

// --- MIDI EXPORT (GRID PERFECT) ---
juce::File NewProjectAudioProcessor::createMidiFileForExport(int numBars)
{
    juce::MidiMessageSequence track;
    const int ppq = 960;
    double totalLengthTicks = (4.0 * ppq) * numBars;

    std::array<LayerRuntime, 3> simRuntime;
    for (auto& rt : simRuntime) {
        rt.currentStep = 0;
        rt.currentOctave = 0;
        rt.samplesProcessed = 0;
        rt.isMovingForward = true;
    }

    // --- GLOBAL SOLO CHECK ---
    bool anySoloActive = false;
    for (int i = 0; i < 3; ++i) if (mySequencer.layers[i].settings.isSoloed) anySoloActive = true;

    for (int i = 0; i < 3; ++i) {
        auto& layer = mySequencer.layers[i];
        if (!layer.settings.isActive) continue;

        // Mute/Solo im Export
        if (anySoloActive && !layer.settings.isSoloed) continue;
        if (!anySoloActive && layer.settings.isMuted) continue;

        auto& rt = simRuntime[i];
        if (layer.settings.direction == 1) rt.currentStep = layer.settings.numSteps - 1;

        double ticksPerStep = 240.0; // Default 1/16
        bool allowSwing = true;

        switch (layer.settings.rateIndex) {
        case 0: ticksPerStep = 960.0; break;
        case 1: ticksPerStep = 480.0; break;
        case 2: ticksPerStep = 240.0; break;
        case 3: ticksPerStep = 120.0; break;
        case 4: ticksPerStep = 320.0; allowSwing = false; break;
        case 5: ticksPerStep = 160.0; allowSwing = false; break;
        }

        double currentTick = 0.0;
        int stepCounterForSwing = 0;
        int midiChannel = i + 1;
        std::array<juce::MidiMessageSequence::MidiEventHolder*, 128> lastOff{};

        while (currentTick < totalLengthTicks)
        {
            double stepDur = ticksPerStep;
            if (allowSwing && layer.settings.swing > 0.01f) {
                double swingPixels = ticksPerStep * layer.settings.swing;
                if (stepCounterForSwing % 2 == 0) stepDur += swingPixels;
                else stepDur -= swingPixels;
            }

            int stepIdx = rt.currentStep;
            auto& step = layer.steps[stepIdx];

            if (step.active) {
                int rootBase = 60 + layer.settings.rootNote;
                int octShift = rt.currentOctave * 12;
                int transpose = layer.settings.transpose;
                int interval = SequencerData::quantizeNote(step.noteOffset, layer.settings.scaleType);

                int note = juce::jlimit(0, 127, rootBase + interval + octShift + transpose);

                double noteOnPos = currentTick;
                double noteLen = stepDur * layer.settings.gateLength;

                if (noteOnPos + noteLen > totalLengthTicks) noteLen = totalLengthTicks - noteOnPos;

                if (noteLen > 1.0) {
                    auto onMsg = juce::MidiMessage::noteOn(midiChannel, note, step.velocity);
                    onMsg.setTimeStamp((int)(noteOnPos + 0.5));
                    // Same pitch still sounding (gate over 100 %): end it here, like the live playback does
                    if (auto* off = lastOff[(size_t)note]; off != nullptr && off->message.getTimeStamp() > onMsg.getTimeStamp())
                        off->message.setTimeStamp(onMsg.getTimeStamp());
                    track.addEvent(onMsg);

                    auto offMsg = juce::MidiMessage::noteOff(midiChannel, note);
                    offMsg.setTimeStamp((int)(noteOnPos + noteLen + 0.5));
                    lastOff[(size_t)note] = track.addEvent(offMsg);
                }
            }

            // Logic to advance step
            int dir = layer.settings.direction;
            int nSteps = layer.settings.numSteps;
            int octRange = layer.settings.octaveRange;

            auto advOct = [&]() { rt.currentOctave++; if (rt.currentOctave >= octRange) rt.currentOctave = 0; };

            if (dir == 0) {
                rt.currentStep++;
                if (rt.currentStep >= nSteps) { rt.currentStep = 0; advOct(); }
            }
            else if (dir == 1) {
                rt.currentStep--;
                if (rt.currentStep < 0) { rt.currentStep = nSteps - 1; advOct(); }
            }
            else if (dir == 2) {
                if (rt.isMovingForward) {
                    rt.currentStep++;
                    if (rt.currentStep >= nSteps) {
                        rt.currentStep = nSteps - 2;
                        if (rt.currentStep < 0) rt.currentStep = 0;
                        rt.isMovingForward = false;
                    }
                }
                else {
                    rt.currentStep--;
                    if (rt.currentStep < 0) {
                        rt.currentStep = 1;
                        if (rt.currentStep >= nSteps) rt.currentStep = 0;
                        rt.isMovingForward = true;
                        advOct();
                    }
                }
            }
            else if (dir == 3) {
                juce::Random r;
                rt.currentStep = r.nextInt(nSteps);
                if (octRange > 1) rt.currentOctave = r.nextInt(octRange); else rt.currentOctave = 0;
            }

            currentTick += stepDur;
            stepCounterForSwing++;
        }
    }

    track.sort();
    track.updateMatchedPairs();

    juce::MidiFile midiFile;
    midiFile.setTicksPerQuarterNote(ppq);
    midiFile.addTrack(track);

    juce::File tempFile = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("SonicCrypt_Export.mid");
    if (tempFile.exists()) tempFile.deleteFile();

    juce::FileOutputStream stream(tempFile);
    if (stream.openedOk()) midiFile.writeTo(stream);

    return tempFile;
}

// --- STANDARD ---
juce::File NewProjectAudioProcessor::getPresetFolder() const {
    auto docDir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    return docDir.getChildFile("SonicCrypt").getChildFile("SCSeq").getChildFile("Presets");
}
void NewProjectAudioProcessor::savePreset(const juce::String& name) {
    auto folder = getPresetFolder();
    if (!folder.exists()) folder.createDirectory();
    auto file = folder.getChildFile(name + ".xml");
    auto xml = mySequencer.toXml();
    xml->writeTo(file);
}
void NewProjectAudioProcessor::loadPresetFile(const juce::File& file) {
    if (file.existsAsFile()) {
        auto xml = juce::XmlDocument::parse(file);
        if (xml) mySequencer.fromXml(*xml);
    }
}

// --- STATE INFORMATION (Updated for UI Size) ---
void NewProjectAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto xml = mySequencer.toXml();

    // Save UI Size
    xml->setAttribute("uiWidth", lastUIWidth);
    xml->setAttribute("uiHeight", lastUIHeight);

    copyXmlToBinary(*xml, destData);
}

void NewProjectAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml.get() != nullptr) {
        // FIX: Nutze den aktuellen Wert (lastUIWidth) als Fallback, nicht den Startwert (1150).
        // Das verhindert, dass alte Projekte die Größe zurücksetzen.
        lastUIWidth = xml->getIntAttribute("uiWidth", lastUIWidth);
        lastUIHeight = xml->getIntAttribute("uiHeight", lastUIHeight);

        // Sicherheitscheck: Verhindere zu kleine Fenster (z.B. Fehler beim Laden)
        if (lastUIWidth < 100) lastUIWidth = 1180;
        if (lastUIHeight < 100) lastUIHeight = 720;

        mySequencer.fromXml(*xml);
        stateLoaded = true;
    }
}

void NewProjectAudioProcessor::notifyStateChanged() {
    updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
}

const juce::String NewProjectAudioProcessor::getName() const { return JucePlugin_Name; }
bool NewProjectAudioProcessor::acceptsMidi() const { return true; }
bool NewProjectAudioProcessor::producesMidi() const { return true; }
bool NewProjectAudioProcessor::isMidiEffect() const { return true; }
double NewProjectAudioProcessor::getTailLengthSeconds() const { return 0.0; }
int NewProjectAudioProcessor::getNumPrograms() { return 1; }
int NewProjectAudioProcessor::getCurrentProgram() { return 0; }
void NewProjectAudioProcessor::setCurrentProgram(int index) { juce::ignoreUnused(index); }
const juce::String NewProjectAudioProcessor::getProgramName(int index) { juce::ignoreUnused(index); return {}; }
void NewProjectAudioProcessor::changeProgramName(int index, const juce::String& newName) { juce::ignoreUnused(index, newName); }

void NewProjectAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    juce::ignoreUnused(sampleRate, samplesPerBlock);
    for (auto& rt : layerRuntime) {
        rt.currentStep = 0; rt.currentOctave = 0;
        rt.samplesProcessed = 0; rt.isMovingForward = true;
        rt.stepPending = true; rt.swingCounter = 0; rt.gridPos = 0.0; rt.lastRateIndex = -1;
    }
    activeInputNote = -1;
    numHeldNotes = 0;
    clockBeats = 0.0;
    followsHost = false;
    activeNotes.clear();
    activeNotes.reserve(128);
}

void NewProjectAudioProcessor::releaseResources() {}

bool NewProjectAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    return true;
}

double NewProjectAudioProcessor::getStepLengthInBeats(int rateIndex) {
    switch (rateIndex) {
    case 0: return 1.0;
    case 1: return 0.5;
    case 3: return 0.125;
    case 4: return 1.0 / 3.0;
    case 5: return 1.0 / 6.0;
    default: return 0.25;
    }
}

void NewProjectAudioProcessor::removeHeldNote(int note) {
    int kept = 0;
    for (int i = 0; i < numHeldNotes; ++i)
        if (heldNotes[(size_t)i] != note) heldNotes[(size_t)kept++] = heldNotes[(size_t)i];
    numHeldNotes = kept;
}

void NewProjectAudioProcessor::handleIncomingMidi(const juce::MidiMessage& msg) {
    if (msg.isNoteOn()) {
        removeHeldNote(msg.getNoteNumber());
        heldNotes[(size_t)numHeldNotes++] = msg.getNoteNumber();
        activeInputNote = msg.getNoteNumber();

        for (int i = 0; i < 3; ++i) {
            auto& rt = layerRuntime[(size_t)i];
            auto& settings = mySequencer.layers[(size_t)i].settings;
            rt.currentOctave = 0; rt.isMovingForward = true;
            rt.currentStep = (settings.direction == 1) ? settings.numSteps - 1 : 0;
            rt.stepPending = true;
            rt.swingCounter = 0;
            rt.lastRateIndex = settings.rateIndex;

            // The first step plays at once, the following ones sit on the host grid
            const double step = getStepLengthInBeats(settings.rateIndex);
            rt.gridPos = followsHost ? std::round(clockBeats / step) * step : clockBeats;
        }
    }
    else if (msg.isNoteOff()) {
        removeHeldNote(msg.getNoteNumber());
        // Fall back to the newest note that is still held, the pattern keeps running
        activeInputNote = numHeldNotes > 0 ? heldNotes[(size_t)(numHeldNotes - 1)] : -1;
    }
    else if (msg.isAllNotesOff() || msg.isAllSoundOff()) {
        numHeldNotes = 0;
        activeInputNote = -1;
        for (auto& n : activeNotes) n.samplesRemaining = 0;
    }
}

void NewProjectAudioProcessor::startNote(int note, float velocity, int lengthInSamples, juce::MidiBuffer& output, int samplePos) {
    for (auto it = activeNotes.begin(); it != activeNotes.end(); ++it) {
        if (it->noteNumber != note) continue;
        if (it->justStarted) {
            // Another layer plays the same pitch at the same time: one note with the longer gate
            it->samplesRemaining = juce::jmax(it->samplesRemaining, lengthInSamples);
            return;
        }
        // Still sounding: end it first, so its note-off cannot cut the new note later
        output.addEvent(juce::MidiMessage::noteOff(1, note), samplePos);
        activeNotes.erase(it);
        break;
    }
    output.addEvent(juce::MidiMessage::noteOn(1, note, velocity), samplePos);
    activeNotes.push_back({ note, lengthInSamples, true });
}

void NewProjectAudioProcessor::advanceStep(LayerRuntime& rt, const LayerSettings& settings) {
    int dir = settings.direction;
    int octRange = settings.octaveRange;
    int numSteps = settings.numSteps;
    auto advOct = [&]() { rt.currentOctave++; if (rt.currentOctave >= octRange) rt.currentOctave = 0; };

    if (dir == 0) { rt.currentStep++; if (rt.currentStep >= numSteps) { rt.currentStep = 0; advOct(); } }
    else if (dir == 1) { rt.currentStep--; if (rt.currentStep < 0) { rt.currentStep = numSteps - 1; advOct(); } }
    else if (dir == 2) {
        if (rt.isMovingForward) { rt.currentStep++; if (rt.currentStep >= numSteps) { rt.currentStep = numSteps - 2; if (rt.currentStep < 0) rt.currentStep = 0; rt.isMovingForward = false; } }
        else { rt.currentStep--; if (rt.currentStep < 0) { rt.currentStep = 1; if (rt.currentStep >= numSteps) rt.currentStep = 0; rt.isMovingForward = true; advOct(); } }
    }
    else if (dir == 3) {
        juce::Random r; rt.currentStep = r.nextInt(numSteps);
        if (octRange > 1) rt.currentOctave = r.nextInt(octRange); else rt.currentOctave = 0;
    }
}

void NewProjectAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    incomingMidi.clear();
    incomingMidi.swapWith(midiMessages);

    double bpm = 120.0;
    bool hostPlaying = false;
    double hostPpq = 0.0;
    if (auto* ph = getPlayHead()) {
        if (auto pos = ph->getPosition(); pos.hasValue()) {
            if (pos->getBpm().hasValue() && *pos->getBpm() > 0.0) bpm = *pos->getBpm();
            if (pos->getIsPlaying() && pos->getPpqPosition().hasValue()) { hostPlaying = true; hostPpq = *pos->getPpqPosition(); }
        }
    }
    const double samplesPerBeat = getSampleRate() * 60.0 / bpm;
    const double beatsPerSample = 1.0 / samplesPerBeat;

    if (hostPlaying) {
        // Start, loop or jump: carry the running step over and put it back on the grid
        const double jump = hostPpq - clockBeats;
        if (!followsHost || std::abs(jump) > 0.02) {
            for (auto& rt : layerRuntime) {
                const double step = getStepLengthInBeats(rt.lastRateIndex);
                rt.gridPos = std::round((rt.gridPos + jump) / step) * step;
            }
        }
        clockBeats = hostPpq;
    }
    followsHost = hostPlaying;

    int numSamples = buffer.getNumSamples();
    auto midiIt = incomingMidi.begin();
    const auto midiEnd = incomingMidi.end();

    for (int s = 0; s < numSamples; ++s) {
        for (; midiIt != midiEnd && (*midiIt).samplePosition <= s; ++midiIt)
            handleIncomingMidi((*midiIt).getMessage());

        if (activeInputNote >= 0) {

            // --- GLOBAL SOLO CHECK ---
            bool anySoloActive = false;
            for (auto& l : mySequencer.layers) if (l.settings.isSoloed) anySoloActive = true;

            for (int i = 0; i < 3; ++i) {
                auto& layer = mySequencer.layers[(size_t)i];
                auto& rt = layerRuntime[(size_t)i];

                // MUTE / SOLO Logic: silent layers keep running so they come back in time
                bool audible = layer.settings.isActive;
                if (anySoloActive && !layer.settings.isSoloed) audible = false;
                if (!anySoloActive && layer.settings.isMuted) audible = false;

                const int rateIndex = layer.settings.rateIndex;
                const double step = getStepLengthInBeats(rateIndex);
                // Same rules as the MIDI export: no swing on triplets
                const double swing = (rateIndex < 4) ? step * layer.settings.swing : 0.0;

                if (rateIndex != rt.lastRateIndex) {
                    rt.lastRateIndex = rateIndex;
                    if (followsHost) rt.gridPos = std::round(rt.gridPos / step) * step;
                }

                // The step after a long one starts late by the swing amount
                auto nextStepStart = [&]() { return rt.gridPos + step + ((rt.swingCounter % 2) == 0 ? swing : 0.0); };

                if (!rt.stepPending && clockBeats + 0.5 * beatsPerSample >= nextStepStart()) {
                    rt.gridPos += step;
                    rt.swingCounter++;
                    advanceStep(rt, layer.settings);
                    rt.stepPending = true;

                    // Too far behind (rate or position changed): continue from here instead of rushing
                    if (clockBeats + 0.5 * beatsPerSample >= nextStepStart())
                        rt.gridPos = followsHost ? std::floor((clockBeats + 0.5 * beatsPerSample) / step) * step : clockBeats;
                }

                if (rt.stepPending) {
                    rt.stepPending = false;
                    if (rt.currentStep >= layer.settings.numSteps) rt.currentStep = 0;
                    if (rt.currentStep < 0) rt.currentStep = 0;
                    auto& currentStep = layer.steps[(size_t)rt.currentStep];
                    if (currentStep.active && audible) {
                        int transposeDelta = activeInputNote - 60;
                        int rootBase = 60 + layer.settings.rootNote;
                        int octShift = rt.currentOctave * 12;
                        int transpose = layer.settings.transpose;
                        int interval = SequencerData::quantizeNote(currentStep.noteOffset, layer.settings.scaleType);

                        int finalNote = juce::jlimit(0, 127, rootBase + transposeDelta + interval + octShift + transpose);

                        const double stepBeats = (rt.swingCounter % 2) == 0 ? step + swing : step - swing;
                        int gateLen = (int)(stepBeats * samplesPerBeat * layer.settings.gateLength);
                        startNote(finalNote, currentStep.velocity, gateLen, midiMessages, s);
                    }
                }
            }
        }
        for (int k = (int)activeNotes.size() - 1; k >= 0; --k) {
            auto& n = activeNotes[(size_t)k];
            n.justStarted = false;
            n.samplesRemaining--;
            if (n.samplesRemaining <= 0) {
                midiMessages.addEvent(juce::MidiMessage::noteOff(1, n.noteNumber), s);
                activeNotes.erase(activeNotes.begin() + k);
            }
        }
        clockBeats += beatsPerSample;
    }

    // Events without a sample of their own (empty blocks)
    for (; midiIt != midiEnd; ++midiIt)
        handleIncomingMidi((*midiIt).getMessage());
}

bool NewProjectAudioProcessor::hasEditor() const { return true; }
juce::AudioProcessorEditor* NewProjectAudioProcessor::createEditor() { return new NewProjectAudioProcessorEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new NewProjectAudioProcessor(); }