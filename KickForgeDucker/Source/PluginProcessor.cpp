#include "PluginProcessor.h"
#include "PluginEditor.h"

KickForgeDuckerAudioProcessor::KickForgeDuckerAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",     juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output",    juce::AudioChannelSet::stereo(), true)
                          .withInput  ("Sidechain", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "KICKFORGE_DUCKER_PARAMS", createParameterLayout()),
      factoryPresets (SonicCrypt::getKickForgeDuckerFactoryPresets())
{
    loadFactoryPreset (0);
    slotAState = apvts.copyState();
    slotBState = apvts.copyState();
}

juce::AudioProcessorValueTreeState::ParameterLayout KickForgeDuckerAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto pid = [] (const char* id) { return juce::ParameterID { id, 1 }; };
    auto lbl = [] (const char* unit) { return juce::AudioParameterFloatAttributes().withLabel (unit); };

    p.push_back (std::make_unique<juce::AudioParameterBool> (pid ("enabled"), "Active", true));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        pid ("sourceMode"), "Tracking Source",
        juce::StringArray { "KickForge Link", "Ext Sidechain" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        pid ("linkChannel"), "Link Channel",
        juce::StringArray { "CH 1", "CH 2", "CH 3", "CH 4", "CH 5", "CH 6", "CH 7", "CH 8" }, 0));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("amount"), "Master Amount", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 1.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("coreDepthDb"), "Core Sweep Depth", juce::NormalisableRange<float> (0.0f, 36.0f, 0.25f), 22.0f, lbl ("dB")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("coreQ"), "Core Sweep Q", juce::NormalisableRange<float> (0.6f, 6.0f, 0.05f, 0.5f), 2.1f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("subDepthDb"), "Sub Guard Depth", juce::NormalisableRange<float> (0.0f, 36.0f, 0.25f), 18.0f, lbl ("dB")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("subQ"), "Sub Guard Q", juce::NormalisableRange<float> (0.6f, 5.0f, 0.05f, 0.5f), 1.6f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("clickDepthDb"), "Click Dip Depth", juce::NormalisableRange<float> (0.0f, 24.0f, 0.25f), 10.0f, lbl ("dB")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("clickQ"), "Click Dip Q", juce::NormalisableRange<float> (0.8f, 6.0f, 0.05f, 0.5f), 2.2f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("broadbandBlend"), "Broadband Blend", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.0f));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("attackMs"), "Attack", juce::NormalisableRange<float> (0.2f, 30.0f, 0.1f, 0.45f), 1.2f, lbl ("ms")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("releaseMs"), "Release", juce::NormalisableRange<float> (10.0f, 400.0f, 1.0f, 0.45f), 65.0f, lbl ("ms")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("sensitivity"), "Sensitivity", juce::NormalisableRange<float> (0.25f, 4.0f, 0.01f, 0.5f), 1.15f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("freqOffsetPct"), "Freq Trim", juce::NormalisableRange<float> (-25.0f, 25.0f, 0.5f), 0.0f, lbl ("%")));
    p.push_back (std::make_unique<juce::AudioParameterBool> (pid ("listenDelta"), "Listen Delta", false));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("outputGainDb"), "Output Gain", juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f, lbl ("dB")));

    return { p.begin(), p.end() };
}

void KickForgeDuckerAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    ducker.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (0); // Zero-latency TPT-SVF dynamic tracking!
    linkBus.attach();
}

void KickForgeDuckerAudioProcessor::releaseResources()
{
    ducker.reset();
}

bool KickForgeDuckerAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainIn  = layouts.getMainInputChannelSet();
    const auto& mainOut = layouts.getMainOutputChannelSet();
    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;
    if (mainIn != mainOut)
        return false;
    if (layouts.inputBuses.size() > 1)
    {
        const auto& sc = layouts.getChannelSet (true, 1);
        if (! sc.isDisabled() && sc != juce::AudioChannelSet::mono() && sc != juce::AudioChannelSet::stereo())
            return false;
    }
    return true;
}

