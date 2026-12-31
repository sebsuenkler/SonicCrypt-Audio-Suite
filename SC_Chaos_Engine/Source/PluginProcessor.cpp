/*
  ==============================================================================

    SonicCrypt Chaos Engine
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

// Older versions appended to an existing preset file instead of overwriting it.
// Walks over all complete presets in the file and returns the start of the newest one.
static juce::int64 findNewestPresetStart(juce::InputStream& in)
{
    juce::int64 newest = 0;
    const auto total = in.getTotalLength();
    while (!in.isExhausted()) {
        const auto start = in.getPosition();
        if (in.readString() != "SCBIN4") break;
        const auto paramSize = in.readInt64();
        if (paramSize <= 0 || paramSize >= 1024 * 1024 || in.getPosition() + paramSize > total) break;
        in.setPosition(in.getPosition() + paramSize);
        bool complete = true;
        for (int i = 0; i < 4 && complete; ++i) {
            if (in.isExhausted()) { complete = false; break; }
            if (!in.readBool()) continue;
            in.readDouble();
            const juce::int64 channels = in.readInt();
            const juce::int64 samples = in.readInt();
            const auto next = in.getPosition() + channels * samples * (juce::int64)sizeof(float);
            if (channels <= 0 || channels > 64 || samples < 0 || next > total) complete = false;
            else in.setPosition(next);
        }
        if (!complete) break;
        newest = start;
    }
    return newest;
}

SonicCryptChaosAudioProcessor::SonicCryptChaosAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true).withOutput("Output", juce::AudioChannelSet::stereo(), true)),
    apvts(*this, nullptr, "Parameters", createParameterLayout())
#endif
{
    formatManager.registerBasicFormats();
    synth.clearSounds(); synth.clearVoices();
    synth.addSound(new SonicCryptSound());
    for (int i = 0; i < maxVoices; i++) synth.addVoice(new SonicCryptVoice());
    currentMode = ChaosMode::Rhythm;
    rhythmPattern.fill(1.0f);
    currentOutputLevel = 0.0f;

    auto folder = getPresetFolder();
    if (!folder.exists()) folder.createDirectory();
}

SonicCryptChaosAudioProcessor::~SonicCryptChaosAudioProcessor() {}

juce::AudioProcessorValueTreeState::ParameterLayout SonicCryptChaosAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<juce::AudioParameterChoice>("mode", "Chaos Mode", juce::StringArray{ "OneShot", "Rhythm", "Drone" }, 1));
    layout.add(std::make_unique<juce::AudioParameterBool>("lfoOn", "Drift LFO", true));
    layout.add(std::make_unique<juce::AudioParameterChoice>("lfoRate", "LFO Rate", juce::StringArray{ "1/1", "1/2", "1/4", "1/8", "1/16", "1/32" }, 3));
    layout.add(std::make_unique<juce::AudioParameterFloat>("lfoDepth", "LFO Wobble", 0.0f, 1.0f, 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>("attack", "Attack", 0.0f, 5.0f, 0.1f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("release", "Release", 0.01f, 10.0f, 0.5f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("drive", "Distortion", 0.0f, 50.0f, 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("cutoff", "Filter Freq", juce::NormalisableRange<float>(20.0f, 20000.0f, 1.0f, 0.2f), 20000.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("resonance", "Filter Res", 0.0f, 1.0f, 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("delayTime", "Delay Time", 0.01f, 1.0f, 0.5f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("delayFeedback", "Delay Fdbk", 0.0f, 0.95f, 0.3f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("reverbSize", "Reverb Size", 0.0f, 1.0f, 0.5f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("reverbMix", "Reverb Mix", 0.0f, 1.0f, 0.3f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("gain", "Master Gain", 0.0f, 2.0f, 1.0f));
    layout.add(std::make_unique<juce::AudioParameterChoice>("rhythmRate", "Rhythm Rate", juce::StringArray{ "1/4", "1/8", "1/16", "1/32" }, 2));

    return layout;
}

void SonicCryptChaosAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate(sampleRate);
    juce::dsp::ProcessSpec spec{ sampleRate, (juce::uint32)samplesPerBlock, (juce::uint32)getTotalNumOutputChannels() };
    distortionModule.prepare(spec); distortionModule.functionToUse = [](float x) { return std::tanh(x); };
    filterModule.prepare(spec); delayModule.prepare(spec); delayModule.setMaximumDelayInSamples(sampleRate * 2.0);
    reverbModule.prepare(spec); gainModule.prepare(spec); limiterModule.prepare(spec); limiterModule.setThreshold(-0.5f); limiterModule.setRelease(100.0f);
    lfoPhase = 0.0f; gatePhaseSamples = 0.0; lastNote = 60;
    delayTimeSmoothed.reset(sampleRate, 0.2);
    delayTimeSmoothed.setCurrentAndTargetValue((float)(*apvts.getRawParameterValue("delayTime") * sampleRate));
    gateSmoothed.reset(sampleRate, 0.0015);
    gateSmoothed.setCurrentAndTargetValue(1.0f);
}

void SonicCryptChaosAudioProcessor::releaseResources() {}

void SonicCryptChaosAudioProcessor::resetEffects() { delayModule.reset(); reverbModule.reset(); lfoPhase = 0.0f; gatePhaseSamples = 0.0; }

void SonicCryptChaosAudioProcessor::processBlock(juce::AudioBuffer<float>& hostBuffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    hostBuffer.clear();
    // Only the output channels: the effects are prepared for exactly those
    const int numOutputs = juce::jmin(hostBuffer.getNumChannels(), getTotalNumOutputChannels());
    if (numOutputs <= 0) return;
    juce::AudioBuffer<float> buffer(hostBuffer.getArrayOfWritePointers(), numOutputs, hostBuffer.getNumSamples());
    currentMode = static_cast<ChaosMode>(static_cast<int>(*apvts.getRawParameterValue("mode")));

    // Requested by triggerRandomChaos: done here so voices and effects are only touched by the audio thread
    if (stopVoicesPending.exchange(false)) {
        for (int i = 0; i < synth.getNumVoices(); ++i) if (auto* voice = synth.getVoice(i)) voice->stopNote(0.0f, false);
        resetEffects();
    }

    for (const auto metadata : midiMessages) {
        if (metadata.getMessage().isNoteOn()) {
            lfoPhase = 0.0f; gatePhaseSamples = 0.0; lastNote = metadata.getMessage().getNoteNumber();
        }
    }

    bool shouldLoop = (currentMode != ChaosMode::OneShot);
    juce::ADSR::Parameters adsrParams;
    adsrParams.attack = *apvts.getRawParameterValue("attack");
    adsrParams.decay = 0.0f; adsrParams.sustain = 1.0f;
    adsrParams.release = *apvts.getRawParameterValue("release");

    for (int i = 0; i < synth.getNumVoices(); ++i) {
        if (auto* voice = dynamic_cast<SonicCryptVoice*>(synth.getVoice(i))) {
            voice->setLooping(shouldLoop); voice->setADSR(adsrParams);
        }
    }

    { juce::ScopedLock sl(sampleLoadingLock); synth.renderNextBlock(buffer, midiMessages, 0, buffer.getNumSamples()); }

    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);

    double bpm = 120.0; double ppq = 0.0; bool isPlaying = false;
    if (auto* ph = getPlayHead()) {
        if (auto pos = ph->getPosition()) {
            isPlaying = pos->getIsPlaying();
            if (pos->getBpm().hasValue()) bpm = *pos->getBpm();
            if (pos->getPpqPosition().hasValue()) ppq = *pos->getPpqPosition();
        }
    }

    if (currentMode == ChaosMode::Rhythm) {
        int rateIdx = (int)*apvts.getRawParameterValue("rhythmRate");
        float currentGrid = 1.0f; if (rateIdx == 1) currentGrid = 2.0f; else if (rateIdx == 2) currentGrid = 4.0f; else if (rateIdx == 3) currentGrid = 8.0f;
        double samplesPerStep = (60.0 / bpm) * (1.0 / currentGrid) * getSampleRate();
        auto gateAfterBlock = gateSmoothed;
        for (int c = 0; c < buffer.getNumChannels(); ++c) {
            auto* data = buffer.getWritePointer(c);
            double localGatePhase = gatePhaseSamples;
            auto localGate = gateSmoothed; // short ramp so the gate does not click
            for (int s = 0; s < buffer.getNumSamples(); ++s) {
                double effectivePos = isPlaying ? (ppq + (s / getSampleRate()) * (bpm / 60.0)) * currentGrid : (localGatePhase / samplesPerStep);
                int step = (int)std::floor(effectivePos) % 16;
                if (step < 0) step = 0; if (step > 15) step = 15;
                localGate.setTargetValue(rhythmPattern[step]);
                data[s] *= localGate.getNextValue();
                localGatePhase += 1.0;
            }
            gateAfterBlock = localGate;
            if (c == 0 && !isPlaying) gatePhaseSamples += (double)buffer.getNumSamples();
        }
        gateSmoothed = gateAfterBlock;
    }
    else gateSmoothed.setCurrentAndTargetValue(1.0f);

    float lfoMod = 0.0f;
    if (*apvts.getRawParameterValue("lfoOn") > 0.5f) {
        int rateIndex = (int)*apvts.getRawParameterValue("lfoRate");
        // Cycles per quarter note, same order as the menu: 1/1, 1/2, 1/4, 1/8, 1/16, 1/32
        static constexpr double cyclesPerBeat[] = { 0.25, 0.5, 1.0, 2.0, 4.0, 8.0 };
        const double rateFactor = cyclesPerBeat[juce::jlimit(0, 5, rateIndex)];
        const double hz = bpm / 60.0 * rateFactor;

        if (isPlaying && currentMode != ChaosMode::OneShot) {
            double syncedPhase = ppq * rateFactor * 2.0 * juce::MathConstants<double>::pi;
            lfoMod = std::sin(syncedPhase) * (*apvts.getRawParameterValue("lfoDepth"));
        }
        else {
            double phaseInc = (hz * juce::MathConstants<double>::twoPi) / getSampleRate();
            lfoPhase += (float)(phaseInc * buffer.getNumSamples());
            lfoPhase = std::fmod(lfoPhase, juce::MathConstants<float>::twoPi);
            lfoMod = std::sin(lfoPhase) * (*apvts.getRawParameterValue("lfoDepth"));
        }
    }

    float drive = *apvts.getRawParameterValue("drive");
    if (drive > 0.1f) {
        float gain = std::pow(10.0f, drive / 20.0f);
        for (int c = 0; c < buffer.getNumChannels(); ++c) {
            auto* data = buffer.getWritePointer(c);
            for (int s = 0; s < buffer.getNumSamples(); ++s) data[s] = std::tanh(data[s] * gain);
        }
    }

    float cutoff = *apvts.getRawParameterValue("cutoff");
    float keyTrack = std::pow(2.0f, (lastNote - 60.0f) / 12.0f);
    cutoff *= keyTrack;
    if (std::abs(lfoMod) > 0.001f) cutoff *= std::pow(2.0f, lfoMod * 3.0f);
    cutoff = juce::jlimit(20.0f, 20000.0f, cutoff);
    filterModule.setCutoffFrequencyHz(cutoff);
    filterModule.setResonance(*apvts.getRawParameterValue("resonance"));
    filterModule.setMode(juce::dsp::LadderFilterMode::LPF12);
    filterModule.process(context);

    float targetDelay = (float)(*apvts.getRawParameterValue("delayTime") * getSampleRate());
    delayTimeSmoothed.setTargetValue(targetDelay);
    {
        const float fb = juce::jlimit(0.0f, 0.95f, apvts.getRawParameterValue("delayFeedback")->load());
        const float dryLevel = 1.0f - (fb * 0.5f);
        const float maxDelay = (float)delayModule.getMaximumDelayInSamples();
        for (int s = 0; s < buffer.getNumSamples(); ++s) {
            delayModule.setDelay(juce::jlimit(1.0f, maxDelay, delayTimeSmoothed.getNextValue()));
            for (int c = 0; c < buffer.getNumChannels(); ++c) {
                auto* data = buffer.getWritePointer(c);
                const float dry = data[s];
                const float echo = delayModule.popSample(c);
                delayModule.pushSample(c, dry + echo * fb);
                data[s] = echo + dry * dryLevel;
            }
        }
    }

    juce::dsp::Reverb::Parameters rp;
    rp.roomSize = *apvts.getRawParameterValue("reverbSize");
    rp.wetLevel = *apvts.getRawParameterValue("reverbMix");
    rp.dryLevel = 1.0f - rp.wetLevel;
    reverbModule.setParameters(rp); reverbModule.process(context);
    gainModule.setGainLinear(*apvts.getRawParameterValue("gain"));
    gainModule.process(context); limiterModule.process(context);

    // VISUALIZATION MEASUREMENT
    currentOutputLevel = buffer.getMagnitude(0, buffer.getNumSamples());
}

void SonicCryptChaosAudioProcessor::triggerRandomChaos()
{
    stopVoicesPending = true;
    juce::Random rng(juce::Time::currentTimeMillis());
    auto setParam = [&](juce::String id, float v) {
        if (auto* p = apvts.getParameter(id)) {
            auto r = p->getNormalisableRange();
            p->setValueNotifyingHost(r.convertTo0to1(juce::jlimit(r.start, r.end, v)));
        }
        };
    auto randRange = [&](float min, float max) { return min + rng.nextFloat() * (max - min); };

    // Not currentMode: that one only follows the menu while the host is processing audio
    const auto selectedMode = static_cast<ChaosMode>(static_cast<int>(*apvts.getRawParameterValue("mode")));
    rhythmPattern.fill(1.0f);
    if (selectedMode == ChaosMode::Rhythm) {
        rhythmPattern.fill(0.0f); rhythmPattern[0] = 1.0f; rhythmPattern[8] = 1.0f;
        for (int i = 0; i < 16; i++) if (rng.nextFloat() > 0.6f) rhythmPattern[i] = 1.0f;
        setParam("attack", 0.001f); setParam("release", 0.15f);
        setParam("drive", randRange(15.0f, 40.0f));
        setParam("lfoDepth", randRange(0.4f, 0.8f));
        setParam("cutoff", randRange(500.0f, 5000.0f));
        setParam("resonance", randRange(0.2f, 0.6f));
        setParam("reverbMix", randRange(0.1f, 0.4f));
        setParam("delayTime", randRange(0.1f, 0.4f));
        setParam("delayFeedback", randRange(0.2f, 0.5f));
    }
    else if (selectedMode == ChaosMode::Drone) {
        setParam("attack", randRange(1.5f, 4.0f)); setParam("release", randRange(4.0f, 9.0f));
        setParam("drive", randRange(2.0f, 15.0f)); setParam("lfoDepth", randRange(0.05f, 0.25f));
        setParam("cutoff", randRange(150.0f, 1500.0f)); setParam("resonance", randRange(0.5f, 0.9f));
        setParam("reverbSize", randRange(0.8f, 1.0f)); setParam("reverbMix", randRange(0.7f, 1.0f));
        setParam("delayTime", randRange(0.5f, 1.5f)); setParam("delayFeedback", randRange(0.6f, 0.9f));
    }
    else {
        setParam("attack", 0.0f); setParam("release", randRange(0.3f, 1.0f)); setParam("drive", randRange(10.0f, 50.0f));
        setParam("reverbMix", randRange(0.2f, 0.5f)); setParam("reverbSize", randRange(0.3f, 0.6f));
        setParam("delayTime", randRange(0.01f, 0.15f)); setParam("delayFeedback", randRange(0.1f, 0.3f));
        setParam("lfoDepth", 0.0f); setParam("resonance", randRange(0.0f, 0.4f)); setParam("cutoff", randRange(1000.0f, 15000.0f));
    }
    shuffleSamplesFromCache();
}

void SonicCryptChaosAudioProcessor::loadSamplesFromFolder(const juce::File& folder)
{
    if (!folder.isDirectory()) return;
    {
        juce::ScopedLock sl(sampleContentLock);
        currentSampleFolder = folder;
        scanSampleFolder();
    }
    shuffleSamplesFromCache();
}

void SonicCryptChaosAudioProcessor::scanSampleFolder()
{
    allSamplePaths.clear();
    juce::StringArray allowedFormats = { "*.wav", "*.aiff", "*.aif", "*.mp3", "*.flac", "*.ogg" };
    for (auto entry : juce::RangedDirectoryIterator(currentSampleFolder, true, allowedFormats.joinIntoString(";")))
        allSamplePaths.add(entry.getFile().getFullPathName());
    scannedSampleFolder = currentSampleFolder;
}

// Exchanges the finished layers under a short lock, so the audio thread never waits for file access
void SonicCryptChaosAudioProcessor::swapInLayers(SonicCryptSound& newLayers)
{
    auto* sound = dynamic_cast<SonicCryptSound*>(synth.getSound(0).get());
    if (!sound) return;
    juce::ScopedLock sl(sampleLoadingLock);
    std::swap(sound->layers, newLayers.layers);
}

void SonicCryptChaosAudioProcessor::loadSmartSliceIntoSound(SonicCryptSound* sound, int layerIndex, juce::File file)
{
    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples < 2) return;
    int maxSliceLen = 10 * (int)reader->sampleRate;
    int fileLen = (int)reader->lengthInSamples;
    int sliceLen = juce::jmin(fileLen, maxSliceLen);
    juce::Random rng(juce::Time::currentTimeMillis() + layerIndex);
    int startPos = 0;
    if (fileLen > sliceLen) startPos = rng.nextInt(fileLen - sliceLen);

    juce::AudioBuffer<float> finalBuffer((int)reader->numChannels, sliceLen);
    reader->read(&finalBuffer, 0, sliceLen, startPos, true, true);
    float magnitude = finalBuffer.getMagnitude(0, sliceLen);
    if (magnitude > 0.001f) { float gain = 0.95f / magnitude; finalBuffer.applyGain(gain); }

    float pan = 0.5f;
    if (layerIndex == 0) pan = 0.2f;
    else if (layerIndex == 1) pan = 0.8f;
    else if (layerIndex == 2) pan = 0.4f;
    else pan = 0.6f;

    sound->setLayer(layerIndex, finalBuffer, reader->sampleRate, pan);
}

void SonicCryptChaosAudioProcessor::shuffleSamplesFromCache()
{
    juce::ScopedLock sl(sampleContentLock);
    // After loading a preset or project only the folder is known: scan it before the first shuffle
    if (currentSampleFolder != scannedSampleFolder && currentSampleFolder.isDirectory()) scanSampleFolder();
    if (allSamplePaths.isEmpty()) return;
    juce::ReferenceCountedObjectPtr<SonicCryptSound> newLayers = new SonicCryptSound();
    juce::Random rng(juce::Time::currentTimeMillis());
    for (int i = 0; i < 4; ++i) {
        auto pathIndex = rng.nextInt(allSamplePaths.size());
        loadSmartSliceIntoSound(newLayers.get(), i, juce::File(allSamplePaths[pathIndex]));
    }
    swapInLayers(*newLayers);
}

juce::File SonicCryptChaosAudioProcessor::getPresetFolder() const {
    auto docDir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    return docDir.getChildFile("SonicCrypt").getChildFile("ChaosEngine").getChildFile("Presets");
}
void SonicCryptChaosAudioProcessor::writeAudioLayerToStream(juce::OutputStream& out, SonicCryptSound* sound, int layerIndex) {
    auto& layer = sound->layers[layerIndex]; out.writeBool(layer.isValid);
    if (layer.isValid) {
        out.writeDouble(layer.sourceRate); out.writeInt(layer.buffer.getNumChannels()); out.writeInt(layer.buffer.getNumSamples());
        for (int c = 0; c < layer.buffer.getNumChannels(); ++c) out.write(layer.buffer.getReadPointer(c), layer.buffer.getNumSamples() * sizeof(float));
    }
}
void SonicCryptChaosAudioProcessor::readAudioLayerFromStream(juce::InputStream& in, SonicCryptSound* sound, int layerIndex) {
    if (in.readBool()) {
        double rate = in.readDouble(); int channels = in.readInt(); int samples = in.readInt();
        // A damaged file must not make us allocate more than it can contain
        const juce::int64 bytes = (juce::int64)channels * (juce::int64)samples * (juce::int64)sizeof(float);
        if (channels > 0 && channels <= 64 && samples > 1 && rate > 0.0 && std::isfinite(rate) && bytes <= in.getNumBytesRemaining()) {
            juce::AudioBuffer<float> buf(channels, samples);
            for (int c = 0; c < channels; ++c) in.read(buf.getWritePointer(c), samples * sizeof(float));
            float pan = 0.5f; if (layerIndex == 0) pan = 0.2f; else if (layerIndex == 1) pan = 0.8f; else if (layerIndex == 2) pan = 0.4f; else pan = 0.6f;
            sound->setLayer(layerIndex, buf, rate, pan);
        }
        else if (bytes > 0) { in.skipNextBytes(juce::jmin(bytes, in.getNumBytesRemaining())); }
    }
}
void SonicCryptChaosAudioProcessor::savePreset(const juce::String& name) {
    auto folder = getPresetFolder(); if (!folder.exists()) folder.createDirectory();
    auto file = folder.getChildFile(name + ".scp");
    juce::ScopedLock sl(sampleContentLock);
    juce::FileOutputStream out(file);
    if (out.openedOk()) {
        out.setPosition(0); out.truncate(); // the stream opens at the end of an existing file
        out.writeString("SCBIN4");
        juce::MemoryBlock paramBlock; {
            juce::MemoryOutputStream mos(paramBlock, false); auto state = apvts.copyState();
            state.setProperty("sampleFolder", currentSampleFolder.getFullPathName(), nullptr);
            juce::String patternString; for (float f : rhythmPattern) patternString += (f > 0.5f ? "1" : "0");
            state.setProperty("rhythmPattern", patternString, nullptr);
            state.writeToStream(mos);
        }
        out.writeInt64(paramBlock.getSize()); out.write(paramBlock.getData(), paramBlock.getSize());
        auto* sound = dynamic_cast<SonicCryptSound*>(synth.getSound(0).get());
        if (sound) { for (int i = 0; i < 4; ++i) writeAudioLayerToStream(out, sound, i); }
    }
}
void SonicCryptChaosAudioProcessor::loadPresetFile(const juce::File& file) {
    if (!file.existsAsFile()) return;
    juce::ScopedLock sl(sampleContentLock);
    juce::FileInputStream in(file);
    if (in.openedOk()) {
        in.setPosition(findNewestPresetStart(in));
        if (in.readString() != "SCBIN4") return;
        juce::int64 paramSize = in.readInt64();
        if (paramSize > 0 && paramSize < 1024 * 1024) {
            juce::MemoryBlock paramBlock; in.readIntoMemoryBlock(paramBlock, (size_t)paramSize);
            juce::MemoryInputStream mis(paramBlock, false);
            auto state = juce::ValueTree::readFromStream(mis); if (state.isValid()) apvts.replaceState(state);
        }
        currentSampleFolder = juce::File(apvts.state.getProperty("sampleFolder").toString());
        juce::String pat = apvts.state.getProperty("rhythmPattern").toString();
        for (int i = 0; i < 16; ++i) if (i < pat.length()) rhythmPattern[i] = (pat[i] == '1' ? 1.0f : 0.0f);
        juce::ReferenceCountedObjectPtr<SonicCryptSound> newLayers = new SonicCryptSound();
        for (int i = 0; i < 4; ++i) readAudioLayerFromStream(in, newLayers.get(), i);
        swapInLayers(*newLayers);
    }
}

// --- STATE INFORMATION (UPDATED FOR UI SIZE) ---
void SonicCryptChaosAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    juce::ScopedLock sl(sampleContentLock);
    juce::MemoryOutputStream out(destData, false);
    out.writeString("SCDAW4");

    // Sicherstellen, dass die Variablen im State-Tree aktuell sind
    auto state = apvts.copyState();
    state.setProperty("sampleFolder", currentSampleFolder.getFullPathName(), nullptr);
    juce::String patternString; for (float f : rhythmPattern) patternString += (f > 0.5f ? "1" : "0");
    state.setProperty("rhythmPattern", patternString, nullptr);

    // EXPLIZIT SPEICHERN
    state.setProperty("uiWidth", lastUIWidth, nullptr);
    state.setProperty("uiHeight", lastUIHeight, nullptr);

    state.writeToStream(out);

    auto* sound = dynamic_cast<SonicCryptSound*>(synth.getSound(0).get());
    if (sound) { for (int i = 0; i < 4; ++i) writeAudioLayerToStream(out, sound, i); }
}

void SonicCryptChaosAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    juce::ScopedLock sl(sampleContentLock);
    juce::MemoryInputStream in(data, sizeInBytes, false);

    if (in.readString() == "SCDAW4") {
        auto newState = juce::ValueTree::readFromStream(in);

        if (newState.isValid()) {
            // FIX: Behalte die aktuelle Größe, falls das geladene Preset keine hat (weil es alt ist)
            int currentW = lastUIWidth;
            int currentH = lastUIHeight;

            // Wenn im neuen State Werte stehen, nimm diese. Sonst behalte currentW/H.
            if (newState.hasProperty("uiWidth")) currentW = newState.getProperty("uiWidth");
            if (newState.hasProperty("uiHeight")) currentH = newState.getProperty("uiHeight");

            // State ersetzen
            apvts.replaceState(newState);

            // Werte wieder in die Variablen und in den State schreiben (damit sie beim nächsten Save da sind)
            lastUIWidth = currentW;
            lastUIHeight = currentH;

            // Zur Sicherheit auch zurück in den Tree schreiben, falls es ein altes Preset war
            apvts.state.setProperty("uiWidth", lastUIWidth, nullptr);
            apvts.state.setProperty("uiHeight", lastUIHeight, nullptr);

            currentSampleFolder = juce::File(newState.getProperty("sampleFolder").toString());
            juce::String pat = newState.getProperty("rhythmPattern").toString();
            for (int i = 0; i < 16; ++i) if (i < pat.length()) rhythmPattern[i] = (pat[i] == '1' ? 1.0f : 0.0f);
        }

        juce::ReferenceCountedObjectPtr<SonicCryptSound> newLayers = new SonicCryptSound();
        for (int i = 0; i < 4; ++i) readAudioLayerFromStream(in, newLayers.get(), i);
        swapInLayers(*newLayers);
    }
}
bool SonicCryptChaosAudioProcessor::hasEditor() const { return true; }
juce::AudioProcessorEditor* SonicCryptChaosAudioProcessor::createEditor() { return new SonicCryptChaosAudioProcessorEditor(*this); }
const juce::String SonicCryptChaosAudioProcessor::getName() const { return "SonicCrypt Chaos"; }
bool SonicCryptChaosAudioProcessor::acceptsMidi() const { return true; }
bool SonicCryptChaosAudioProcessor::producesMidi() const { return false; }
bool SonicCryptChaosAudioProcessor::isMidiEffect() const { return false; }
double SonicCryptChaosAudioProcessor::getTailLengthSeconds() const { return 12.0; }
int SonicCryptChaosAudioProcessor::getNumPrograms() { return 1; }
int SonicCryptChaosAudioProcessor::getCurrentProgram() { return 0; }
void SonicCryptChaosAudioProcessor::setCurrentProgram(int) {}
const juce::String SonicCryptChaosAudioProcessor::getProgramName(int) { return {}; }
void SonicCryptChaosAudioProcessor::changeProgramName(int, const juce::String&) {}
bool SonicCryptChaosAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    const auto in = layouts.getMainInputChannelSet();
    return in.isDisabled() || in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}
void SonicCryptChaosAudioProcessor::valueTreePropertyChanged(juce::ValueTree&, const juce::Identifier&) {}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SonicCryptChaosAudioProcessor(); }