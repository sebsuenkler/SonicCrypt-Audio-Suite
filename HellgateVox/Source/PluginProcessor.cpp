#include "PluginProcessor.h"
#include "PluginEditor.h"

HellgateVoxAudioProcessor::HellgateVoxAudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "HellgateVoxState", createParameterLayout())
{
    for (auto& a : ccParamMap) a.store (nullptr, std::memory_order_relaxed);
    loadFactoryPreset (0);
}

juce::AudioProcessorValueTreeState::ParameterLayout HellgateVoxAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    // 1. Pre-Stage
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "inputDb", 1 },    "Input Gain dB", juce::NormalisableRange<float> (-12.0f, 24.0f, 0.2f), 8.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "gateThresh", 1 }, "Noise Gate dB", juce::NormalisableRange<float> (-80.0f, -15.0f, 0.5f), -55.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "hpfHz", 1 },      "HPF Hz",        juce::NormalisableRange<float> (35.0f, 420.0f, 1.0f, 0.4f), 115.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "biteDb", 1 },     "Presence Bite dB", juce::NormalisableRange<float> (0.0f, 15.0f, 0.2f), 7.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "smashComp", 1 },  "Smash Comp %",  juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 72.0f));

    // 2. 16-Band Cyber Vocoder & Ring Mod
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "vocoderMix", 1 }, "Vocoder Mix %", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "vocCarrier", 1 }, "Carrier Wave",  juce::StringArray { "Hypersaw", "Cyber Pulse", "Noise + Saw" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "vocPitch", 1 },   "Carrier MIDI",  juce::NormalisableRange<float> (28.0f, 72.0f, 1.0f), 45.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "ringModHz", 1 },  "Ring Mod Hz",   juce::NormalisableRange<float> (20.0f, 1200.0f, 1.0f, 0.35f), 140.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "ringModMix", 1 }, "Ring Mod %",    juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f));

    // 3. Demon Pitch-Shifter & Stereo Doubler
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "pitchSemi", 1 },  "Demon Pitch ST", juce::NormalisableRange<float> (-12.0f, 12.0f, 1.0f), -12.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "pitchMix", 1 },   "Demon Layer %",  juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 25.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "doublerMix", 1 }, "Stereo Doubler %", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 42.0f));

    // 4. Cascaded Aggro Distortion
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "tubeDrive", 1 },   "Tube Drive dB", juce::NormalisableRange<float> (0.0f, 24.0f, 0.2f), 15.0f));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "harshMode", 1 },   "Harsh Stage",   juce::StringArray { "Hard Clip", "Wavefolder", "Rectifier" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "harshAmt", 1 },    "Harsh Crunch %", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 58.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "bitcrushAmt", 1 }, "Bitcrush/SRR %", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 12.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "postToneHz", 1 },  "Post Tone Hz",  juce::NormalisableRange<float> (1200.0f, 18000.0f, 10.0f, 0.35f), 7800.0f));

    // 5. Space & Output
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "slapMs", 1 },  "Slapback ms", juce::NormalisableRange<float> (25.0f, 550.0f, 1.0f, 0.45f), 92.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "slapFb", 1 },  "Slap FB %",   juce::NormalisableRange<float> (0.0f, 82.0f, 0.5f), 30.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "slapMix", 1 }, "Slap Mix %",  juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 20.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "revSize", 1 }, "Hall Size %", juce::NormalisableRange<float> (10.0f, 95.0f, 0.5f), 58.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "revMix", 1 },  "Hall Mix %",  juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 18.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "dryWet", 1 },  "Dry / Wet %", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 100.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "outDb", 1 },   "Output dB",   juce::NormalisableRange<float> (-24.0f, 6.0f, 0.1f), 0.0f));

    return { p.begin(), p.end() };
}

bool HellgateVoxAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::stereo()) && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void HellgateVoxAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    activeMidiNote = -1.0f;
}

