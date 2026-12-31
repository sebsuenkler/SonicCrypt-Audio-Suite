#include "PluginProcessor.h"
#include "PluginEditor.h"

KickForgeAudioProcessor::KickForgeAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Bass In", juce::AudioChannelSet::stereo(), false)
                          .withOutput ("Output",  juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "KICKFORGE_PARAMS", createParameterLayout()),
      factoryPresets (SonicCrypt::getKickForgeFactoryPresets())
{
    loadFactoryPreset (0);
    slotAState = apvts.copyState();
    slotBState = apvts.copyState();
}

KickForgeAudioProcessor::~KickForgeAudioProcessor()
{
    linkBus.clearChannel (lastPublishedChannel);
}

juce::AudioProcessorValueTreeState::ParameterLayout KickForgeAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    auto pid = [] (const char* id) { return juce::ParameterID { id, 1 }; };
    auto lbl = [] (const char* unit) { return juce::AudioParameterFloatAttributes().withLabel (unit); };

    // Layer 1: Sub / Body Core
    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        pid ("coreShape"), "Core Shape",
        juce::StringArray { "Pure Sine", "Warm Tri-Sine", "Analog Pulse", "Sat Sine" }, 1));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("pitchStartHz"), "Pitch Start", juce::NormalisableRange<float> (80.0f, 2500.0f, 1.0f, 0.35f), 820.0f, lbl ("Hz")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("pitchMidHz"), "Pitch Mid", juce::NormalisableRange<float> (50.0f, 500.0f, 0.5f, 0.45f), 145.0f, lbl ("Hz")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("subRootHz"), "Sub Root", juce::NormalisableRange<float> (28.0f, 110.0f, 0.05f, 0.6f), 49.0f, lbl ("Hz")));
    p.push_back (std::make_unique<juce::AudioParameterBool> (pid ("keytrack"), "MIDI Keytrack", false));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("pitchTime1Ms"), "Sweep Time 1", juce::NormalisableRange<float> (2.0f, 80.0f, 0.1f, 0.45f), 12.0f, lbl ("ms")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("pitchTime2Ms"), "Sweep Time 2", juce::NormalisableRange<float> (10.0f, 350.0f, 0.5f, 0.45f), 65.0f, lbl ("ms")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("pitchCurve"), "Pitch Curve", juce::NormalisableRange<float> (0.15f, 2.5f, 0.01f, 0.65f), 0.55f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("coreAttackMs"), "Core Attack", juce::NormalisableRange<float> (0.0f, 15.0f, 0.05f, 0.5f), 0.4f, lbl ("ms")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("coreHoldMs"), "Core Hold", juce::NormalisableRange<float> (0.0f, 250.0f, 0.5f, 0.5f), 28.0f, lbl ("ms")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("coreDecayMs"), "Core Decay", juce::NormalisableRange<float> (35.0f, 1500.0f, 1.0f, 0.45f), 310.0f, lbl ("ms")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("coreAmpCurve"), "Amp Curve", juce::NormalisableRange<float> (0.3f, 3.0f, 0.01f), 1.2f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("phaseStartDeg"), "Phase Lock", juce::NormalisableRange<float> (0.0f, 360.0f, 1.0f), 0.0f, lbl ("deg")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("coreLevel"), "Core Level", juce::NormalisableRange<float> (0.0f, 1.4f, 0.01f), 1.0f));
    p.push_back (std::make_unique<juce::AudioParameterBool> (pid ("coreSolo"), "Core Solo", false));
    p.push_back (std::make_unique<juce::AudioParameterBool> (pid ("coreMute"), "Core Mute", false));

    // Layer 2: Punch / Mid-Body
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("punchFreqHz"), "Punch Freq", juce::NormalisableRange<float> (70.0f, 480.0f, 1.0f, 0.5f), 155.0f, lbl ("Hz")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("punchSweepOct"), "Punch Sweep", juce::NormalisableRange<float> (0.0f, 2.0f, 0.01f), 0.7f, lbl ("oct")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("punchDecayMs"), "Punch Decay", juce::NormalisableRange<float> (12.0f, 260.0f, 0.5f, 0.5f), 75.0f, lbl ("ms")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("punchDrive"), "Punch Drive", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.50f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("punchLevel"), "Punch Level", juce::NormalisableRange<float> (0.0f, 1.2f, 0.01f), 0.55f));
    p.push_back (std::make_unique<juce::AudioParameterBool> (pid ("punchSolo"), "Punch Solo", false));
    p.push_back (std::make_unique<juce::AudioParameterBool> (pid ("punchMute"), "Punch Mute", false));

    // Layer 3: Click / Transient
    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        pid ("clickMode"), "Click Mode",
        juce::StringArray { "Crisp Impulse", "Filtered Noise", "Analog Rim", "Metallic FM", "Vinyl Snap", "Hard Techno Tick" }, 5));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("clickFreqHz"), "Click Freq", juce::NormalisableRange<float> (600.0f, 11000.0f, 10.0f, 0.4f), 3800.0f, lbl ("Hz")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("clickQ"), "Click Q", juce::NormalisableRange<float> (0.6f, 8.0f, 0.05f, 0.5f), 1.8f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("clickDecayMs"), "Click Decay", juce::NormalisableRange<float> (1.5f, 90.0f, 0.1f, 0.45f), 11.0f, lbl ("ms")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("clickLevel"), "Click Level", juce::NormalisableRange<float> (0.0f, 1.2f, 0.01f), 0.50f));
    p.push_back (std::make_unique<juce::AudioParameterBool> (pid ("clickSolo"), "Click Solo", false));
    p.push_back (std::make_unique<juce::AudioParameterBool> (pid ("clickMute"), "Click Mute", false));

    // Layer 4: Industrial Rumble
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("rumbleLevel"), "Rumble Level", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.58f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("rumbleCutoffHz"), "Rumble Cut", juce::NormalisableRange<float> (55.0f, 320.0f, 1.0f, 0.5f), 125.0f, lbl ("Hz")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("rumbleDecay"), "Rumble Decay", juce::NormalisableRange<float> (0.1f, 0.95f, 0.01f), 0.68f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("rumbleDrive"), "Rumble Drive", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.65f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("rumbleDuck"), "Rumble Duck", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.88f));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        pid ("rumbleSync"), "Rumble Sync",
        juce::StringArray { "Free", "1/16", "1/8", "1/16D" }, 1));
    p.push_back (std::make_unique<juce::AudioParameterBool> (pid ("rumbleSolo"), "Rumble Solo", false));
    p.push_back (std::make_unique<juce::AudioParameterBool> (pid ("rumbleMute"), "Rumble Mute", false));

    // Master 4x OS Drive, Tone & Output
    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        pid ("driveMode"), "Drive Mode",
        juce::StringArray { "Clean", "Tube Warmth", "Hard Clip", "Schranz", "Wavefold" }, 2));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("masterDrive"), "Master Drive", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.42f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("masterTone"), "Master Tone", juce::NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("masterClip"), "Master Clip", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.35f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("masterGainDb"), "Master Gain", juce::NormalisableRange<float> (-18.0f, 12.0f, 0.1f), 0.0f, lbl ("dB")));

    // KickLink Telemetry Channel + Optional Inline Bass Duck
    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        pid ("linkChannel"), "Link Channel",
        juce::StringArray { "CH 1", "CH 2", "CH 3", "CH 4", "CH 5", "CH 6", "CH 7", "CH 8" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterBool> (pid ("inlineDuckEnabled"), "Inline Bass Duck", false));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("inlineDuckDepthDb"), "Inline Duck Depth", juce::NormalisableRange<float> (0.0f, 36.0f, 0.5f), 18.0f, lbl ("dB")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("inlineDuckQ"), "Inline Duck Q", juce::NormalisableRange<float> (0.6f, 5.0f, 0.05f), 1.8f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("inlineDuckRelMs"), "Inline Duck Release", juce::NormalisableRange<float> (15.0f, 300.0f, 1.0f), 70.0f, lbl ("ms")));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        pid ("inlineDuckBbBlend"), "Inline BB Blend", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.15f));

    return { p.begin(), p.end() };
}

void KickForgeAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    setLatencySamples (engine.getLatencySamples());
    linkBus.attach();
}

void KickForgeAudioProcessor::releaseResources()
{
    linkBus.clearChannel (lastPublishedChannel);
    engine.reset();
}

bool KickForgeAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    const auto& in = layouts.getMainInputChannelSet();
    if (! in.isDisabled() && in != juce::AudioChannelSet::mono() && in != juce::AudioChannelSet::stereo())
        return false;
    return true;
}

SonicCrypt::KickForgeParams KickForgeAudioProcessor::readParams (double bpm) const noexcept
{
    auto val = [this] (const char* id) noexcept -> float
    {
        if (auto* p = apvts.getRawParameterValue (id))
            return p->load (std::memory_order_relaxed);
        return 0.0f;
    };

    SonicCrypt::KickForgeParams k {};
    k.coreShape     = static_cast<int> (std::lround (val ("coreShape")));
    k.pitchStartHz  = val ("pitchStartHz");
    k.pitchMidHz    = val ("pitchMidHz");
    k.subRootHz     = val ("subRootHz");
    k.keytrack      = val ("keytrack") > 0.5f;
    k.pitchTime1Ms  = val ("pitchTime1Ms");
    k.pitchTime2Ms  = val ("pitchTime2Ms");
    k.pitchCurve    = val ("pitchCurve");
    k.coreAttackMs  = val ("coreAttackMs");
    k.coreHoldMs    = val ("coreHoldMs");
    k.coreDecayMs   = val ("coreDecayMs");
    k.coreAmpCurve  = val ("coreAmpCurve");
    k.phaseStartDeg = val ("phaseStartDeg");
    k.coreLevel     = val ("coreLevel");
    k.coreSolo      = val ("coreSolo") > 0.5f;
    k.coreMute      = val ("coreMute") > 0.5f;

    k.punchFreqHz   = val ("punchFreqHz");
    k.punchSweepOct = val ("punchSweepOct");
    k.punchDecayMs  = val ("punchDecayMs");
    k.punchDrive    = val ("punchDrive");
    k.punchLevel    = val ("punchLevel");
    k.punchSolo     = val ("punchSolo") > 0.5f;
    k.punchMute     = val ("punchMute") > 0.5f;

    k.clickMode     = static_cast<int> (std::lround (val ("clickMode")));
    k.clickFreqHz   = val ("clickFreqHz");
    k.clickQ        = val ("clickQ");
    k.clickDecayMs  = val ("clickDecayMs");
    k.clickLevel    = val ("clickLevel");
    k.clickSolo     = val ("clickSolo") > 0.5f;
    k.clickMute     = val ("clickMute") > 0.5f;

    k.rumbleLevel    = val ("rumbleLevel");
    k.rumbleCutoffHz = val ("rumbleCutoffHz");
    k.rumbleDecay    = val ("rumbleDecay");
    k.rumbleDrive    = val ("rumbleDrive");
    k.rumbleDuck     = val ("rumbleDuck");
    k.rumbleSync     = static_cast<int> (std::lround (val ("rumbleSync")));
    k.rumbleSolo     = val ("rumbleSolo") > 0.5f;
    k.rumbleMute     = val ("rumbleMute") > 0.5f;

    k.driveMode     = static_cast<int> (std::lround (val ("driveMode")));
    k.masterDrive   = val ("masterDrive");
    k.masterTone    = val ("masterTone");
    k.masterClip    = val ("masterClip");
    k.masterGainDb  = val ("masterGainDb");

    k.linkChannel       = std::clamp (static_cast<int> (std::lround (val ("linkChannel"))), 0, 7);
    k.inlineDuckEnabled = val ("inlineDuckEnabled") > 0.5f;
    k.inlineDuckDepthDb = val ("inlineDuckDepthDb");
    k.inlineDuckQ       = val ("inlineDuckQ");
    k.inlineDuckRelMs   = val ("inlineDuckRelMs");
    k.inlineDuckBbBlend = val ("inlineDuckBbBlend");
    k.hostBpm           = bpm;
    return k;
}