SonicCrypt::FrequencyDuckerParams KickForgeDuckerAudioProcessor::readParams() const noexcept
{
    auto val = [this] (const char* id) noexcept -> float
    {
        if (auto* p = apvts.getRawParameterValue (id))
            return p->load (std::memory_order_relaxed);
        return 0.0f;
    };

    SonicCrypt::FrequencyDuckerParams d {};
    d.enabled        = val ("enabled") > 0.5f;
    d.sourceMode     = static_cast<int> (std::lround (val ("sourceMode")));
    d.linkChannel    = std::clamp (static_cast<int> (std::lround (val ("linkChannel"))), 0, 7);
    d.amount         = val ("amount");
    d.coreDepthDb    = val ("coreDepthDb");
    d.coreQ          = val ("coreQ");
    d.subDepthDb     = val ("subDepthDb");
    d.subQ           = val ("subQ");
    d.clickDepthDb   = val ("clickDepthDb");
    d.clickQ         = val ("clickQ");
    d.broadbandBlend = val ("broadbandBlend");
    d.attackMs       = val ("attackMs");
    d.releaseMs      = val ("releaseMs");
    d.sensitivity    = val ("sensitivity");
    d.freqOffsetPct  = val ("freqOffsetPct");
    d.listenDelta    = val ("listenDelta") > 0.5f;
    d.outputGainDb   = val ("outputGainDb");
    return d;
}

void KickForgeDuckerAudioProcessor::handleMidiLearn (const juce::MidiBuffer& midi)
{
    if (midi.isEmpty())
        return;

    const juce::SpinLock::ScopedTryLockType lock (midiMapLock);
    if (! lock.isLocked())
        return;

    for (const auto metadata : midi)
    {
        const auto msg = metadata.getMessage();
        if (! msg.isController())
            continue;

        const int cc = msg.getControllerNumber();
        const float norm = static_cast<float> (msg.getControllerValue()) / 127.0f;

        if (midiLearnParamID.isNotEmpty())
        {
            for (auto it = ccToParam.begin(); it != ccToParam.end(); )
                it = (it->second == midiLearnParamID) ? ccToParam.erase (it) : std::next (it);
            ccToParam[cc] = midiLearnParamID;
            midiLearnParamID.clear();
        }

        if (auto it = ccToParam.find (cc); it != ccToParam.end())
        {
            if (auto* param = apvts.getParameter (it->second))
                param->setValueNotifyingHost (norm);
        }
    }
}

void KickForgeDuckerAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    handleMidiLearn (midiMessages);

    auto mainBus = getBusBuffer (buffer, true, 0);
    juce::AudioBuffer<float> scBus;
    const bool hasScBus = (getBusCount (true) > 1
                           && getBus (true, 1) != nullptr
                           && getBus (true, 1)->isEnabled()
                           && getBus (true, 1)->getNumberOfChannels() > 0);
    if (hasScBus)
        scBus = getBusBuffer (buffer, true, 1);

    const int numSamples = mainBus.getNumSamples();
    float inPeak = 0.0f;
    for (int ch = 0; ch < mainBus.getNumChannels(); ++ch)
        inPeak = std::max (inPeak, mainBus.getMagnitude (ch, 0, numSamples));

    const auto params = readParams();
    ducker.process (mainBus, hasScBus ? &scBus : nullptr, &linkBus, nullptr, params);

    float outPeak = 0.0f;
    for (int ch = 0; ch < mainBus.getNumChannels(); ++ch)
        outPeak = std::max (outPeak, mainBus.getMagnitude (ch, 0, numSamples));

    // Push mono sum into FFT ring for live bass spectrum display
    const float* l = mainBus.getReadPointer (0);
    const float* r = (mainBus.getNumChannels() > 1) ? mainBus.getReadPointer (1) : l;
    for (int i = 0; i < numSamples; ++i)
    {
        fftFifo[static_cast<size_t> (fftFifoIndex++)] = 0.5f * (l[i] + r[i]);
        if (fftFifoIndex >= kFftSize)
        {
            if (! fftReady.load (std::memory_order_acquire))
            {
                std::fill (fftWork.begin(), fftWork.end(), 0.0f);
                std::copy (fftFifo.begin(), fftFifo.end(), fftWork.begin());
                fftReady.store (true, std::memory_order_release);
            }
            fftFifoIndex = 0;
        }
    }

    if (const juce::SpinLock::ScopedTryLockType lock (uiLock); lock.isLocked())
    {
        uiSnapshot.tel         = ducker.getTelemetry();
        uiSnapshot.coreQ       = params.coreQ;
        uiSnapshot.subQ        = params.subQ;
        uiSnapshot.clickQ      = params.clickQ;
        uiSnapshot.linkChannel = params.linkChannel;
        uiSnapshot.inPeak      = inPeak;
        uiSnapshot.outPeak     = outPeak;
        uiSnapshot.sampleRate  = currentSampleRate;
    }
}