double HellgateVoxAudioProcessor::getTailLengthSeconds() const
{
    auto raw = [this] (const char* pid) { return static_cast<double> (apvts.getRawParameterValue (pid)->load()); };
    double tail = 0.0;
    if (raw ("slapMix") > 0.5) // Cross-fed delay: 1.0x / 1.28x slap time per pass, down to -60 dB
    {
        const double t = raw ("slapMs") * 0.001 * 1.14;
        tail += t * (2.0 - 6.91 / std::log (juce::jlimit (0.001, 0.95, raw ("slapFb") * 0.01)));
    }
    if (raw ("revMix") > 0.5) // One tank half: about 0.36 s * scale, two decay stages
    {
        const double sz = raw ("revSize") * 0.01;
        tail += 0.48 * (0.60 + 0.56 * sz) * (1.0 - 6.91 / (2.0 * std::log (0.35 + 0.53 * std::pow (sz, 0.78))));
    }
    return juce::jlimit (3.0, 60.0, tail);
}

void HellgateVoxAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n <= 0) return;

    // Optional MIDI note controls Vocoder carrier pitch!
    for (const auto meta : midiMessages)
    {
        const auto m = meta.getMessage();
        if (m.isNoteOn()) activeMidiNote = static_cast<float> (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff()) activeMidiNote = -1.0f;
        else if (m.isController() && m.getControllerNumber() < 120) // 120..127 are channel mode messages
        {
            const int cc = m.getControllerNumber();
            const float norm = static_cast<float> (m.getControllerValue()) / 127.0f;
            if (auto* target = learningParam.exchange (nullptr, std::memory_order_acq_rel))
            {
                for (auto& s : ccParamMap) if (s.load (std::memory_order_relaxed) == target) s.store (nullptr, std::memory_order_relaxed);
                if (cc >= 0 && cc < 128) ccParamMap[static_cast<size_t> (cc)].store (target, std::memory_order_release);
            }
            if (cc >= 0 && cc < 128)
                if (auto* p = ccParamMap[static_cast<size_t> (cc)].load (std::memory_order_acquire))
                    p->setValueNotifyingHost (norm);
        }
    }

    if (getTotalNumInputChannels() == 1 && buffer.getNumChannels() >= 2)
        buffer.copyFrom (1, 0, buffer, 0, 0, n);

    HellgateVox::VoxParams vp;
    vp.inputDb      = apvts.getRawParameterValue ("inputDb")->load();
    vp.gateThresh   = apvts.getRawParameterValue ("gateThresh")->load();
    vp.hpfHz        = apvts.getRawParameterValue ("hpfHz")->load();
    vp.biteDb       = apvts.getRawParameterValue ("biteDb")->load();
    vp.smashComp    = apvts.getRawParameterValue ("smashComp")->load() * 0.01f;
    vp.vocoderMix   = apvts.getRawParameterValue ("vocoderMix")->load() * 0.01f;
    vp.vocCarrier   = static_cast<int> (apvts.getRawParameterValue ("vocCarrier")->load());
    vp.vocPitchMidi = apvts.getRawParameterValue ("vocPitch")->load();
    vp.ringModHz    = apvts.getRawParameterValue ("ringModHz")->load();
    vp.ringModMix   = apvts.getRawParameterValue ("ringModMix")->load() * 0.01f;
    vp.pitchSemi    = apvts.getRawParameterValue ("pitchSemi")->load();
    vp.pitchMix     = apvts.getRawParameterValue ("pitchMix")->load() * 0.01f;
    vp.doublerMix   = apvts.getRawParameterValue ("doublerMix")->load() * 0.01f;
    vp.tubeDriveDb  = apvts.getRawParameterValue ("tubeDrive")->load();
    vp.harshMode    = static_cast<int> (apvts.getRawParameterValue ("harshMode")->load());
    vp.harshAmt     = apvts.getRawParameterValue ("harshAmt")->load() * 0.01f;
    vp.bitcrushAmt  = apvts.getRawParameterValue ("bitcrushAmt")->load() * 0.01f;
    vp.postToneHz   = apvts.getRawParameterValue ("postToneHz")->load();
    vp.slapMs       = apvts.getRawParameterValue ("slapMs")->load();
    vp.slapFb       = apvts.getRawParameterValue ("slapFb")->load() * 0.01f;
    vp.slapMix      = apvts.getRawParameterValue ("slapMix")->load() * 0.01f;
    vp.revSize      = apvts.getRawParameterValue ("revSize")->load() * 0.01f;
    vp.revMix       = apvts.getRawParameterValue ("revMix")->load() * 0.01f;
    vp.dryWet       = apvts.getRawParameterValue ("dryWet")->load() * 0.01f;
    vp.outDb        = apvts.getRawParameterValue ("outDb")->load();

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : L;
    for (int i = 0; i < n; ++i) // one NaN / Inf from another plugin would stay in the filters forever
    {
        if (! std::isfinite (L[i])) L[i] = 0.0f;
        if (! std::isfinite (R[i])) R[i] = 0.0f;
    }
    engine.processBlock (L, R, n, vp, activeMidiNote);

    float pkL = 0.0f, pkR = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        pkL = juce::jmax (pkL, std::abs (L[i])); pkR = juce::jmax (pkR, std::abs (R[i]));
        if (++scopeDecim >= 4)
        {
            scopeDecim = 0;
            const int w = scopeWriteIdx.load (std::memory_order_relaxed);
            scopeRing[static_cast<size_t> (w)] = 0.5f * (L[i] + R[i]);
            scopeWriteIdx.store ((w + 1) % kScopeSize, std::memory_order_relaxed);
        }
    }
    outputPeakL.store (juce::jmax (pkL, outputPeakL.load (std::memory_order_relaxed) * 0.85f), std::memory_order_relaxed);
    outputPeakR.store (juce::jmax (pkR, outputPeakR.load (std::memory_order_relaxed) * 0.85f), std::memory_order_relaxed);
    gainReduction.store (engine.getLastGainReduction(), std::memory_order_relaxed);
}

void HellgateVoxAudioProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    if (getTotalNumInputChannels() == 1 && buffer.getNumChannels() >= 2) // mono in, stereo out
        buffer.copyFrom (1, 0, buffer, 0, 0, buffer.getNumSamples());
}

void HellgateVoxAudioProcessor::setParamPlain (const juce::String& pid, float plainVal)
{
    if (auto* p = apvts.getParameter (pid)) p->setValueNotifyingHost (p->convertTo0to1 (plainVal));
}

void HellgateVoxAudioProcessor::pushUndoSnapshot()
{
    juce::MemoryBlock mb; getStateInformation (mb); undoStack.push_back (std::move (mb));
    if (undoStack.size() > 24) undoStack.erase (undoStack.begin());
}

bool HellgateVoxAudioProcessor::undoLastChange()
{
    if (undoStack.empty()) return false;
    auto mb = std::move (undoStack.back()); undoStack.pop_back();
    applyState (mb.getData(), static_cast<int> (mb.getSize()), false);
    return true;
}

void HellgateVoxAudioProcessor::toggleABSlot()
{
    juce::MemoryBlock cur; getStateInformation (cur);
    if (! slotBActive) { slotAState = cur; slotBActive = true;  if (slotBState.getSize() > 0) applyState (slotBState.getData(), static_cast<int> (slotBState.getSize()), false); }
    else               { slotBState = cur; slotBActive = false; if (slotAState.getSize() > 0) applyState (slotAState.getData(), static_cast<int> (slotAState.getSize()), false); }
}

void HellgateVoxAudioProcessor::copyToOtherABSlot()
{
    juce::MemoryBlock cur; getStateInformation (cur);
    if (! slotBActive) slotBState = cur; else slotAState = cur;
}

void HellgateVoxAudioProcessor::rndVox()
{
    pushUndoSnapshot();
    std::mt19937 r (std::random_device{}());
    const int n = static_cast<int> (HellgateVox::getFactoryPresetTable().size());
    loadFactoryPreset (std::uniform_int_distribution<int> (0, n - 1) (r));
}