void KickForgeAudioProcessor::handleMidiLearn (const juce::MidiBuffer& midi)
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

void KickForgeAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    handleMidiLearn (midiMessages);

    double bpm = 135.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto hostBpm = pos->getBpm())
                if (*hostBpm >= 40.0 && *hostBpm <= 260.0)
                    bpm = *hostBpm;

    auto params = readParams (bpm);
    // Only run Inline Bass Ducking when the host actually has an enabled Audio Input bus
    const bool hasAudioIn = (getTotalNumInputChannels() > 0
                             && getBusCount (true) > 0
                             && getBus (true, 0) != nullptr
                             && getBus (true, 0)->isEnabled());
    if (! hasAudioIn)
        params.inlineDuckEnabled = false;
    else if (params.inlineDuckEnabled && getMainBusNumInputChannels() == 1 && buffer.getNumChannels() > 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, buffer.getNumSamples()); // mono bass into a stereo output: both sides

    if (params.linkChannel != lastPublishedChannel)
    {
        linkBus.clearChannel (lastPublishedChannel);
        lastPublishedChannel = params.linkChannel;
    }

    const bool manualTrig = pendingAudition.exchange (false, std::memory_order_acq_rel);
    const int numSamples = buffer.getNumSamples();
    const int maxChunk   = engine.getMaxBlockSize();
    if (numSamples <= maxChunk)
    {
        engine.processBlock (buffer, midiMessages, params, &linkBus, manualTrig);
    }
    else
    {
        // Some hosts send more samples than announced: split those blocks
        for (int start = 0; start < numSamples; start += maxChunk)
        {
            const int len = std::min (maxChunk, numSamples - start);
            juce::AudioBuffer<float> chunk (buffer.getArrayOfWritePointers(), buffer.getNumChannels(), start, len);
            chunkMidi.clear();
            chunkMidi.addEvents (midiMessages, start, len, -start);
            engine.processBlock (chunk, chunkMidi, params, &linkBus, manualTrig && start == 0);
        }
    }

    const auto& tel = engine.getTelemetry();
    uiCoreFreqHz.store  (tel.coreFreqHz,  std::memory_order_relaxed);
    uiSubFreqHz.store   (tel.subFreqHz,   std::memory_order_relaxed);
    uiClickFreqHz.store (tel.clickFreqHz, std::memory_order_relaxed);
    uiCoreEnv.store     (tel.coreEnv,     std::memory_order_relaxed);
    uiTotalEnv.store    (tel.totalEnv,    std::memory_order_relaxed);
    uiOutPeak.store     (tel.kickPeak,    std::memory_order_relaxed);
    uiInlineGrDb.store  (engine.getInlineDuckTelemetry().totalGrDb, std::memory_order_relaxed);
    uiLinkChannel.store (params.linkChannel, std::memory_order_relaxed);
    uiVoiceActive.store (tel.active != 0, std::memory_order_relaxed);

    if (const juce::SpinLock::ScopedTryLockType lock (displayLock); lock.isLocked())
    {
        waveCopy  = engine.getWaveDisplay();
        pitchCopy = engine.getPitchDisplay();
    }
}

