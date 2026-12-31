#include "PluginProcessor.h"
#include "PluginEditor.h"

OverpressureAudioProcessor::OverpressureAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "OVERPRESSURE_STATE", createParameterLayout())
{
    for (auto& slot : ccMap) slot.store (nullptr, std::memory_order_relaxed);
    for (auto& bp : bandPeaks) bp.store (0.0f, std::memory_order_relaxed);

    // Cache atomic pointers once
    pInGain    = apvts.getRawParameterValue ("in_gain");
    pOutGain   = apvts.getRawParameterValue ("out_gain");
    pGlobalMix = apvts.getRawParameterValue ("global_mix");
    pAutoGain  = apvts.getRawParameterValue ("auto_gain");
    pOs8x      = apvts.getRawParameterValue ("os_8x");
    pX1        = apvts.getRawParameterValue ("xover1");
    pX2        = apvts.getRawParameterValue ("xover2");
    pX3        = apvts.getRawParameterValue ("xover3");

    for (int b = 0; b < Overpressure::kNumBands; ++b)
    {
        const auto pre = "b" + juce::String (b) + "_";
        auto& bp = pBands[static_cast<size_t> (b)];
        bp.algo   = apvts.getRawParameterValue (pre + "algo");
        bp.drive  = apvts.getRawParameterValue (pre + "drive");
        bp.crush  = apvts.getRawParameterValue (pre + "crush");
        bp.tone   = apvts.getRawParameterValue (pre + "tone");
        bp.mix    = apvts.getRawParameterValue (pre + "mix");
        bp.gain   = apvts.getRawParameterValue (pre + "gain");
        bp.width  = apvts.getRawParameterValue (pre + "width");
        bp.bypass = apvts.getRawParameterValue (pre + "bypass");
        bp.solo   = apvts.getRawParameterValue (pre + "solo");
        bp.mute   = apvts.getRawParameterValue (pre + "mute");
    }

    pExcOn    = apvts.getRawParameterValue ("exc_on");
    pExcPre   = apvts.getRawParameterValue ("exc_pre");
    pExcDrive = apvts.getRawParameterValue ("exc_drive");
    pExcFreq  = apvts.getRawParameterValue ("exc_freq");
    pExcMix   = apvts.getRawParameterValue ("exc_mix");

    pEqOn    = apvts.getRawParameterValue ("eq_on");
    pEqHpf   = apvts.getRawParameterValue ("eq_hpf");
    pEqLow   = apvts.getRawParameterValue ("eq_low");
    pEqLoMid = apvts.getRawParameterValue ("eq_lomid");
    pEqMid   = apvts.getRawParameterValue ("eq_mid");
    pEqHiMid = apvts.getRawParameterValue ("eq_himid");
    pEqHigh  = apvts.getRawParameterValue ("eq_high");

    pTrOn  = apvts.getRawParameterValue ("tr_on");
    pTrAtt = apvts.getRawParameterValue ("tr_attack");
    pTrSus = apvts.getRawParameterValue ("tr_sustain");

    pCompOn  = apvts.getRawParameterValue ("comp_on");
    pCompThr = apvts.getRawParameterValue ("comp_thresh");
    pCompRat = apvts.getRawParameterValue ("comp_ratio");
    pCompAtt = apvts.getRawParameterValue ("comp_att");
    pCompRel = apvts.getRawParameterValue ("comp_rel");
    pCompMix = apvts.getRawParameterValue ("comp_mix");

    pClipOn   = apvts.getRawParameterValue ("clip_on");
    pClipDrv  = apvts.getRawParameterValue ("clip_drive");
    pClipHard = apvts.getRawParameterValue ("clip_hard");
    pLimOn    = apvts.getRawParameterValue ("lim_on");
    pLimCeil  = apvts.getRawParameterValue ("lim_ceil");

    loadFactoryPreset (0);
    slotAState = apvts.copyState();
    slotBState = apvts.copyState();
}