void HellgateVoxAudioProcessor::mutatePatch()
{
    pushUndoSnapshot();
    std::mt19937 r (std::random_device{}());
    std::uniform_real_distribution<float> d (-0.14f, 0.14f);
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (rp->getParameterID() != "outDb" && rp->getParameterID() != "dryWet")
                rp->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, rp->getValue() + d (r)));
}

void HellgateVoxAudioProcessor::loadFactoryPreset (int idx)
{
    const auto& tbl = HellgateVox::getFactoryPresetTable();
    if (idx >= 0 && idx < static_cast<int> (tbl.size()))
    {
        const auto& info = tbl[static_cast<size_t> (idx)];
        { const juce::ScopedLock sl (metaLock); currentPresetName = info.name; currentPresetCategory = info.category; currentFactoryIdx = idx; currentPresetFile = juce::File(); }
        HellgateVox::applyFactoryPreset (info, [this] (const juce::String& pid, float v) { setParamPlain (pid, v); });
    }
}

void HellgateVoxAudioProcessor::stepPreset (int delta)
{
    const auto all = presetManager.scanAllPresets(); if (all.empty()) return;
    juce::String cur; int curIdx = -1; juce::File curFile;
    { const juce::ScopedLock sl (metaLock); cur = currentPresetName; curIdx = currentFactoryIdx; curFile = currentPresetFile; }
    int idx = -1;
    for (int i = 0; i < static_cast<int> (all.size()); ++i)
    {
        const auto& e = all[static_cast<size_t> (i)];
        if (e.name == cur && (e.isFactory ? (e.factoryIdx == curIdx) : (e.file == curFile))) { idx = i; break; }
    }
    if (idx < 0)
        for (int i = 0; i < static_cast<int> (all.size()); ++i) if (all[static_cast<size_t> (i)].name == cur) { idx = i; break; }
    const int n = static_cast<int> (all.size());
    int next = (idx < 0) ? 0 : ((idx + delta) % n + n) % n;
    for (int tries = 0; tries < n; ++tries) // an unreadable user file is skipped
    {
        const auto& e = all[static_cast<size_t> (next)];
        if (e.isFactory) { loadFactoryPreset (e.factoryIdx); return; }
        if (loadUserPresetFile (e.file)) return;
        next = ((next + (delta >= 0 ? 1 : -1)) % n + n) % n;
    }
}

bool HellgateVoxAudioProcessor::saveUserPreset (const juce::String& name, const juce::String& cat)
{
    const auto safe = juce::File::createLegalFileName (name).trim(); if (safe.isEmpty()) return false;
    auto f = HellgateVox::PresetManager::getPresetsDir().getChildFile (safe + ".hgvox");
    std::unique_ptr<juce::XmlElement> xml (apvts.copyState().createXml()); if (xml == nullptr) return false;
    auto* m = xml->createNewChildElement ("HgVoxMeta"); m->setAttribute ("name", name); m->setAttribute ("category", cat);
    if (xml->writeTo (f)) { const juce::ScopedLock sl (metaLock); currentPresetName = name; currentPresetCategory = cat; currentFactoryIdx = -1; currentPresetFile = f; return true; }
    return false;
}

bool HellgateVoxAudioProcessor::loadUserPresetFile (const juce::File& file)
{
    if (! file.existsAsFile()) return false;
    if (auto xml = juce::XmlDocument::parse (file))
    {
        if (const auto* m = HellgateVox::getLastChildByName (*xml, "HgVoxMeta"))
        {
            const juce::ScopedLock sl (metaLock);
            currentPresetName = m->getStringAttribute ("name", file.getFileNameWithoutExtension());
            currentPresetCategory = m->getStringAttribute ("category", "Whisper Crushers");
        }
        else
        {
            const juce::ScopedLock sl (metaLock);
            currentPresetName = file.getFileNameWithoutExtension(); currentPresetCategory = "Whisper Crushers";
        }
        { const juce::ScopedLock sl (metaLock); currentFactoryIdx = -1; currentPresetFile = file; }
        apvts.replaceState (HellgateVox::getParameterState (*xml));
        return true;
    }
    return false;
}