KickForgeAudioProcessor::UiSnapshot KickForgeAudioProcessor::getUiSnapshot() const noexcept
{
    UiSnapshot s;
    s.coreFreqHz   = uiCoreFreqHz.load (std::memory_order_relaxed);
    s.subFreqHz    = uiSubFreqHz.load (std::memory_order_relaxed);
    s.clickFreqHz  = uiClickFreqHz.load (std::memory_order_relaxed);
    s.coreEnv      = uiCoreEnv.load (std::memory_order_relaxed);
    s.totalEnv     = uiTotalEnv.load (std::memory_order_relaxed);
    s.outputPeak   = uiOutPeak.load (std::memory_order_relaxed);
    s.inlineGrDb   = uiInlineGrDb.load (std::memory_order_relaxed);
    s.linkAttached = linkBus.isAttached();
    s.linkChannel  = uiLinkChannel.load (std::memory_order_relaxed);
    s.voiceActive  = uiVoiceActive.load (std::memory_order_relaxed);
    return s;
}

void KickForgeAudioProcessor::getWaveDisplay (std::array<float, SonicCrypt::KickForgeEngine::kWaveCaptureLen>& dst) const noexcept
{
    const juce::SpinLock::ScopedLockType lock (displayLock);
    dst = waveCopy;
}

void KickForgeAudioProcessor::getPitchDisplay (std::array<float, SonicCrypt::KickForgeEngine::kPitchCaptureLen>& dst) const noexcept
{
    const juce::SpinLock::ScopedLockType lock (displayLock);
    dst = pitchCopy;
}

int KickForgeAudioProcessor::getNumPrograms()
{
    return static_cast<int> (factoryPresets.size());
}

void KickForgeAudioProcessor::setCurrentProgram (int index)
{
    loadFactoryPreset (index);
}