KickForgeDuckerAudioProcessor::UiSnapshot KickForgeDuckerAudioProcessor::getUiSnapshot() const noexcept
{
    const juce::SpinLock::ScopedLockType lock (uiLock);
    return uiSnapshot;
}

bool KickForgeDuckerAudioProcessor::popFftData (std::array<float, kFftSize * 2>& dst) noexcept
{
    if (! fftReady.load (std::memory_order_acquire))
        return false;
    dst = fftWork;
    fftReady.store (false, std::memory_order_release);
    return true;
}

int KickForgeDuckerAudioProcessor::getNumPrograms()
{
    return static_cast<int> (factoryPresets.size());
}

void KickForgeDuckerAudioProcessor::setCurrentProgram (int index)
{
    loadFactoryPreset (index);
}

const juce::String KickForgeDuckerAudioProcessor::getProgramName (int index)
{
    if (index >= 0 && index < static_cast<int> (factoryPresets.size()))
        return factoryPresets[static_cast<size_t> (index)].name;
    return {};
}

void KickForgeDuckerAudioProcessor::loadFactoryPreset (int index)
{
    if (index < 0 || index >= static_cast<int> (factoryPresets.size()))
        return;

    for (auto* param : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            if (rp->paramID != "linkChannel") // Preserve user's Link Channel assignment!
                rp->setValueNotifyingHost (rp->getDefaultValue());

    const auto& preset = factoryPresets[static_cast<size_t> (index)];
    for (const auto& [id, value] : preset.values)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (value));
    }

    currentPresetIndex = index;
    currentPresetName  = preset.name;
}

juce::File KickForgeDuckerAudioProcessor::getUserPresetsDirectory() const
{
    auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("SonicCrypt")
                   .getChildFile ("KickForgeDucker")
                   .getChildFile ("Presets");
    dir.createDirectory();
    return dir;
}

bool KickForgeDuckerAudioProcessor::saveUserPreset (const juce::String& name, const juce::String& category)
{
    auto safe = juce::File::createLegalFileName (name.trim());
    if (safe.isEmpty())
        return false;

    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (xml == nullptr)
        return false;

    xml->setAttribute ("presetName", name.trim());
    xml->setAttribute ("presetCategory", category.trim().isEmpty() ? "User" : category.trim());

    auto file = getUserPresetsDirectory().getChildFile (safe + ".sckd");
    if (xml->writeTo (file))
    {
        currentPresetName = name.trim();
        return true;
    }
    return false;
}

bool KickForgeDuckerAudioProcessor::loadUserPreset (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;
    auto xml = juce::parseXML (file);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return false;

    // Keep the user's Link Channel, and no MIDI map inside the parameter state
    auto* linkParam = apvts.getParameter ("linkChannel");
    const float linkValue = linkParam != nullptr ? linkParam->getValue() : 0.0f;
    xml->deleteAllChildElementsWithTagName ("MIDI_MAP");
    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    if (linkParam != nullptr)
        linkParam->setValueNotifyingHost (linkValue);

    currentPresetName = xml->getStringAttribute ("presetName", file.getFileNameWithoutExtension());
    return true;
}