void HellgateVoxAudioProcessor::startMidiLearn (const juce::String& pid) { if (auto* p = apvts.getParameter (pid)) learningParam.store (p, std::memory_order_release); }
void HellgateVoxAudioProcessor::cancelMidiLearn() noexcept { learningParam.store (nullptr, std::memory_order_release); }
bool HellgateVoxAudioProcessor::isLearningParam (const juce::String& pid) const noexcept { auto* p = apvts.getParameter (pid); return p != nullptr && learningParam.load (std::memory_order_acquire) == p; }
juce::String HellgateVoxAudioProcessor::getMidiLearnParamName() const { if (auto* p = learningParam.load (std::memory_order_acquire)) return p->getName (40); return {}; }
int HellgateVoxAudioProcessor::getMidiCcForParam (const juce::String& pid) const noexcept
{
    auto* p = apvts.getParameter (pid); if (p == nullptr) return -1;
    for (int cc = 0; cc < 128; ++cc) if (ccParamMap[static_cast<size_t> (cc)].load (std::memory_order_acquire) == p) return cc;
    return -1;
}
void HellgateVoxAudioProcessor::clearMidiLearnForParam (const juce::String& pid) noexcept
{
    auto* p = apvts.getParameter (pid); if (p == nullptr) return;
    for (auto& s : ccParamMap) if (s.load (std::memory_order_acquire) == p) s.store (nullptr, std::memory_order_release);
}

void HellgateVoxAudioProcessor::writeMidiLearnToXml (juce::XmlElement& parent) const
{
    auto* el = parent.createNewChildElement ("MidiLearn");
    for (int cc = 0; cc < 128; ++cc)
        if (auto* p = ccParamMap[static_cast<size_t> (cc)].load (std::memory_order_acquire))
        {
            auto* m = el->createNewChildElement ("Map");
            m->setAttribute ("cc", cc); m->setAttribute ("id", p->getParameterID());
        }
}

void HellgateVoxAudioProcessor::readMidiLearnFromXml (const juce::XmlElement& parent)
{
    for (auto& s : ccParamMap) s.store (nullptr, std::memory_order_relaxed);
    if (const auto* el = HellgateVox::getLastChildByName (parent, "MidiLearn"))
        for (const auto* m : el->getChildWithTagNameIterator ("Map"))
        {
            const int cc = m->getIntAttribute ("cc", -1);
            if (cc >= 0 && cc < 128)
                if (auto* p = apvts.getParameter (m->getStringAttribute ("id")))
                    ccParamMap[static_cast<size_t> (cc)].store (p, std::memory_order_release);
        }
}

void HellgateVoxAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
    {
        auto* m = xml->createNewChildElement ("HgVoxMeta");
        m->setAttribute ("name", getCurrentPresetName());
        m->setAttribute ("category", getCurrentPresetCategory());
        writeMidiLearnToXml (*xml);
        copyXmlToBinary (*xml, destData);
    }
}

void HellgateVoxAudioProcessor::setStateInformation (const void* data, int sizeInBytes) { applyState (data, sizeInBytes, true); }

// Undo and A/B restore the sound only and keep the current MIDI Learn assignments
void HellgateVoxAudioProcessor::applyState (const void* data, int sizeInBytes, bool restoreMidiLearn)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (const auto* m = HellgateVox::getLastChildByName (*xml, "HgVoxMeta"))
        {
            const juce::ScopedLock sl (metaLock);
            currentPresetName = m->getStringAttribute ("name", "HellgateVox Patch");
            currentPresetCategory = m->getStringAttribute ("category", "Whisper Crushers");
        }
        if (restoreMidiLearn) readMidiLearnFromXml (*xml);
        apvts.replaceState (HellgateVox::getParameterState (*xml));
    }
}

juce::AudioProcessorEditor* HellgateVoxAudioProcessor::createEditor() { return new HellgateVoxAudioProcessorEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HellgateVoxAudioProcessor(); }