const juce::String KickForgeAudioProcessor::getProgramName (int index)
{
    if (index >= 0 && index < static_cast<int> (factoryPresets.size()))
        return factoryPresets[static_cast<size_t> (index)].name;
    return {};
}

void KickForgeAudioProcessor::loadFactoryPreset (int index)
{
    if (index < 0 || index >= static_cast<int> (factoryPresets.size()))
        return;

    // Reset all parameters to default first, then apply preset overrides
    for (auto* param : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            if (rp->paramID != "linkChannel" && ! rp->paramID.startsWith ("inlineDuck")) // Preserve the user's routing!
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

void KickForgeAudioProcessor::randomizeKick (KickRandomMode mode)
{
    auto& rng = juce::Random::getSystemRandom();
    auto rFloat = [&rng] (float lo, float hi) noexcept { return lo + rng.nextFloat() * (hi - lo); };
    auto setP = [this] (const char* id, float plainVal)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (plainVal));
    };

    const bool techno = (mode == KickRandomMode::HardTechnoRumble);
    const bool psy    = (mode == KickRandomMode::CleanPsyClub);

    if (mode != KickRandomMode::ClickAndPunchOnly)
    {
        // Musical sub root tuned to common club keys (D1=36.7 Hz .. B1=61.7 Hz)
        static constexpr float kClubRoots[] = { 36.71f, 38.89f, 41.20f, 43.65f, 46.25f, 49.00f, 51.91f, 55.00f, 58.27f };
        const float rootHz = kClubRoots[rng.nextInt (static_cast<int> (std::size (kClubRoots)))];

        setP ("coreShape",     static_cast<float> (psy ? rng.nextInt (2) : rng.nextInt (4)));
        setP ("subRootHz",     rootHz);
        setP ("pitchStartHz",  psy ? rFloat (950.0f, 1950.0f) : rFloat (360.0f, 1650.0f));
        setP ("pitchMidHz",    rFloat (std::max (rootHz * 1.8f, 95.0f), techno ? 240.0f : 195.0f));
        setP ("pitchTime1Ms",  psy ? rFloat (5.0f, 11.0f)  : rFloat (7.0f, 22.0f));
        setP ("pitchTime2Ms",  psy ? rFloat (24.0f, 52.0f) : rFloat (35.0f, 95.0f));
        setP ("pitchCurve",    rFloat (0.35f, 0.95f));
        setP ("coreAttackMs",  rFloat (0.2f, 1.5f));
        setP ("coreHoldMs",    psy ? rFloat (8.0f, 24.0f)  : rFloat (14.0f, 48.0f));
        setP ("coreDecayMs",   psy ? rFloat (135.0f, 220.0f) : rFloat (185.0f, 420.0f));
        setP ("coreAmpCurve",  rFloat (0.85f, 1.65f));
        setP ("phaseStartDeg", rng.nextBool() ? 0.0f : rFloat (0.0f, 180.0f));
        setP ("coreLevel",     rFloat (0.88f, 1.15f));
        setP ("coreSolo",      0.0f);
        setP ("coreMute",      0.0f);

        // Rumble layer (strong in Hard Techno, off in Clean Psy, optional in Full)
        const bool wantRumble = techno || (! psy && rng.nextFloat() < 0.45f);
        setP ("rumbleLevel",    wantRumble ? rFloat (0.28f, techno ? 0.72f : 0.55f) : 0.0f);
        setP ("rumbleCutoffHz", rFloat (85.0f, 165.0f));
        setP ("rumbleDecay",    rFloat (0.45f, 0.80f));
        setP ("rumbleDrive",    rFloat (0.30f, 0.85f));
        setP ("rumbleDuck",     rFloat (0.78f, 0.96f));
        setP ("rumbleSync",     static_cast<float> (1 + rng.nextInt (3)));
        setP ("rumbleSolo",     0.0f);
        setP ("rumbleMute",     0.0f);

        // Master 4x OS Drive & Clipper
        setP ("driveMode",   static_cast<float> (psy ? rng.nextInt (2) : (techno ? (1 + rng.nextInt (4)) : rng.nextInt (5))));
        setP ("masterDrive", psy ? rFloat (0.08f, 0.28f) : (techno ? rFloat (0.38f, 0.82f) : rFloat (0.15f, 0.65f)));
        setP ("masterTone",  rFloat (-0.25f, 0.30f));
        setP ("masterClip",  psy ? rFloat (0.15f, 0.35f) : rFloat (0.22f, 0.65f));
        setP ("masterGainDb", 0.0f);
    }

    // Layer 2: Punch & Layer 3: Click
    setP ("punchFreqHz",   rFloat (110.0f, 240.0f));
    setP ("punchSweepOct", rFloat (0.25f, 1.45f));
    setP ("punchDecayMs",  rFloat (32.0f, 115.0f));
    setP ("punchDrive",    rFloat (0.15f, techno ? 0.90f : 0.65f));
    setP ("punchLevel",    psy ? rFloat (0.12f, 0.42f) : rFloat (0.30f, 0.78f));
    setP ("punchSolo",     0.0f);
    setP ("punchMute",     0.0f);

    setP ("clickMode",    static_cast<float> (rng.nextInt (6)));
    setP ("clickFreqHz",  rFloat (1600.0f, 6800.0f));
    setP ("clickQ",       rFloat (0.9f, 3.8f));
    setP ("clickDecayMs", rFloat (4.0f, 24.0f));
    setP ("clickLevel",   rFloat (0.25f, 0.72f));
    setP ("clickSolo",    0.0f);
    setP ("clickMute",    0.0f);

    ++randomRollCount;
    const juce::String prefix = techno ? "Random Techno #"
                              : psy    ? "Random Psy #"
                              : (mode == KickRandomMode::ClickAndPunchOnly) ? "Random Snap #"
                                                                            : "Random Kick #";
    currentPresetName = prefix + juce::String (randomRollCount);
    triggerAudition();
}