juce::AudioProcessorValueTreeState::ParameterLayout OverpressureAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    using APF = juce::AudioParameterFloat;
    using APB = juce::AudioParameterBool;
    using APC = juce::AudioParameterChoice;
    using NR  = juce::NormalisableRange<float>;

    params.push_back (std::make_unique<APF> ("in_gain",    "Input Gain",   NR (-24.0f, 24.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<APF> ("out_gain",   "Output Gain",  NR (-24.0f, 24.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<APF> ("global_mix", "Global Mix",   NR (0.0f, 1.0f, 0.005f), 1.0f));
    params.push_back (std::make_unique<APB> ("auto_gain",  "Auto Gain",    true));
    params.push_back (std::make_unique<APB> ("os_8x",      "8x HQ OS",     false));

    params.push_back (std::make_unique<APF> ("xover1", "Low / Low-Mid Hz",  NR (40.0f,  400.0f,  1.0f, 0.45f), 120.0f));
    params.push_back (std::make_unique<APF> ("xover2", "Low-Mid / Mid Hz",  NR (200.0f, 2500.0f, 1.0f, 0.45f), 650.0f));
    params.push_back (std::make_unique<APF> ("xover3", "Mid / High Hz",     NR (1200.0f,12000.0f,1.0f, 0.45f), 3500.0f));

    const auto& algos = Overpressure::getAlgoNames();
    static constexpr int   kDefAlgos[4]  = { Overpressure::kAnalogTape, Overpressure::kSoftSaturate, Overpressure::kTubeTriode, Overpressure::kHarmonicExciter };
    static constexpr float kDefWidth[4]  = { 0.0f, 1.0f, 1.0f, 1.15f };
    for (int b = 0; b < Overpressure::kNumBands; ++b)
    {
        const auto pre = "b" + juce::String (b) + "_";
        const auto lbl = juce::String (Overpressure::getBandName (b)) + " ";
        params.push_back (std::make_unique<APC> (pre + "algo",   lbl + "Algorithm", algos, kDefAlgos[b]));
        params.push_back (std::make_unique<APF> (pre + "drive",  lbl + "Drive",     NR (0.0f, 1.0f, 0.005f), 0.30f));
        params.push_back (std::make_unique<APF> (pre + "crush",  lbl + "Crush",     NR (0.0f, 1.0f, 0.005f), 0.20f));
        params.push_back (std::make_unique<APF> (pre + "tone",   lbl + "Tone",      NR (-1.0f, 1.0f, 0.01f), 0.0f));
        params.push_back (std::make_unique<APF> (pre + "mix",    lbl + "Mix",       NR (0.0f, 1.0f, 0.005f), 0.65f));
        params.push_back (std::make_unique<APF> (pre + "gain",   lbl + "Gain",      NR (-18.0f, 18.0f, 0.1f), 0.0f));
        params.push_back (std::make_unique<APF> (pre + "width",  lbl + "Width",     NR (0.0f, 2.0f, 0.01f), kDefWidth[b]));
        params.push_back (std::make_unique<APB> (pre + "bypass", lbl + "Bypass",    false));
        params.push_back (std::make_unique<APB> (pre + "solo",   lbl + "Solo",      false));
        params.push_back (std::make_unique<APB> (pre + "mute",   lbl + "Mute",      false));
    }

    // Rack 1: Harmonic Exciter
    params.push_back (std::make_unique<APB> ("exc_on",    "Exciter On",    false));
    params.push_back (std::make_unique<APB> ("exc_pre",   "Exciter Pre",   true));
    params.push_back (std::make_unique<APF> ("exc_drive", "Exciter Drive", NR (0.0f, 1.0f, 0.005f), 0.35f));
    params.push_back (std::make_unique<APF> ("exc_freq",  "Exciter Freq",  NR (800.0f, 10000.0f, 10.0f, 0.45f), 2800.0f));
    params.push_back (std::make_unique<APF> ("exc_mix",   "Exciter Mix",   NR (0.0f, 1.0f, 0.005f), 0.35f));

    // Rack 2: 6-Band EQ
    params.push_back (std::make_unique<APB> ("eq_on",    "EQ On",        false));
    params.push_back (std::make_unique<APF> ("eq_hpf",   "EQ Sub HPF",   NR (20.0f, 160.0f, 1.0f, 0.5f), 28.0f));
    params.push_back (std::make_unique<APF> ("eq_low",   "EQ Low",       NR (-12.0f, 12.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<APF> ("eq_lomid", "EQ Low-Mid",   NR (-12.0f, 12.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<APF> ("eq_mid",   "EQ Mid",       NR (-12.0f, 12.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<APF> ("eq_himid", "EQ High-Mid",  NR (-12.0f, 12.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<APF> ("eq_high",  "EQ High",      NR (-12.0f, 12.0f, 0.1f), 0.0f));

    // Rack 3: Transient Shaper
    params.push_back (std::make_unique<APB> ("tr_on",      "Transient On",      false));
    params.push_back (std::make_unique<APF> ("tr_attack",  "Transient Attack",  NR (-1.0f, 1.0f, 0.01f), 0.0f));
    params.push_back (std::make_unique<APF> ("tr_sustain", "Transient Sustain", NR (-1.0f, 1.0f, 0.01f), 0.0f));

    // Rack 4: Glue Compressor
    params.push_back (std::make_unique<APB> ("comp_on",     "Glue Comp On",      false));
    params.push_back (std::make_unique<APF> ("comp_thresh", "Comp Threshold",    NR (-36.0f, 0.0f, 0.2f), -14.0f));
    params.push_back (std::make_unique<APF> ("comp_ratio",  "Comp Ratio",        NR (1.5f, 12.0f, 0.1f, 0.6f), 4.0f));
    params.push_back (std::make_unique<APF> ("comp_att",    "Comp Attack ms",    NR (0.5f, 50.0f, 0.1f, 0.5f), 10.0f));
    params.push_back (std::make_unique<APF> ("comp_rel",    "Comp Release ms",   NR (15.0f, 400.0f, 1.0f, 0.5f), 90.0f));
    params.push_back (std::make_unique<APF> ("comp_mix",    "Comp Mix",          NR (0.0f, 1.0f, 0.005f), 0.75f));

    // Rack 5: Clipper & Safety Limiter
    params.push_back (std::make_unique<APB> ("clip_on",    "Clipper On",     true));
    params.push_back (std::make_unique<APF> ("clip_drive", "Clipper Drive",  NR (0.0f, 18.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<APB> ("clip_hard",  "Hard Clip",      false));
    params.push_back (std::make_unique<APB> ("lim_on",     "Limiter On",     true));
    params.push_back (std::make_unique<APF> ("lim_ceil",   "Limiter Ceil",   NR (-12.0f, 0.0f, 0.1f), -0.3f));

    return { params.begin(), params.end() };
}

bool OverpressureAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto mainIn  = layouts.getMainInputChannelSet();
    const auto mainOut = layouts.getMainOutputChannelSet();
    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;
    return mainIn == mainOut;
}

void OverpressureAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    const bool use8x = pOs8x && pOs8x->load (std::memory_order_relaxed) > 0.5f;
    lastReportedLatency = engine.getLatencySamples (use8x);
    setLatencySamples (lastReportedLatency);
}

void OverpressureAudioProcessor::readEngineParams (Overpressure::EngineParams& out) const noexcept
{
    out.inputGainDb  = pInGain->load (std::memory_order_relaxed);
    out.outputGainDb = pOutGain->load (std::memory_order_relaxed);
    out.globalMix    = pGlobalMix->load (std::memory_order_relaxed);
    out.autoGainOn   = pAutoGain->load (std::memory_order_relaxed) > 0.5f;
    out.os8xHQ       = pOs8x->load (std::memory_order_relaxed) > 0.5f;
    out.xover1Hz     = pX1->load (std::memory_order_relaxed);
    out.xover2Hz     = pX2->load (std::memory_order_relaxed);
    out.xover3Hz     = pX3->load (std::memory_order_relaxed);

    for (int b = 0; b < Overpressure::kNumBands; ++b)
    {
        const auto& src = pBands[static_cast<size_t> (b)];
        auto& dst = out.bands[static_cast<size_t> (b)];
        dst.algo   = static_cast<int> (std::lround (src.algo->load (std::memory_order_relaxed)));
        dst.drive  = src.drive->load (std::memory_order_relaxed);
        dst.crush  = src.crush->load (std::memory_order_relaxed);
        dst.tone   = src.tone->load (std::memory_order_relaxed);
        dst.mix    = src.mix->load (std::memory_order_relaxed);
        dst.gainDb = src.gain->load (std::memory_order_relaxed);
        dst.width  = src.width->load (std::memory_order_relaxed);
        dst.bypass = src.bypass->load (std::memory_order_relaxed) > 0.5f;
        dst.solo   = src.solo->load (std::memory_order_relaxed) > 0.5f;
        dst.mute   = src.mute->load (std::memory_order_relaxed) > 0.5f;
    }

    auto& r = out.rack;
    r.excOn    = pExcOn->load (std::memory_order_relaxed) > 0.5f;
    r.excPre   = pExcPre->load (std::memory_order_relaxed) > 0.5f;
    r.excDrive = pExcDrive->load (std::memory_order_relaxed);
    r.excFreq  = pExcFreq->load (std::memory_order_relaxed);
    r.excMix   = pExcMix->load (std::memory_order_relaxed);

    r.eqOn      = pEqOn->load (std::memory_order_relaxed) > 0.5f;
    r.eqHpfHz   = pEqHpf->load (std::memory_order_relaxed);
    r.eqLowDb   = pEqLow->load (std::memory_order_relaxed);
    r.eqLoMidDb = pEqLoMid->load (std::memory_order_relaxed);
    r.eqMidDb   = pEqMid->load (std::memory_order_relaxed);
    r.eqHiMidDb = pEqHiMid->load (std::memory_order_relaxed);
    r.eqHighDb  = pEqHigh->load (std::memory_order_relaxed);

    r.trOn      = pTrOn->load (std::memory_order_relaxed) > 0.5f;
    r.trAttack  = pTrAtt->load (std::memory_order_relaxed);
    r.trSustain = pTrSus->load (std::memory_order_relaxed);

    r.compOn       = pCompOn->load (std::memory_order_relaxed) > 0.5f;
    r.compThreshDb = pCompThr->load (std::memory_order_relaxed);
    r.compRatio    = pCompRat->load (std::memory_order_relaxed);
    r.compAttackMs = pCompAtt->load (std::memory_order_relaxed);
    r.compRelMs    = pCompRel->load (std::memory_order_relaxed);
    r.compMix      = pCompMix->load (std::memory_order_relaxed);

    r.clipOn      = pClipOn->load (std::memory_order_relaxed) > 0.5f;
    r.clipDriveDb = pClipDrv->load (std::memory_order_relaxed);
    r.clipHard    = pClipHard->load (std::memory_order_relaxed) > 0.5f;
    r.limOn       = pLimOn->load (std::memory_order_relaxed) > 0.5f;
    r.limCeilDb   = pLimCeil->load (std::memory_order_relaxed);
}

void OverpressureAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    // Handle MIDI CC Learn cleanly on audio thread
    for (const auto meta : midiMessages)
    {
        const auto msg = meta.getMessage();
        if (msg.isController())
        {
            const int cc = juce::jlimit (0, 127, msg.getControllerNumber());
            const float norm = static_cast<float> (msg.getControllerValue()) / 127.0f;
            if (auto* target = learningParam.exchange (nullptr, std::memory_order_acq_rel))
                ccMap[static_cast<size_t> (cc)].store (target, std::memory_order_release);
            if (auto* mapped = ccMap[static_cast<size_t> (cc)].load (std::memory_order_acquire))
                mapped->setValueNotifyingHost (norm);
        }
    }

    const int numCh = buffer.getNumChannels();
    const int N     = buffer.getNumSamples();
    if (numCh <= 0 || N <= 0) return;

    float iPkL = 0.0f, iPkR = 0.0f;
    {
        const float* rL = buffer.getReadPointer (0);
        const float* rR = numCh > 1 ? buffer.getReadPointer (1) : rL;
        for (int n = 0; n < N; ++n)
        {
            iPkL = std::max (iPkL, std::abs (rL[n]));
            iPkR = std::max (iPkR, std::abs (rR[n]));
        }
    }
    inPeakL.store (iPkL, std::memory_order_relaxed);
    inPeakR.store (iPkR, std::memory_order_relaxed);

    Overpressure::EngineParams ep;
    readEngineParams (ep);

    const int lat = engine.getLatencySamples (ep.os8xHQ);
    if (lat != lastReportedLatency)
    {
        lastReportedLatency = lat;
        setLatencySamples (lat);
    }

    // Some hosts send more samples than announced: split those blocks
    const int maxChunk = engine.getMaxBlockSize();
    for (int start = 0; start < N; start += maxChunk)
    {
        juce::AudioBuffer<float> chunk (buffer.getArrayOfWritePointers(), std::min (2, numCh), start, std::min (maxChunk, N - start));
        engine.process (chunk, ep);
    }

    float oPkL = 0.0f, oPkR = 0.0f;
    const float* oL = buffer.getReadPointer (0);
    const float* oR = numCh > 1 ? buffer.getReadPointer (1) : oL;
    int w = fftWriteIdx.load (std::memory_order_relaxed);
    for (int n = 0; n < N; ++n)
    {
        const float l = oL[n], r = oR[n];
        oPkL = std::max (oPkL, std::abs (l));
        oPkR = std::max (oPkR, std::abs (r));
        fftRing[static_cast<size_t> (w)] = 0.5f * (l + r);
        w = (w + 1) & (kFftSize - 1);
    }
    fftWriteIdx.store (w, std::memory_order_relaxed);
    outPeakL.store (oPkL, std::memory_order_relaxed);
    outPeakR.store (oPkR, std::memory_order_relaxed);
    autoGainDb.store (engine.getAutoGainDb(), std::memory_order_relaxed);
    compGrDb.store   (engine.getCompGrDb(),   std::memory_order_relaxed);
    limGrDb.store    (engine.getLimGrDb(),    std::memory_order_relaxed);
    for (int b = 0; b < Overpressure::kNumBands; ++b)
        bandPeaks[static_cast<size_t> (b)].store (engine.getBandPeak (b), std::memory_order_relaxed);
}

void OverpressureAudioProcessor::setParamPlain (const juce::String& pid, float plainVal)
{
    if (auto* p = apvts.getParameter (pid))
        p->setValueNotifyingHost (p->convertTo0to1 (plainVal));
}

void OverpressureAudioProcessor::loadFactoryPreset (int idx)
{
    const auto& table = Overpressure::getFactoryPresets();
    if (table.empty()) return;
    const int safeIdx = ((idx % static_cast<int> (table.size())) + static_cast<int> (table.size())) % static_cast<int> (table.size());
    const auto& pr = table[static_cast<size_t> (safeIdx)];

    // Everything the preset does not define goes back to its default (the quality setting stays)
    for (auto* param : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            if (rp->paramID != "os_8x")
                rp->setValueNotifyingHost (rp->getDefaultValue());

    setParamPlain ("in_gain", 0.0f);
    setParamPlain ("out_gain", 0.0f);
    setParamPlain ("global_mix", 1.0f);
    setParamPlain ("auto_gain", 1.0f);
    setParamPlain ("xover1", pr.x1);
    setParamPlain ("xover2", pr.x2);
    setParamPlain ("xover3", pr.x3);

    for (int b = 0; b < Overpressure::kNumBands; ++b)
    {
        const auto pre = "b" + juce::String (b) + "_";
        setParamPlain (pre + "algo",   static_cast<float> (pr.algo[b]));
        setParamPlain (pre + "drive",  pr.drive[b]);
        setParamPlain (pre + "crush",  pr.crush[b]);
        setParamPlain (pre + "tone",   pr.tone[b]);
        setParamPlain (pre + "mix",    pr.mix[b]);
        setParamPlain (pre + "gain",   pr.gainDb[b]);
        setParamPlain (pre + "width",  pr.width[b]);
        setParamPlain (pre + "bypass", 0.0f);
        setParamPlain (pre + "solo",   0.0f);
        setParamPlain (pre + "mute",   0.0f);
    }

    setParamPlain ("exc_on",      pr.excOn  ? 1.0f : 0.0f);
    setParamPlain ("eq_on",       pr.eqOn   ? 1.0f : 0.0f);
    setParamPlain ("tr_on",       pr.trOn   ? 1.0f : 0.0f);
    setParamPlain ("tr_attack",   pr.trAttack);
    setParamPlain ("tr_sustain",  pr.trSustain);
    setParamPlain ("comp_on",     pr.compOn ? 1.0f : 0.0f);
    setParamPlain ("comp_thresh", pr.compThresh);
    setParamPlain ("clip_on",     pr.clipOn ? 1.0f : 0.0f);
    setParamPlain ("clip_drive",  pr.clipDrive);
    setParamPlain ("lim_on",      pr.limOn  ? 1.0f : 0.0f);

    const juce::ScopedLock sl (metaLock);
    currentFactoryIdx     = safeIdx;
    currentPresetName     = pr.name;
    currentPresetCategory = pr.category;
}

void OverpressureAudioProcessor::stepPreset (int delta)
{
    loadFactoryPreset (currentFactoryIdx + delta);
}

void OverpressureAudioProcessor::randomizeParameters (RandomMode mode)
{
    auto& rng = juce::Random::getSystemRandom();
    auto rFloat = [&rng] (float lo, float hi) noexcept { return lo + rng.nextFloat() * (hi - lo); };
    const bool extreme = (mode == RandomMode::ExtremeChaos);

    if (mode != RandomMode::RackOnly)
    {
        // Ordered 4-band crossover frequencies
        const float x1 = rFloat (60.0f, 220.0f);
        const float x2 = rFloat (std::max (x1 * 1.9f, 340.0f), 1550.0f);
        const float x3 = rFloat (std::max (x2 * 1.8f, 2200.0f), 7400.0f);
        setParamPlain ("xover1", x1);
        setParamPlain ("xover2", x2);
        setParamPlain ("xover3", x3);

        // Pick 4 distinct distortion algorithms so every frequency band gets its own unexpected flavor
        std::vector<int> pool;
        if (extreme)
        {
            pool = {
                Overpressure::kIndustrialBurn, Overpressure::kSchranzGrind, Overpressure::kWavefolder,
                Overpressure::kSineFold, Overpressure::kRectifyOctave, Overpressure::kPhaseDistort,
                Overpressure::kBrokenAmp, Overpressure::kChaosShaper, Overpressure::kBitcrusher,
                Overpressure::kRateCrush, Overpressure::kTransistorFuzz, Overpressure::kScreamingOD
            };
        }
        else
        {
            pool.resize (Overpressure::kNumAlgos);
            for (int i = 0; i < Overpressure::kNumAlgos; ++i)
                pool[static_cast<size_t> (i)] = i;
        }

        // Fisher-Yates partial shuffle for 4 unique algorithms
        for (int b = 0; b < Overpressure::kNumBands; ++b)
        {
            const int swapIdx = b + rng.nextInt (static_cast<int> (pool.size()) - b);
            std::swap (pool[static_cast<size_t> (b)], pool[static_cast<size_t> (swapIdx)]);
        }

        for (int b = 0; b < Overpressure::kNumBands; ++b)
        {
            const auto pre = "b" + juce::String (b) + "_";
            setParamPlain (pre + "algo",   static_cast<float> (pool[static_cast<size_t> (b)]));
            setParamPlain (pre + "drive",  extreme ? rFloat (0.55f, 1.00f) : rFloat (0.20f, 0.96f));
            setParamPlain (pre + "crush",  extreme ? rFloat (0.45f, 1.00f) : rFloat (0.05f, 0.90f));
            setParamPlain (pre + "tone",   extreme ? rFloat (-0.90f, 0.90f) : rFloat (-0.70f, 0.70f));
            setParamPlain (pre + "mix",    extreme ? rFloat (0.55f, 1.00f) : rFloat (0.30f, 1.00f));
            setParamPlain (pre + "gain",   extreme ? rFloat (-4.5f, 5.5f) : rFloat (-3.5f, 3.5f));
            // Keep Lows punchy/controlled stereo while letting Mids/Highs spread unexpectedly
            const float w = (b == 0) ? rFloat (0.0f, extreme ? 0.9f : 0.55f)
                                     : rFloat (extreme ? 0.25f : 0.45f, extreme ? 2.0f : 1.75f);
            setParamPlain (pre + "width",  w);
            setParamPlain (pre + "bypass", (! extreme && rng.nextFloat() < 0.12f) ? 1.0f : 0.0f);
            setParamPlain (pre + "solo",   0.0f);
            setParamPlain (pre + "mute",   0.0f);
        }
    }

    if (mode != RandomMode::BandsOnly)
    {
        const bool excOn = extreme || (rng.nextFloat() < 0.60f);
        setParamPlain ("exc_on",    excOn ? 1.0f : 0.0f);
        setParamPlain ("exc_pre",   rng.nextBool() ? 1.0f : 0.0f);
        setParamPlain ("exc_drive", rFloat (extreme ? 0.45f : 0.20f, 0.95f));
        setParamPlain ("exc_freq",  rFloat (1200.0f, 7500.0f));
        setParamPlain ("exc_mix",   rFloat (0.25f, extreme ? 0.95f : 0.70f));

        const bool eqOn = extreme || (rng.nextFloat() < 0.55f);
        setParamPlain ("eq_on",    eqOn ? 1.0f : 0.0f);
        setParamPlain ("eq_hpf",   rFloat (22.0f, 55.0f));
        setParamPlain ("eq_low",   rFloat (-3.5f, 4.5f));
        setParamPlain ("eq_lomid", rFloat (-4.5f, 3.5f));
        setParamPlain ("eq_mid",   rFloat (-4.0f, 4.5f));
        setParamPlain ("eq_himid", rFloat (-3.5f, 5.0f));
        setParamPlain ("eq_high",  rFloat (-3.0f, 5.0f));

        const bool trOn = extreme || (rng.nextFloat() < 0.55f);
        setParamPlain ("tr_on",      trOn ? 1.0f : 0.0f);
        setParamPlain ("tr_attack",  rFloat (extreme ? -0.65f : -0.35f, extreme ? 0.95f : 0.75f));
        setParamPlain ("tr_sustain", rFloat (extreme ? -0.75f : -0.45f, extreme ? 0.85f : 0.55f));

        const bool compOn = rng.nextFloat() < 0.65f;
        setParamPlain ("comp_on",     compOn ? 1.0f : 0.0f);
        setParamPlain ("comp_thresh", rFloat (-26.0f, -8.0f));
        setParamPlain ("comp_ratio",  rFloat (2.0f, extreme ? 12.0f : 8.0f));
        setParamPlain ("comp_att",    rFloat (1.5f, 25.0f));
        setParamPlain ("comp_rel",    rFloat (35.0f, 240.0f));
        setParamPlain ("comp_mix",    rFloat (0.35f, 1.0f));

        const bool clipOn = extreme || (rng.nextFloat() < 0.65f);
        setParamPlain ("clip_on",    clipOn ? 1.0f : 0.0f);
        setParamPlain ("clip_hard",  (extreme || rng.nextBool()) ? 1.0f : 0.0f);
        setParamPlain ("clip_drive", rFloat (extreme ? 4.0f : 1.0f, extreme ? 14.0f : 9.0f));
        setParamPlain ("lim_on",     1.0f); // Always keep True-Peak Safety Limiter engaged!
    }

    const juce::ScopedLock sl (metaLock);
    ++randomRollCount;
    const juce::String prefix = (mode == RandomMode::ExtremeChaos) ? "Chaos Roll #"
                              : (mode == RandomMode::BandsOnly)    ? "Random Bands #"
                              : (mode == RandomMode::RackOnly)     ? "Random Rack #"
                                                                   : "Random Alchemy #";
    currentPresetName     = prefix + juce::String (randomRollCount);
    currentPresetCategory = "Random";
}

bool OverpressureAudioProcessor::saveUserPreset (const juce::String& name)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty()) return false;
    auto xml = apvts.copyState().createXml();
    if (! xml) return false;
    auto file = presetManager.getUserDir().getChildFile (clean + ".scovp");
    if (! xml->writeTo (file)) return false;
    const juce::ScopedLock sl (metaLock);
    currentPresetName     = clean;
    currentPresetCategory = "User";
    return true;
}

bool OverpressureAudioProcessor::loadUserPresetFile (const juce::File& file)
{
    if (! file.existsAsFile()) return false;
    if (auto xml = juce::XmlDocument::parse (file))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            const juce::ScopedLock sl (metaLock);
            currentPresetName     = file.getFileNameWithoutExtension();
            currentPresetCategory = "User";
            return true;
        }
    }
    return false;
}

void OverpressureAudioProcessor::toggleABSlot()
{
    if (! slotBActive)
    {
        slotAState = apvts.copyState();
        if (slotBState.isValid()) apvts.replaceState (slotBState.createCopy());
        slotBActive = true;
    }
    else
    {
        slotBState = apvts.copyState();
        if (slotAState.isValid()) apvts.replaceState (slotAState.createCopy());
        slotBActive = false;
    }
}

void OverpressureAudioProcessor::copyToOtherABSlot()
{
    if (slotBActive) slotAState = apvts.copyState();
    else             slotBState = apvts.copyState();
}

void OverpressureAudioProcessor::startMidiLearn (const juce::String& pid)
{
    learningParam.store (apvts.getParameter (pid), std::memory_order_release);
}
void OverpressureAudioProcessor::cancelMidiLearn() noexcept
{
    learningParam.store (nullptr, std::memory_order_release);
}
bool OverpressureAudioProcessor::isLearningParam (const juce::String& pid) const noexcept
{
    auto* cur = learningParam.load (std::memory_order_acquire);
    return cur != nullptr && cur == apvts.getParameter (pid);
}
int OverpressureAudioProcessor::getMidiCcForParam (const juce::String& pid) const noexcept
{
    auto* target = apvts.getParameter (pid);
    if (! target) return -1;
    for (int cc = 0; cc < 128; ++cc)
        if (ccMap[static_cast<size_t> (cc)].load (std::memory_order_acquire) == target)
            return cc;
    return -1;
}
void OverpressureAudioProcessor::clearMidiLearnForParam (const juce::String& pid) noexcept
{
    auto* target = apvts.getParameter (pid);
    if (! target) return;
    for (int cc = 0; cc < 128; ++cc)
        if (ccMap[static_cast<size_t> (cc)].load (std::memory_order_acquire) == target)
            ccMap[static_cast<size_t> (cc)].store (nullptr, std::memory_order_release);
}

void OverpressureAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
    {
        xml->setAttribute ("presetName", getCurrentPresetName());
        xml->setAttribute ("presetCat",  getCurrentPresetCategory());

        xml->deleteAllChildElementsWithTagName ("MIDI_MAP");
        auto* midiXml = xml->createNewChildElement ("MIDI_MAP");
        for (int cc = 0; cc < 128; ++cc)
        {
            if (auto* mapped = ccMap[static_cast<size_t> (cc)].load (std::memory_order_acquire))
            {
                auto* m = midiXml->createNewChildElement ("MAP");
                m->setAttribute ("cc", cc);
                m->setAttribute ("param", mapped->paramID);
            }
        }
        copyXmlToBinary (*xml, destData);
    }
}

void OverpressureAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            const juce::ScopedLock sl (metaLock);
            currentPresetName     = xml->getStringAttribute ("presetName", "Custom");
            currentPresetCategory = xml->getStringAttribute ("presetCat",  "User");
            const auto& table = Overpressure::getFactoryPresets();
            for (size_t i = 0; i < table.size(); ++i) // so that < and > continue from the loaded preset
                if (currentPresetName == table[i].name) currentFactoryIdx = static_cast<int> (i);

            if (auto* midiXml = xml->getChildByName ("MIDI_MAP"))
            {
                for (auto& slot : ccMap) slot.store (nullptr, std::memory_order_release);
                for (auto* m : midiXml->getChildIterator())
                {
                    const int cc = m->getIntAttribute ("cc", -1);
                    if (cc >= 0 && cc < 128)
                        ccMap[static_cast<size_t> (cc)].store (apvts.getParameter (m->getStringAttribute ("param")), std::memory_order_release);
                }
                xml->deleteAllChildElementsWithTagName ("MIDI_MAP"); // must not become part of the parameter state
            }

            apvts.replaceState (juce::ValueTree::fromXml (*xml));

            // A/B starts from the loaded project, not from whatever was there before
            slotAState = apvts.copyState();
            slotBState = apvts.copyState();
            slotBActive = false;
        }
    }
}

juce::AudioProcessorEditor* OverpressureAudioProcessor::createEditor()
{
    return new OverpressureAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OverpressureAudioProcessor();
}