bool KickForgeDuckerAudioProcessor::deleteUserPreset (const juce::File& file)
{
    return file.existsAsFile() && file.deleteFile();
}

void KickForgeDuckerAudioProcessor::setABSlot (bool slotB)
{
    if (slotB == activeSlotB)
        return;
    if (activeSlotB) slotBState = apvts.copyState();
    else             slotAState = apvts.copyState();

    activeSlotB = slotB;
    const auto& target = activeSlotB ? slotBState : slotAState;
    if (target.isValid())
        apvts.replaceState (target.createCopy());
}

void KickForgeDuckerAudioProcessor::copyAtoB()
{
    if (activeSlotB) slotAState = apvts.copyState();
    else             slotBState = apvts.copyState();
}

void KickForgeDuckerAudioProcessor::startMidiLearn (const juce::String& paramID)
{
    const juce::SpinLock::ScopedLockType lock (midiMapLock);
    midiLearnParamID = paramID;
}

void KickForgeDuckerAudioProcessor::cancelMidiLearn()
{
    const juce::SpinLock::ScopedLockType lock (midiMapLock);
    midiLearnParamID.clear();
}

void KickForgeDuckerAudioProcessor::clearMidiMapping (const juce::String& paramID)
{
    const juce::SpinLock::ScopedLockType lock (midiMapLock);
    for (auto it = ccToParam.begin(); it != ccToParam.end(); )
        it = (it->second == paramID) ? ccToParam.erase (it) : std::next (it);
}

juce::String KickForgeDuckerAudioProcessor::getMidiLearnTarget() const
{
    const juce::SpinLock::ScopedLockType lock (midiMapLock);
    return midiLearnParamID;
}

int KickForgeDuckerAudioProcessor::getMappedCC (const juce::String& paramID) const
{
    const juce::SpinLock::ScopedLockType lock (midiMapLock);
    for (const auto& [cc, id] : ccToParam)
        if (id == paramID)
            return cc;
    return -1;
}

void KickForgeDuckerAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (xml != nullptr)
    {
        xml->setAttribute ("presetName", currentPresetName);
        xml->setAttribute ("presetIndex", currentPresetIndex);
        xml->deleteAllChildElementsWithTagName ("MIDI_MAP");
        auto* midiXml = xml->createNewChildElement ("MIDI_MAP");
        const juce::SpinLock::ScopedLockType lock (midiMapLock);
        for (const auto& [cc, id] : ccToParam)
        {
            auto* m = midiXml->createNewChildElement ("MAP");
            m->setAttribute ("cc", cc);
            m->setAttribute ("param", id);
        }
        copyXmlToBinary (*xml, destData);
    }
}

void KickForgeDuckerAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
    {
        currentPresetName  = xml->getStringAttribute ("presetName", "Custom");
        currentPresetIndex = xml->getIntAttribute ("presetIndex", 0);
        // Projects saved by older versions can contain several maps, the last one is the newest
        juce::XmlElement* midiXml = nullptr;
        for (auto* child : xml->getChildWithTagNameIterator ("MIDI_MAP"))
            midiXml = child;
        if (midiXml != nullptr)
        {
            const juce::SpinLock::ScopedLockType lock (midiMapLock);
            ccToParam.clear();
            for (auto* m : midiXml->getChildIterator())
                ccToParam[m->getIntAttribute ("cc", -1)] = m->getStringAttribute ("param");
        }
        xml->deleteAllChildElementsWithTagName ("MIDI_MAP"); // must not become part of the parameter state
        apvts.replaceState (juce::ValueTree::fromXml (*xml));

        // A/B starts from the loaded project, not from whatever was there before
        slotAState  = apvts.copyState();
        slotBState  = apvts.copyState();
        activeSlotB = false;
    }
}

juce::AudioProcessorEditor* KickForgeDuckerAudioProcessor::createEditor()
{
    return new KickForgeDuckerAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KickForgeDuckerAudioProcessor();
}