juce::File KickForgeAudioProcessor::getUserPresetsDirectory() const
{
    auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("SonicCrypt")
                   .getChildFile ("KickForge")
                   .getChildFile ("Presets");
    dir.createDirectory();
    return dir;
}

bool KickForgeAudioProcessor::saveUserPreset (const juce::String& name, const juce::String& category)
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

    auto file = getUserPresetsDirectory().getChildFile (safe + ".sckf");
    if (xml->writeTo (file))
    {
        currentPresetName = name.trim();
        return true;
    }
    return false;
}

bool KickForgeAudioProcessor::loadUserPreset (const juce::File& file)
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

bool KickForgeAudioProcessor::deleteUserPreset (const juce::File& file)
{
    return file.existsAsFile() && file.deleteFile();
}

void KickForgeAudioProcessor::setABSlot (bool slotB)
{
    if (slotB == activeSlotB)
        return;
    if (activeSlotB)
        slotBState = apvts.copyState();
    else
        slotAState = apvts.copyState();

    activeSlotB = slotB;
    const auto& target = activeSlotB ? slotBState : slotAState;
    if (target.isValid())
        apvts.replaceState (target.createCopy());
}

void KickForgeAudioProcessor::copyAtoB()
{
    if (activeSlotB)
        slotAState = apvts.copyState();
    else
        slotBState = apvts.copyState();
}

void KickForgeAudioProcessor::startMidiLearn (const juce::String& paramID)
{
    const juce::SpinLock::ScopedLockType lock (midiMapLock);
    midiLearnParamID = paramID;
}

void KickForgeAudioProcessor::cancelMidiLearn()
{
    const juce::SpinLock::ScopedLockType lock (midiMapLock);
    midiLearnParamID.clear();
}

void KickForgeAudioProcessor::clearMidiMapping (const juce::String& paramID)
{
    const juce::SpinLock::ScopedLockType lock (midiMapLock);
    for (auto it = ccToParam.begin(); it != ccToParam.end(); )
        it = (it->second == paramID) ? ccToParam.erase (it) : std::next (it);
}

juce::String KickForgeAudioProcessor::getMidiLearnTarget() const
{
    const juce::SpinLock::ScopedLockType lock (midiMapLock);
    return midiLearnParamID;
}

int KickForgeAudioProcessor::getMappedCC (const juce::String& paramID) const
{
    const juce::SpinLock::ScopedLockType lock (midiMapLock);
    for (const auto& [cc, id] : ccToParam)
        if (id == paramID)
            return cc;
    return -1;
}

void KickForgeAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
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

void KickForgeAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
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

juce::AudioProcessorEditor* KickForgeAudioProcessor::createEditor()
{
    return new KickForgeAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KickForgeAudioProcessor();
}
