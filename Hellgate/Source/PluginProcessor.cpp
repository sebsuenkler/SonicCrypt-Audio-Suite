#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <utility>

HellgateAudioProcessor::HellgateAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "HellgateState", createParameterLayout())
{
    for (auto& a : ccParamMap) a.store (nullptr, std::memory_order_relaxed);
    for (auto& n : liveActiveNotes) n.store (false, std::memory_order_relaxed);
    for (auto& f : livePadFlash) f.store (0.0f, std::memory_order_relaxed);
    for (int d = 0; d < Hellgate::kNumDrumPads; ++d)
    {
        const juce::String pfx = "D" + juce::String (d) + "_";
        auto raw = [this, &pfx] (const char* id) { return apvts.getRawParameterValue (pfx + id); };
        drumRaw[static_cast<size_t> (d)] = { raw ("model"), raw ("mute"), raw ("solo"), raw ("pitch"), raw ("decay"), raw ("tone"), raw ("drive"), raw ("level"), raw ("pan") };
    }
    heldMidiNotes.reserve (128);
    loadFactoryPreset (0);
}

juce::AudioProcessorValueTreeState::ParameterLayout HellgateAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    const juce::StringArray syncDivs { "1/32", "1/16", "1/8T", "1/8", "1/8D", "1/4", "1/2", "1/1" };

    // Global Mode
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "kitMode", 1 }, "Aggro Drum Kit Mode", false));

    // --- Tab 1: Dual Wavetable + Unison + Warp + 8-Mode Studio Filter ---
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "osc1Wave", 1 },     "OSC 1 Wavetable", Hellgate::getOscWaveNames(), 0));
    p.push_back (std::make_unique<juce::AudioParameterInt>    (juce::ParameterID { "osc1Unison", 1 },   "OSC 1 Unison", 1, 7, 5));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "osc1WtPos", 1 },    "OSC 1 WT Pos", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 35.0f));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "osc1WarpMode", 1 }, "OSC 1 Warp Mode", Hellgate::getWarpModeNames(), 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "osc1WarpAmt", 1 },  "OSC 1 Warp", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "osc1Detune", 1 },   "OSC 1 Detune", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 45.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "osc1Spread", 1 },   "Stereo Spread", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 78.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "osc1Mix", 1 },      "OSC 1 Level", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 92.0f));

    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "osc2Wave", 1 },     "OSC 2 Wavetable", Hellgate::getOscWaveNames(), 0));
    p.push_back (std::make_unique<juce::AudioParameterInt>    (juce::ParameterID { "osc2Unison", 1 },   "OSC 2 Unison", 1, 7, 3));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "osc2WtPos", 1 },    "OSC 2 WT Pos", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 25.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "osc2Semi", 1 },     "OSC 2 Semi", juce::NormalisableRange<float> (-24.0f, 24.0f, 1.0f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "osc2Fine", 1 },     "OSC 2 Fine", juce::NormalisableRange<float> (-50.0f, 50.0f, 0.5f), 8.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "osc2Detune", 1 },   "OSC 2 Detune", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 30.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "osc2Mix", 1 },      "OSC 2 Level", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 62.0f));

    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "fmAmt", 1 },        "FM Amount", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "ringModAmt", 1 },   "Ring Mod", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "subMix", 1 },       "Sub Osc", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 25.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "noiseMix", 1 },     "White Noise", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "analogDrift", 1 },  "Analog Drift", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 22.0f));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "chordMode", 1 },    "Dark Chord Mode", Hellgate::getChordModeNames(), 0));

    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "fltMode", 1 }, "Filter Mode", Hellgate::getFilterModeNames(), 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "fltCut", 1 }, "Cutoff Hz", juce::NormalisableRange<float> (40.0f, 18000.0f, 1.0f, 0.30f), 4200.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "fltRes", 1 }, "Resonance", juce::NormalisableRange<float> (0.55f, 4.6f, 0.02f), 1.4f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "fltDrive", 1 }, "Filter Drive", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 32.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "fltEnvAmt", 1 }, "Filter Env", juce::NormalisableRange<float> (-100.0f, 100.0f, 1.0f), 44.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "fltKeyTrack", 1 }, "Filter Keytrack", juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 40.0f));
    p.push_back (std::make_unique<juce::AudioParameterBool>  (juce::ParameterID { "oscRetrig", 1 }, "Osc Phase Retrig", false));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "pitchEnvAmt", 1 }, "Pitch Env ST", juce::NormalisableRange<float> (-24.0f, 24.0f, 0.5f), 0.0f));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "ampA", 1 }, "Amp Attack",  juce::NormalisableRange<float> (0.001f, 3.0f, 0.001f, 0.32f), 0.004f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "ampD", 1 }, "Amp Decay",   juce::NormalisableRange<float> (0.02f, 4.0f, 0.005f, 0.4f), 0.38f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "ampS", 1 }, "Amp Sustain", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 82.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "ampR", 1 }, "Amp Release", juce::NormalisableRange<float> (0.02f, 5.0f, 0.005f, 0.4f), 0.32f));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "fltA", 1 }, "Flt Attack",  juce::NormalisableRange<float> (0.001f, 3.0f, 0.001f, 0.32f), 0.004f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "fltD", 1 }, "Flt Decay",   juce::NormalisableRange<float> (0.02f, 4.0f, 0.005f, 0.4f), 0.28f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "fltS", 1 }, "Flt Sustain", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 28.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "fltR", 1 }, "Flt Release", juce::NormalisableRange<float> (0.02f, 5.0f, 0.005f, 0.4f), 0.28f));

    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "lfoSync", 1 }, "LFO 1 Sync", true));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "lfoDiv", 1 }, "LFO 1 Div", syncDivs, 5));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "lfoRate", 1 }, "LFO 1 Hz", juce::NormalisableRange<float> (0.05f, 25.0f, 0.02f, 0.4f), 1.5f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "lfoAmt", 1 }, "LFO 1 Amt A", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "lfoPitchAmt", 1 }, "LFO 1 Amt B", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f));

    // --- Tab 2: Sylenth1 / Vanguard Dual LFOs, Mod Envelope, Glide & Pitch Bend ---
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "lfo1Wave", 1 },   "LFO 1 Wave", Hellgate::getLfoWaveNames(), 0));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "lfo1Retrig", 1 }, "LFO 1 Retrig", false));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "lfo1Dest1", 1 },  "LFO 1 Dest A", Hellgate::getModDestNames(), 1)); // Filter Cutoff
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "lfo1Dest2", 1 },  "LFO 1 Dest B", Hellgate::getModDestNames(), 3)); // Pitch (Both)

    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "lfo2Wave", 1 },   "LFO 2 Wave", Hellgate::getLfoWaveNames(), 1));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "lfo2Sync", 1 },   "LFO 2 Sync", true));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "lfo2Div", 1 },    "LFO 2 Div", syncDivs, 3));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "lfo2Rate", 1 },   "LFO 2 Hz", juce::NormalisableRange<float> (0.05f, 25.0f, 0.02f, 0.4f), 3.0f));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "lfo2Retrig", 1 }, "LFO 2 Retrig", false));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "lfo2Dest1", 1 },  "LFO 2 Dest A", Hellgate::getModDestNames(), 5)); // PWM / Shape
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "lfo2Amt1", 1 },   "LFO 2 Amt A", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "lfo2Dest2", 1 },  "LFO 2 Dest B", Hellgate::getModDestNames(), 7)); // Stereo Pan
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "lfo2Amt2", 1 },   "LFO 2 Amt B", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f));

    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "modEnvA", 1 },    "Mod Env Attack", juce::NormalisableRange<float> (0.001f, 2.5f, 0.001f, 0.35f), 0.004f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "modEnvD", 1 },    "Mod Env Decay",  juce::NormalisableRange<float> (0.02f, 3.5f, 0.005f, 0.4f), 0.25f));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "modEnvDest", 1 }, "Mod Env Dest", Hellgate::getModDestNames(), 3)); // Pitch (Both)
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "modEnvAmt", 1 },  "Mod Env Amt", juce::NormalisableRange<float> (-100.0f, 100.0f, 1.0f), 0.0f));

    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "monoLegato", 1 }, "Mono / Legato", false));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "glideOn", 1 },    "Global Seq Glide", false));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "glideMs", 1 },    "Glide / Slide ms", juce::NormalisableRange<float> (0.0f, 500.0f, 1.0f, 0.45f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterInt>    (juce::ParameterID { "pbRange", 1 },    "Pitch Bend Range ST", 1, 24, 2));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mwDest", 1 },     "Mod Wheel Dest", Hellgate::getModWheelDestNames(), 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "mwAmt", 1 },      "Mod Wheel Amt", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 60.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "velToFlt", 1 },   "Vel -> Filter", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 25.0f));

    // 4 Automatable Performance Macros (DARK<->COLD, AGGRO, MOTION, SPACE)
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "macroDarkCold", 1 }, "Macro: Dark <-> Cold", juce::NormalisableRange<float> (-100.0f, 100.0f, 1.0f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "macroAggro", 1 },    "Macro: Aggro Grit",    juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "macroMotion", 1 },   "Macro: Motion",        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "macroSpace", 1 },    "Macro: Space/Hall",    juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f));

    // DS Thorn-Style 16-Step Glitch Sequencer
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "glitchOn", 1 },    "Glitch Seq On", false));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "glitchDiv", 1 },   "Glitch Div", syncDivs, 1));
    p.push_back (std::make_unique<juce::AudioParameterInt>    (juce::ParameterID { "glitchSteps", 1 }, "Glitch Steps", 2, 16, 16));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "glitchMix", 1 },   "Glitch Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 100.0f));

    // --- Tab 2: 16-Step Trance Gate + Arp & Note-Triggered Pitch Sequencer ---
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "gateOn", 1 },     "Trance Gate On", false));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "gateDiv", 1 },    "Gate Div", syncDivs, 1));
    p.push_back (std::make_unique<juce::AudioParameterInt>    (juce::ParameterID { "gateSteps", 1 },  "Gate Steps", 2, 16, 16));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "gateDepth", 1 },  "Gate Depth", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 88.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "gateLen", 1 },    "Gate Length", juce::NormalisableRange<float> (10.0f, 98.0f, 0.5f), 62.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "gateSmooth", 1 }, "Gate Smooth", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 14.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "gatePan", 1 },    "Gate Stereo Pan", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 45.0f));

    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "arpOn", 1 },      "Arp On", false));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "arpMode", 1 },    "Arp Mode", juce::StringArray { "Up", "Down", "Up/Down", "Random" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterInt>    (juce::ParameterID { "arpOct", 1 },     "Arp Octaves", 1, 4, 2));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "seqOn", 1 },      "Pitch Seq On", false));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "seqDiv", 1 },     "Seq/Arp Div", syncDivs, 1));
    p.push_back (std::make_unique<juce::AudioParameterInt>    (juce::ParameterID { "seqSteps", 1 },   "Seq/Arp Steps", 2, 16, 16));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "seqGateLen", 1 }, "Seq/Arp Gate %", juce::NormalisableRange<float> (15.0f, 98.0f, 0.5f), 62.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "seqSwing", 1 },   "Seq/Arp Swing", juce::NormalisableRange<float> (0.0f, 65.0f, 0.5f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "seqScale", 1 },   "Seq Dark Scale", Hellgate::getSeqScaleNames(), 0));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "dawSync", 1 },    "DAW BPM Sync", true));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "manualBpm", 1 },  "Manual BPM", juce::NormalisableRange<float> (80.0f, 190.0f, 0.5f), 142.0f));

    // --- Tab 3: 8-Part Aggrotech Drum Synthesizer + 8x16 Sequencer ---
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "drumSeqOn", 1 },    "Drum Seq On", false));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "drumKeyTrig", 1 },  "Drum Key Trig", true));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "drumBeatLock", 1 }, "Lock Drum Beat", false));

    const auto& dNames = Hellgate::getDrumPadNames();
    for (int d = 0; d < Hellgate::kNumDrumPads; ++d)
    {
        const juce::String dp = "D" + juce::String (d) + "_";
        const juce::String dn = dNames[d] + " ";
        p.push_back (std::make_unique<juce::AudioParameterInt>   (juce::ParameterID { dp + "model", 1 }, dn + "Model", 0, 49, 0));
        p.push_back (std::make_unique<juce::AudioParameterBool>  (juce::ParameterID { dp + "mute", 1 },  dn + "Mute", false));
        p.push_back (std::make_unique<juce::AudioParameterBool>  (juce::ParameterID { dp + "solo", 1 },  dn + "Solo", false));
        p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { dp + "pitch", 1 }, dn + "Pitch", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 50.0f));
        p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { dp + "decay", 1 }, dn + "Decay", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 55.0f));
        p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { dp + "tone", 1 },  dn + "Tone",  juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 72.0f));
        p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { dp + "drive", 1 }, dn + "Drive", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 45.0f));
        p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { dp + "level", 1 }, dn + "Level", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 88.0f));
        p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { dp + "pan", 1 },   dn + "Pan",   juce::NormalisableRange<float> (-100.0f, 100.0f, 1.0f), 0.0f));
    }

    // --- Tab 4: Virus Distortion & Club Master FX ---
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "distOn", 1 }, "Distortion On", true));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "distMode", 1 }, "Dist Mode", Hellgate::getDistModeNames(), 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "distDrive", 1 }, "Dist Drive dB", juce::NormalisableRange<float> (0.0f, 24.0f, 0.2f), 6.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "distMix", 1 },   "Dist Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 28.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "phaserMix", 1 }, "Phaser Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "chorusMix", 1 }, "Chorus Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 26.0f));

    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "delaySync", 1 }, "Delay Sync", true));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "delayDiv", 1 }, "Delay Div", syncDivs, 3));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "delayMs", 1 }, "Delay ms", juce::NormalisableRange<float> (20.0f, 1200.0f, 1.0f, 0.45f), 280.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "delayFb", 1 }, "Delay Feedback", juce::NormalisableRange<float> (0.0f, 88.0f, 0.5f), 38.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "delayMix", 1 }, "Delay Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 22.0f));

    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "revSize", 1 },      "Reverb Size", juce::NormalisableRange<float> (10.0f, 98.0f, 0.5f), 64.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "revDamp", 1 },      "Reverb Damp", juce::NormalisableRange<float> (5.0f, 95.0f, 0.5f), 40.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "revShimmer", 1 },   "Cathedral Shimmer", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "revMix", 1 },       "Reverb Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 20.0f));

    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "analogWarmth", 1 }, "Analog Warmth", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 28.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "coldAir", 1 },      "Cold Air", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 22.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "lowCutHz", 1 },     "Low Cut Hz", juce::NormalisableRange<float> (20.0f, 300.0f, 1.0f, 0.45f), 20.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "eqLowDb", 1 },      "EQ Low dB",  juce::NormalisableRange<float> (-12.0f, 12.0f, 0.2f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "eqMidDb", 1 },      "EQ Mid dB",  juce::NormalisableRange<float> (-12.0f, 12.0f, 0.2f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "eqHighDb", 1 },     "EQ High dB", juce::NormalisableRange<float> (-12.0f, 12.0f, 0.2f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "duckAmt", 1 },      "4/4 Club Ducker", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterBool>   (juce::ParameterID { "bassMono", 1 },     "Bass Mono <120Hz", true));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "pumpAmt", 1 },      "Club Pump", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 16.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  (juce::ParameterID { "masterGain", 1 },   "Master dB", juce::NormalisableRange<float> (-24.0f, 6.0f, 0.1f), 0.0f));

    return { p.begin(), p.end() };
}

bool HellgateAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void HellgateAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = (sampleRate > 1000.0) ? sampleRate : 44100.0;
    for (int i = 0; i < kMaxVoices; ++i)
        voices[static_cast<size_t> (i)].prepare (currentSampleRate, 1000u + static_cast<uint32_t> (i * 313));
    for (int d = 0; d < Hellgate::kNumDrumPads; ++d)
        drumVoices[static_cast<size_t> (d)].prepare (currentSampleRate, d);
    tranceGate.prepare (currentSampleRate);
    glitchSeq.prepare (currentSampleRate);
    masterFx.prepare (currentSampleRate, samplesPerBlock);
    heldMidiNotes.clear();
    sustainDown = false; sustainedKeys.fill (false);
    activeSeqNote = -1;
    gatePpqAccum = seqPpqAccum = drumPpqAccum = glitchPpqAccum = duckPpqAccum = 0.0;
    lastSeqStep = lastDrumStep = -1;
    lastNoteMode = -1;
    modAmpSmooth = -1.0f;
}

double HellgateAudioProcessor::getTailLengthSeconds() const
{
    auto raw = [this] (const char* pid) { return static_cast<double> (apvts.getRawParameterValue (pid)->load()); };
    double tail = 2.1 * raw ("ampR"); // Release runs down to -76 dB
    if (raw ("delayMix") + raw ("macroSpace") > 0.5) // Ping-pong: one feedback round takes two delay times, down to -60 dB
    {
        const double dawBpm = getLiveDawBpm();
        const double bpm = (raw ("dawSync") > 0.5 && dawBpm > 20.0) ? dawBpm : raw ("manualBpm");
        const double t = raw ("delaySync") > 0.5 ? Hellgate::divisionToBeats (static_cast<int> (raw ("delayDiv"))) * 60.0 / bpm
                                                 : raw ("delayMs") * 0.001;
        const double fb = juce::jlimit (0.0, 0.90, raw ("delayFb") * 0.01);
        tail += 2.0 * t * (1.0 - 6.91 / std::log (juce::jlimit (0.001, 0.95, fb * juce::jmax (0.48, fb) * 0.955)));
    }
    if (raw ("revMix") + raw ("macroSpace") > 0.5) // One tank half: about 0.37 s * scale, two decay stages
    {
        const double sz = raw ("revSize") * 0.01;
        tail += 0.48 * (0.62 + 0.56 * sz) * (1.0 - 6.91 / (2.0 * std::log (0.36 + 0.535 * std::pow (sz, 0.78))));
    }
    return juce::jlimit (4.0, 60.0, tail);
}

void HellgateAudioProcessor::triggerSynthNoteOn (int note, float vel, const Hellgate::SynthParams& sp, bool monoMode, bool isLegato)
{
    if (monoMode)
    {
        for (int i = 1; i < kMaxVoices; ++i)
            if (voices[static_cast<size_t> (i)].isActive()) voices[static_cast<size_t> (i)].stopNote (false);
        const int fromNote = (lastPlayedMidiNote >= 0) ? lastPlayedMidiNote : note;
        voices[0].startNote (note, vel, sp, fromNote, isLegato && voices[0].isActive());
        lastPlayedMidiNote = note;
        if (note >= 0 && note < 128) liveActiveNotes[static_cast<size_t> (note)].store (true, std::memory_order_relaxed);
        return;
    }

    // Free voice first, then the oldest one that is only fading out, and a held note only if there is nothing else
    int chosen = -1; uint64_t oldest = 0; bool chosenReleasing = false;
    for (int i = 0; i < kMaxVoices; ++i)
    {
        const auto& v = voices[static_cast<size_t> (i)];
        if (! v.isActive()) { chosen = i; break; }
        const bool rel = v.isReleasing();
        if (chosen < 0 || (rel && ! chosenReleasing) || (rel == chosenReleasing && v.getAge() >= oldest))
        { oldest = v.getAge(); chosen = i; chosenReleasing = rel; }
    }
    if (chosen >= 0) voices[static_cast<size_t> (chosen)].startNote (note, vel, sp, lastPlayedMidiNote, false);
    lastPlayedMidiNote = note;
    if (note >= 0 && note < 128) liveActiveNotes[static_cast<size_t> (note)].store (true, std::memory_order_relaxed);
}

void HellgateAudioProcessor::triggerSynthNoteOff (int note)
{
    for (auto& v : voices)
        if (v.isActive() && (note < 0 || v.getMidiNote() == note))
            v.stopNote (true);
    if (note < 0) for (auto& a : liveActiveNotes) a.store (false, std::memory_order_relaxed);
    else if (note < 128) liveActiveNotes[static_cast<size_t> (note)].store (false, std::memory_order_relaxed);
}

void HellgateAudioProcessor::handleDrumHit (int padIdx, float vel)
{
    if (padIdx < 0 || padIdx >= Hellgate::kNumDrumPads) return;
    bool anySolo = false;
    for (int d = 0; d < Hellgate::kNumDrumPads; ++d)
        if (drumRaw[static_cast<size_t> (d)].solo->load() > 0.5f) { anySolo = true; break; }
    const bool muted = drumRaw[static_cast<size_t> (padIdx)].mute->load() > 0.5f;
    const bool solo  = drumRaw[static_cast<size_t> (padIdx)].solo->load() > 0.5f;
    if (muted || (anySolo && ! solo)) return;

    // Closed Hat (pad 3) chokes Open Hat (pad 4)!
    if (padIdx == 3) drumVoices[4].choke();
    drumVoices[static_cast<size_t> (padIdx)].trigger (vel);
    livePadFlash[static_cast<size_t> (padIdx)].store (1.0f, std::memory_order_relaxed);
}

// Note-offs that arrive while bypassed would be lost and leave the notes hanging afterwards
void HellgateAudioProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    buffer.clear();
    for (auto& v : voices) v.reset();
    for (auto& d : drumVoices) d.reset();
    for (auto& a : liveActiveNotes) a.store (false, std::memory_order_relaxed);
    heldMidiNotes.clear();
    sustainDown = false; sustainedKeys.fill (false);
    activeSeqNote = -1;
}

void HellgateAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0) return;

    // Drain UI MIDI & Pad FIFOs
    {
        int s1, n1, s2, n2;
        uiMidiFifo.prepareToRead (uiMidiFifo.getNumReady(), s1, n1, s2, n2);
        auto push = [&] (int st, int cnt)
        {
            for (int k = 0; k < cnt; ++k)
            {
                const auto& ev = uiMidiBuf[static_cast<size_t> (st + k)];
                midiMessages.addEvent (ev.isOn ? juce::MidiMessage::noteOn (1, ev.note, ev.vel)
                                               : juce::MidiMessage::noteOff (1, ev.note), 0);
            }
        };
        push (s1, n1); push (s2, n2);
        uiMidiFifo.finishedRead (n1 + n2);
    }
    {
        int s1, n1, s2, n2;
        uiPadFifo.prepareToRead (uiPadFifo.getNumReady(), s1, n1, s2, n2);
        auto trig = [&] (int st, int cnt)
        {
            for (int k = 0; k < cnt; ++k)
                handleDrumHit (uiPadBuf[static_cast<size_t> (st + k)].note, static_cast<float> (uiPadBuf[static_cast<size_t> (st + k)].vel) / 127.0f);
        };
        trig (s1, n1); trig (s2, n2);
        uiPadFifo.finishedRead (n1 + n2);
    }
    if (panicRequested.exchange (false, std::memory_order_acq_rel))
    {
        heldMidiNotes.clear();
        sustainedKeys.fill (false);
        triggerSynthNoteOff (-1);
        activeSeqNote = -1;
    }

    // MIDI Learn, Pitch Bend Wheel & CC1 Mod Wheel
    const bool lfo1Retrig = apvts.getRawParameterValue ("lfo1Retrig")->load() > 0.5f;
    const bool lfo2Retrig = apvts.getRawParameterValue ("lfo2Retrig")->load() > 0.5f;
    for (const auto meta : midiMessages)
    {
        const auto m = meta.getMessage();
        if (m.isPitchWheel())
        {
            pitchBendNorm = static_cast<float> (m.getPitchWheelValue() - 8192) / 8192.0f;
        }
        else if (m.isController() && m.getControllerNumber() < 120) // 120..127 are channel mode messages (All Notes Off ...)
        {
            const int cc = m.getControllerNumber();
            const float norm = static_cast<float> (m.getControllerValue()) / 127.0f;
            if (cc == 1) modWheelVal = norm;
            if (auto* target = learningParam.exchange (nullptr, std::memory_order_acq_rel))
            {
                for (auto& slot : ccParamMap)
                    if (slot.load (std::memory_order_relaxed) == target) slot.store (nullptr, std::memory_order_relaxed);
                if (cc >= 0 && cc < 128) ccParamMap[static_cast<size_t> (cc)].store (target, std::memory_order_release);
            }
            if (cc >= 0 && cc < 128)
                if (auto* p = ccParamMap[static_cast<size_t> (cc)].load (std::memory_order_acquire))
                    p->setValueNotifyingHost (norm);
        }
    }

    // DAW BPM & PPQ Position Sync (for 4/4 Sidechain Club Ducker!)
    double dawBpm = 0.0;
    double dawPpq = -1.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (pos->getBpm().hasValue() && *pos->getBpm() > 20.0) dawBpm = *pos->getBpm();
            if (pos->getIsPlaying() && pos->getPpqPosition().hasValue()) dawPpq = *pos->getPpqPosition();
        }
    liveDawBpm.store (dawBpm, std::memory_order_relaxed);

    const bool dawSync = apvts.getRawParameterValue ("dawSync")->load() > 0.5f;
    const double bpm = (dawSync && dawBpm > 20.0) ? dawBpm : static_cast<double> (apvts.getRawParameterValue ("manualBpm")->load());
    const double ppqPerSample = bpm / (60.0 * currentSampleRate);

    // Dual Multi-Waveform LFOs (Sylenth1 / Vanguard Style!)
    auto nextSh = [&]() -> float { lfoRng ^= lfoRng << 13; lfoRng ^= lfoRng >> 17; lfoRng ^= lfoRng << 5; return static_cast<float> (lfoRng & 0xffffu) / 32767.5f - 1.0f; };

    const bool lfo1Sync = apvts.getRawParameterValue ("lfoSync")->load() > 0.5f;
    const double lfo1Hz = lfo1Sync ? (bpm / 60.0) / Hellgate::divisionToBeats (static_cast<int> (apvts.getRawParameterValue ("lfoDiv")->load()))
                                   : static_cast<double> (apvts.getRawParameterValue ("lfoRate")->load());
    const double lfo1Inc = lfo1Hz / currentSampleRate;
    const int    lfo1Wave = static_cast<int> (apvts.getRawParameterValue ("lfo1Wave")->load());
    float lfo1Val = 0.0f;

    const bool lfo2Sync = apvts.getRawParameterValue ("lfo2Sync")->load() > 0.5f;
    const double lfo2Hz = lfo2Sync ? (bpm / 60.0) / Hellgate::divisionToBeats (static_cast<int> (apvts.getRawParameterValue ("lfo2Div")->load()))
                                   : static_cast<double> (apvts.getRawParameterValue ("lfo2Rate")->load());
    const double lfo2Inc = lfo2Hz / currentSampleRate;
    const int    lfo2Wave = static_cast<int> (apvts.getRawParameterValue ("lfo2Wave")->load());
    float lfo2Val = 0.0f;

    // Synth Params & Full 12-Target Modulation Matrix
    Hellgate::SynthParams sp;
    sp.osc1Wave     = static_cast<int> (apvts.getRawParameterValue ("osc1Wave")->load());
    sp.osc1Unison   = static_cast<int> (apvts.getRawParameterValue ("osc1Unison")->load());
    sp.osc1WtPos    = apvts.getRawParameterValue ("osc1WtPos")->load() * 0.01f;
    sp.osc1WarpMode = static_cast<int> (apvts.getRawParameterValue ("osc1WarpMode")->load());
    sp.osc1WarpAmt  = apvts.getRawParameterValue ("osc1WarpAmt")->load() * 0.01f;
    sp.osc1Detune   = apvts.getRawParameterValue ("osc1Detune")->load() * 0.01f;
    sp.osc1Spread   = apvts.getRawParameterValue ("osc1Spread")->load() * 0.01f;
    sp.osc1Mix      = apvts.getRawParameterValue ("osc1Mix")->load() * 0.01f;
    sp.osc2Wave     = static_cast<int> (apvts.getRawParameterValue ("osc2Wave")->load());
    sp.osc2Unison   = static_cast<int> (apvts.getRawParameterValue ("osc2Unison")->load());
    sp.osc2WtPos    = apvts.getRawParameterValue ("osc2WtPos")->load() * 0.01f;
    sp.osc2Semi     = apvts.getRawParameterValue ("osc2Semi")->load();
    sp.osc2Fine     = apvts.getRawParameterValue ("osc2Fine")->load() * 0.02f;
    sp.osc2Detune   = apvts.getRawParameterValue ("osc2Detune")->load() * 0.01f;
    sp.osc2Mix      = apvts.getRawParameterValue ("osc2Mix")->load() * 0.01f;
    sp.fmAmt        = apvts.getRawParameterValue ("fmAmt")->load() * 0.01f;
    sp.ringModAmt   = apvts.getRawParameterValue ("ringModAmt")->load() * 0.01f;
    sp.subMix       = apvts.getRawParameterValue ("subMix")->load() * 0.01f;
    sp.noiseMix     = apvts.getRawParameterValue ("noiseMix")->load() * 0.01f;
    sp.analogDrift  = apvts.getRawParameterValue ("analogDrift")->load() * 0.01f;
    sp.fltMode      = static_cast<int> (apvts.getRawParameterValue ("fltMode")->load());
    sp.fltCut       = apvts.getRawParameterValue ("fltCut")->load();
    sp.fltRes       = apvts.getRawParameterValue ("fltRes")->load();
    sp.fltDrive     = apvts.getRawParameterValue ("fltDrive")->load() * 0.01f;
    sp.fltEnvAmt    = apvts.getRawParameterValue ("fltEnvAmt")->load() * 0.01f;
    sp.fltKeyTrack  = apvts.getRawParameterValue ("fltKeyTrack")->load() * 0.01f;
    sp.oscRetrig    = apvts.getRawParameterValue ("oscRetrig")->load() > 0.5f;
    sp.pitchEnvAmt  = apvts.getRawParameterValue ("pitchEnvAmt")->load();
    sp.ampA = apvts.getRawParameterValue ("ampA")->load(); sp.ampD = apvts.getRawParameterValue ("ampD")->load();
    sp.ampS = apvts.getRawParameterValue ("ampS")->load() * 0.01f; sp.ampR = apvts.getRawParameterValue ("ampR")->load();
    sp.fltA = apvts.getRawParameterValue ("fltA")->load(); sp.fltD = apvts.getRawParameterValue ("fltD")->load();
    sp.fltS = apvts.getRawParameterValue ("fltS")->load() * 0.01f; sp.fltR = apvts.getRawParameterValue ("fltR")->load();

    // Glide, Pitch Bend, Mod Envelope & Velocity
    const bool monoLegato = apvts.getRawParameterValue ("monoLegato")->load() > 0.5f;
    const bool seqGlideOn = apvts.getRawParameterValue ("glideOn")->load() > 0.5f;
    const bool seqOrArp   = (apvts.getRawParameterValue ("seqOn")->load() > 0.5f)
                         || (apvts.getRawParameterValue ("arpOn")->load() > 0.5f);
    // Normal MIDI playing ALWAYS respects glideMs; during SEQ/ARP, global SEQ GLIDE controls it!
    sp.glideMs            = (! seqOrArp || seqGlideOn) ? apvts.getRawParameterValue ("glideMs")->load() : 0.0f;
    sp.pitchBendSemi = pitchBendNorm * apvts.getRawParameterValue ("pbRange")->load();
    sp.velToFlt      = apvts.getRawParameterValue ("velToFlt")->load() * 0.01f;
    sp.modEnvA       = apvts.getRawParameterValue ("modEnvA")->load();
    sp.modEnvD       = apvts.getRawParameterValue ("modEnvD")->load();
    sp.modEnvDest    = static_cast<int> (apvts.getRawParameterValue ("modEnvDest")->load());
    sp.modEnvAmt     = apvts.getRawParameterValue ("modEnvAmt")->load() * 0.01f;
    sp.modWheel      = modWheelVal;

    // Route LFO 1 & LFO 2 + Mod Wheel into all 12 Destinations
    const int mwDest = static_cast<int> (apvts.getRawParameterValue ("mwDest")->load());
    const float mwAmt = apvts.getRawParameterValue ("mwAmt")->load() * 0.01f;
    const float mwEff = modWheelVal * mwAmt;
    const float lfo1Boost = (mwDest == 2) ? (1.0f + mwEff * 1.5f) : 1.0f;

    auto applyMod = [&] (int dest, float val, float amt01)
    {
        if (dest <= 0 || amt01 < 0.001f) return;
        const float m = val * amt01;
        if      (dest == 1)  sp.modLpfOct    += m * 3.0f;
        else if (dest == 2)  sp.modResAdd    += m * 1.8f;
        else if (dest == 3)  sp.modPitchSemi += m * 4.0f;
        else if (dest == 4)  sp.modOsc2Semi  += m * 7.0f;
        else if (dest == 5)  sp.modWt1Add    += m * 0.55f;
        else if (dest == 6)  sp.modWt2Add    += m * 0.55f;
        else if (dest == 7)  sp.modWarpAdd   += m * 0.55f;
        else if (dest == 8)  sp.modAmpMul    *= juce::jlimit (0.15f, 1.4f, 1.0f - (0.5f - 0.5f * val) * amt01 * 0.85f);
        else if (dest == 9)  sp.modPanAdd    += m * 0.90f;
        else if (dest == 10) sp.modFmAdd     += std::abs (m) * 0.55f;
        else if (dest == 11) sp.modDetuneAdd += m * 0.45f;
    };

    const int   lfo1DestA = static_cast<int> (apvts.getRawParameterValue ("lfo1Dest1")->load());
    const int   lfo1DestB = static_cast<int> (apvts.getRawParameterValue ("lfo1Dest2")->load());
    const int   lfo2DestA = static_cast<int> (apvts.getRawParameterValue ("lfo2Dest1")->load());
    const int   lfo2DestB = static_cast<int> (apvts.getRawParameterValue ("lfo2Dest2")->load());
    const float lfo1AmtA  = apvts.getRawParameterValue ("lfoAmt")->load() * 0.01f * lfo1Boost;
    const float lfo1AmtB  = apvts.getRawParameterValue ("lfoPitchAmt")->load() * 0.01f * lfo1Boost;
    const float lfo2AmtA  = apvts.getRawParameterValue ("lfo2Amt1")->load() * 0.01f;
    const float lfo2AmtB  = apvts.getRawParameterValue ("lfo2Amt2")->load() * 0.01f;

    // 4 Automatable Performance Macros (DARK<->COLD, AGGRO, MOTION, SPACE)
    const float macDC  = apvts.getRawParameterValue ("macroDarkCold")->load() * 0.01f; // -1..+1
    const float macAgg = apvts.getRawParameterValue ("macroAggro")->load() * 0.01f;    // 0..1
    const float macMot = apvts.getRawParameterValue ("macroMotion")->load() * 0.01f;   // 0..1
    const float macSpc = apvts.getRawParameterValue ("macroSpace")->load() * 0.01f;    // 0..1

    // Apply Macros to Synth Engine
    sp.fltDrive    = juce::jlimit (0.0f, 1.0f, sp.fltDrive + macAgg * 0.45f);
    sp.fmAmt       = juce::jlimit (0.0f, 1.0f, sp.fmAmt + macAgg * 0.25f);

    // LFO values and everything they modulate, refreshed every kModInterval samples in the render loop
    constexpr int kModInterval = 32;
    int   modCountdown = 0;
    float ampStep = 0.0f, panStep = 0.0f;
    auto updateModulation = [&]
    {
        lfo1Val = Hellgate::evalLfoWave (lfoPhase,  lfo1Wave, lfo1Sh);
        lfo2Val = Hellgate::evalLfoWave (lfo2Phase, lfo2Wave, lfo2Sh);

        sp.modLpfOct = sp.modResAdd = sp.modPitchSemi = sp.modOsc2Semi = 0.0f;
        sp.modWt1Add = sp.modWt2Add = sp.modWarpAdd = sp.modDetuneAdd = sp.modPanAdd = sp.modFmAdd = 0.0f;
        sp.modAmpMul = 1.0f;
        applyMod (lfo1DestA, lfo1Val, lfo1AmtA);
        applyMod (lfo1DestB, lfo1Val, lfo1AmtB);
        applyMod (lfo2DestA, lfo2Val, lfo2AmtA);
        applyMod (lfo2DestB, lfo2Val, lfo2AmtB);

        sp.modLpfOct  += macDC * 1.85f + lfo1Val * macMot * 1.15f;
        sp.modWt1Add  += macDC * 0.30f + lfo2Val * macMot * 0.35f;
        sp.modWarpAdd += macAgg * 0.42f;

        if      (mwDest == 0) sp.modLpfOct    += mwEff * 3.2f;
        else if (mwDest == 1) sp.modPitchSemi += lfo1Val * mwEff * 2.0f;
        else if (mwDest == 3) sp.modWt1Add    += mwEff * 0.85f;
        else if (mwDest == 4) sp.modFmAdd     += mwEff * 0.60f;

        // Tremolo and pan would click in steps: ramp them per sample up to the next refresh
        if (modAmpSmooth < 0.0f) { modAmpSmooth = sp.modAmpMul; modPanSmooth = sp.modPanAdd; }
        ampStep = (sp.modAmpMul - modAmpSmooth) / static_cast<float> (kModInterval);
        panStep = (sp.modPanAdd - modPanSmooth) / static_cast<float> (kModInterval);
        modCountdown = kModInterval;
    };

    // Drum Params
    std::array<Hellgate::AggroDrumParams, Hellgate::kNumDrumPads> dp;
    for (int d = 0; d < Hellgate::kNumDrumPads; ++d)
    {
        const auto& raw = drumRaw[static_cast<size_t> (d)];
        dp[static_cast<size_t> (d)].model = static_cast<int> (raw.model->load());
        dp[static_cast<size_t> (d)].pitch = raw.pitch->load() * 0.01f;
        dp[static_cast<size_t> (d)].decay = raw.decay->load() * 0.01f;
        dp[static_cast<size_t> (d)].tone  = raw.tone->load()  * 0.01f;
        dp[static_cast<size_t> (d)].drive = raw.drive->load() * 0.01f;
        dp[static_cast<size_t> (d)].level = raw.level->load() * 0.01f;
        dp[static_cast<size_t> (d)].pan   = raw.pan->load()   * 0.01f;
        const float fl = livePadFlash[static_cast<size_t> (d)].load (std::memory_order_relaxed);
        if (fl > 0.001f) livePadFlash[static_cast<size_t> (d)].store (fl * 0.85f, std::memory_order_relaxed);
    }

    const bool kitMode     = apvts.getRawParameterValue ("kitMode")->load() > 0.5f;
    const bool drumSeqOn   = apvts.getRawParameterValue ("drumSeqOn")->load() > 0.5f;
    const bool drumKeyTrig = apvts.getRawParameterValue ("drumKeyTrig")->load() > 0.5f;
    const bool arpOn       = apvts.getRawParameterValue ("arpOn")->load() > 0.5f;
    const int  arpMode     = static_cast<int> (apvts.getRawParameterValue ("arpMode")->load());
    const int  arpOct      = static_cast<int> (apvts.getRawParameterValue ("arpOct")->load());
    const bool seqOn       = apvts.getRawParameterValue ("seqOn")->load() > 0.5f;
    const double seqStepBeats  = Hellgate::divisionToBeats (static_cast<int> (apvts.getRawParameterValue ("seqDiv")->load()));
    const int    seqSteps      = juce::jlimit (2, 16, static_cast<int> (apvts.getRawParameterValue ("seqSteps")->load()));
    const float  seqGateLen01  = juce::jlimit (0.15f, 0.98f, apvts.getRawParameterValue ("seqGateLen")->load() * 0.01f);
    const float  seqSwing01    = juce::jlimit (0.0f, 0.65f,  apvts.getRawParameterValue ("seqSwing")->load() * 0.01f);
    const bool gateOn          = apvts.getRawParameterValue ("gateOn")->load() > 0.5f;
    const double gateStepBeats = Hellgate::divisionToBeats (static_cast<int> (apvts.getRawParameterValue ("gateDiv")->load()));
    const int    gateSteps     = juce::jlimit (2, 16, static_cast<int> (apvts.getRawParameterValue ("gateSteps")->load()));
    const float gateDepth      = apvts.getRawParameterValue ("gateDepth")->load() * 0.01f;
    const float gateLen        = apvts.getRawParameterValue ("gateLen")->load() * 0.01f;
    const float gateSmooth     = apvts.getRawParameterValue ("gateSmooth")->load() * 0.01f;
    const float gatePan        = apvts.getRawParameterValue ("gatePan")->load() * 0.01f;
    const int   chordMode      = static_cast<int> (apvts.getRawParameterValue ("chordMode")->load());
    const bool  glitchOn       = apvts.getRawParameterValue ("glitchOn")->load() > 0.5f;
    const double glitchBeats   = Hellgate::divisionToBeats (static_cast<int> (apvts.getRawParameterValue ("glitchDiv")->load()));
    const int    glitchSteps   = juce::jlimit (2, 16, static_cast<int> (apvts.getRawParameterValue ("glitchSteps")->load()));
    const float glitchMix      = apvts.getRawParameterValue ("glitchMix")->load() * 0.01f;

    // Notes are released by the routing they were started with, so end them when Kit, Seq/Arp or Chord mode changes
    const int noteMode = kitMode ? 1 : ((arpOn || seqOn) ? 2 : 3 + chordMode);
    if (lastNoteMode >= 0 && noteMode != lastNoteMode)
    {
        triggerSynthNoteOff (-1);
        activeSeqNote = -1;
    }
    lastNoteMode = noteMode;

    auto triggerChordOn = [&] (int root, float vel, bool leg)
    {
        triggerSynthNoteOn (root, vel, sp, monoLegato && chordMode == 0, leg);
        if (chordMode == 1)      { triggerSynthNoteOn (juce::jmin (127, root + 7), vel * 0.90f, sp, false, false); }
        else if (chordMode == 2) { triggerSynthNoteOn (juce::jmin (127, root + 3), vel * 0.88f, sp, false, false); triggerSynthNoteOn (juce::jmin (127, root + 7), vel * 0.88f, sp, false, false); }
        else if (chordMode == 3) { triggerSynthNoteOn (juce::jmin (127, root + 3), vel * 0.85f, sp, false, false); triggerSynthNoteOn (juce::jmin (127, root + 7), vel * 0.85f, sp, false, false); triggerSynthNoteOn (juce::jmin (127, root + 10), vel * 0.82f, sp, false, false); }
        else if (chordMode == 4) { triggerSynthNoteOn (juce::jmin (127, root + 12), vel * 0.88f, sp, false, false); }
        else if (chordMode == 5) { triggerSynthNoteOn (juce::jmin (127, root + 2), vel * 0.88f, sp, false, false); triggerSynthNoteOn (juce::jmin (127, root + 7), vel * 0.88f, sp, false, false); }
    };
    auto triggerChordOff = [&] (int root)
    {
        static constexpr int kChord[6][4] = { { 0, -1, -1, -1 }, { 0, 7, -1, -1 }, { 0, 3, 7, -1 }, { 0, 3, 7, 10 }, { 0, 12, -1, -1 }, { 0, 2, 7, -1 } };
        const auto& iv = kChord[juce::jlimit (0, 5, chordMode)];
        for (int offs : iv)
        {
            if (offs < 0) continue;
            const int n = juce::jmin (127, root + offs);
            bool needed = false; // still part of the chord of another held key (the released one is not in the list any more)
            for (int held : heldMidiNotes)
                for (int o2 : iv)
                    if (o2 >= 0 && juce::jmin (127, held + o2) == n) needed = true;
            if (! needed) triggerSynthNoteOff (n);
        }
    };

    auto releaseKey = [&] (int note)
    {
        heldMidiNotes.erase (std::remove (heldMidiNotes.begin(), heldMidiNotes.end(), note), heldMidiNotes.end());
        if (! kitMode)
        {
            if (arpOn || seqOn)
            {
                if (heldMidiNotes.empty() && activeSeqNote >= 0) { triggerSynthNoteOff (activeSeqNote); activeSeqNote = -1; liveSeqStep.store (-1); }
            }
            else
            {
                if (monoLegato && chordMode == 0 && ! heldMidiNotes.empty())
                {
                    // Back to the last held key at the current level; releasing a silent key changes nothing
                    const int back = heldMidiNotes.back();
                    const bool sounding = voices[0].isActive();
                    if (! (sounding && voices[0].getMidiNote() == back))
                        triggerSynthNoteOn (back, sounding ? voices[0].getVelocity() : 0.85f, sp, true, true);
                    triggerSynthNoteOff (note);
                }
                else
                    triggerChordOff (note);
            }
        }
    };

    float* outL = buffer.getWritePointer (0);
    float* outR = (buffer.getNumChannels() > 1) ? buffer.getWritePointer (1) : outL;
    auto midiIt = midiMessages.cbegin();
    const auto midiEnd = midiMessages.cend();

    for (int i = 0; i < numSamples; ++i)
    {
        while (midiIt != midiEnd && (*midiIt).samplePosition <= i)
        {
            const auto msg = (*midiIt).getMessage();
            ++midiIt;
            if (msg.isNoteOn())
            {
                const int note = msg.getNoteNumber();
                const float vel = msg.getFloatVelocity();
                if (std::exchange (sustainedKeys[static_cast<size_t> (note)], false)) releaseKey (note); // struck again with the pedal down
                if (lfo1Retrig) { lfoPhase  = 0.0; modCountdown = 0; }
                if (lfo2Retrig) { lfo2Phase = 0.0; modCountdown = 0; }
                const bool wasEmpty = heldMidiNotes.empty();
                // Retrigger on fresh note OR overlapping DAW/Renoise note (>45ms after previous note-on, so chords stay grouped!)
                const bool shouldRetrig = wasEmpty || (samplesSinceLastNoteOn > static_cast<uint64_t> (currentSampleRate * 0.045));
                samplesSinceLastNoteOn = 0;
                if (std::find (heldMidiNotes.begin(), heldMidiNotes.end(), note) == heldMidiNotes.end())
                    heldMidiNotes.push_back (note);

                if (kitMode)
                {
                    if (drumSeqOn && drumKeyTrig)
                    {
                        if (shouldRetrig) { drumPpqAccum = 0.0; lastDrumStep = -1; glitchPpqAccum = 0.0; }
                    }
                    else
                    {
                        const int pad = ((note - 36) % 12 + 12) % 12;
                        handleDrumHit (pad < Hellgate::kNumDrumPads ? pad : (note % Hellgate::kNumDrumPads), vel);
                    }
                }
                else
                {
                    if (shouldRetrig)
                    {
                        gatePpqAccum = 0.0;
                        glitchPpqAccum = 0.0;
                        tranceGate.resetEnv();
                    }
                    if (arpOn || seqOn)
                    {
                        if (shouldRetrig) { seqPpqAccum = 0.0; lastSeqStep = -1; arpIndex = 0; }
                    }
                    else
                    {
                        triggerChordOn (note, vel, ! wasEmpty);
                    }
                }
            }
            else if (msg.isNoteOff())
            {
                if (sustainDown) sustainedKeys[static_cast<size_t> (msg.getNoteNumber())] = true;
                else             releaseKey (msg.getNoteNumber());
            }
            else if (msg.isController() && msg.getControllerNumber() == 64)
            {
                sustainDown = msg.getControllerValue() >= 64;
                if (! sustainDown)
                    for (int k = 0; k < 128; ++k)
                        if (std::exchange (sustainedKeys[static_cast<size_t> (k)], false)) releaseKey (k);
            }
            else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            {
                sustainedKeys.fill (false);
                heldMidiNotes.clear();
                triggerSynthNoteOff (-1);
                activeSeqNote = -1;
            }
        }

        if (modCountdown <= 0) updateModulation();
        --modCountdown;
        modAmpSmooth += ampStep; sp.modAmpMul = modAmpSmooth;
        modPanSmooth += panStep; sp.modPanAdd = modPanSmooth;
        lfoPhase  += lfo1Inc; if (lfoPhase  >= 1.0) { lfoPhase  -= std::floor (lfoPhase);  lfo1Sh = nextSh(); }
        lfo2Phase += lfo2Inc; if (lfo2Phase >= 1.0) { lfo2Phase -= std::floor (lfo2Phase); lfo2Sh = nextSh(); }

        // Sample-accurate Note-Triggered Arp / Pitch Sequencer with Step Count, Staccato Gate % & Swing!
        if (! kitMode && (arpOn || seqOn) && ! heldMidiNotes.empty())
        {
            const double rawSteps = seqPpqAccum / seqStepBeats;
            const double pairIdx  = std::floor (rawSteps * 0.5);
            const double inPair   = rawSteps - pairIdx * 2.0;
            const double split    = 1.0 + static_cast<double> (seqSwing01) * 0.55;
            int64_t stepIdx = 0;
            double  stepFrac = 0.0;
            if (inPair < split)
            {
                stepIdx  = static_cast<int64_t> (pairIdx * 2.0);
                stepFrac = inPair / split;
            }
            else
            {
                stepIdx  = static_cast<int64_t> (pairIdx * 2.0) + 1;
                stepFrac = (inPair - split) / (2.0 - split);
            }

            // Turning SWING up can move the index back by one, that must not start the note a second time.
            // A coarser SEQ DIV moves it back as well, and there it is a new step.
            const bool swingOnly = stepIdx == lastSeqStep - 1 && juce::exactlyEqual (seqStepBeats, lastSeqStepBeats);
            if (stepIdx != lastSeqStep && ! swingOnly)
            {
                lastSeqStep = stepIdx;
                lastSeqStepBeats = seqStepBeats;
                if (activeSeqNote >= 0) { triggerSynthNoteOff (activeSeqNote); activeSeqNote = -1; }

                const int st16 = static_cast<int> (stepIdx % seqSteps);
                liveSeqStep.store (st16, std::memory_order_relaxed);

                if (arpOn)
                {
                    if (synthSeq.getGate (st16))
                    {
                        std::array<int, 128> sorted {};
                        const int numHeld = juce::jmin (128, static_cast<int> (heldMidiNotes.size()));
                        std::copy_n (heldMidiNotes.begin(), numHeld, sorted.begin());
                        std::sort (sorted.begin(), sorted.begin() + numHeld);
                        const int sz = numHeld * arpOct;
                        if (sz > 0)
                        {
                            int pick = 0;
                            if (arpMode == 0) pick = arpIndex % sz;
                            else if (arpMode == 1) pick = (sz - 1) - (arpIndex % sz);
                            else if (arpMode == 2 && sz > 1) { const int cyc = 2 * (sz - 1); const int m = arpIndex % cyc; pick = (m < sz) ? m : (cyc - m); }
                            else pick = static_cast<int> ((stepIdx * 2654435761u) % static_cast<uint64_t> (sz));
                            ++arpIndex;
                            activeSeqNote = juce::jlimit (0, 127, sorted[static_cast<size_t> (pick % numHeld)] + (pick / numHeld) * 12);
                            triggerSynthNoteOn (activeSeqNote, synthSeq.getAccent (st16) ? 1.0f : 0.90f, sp, monoLegato, false);
                        }
                    }
                }
                else if (synthSeq.getGate (st16))
                {
                    const int root = heldMidiNotes.back();
                    activeSeqNote = juce::jlimit (0, 127, root + synthSeq.getPitch (st16));
                    triggerSynthNoteOn (activeSeqNote, synthSeq.getAccent (st16) ? 1.0f : 0.90f, sp, monoLegato, false);
                }
            }
            else if (activeSeqNote >= 0 && stepFrac >= static_cast<double> (seqGateLen01))
            {
                // Tight Staccato Note-Off inside each step (essential for galloping EBM/Aggrotech 16ths!)
                triggerSynthNoteOff (activeSeqNote);
                activeSeqNote = -1;
            }
            seqPpqAccum += ppqPerSample;
        }
        else if (activeSeqNote >= 0)
        {
            triggerSynthNoteOff (activeSeqNote);
            activeSeqNote = -1;
            liveSeqStep.store (-1, std::memory_order_relaxed);
        }

        // Sample-accurate 8x16 Aggrotech Drum Sequencer
        const bool drumRun = kitMode && drumSeqOn && (! drumKeyTrig || ! heldMidiNotes.empty());
        if (drumRun)
        {
            const int64_t dStep = static_cast<int64_t> (std::floor (drumPpqAccum / 0.25));
            if (dStep > lastDrumStep)
            {
                lastDrumStep = dStep;
                const int s16 = static_cast<int> (dStep & 15);
                liveDrumStep.store (s16, std::memory_order_relaxed);
                for (int d = 0; d < Hellgate::kNumDrumPads; ++d)
                    if (drumSeq.getHit (d, s16))
                        handleDrumHit (d, (s16 % 4 == 0) ? 1.0f : 0.86f);
            }
            drumPpqAccum += ppqPerSample;
        }

        // Render Synth Voices + Envelope-Energy-Weighted Polyphonic Headroom Scaling
        // Uses sum(env^2) so quiet release tails in fast 1/16 SEQ/ARP runs NEVER drop volume,
        // while simultaneous multi-note chords still scale by 1/sqrt(N) for 100% clean headroom!
        float sL = 0.0f, sR = 0.0f;
        float activeEnergy = 0.0f;
        for (auto& v : voices)
        {
            if (v.isActive())
            {
                v.renderSample (sL, sR, sp);
                const float e = v.getEnvLevel();
                activeEnergy += e * e;
            }
        }

        const float targetPolyScale = (activeEnergy > 1.0f) ? (1.0f / std::sqrt (activeEnergy)) : 1.0f;
        const float polyCoeff = (targetPolyScale < polyScaleSmooth) ? 0.012f : 0.0005f;
        polyScaleSmooth += polyCoeff * (targetPolyScale - polyScaleSmooth);
        sL *= polyScaleSmooth;
        sR *= polyScaleSmooth;

        if (gateOn)
        {
            int gStep = -1;
            tranceGate.processSample (gatePpqAccum / gateStepBeats, gateDepth, gateLen, gateSmooth, gatePan, sL, sR, gStep, gateSteps);
            liveGateStep.store (gStep, std::memory_order_relaxed);
            gatePpqAccum += ppqPerSample;
        }
        else liveGateStep.store (-1, std::memory_order_relaxed);

        // Render 8 Aggrotech Drum Voices
        float dL = 0.0f, dR = 0.0f;
        for (int d = 0; d < Hellgate::kNumDrumPads; ++d)
            drumVoices[static_cast<size_t> (d)].renderSample (dL, dR, dp[static_cast<size_t> (d)]);

        float mixOutL = sL + dL;
        float mixOutR = sR + dR;

        // DS Thorn-Style 16-Step Glitch Sequencer (runs on Synth & Drums!)
        if (glitchOn)
        {
            int glSt = -1;
            const double glStepSamples = (glitchBeats * 60.0 / bpm) * currentSampleRate;
            glitchSeq.processSample (glitchPpqAccum / glitchBeats, glStepSamples, glitchMix, mixOutL, mixOutR, glSt, glitchSteps);
            liveGlitchStep.store (glSt, std::memory_order_relaxed);
            glitchPpqAccum += ppqPerSample;
        }
        else liveGlitchStep.store (-1, std::memory_order_relaxed);

        outL[i] = mixOutL;
        outR[i] = mixOutR;
        ++samplesSinceLastNoteOn;
    }
    liveLfo1.store (lfo1Val, std::memory_order_relaxed);
    liveLfo2.store (lfo2Val, std::memory_order_relaxed);

    // Studio Master FX Chain + 3-Band EQ + Low-Cut + 4/4 Sidechain Club Ducker + Macros
    const bool  dlySync = apvts.getRawParameterValue ("delaySync")->load() > 0.5f;
    const float dlyMs = dlySync
        ? static_cast<float> (Hellgate::divisionToBeats (static_cast<int> (apvts.getRawParameterValue ("delayDiv")->load())) * (60000.0 / bpm))
        : apvts.getRawParameterValue ("delayMs")->load();

    const double beatPhase01 = (dawSync && dawPpq >= 0.0) ? (dawPpq - std::floor (dawPpq)) : (duckPpqAccum - std::floor (duckPpqAccum));
    duckPpqAccum = std::fmod (duckPpqAccum + ppqPerSample * static_cast<double> (numSamples), 4.0);

    masterFx.processBlock (outL, outR, numSamples,
        (apvts.getRawParameterValue ("distOn")->load() > 0.5f) || (macAgg > 0.02f),
        static_cast<int> (apvts.getRawParameterValue ("distMode")->load()),
        juce::jlimit (0.0f, 24.0f, apvts.getRawParameterValue ("distDrive")->load() + macAgg * 12.0f),
        juce::jlimit (0.0f, 1.0f,  apvts.getRawParameterValue ("distMix")->load() * 0.01f + macAgg * 0.45f),
        juce::jlimit (0.0f, 1.0f,  apvts.getRawParameterValue ("phaserMix")->load() * 0.01f + macMot * 0.35f),
        juce::jlimit (0.0f, 1.0f,  apvts.getRawParameterValue ("chorusMix")->load() * 0.01f + macSpc * 0.35f),
        dlyMs,
        apvts.getRawParameterValue ("delayFb")->load() * 0.01f,
        juce::jlimit (0.0f, 1.0f,  apvts.getRawParameterValue ("delayMix")->load() * 0.01f + macSpc * 0.32f),
        apvts.getRawParameterValue ("revSize")->load() * 0.01f,
        apvts.getRawParameterValue ("revDamp")->load() * 0.01f,
        juce::jlimit (0.0f, 1.0f,  apvts.getRawParameterValue ("revShimmer")->load() * 0.01f + macSpc * 0.35f),
        juce::jlimit (0.0f, 1.0f,  apvts.getRawParameterValue ("revMix")->load() * 0.01f + macSpc * 0.40f),
        juce::jlimit (0.0f, 1.0f,  apvts.getRawParameterValue ("analogWarmth")->load() * 0.01f + juce::jmax (0.0f, -macDC) * 0.50f),
        juce::jlimit (0.0f, 1.0f,  apvts.getRawParameterValue ("coldAir")->load() * 0.01f + juce::jmax (0.0f, macDC) * 0.55f),
        apvts.getRawParameterValue ("lowCutHz")->load(),
        apvts.getRawParameterValue ("eqLowDb")->load(),
        apvts.getRawParameterValue ("eqMidDb")->load(),
        apvts.getRawParameterValue ("eqHighDb")->load(),
        apvts.getRawParameterValue ("duckAmt")->load() * 0.01f,
        beatPhase01, ppqPerSample,
        apvts.getRawParameterValue ("bassMono")->load() > 0.5f,
        apvts.getRawParameterValue ("pumpAmt")->load() * 0.01f,
        apvts.getRawParameterValue ("masterGain")->load());

    // Telemetry & Scope
    float pkL = 0.0f, pkR = 0.0f;
    int vox = 0; for (const auto& v : voices) if (v.isActive()) ++vox;
    activeVoiceCount.store (vox, std::memory_order_relaxed);
    for (int i = 0; i < numSamples; ++i)
    {
        pkL = juce::jmax (pkL, std::abs (outL[i]));
        pkR = juce::jmax (pkR, std::abs (outR[i]));
        if (++scopeDecim >= 4)
        {
            scopeDecim = 0;
            const int w = scopeWriteIdx.load (std::memory_order_relaxed);
            scopeRing[static_cast<size_t> (w)] = 0.5f * (outL[i] + outR[i]);
            scopeWriteIdx.store ((w + 1) % kScopeSize, std::memory_order_relaxed);
        }
    }
    outputPeakL.store (juce::jmax (pkL, outputPeakL.load (std::memory_order_relaxed) * 0.85f), std::memory_order_relaxed);
    outputPeakR.store (juce::jmax (pkR, outputPeakR.load (std::memory_order_relaxed) * 0.85f), std::memory_order_relaxed);
}

//==============================================================================
// Helpers, Randomizers, Undo, A/B, Presets & State
//==============================================================================
void HellgateAudioProcessor::setParamPlain (const juce::String& pid, float plainVal)
{
    if (auto* p = apvts.getParameter (pid))
        p->setValueNotifyingHost (p->convertTo0to1 (plainVal));
}

void HellgateAudioProcessor::pushUndoSnapshot()
{
    juce::MemoryBlock mb; getStateInformation (mb);
    undoStack.push_back (std::move (mb));
    if (undoStack.size() > 24) undoStack.erase (undoStack.begin());
}

bool HellgateAudioProcessor::undoLastChange()
{
    if (undoStack.empty()) return false;
    auto mb = std::move (undoStack.back()); undoStack.pop_back();
    applyState (mb.getData(), static_cast<int> (mb.getSize()), false);
    return true;
}

void HellgateAudioProcessor::toggleABSlot()
{
    juce::MemoryBlock cur; getStateInformation (cur);
    if (! slotBActive) { slotAState = cur; slotBActive = true;  if (slotBState.getSize() > 0) applyState (slotBState.getData(), static_cast<int> (slotBState.getSize()), false); }
    else               { slotBState = cur; slotBActive = false; if (slotAState.getSize() > 0) applyState (slotAState.getData(), static_cast<int> (slotAState.getSize()), false); }
}

void HellgateAudioProcessor::copyToOtherABSlot()
{
    juce::MemoryBlock cur; getStateInformation (cur);
    if (! slotBActive) slotBState = cur; else slotAState = cur;
}

static int pickRandomFactoryInCategory (const char* category)
{
    const auto& bank = Hellgate::getFactoryPresetTable();
    std::vector<int> matches;
    matches.reserve (300);
    for (int i = 0; i < static_cast<int> (bank.size()); ++i)
        if (juce::String (bank[static_cast<size_t> (i)].category) == category)
            matches.push_back (i);
    if (matches.empty()) return 0;
    std::mt19937 r (std::random_device{}());
    return matches[static_cast<size_t> (std::uniform_int_distribution<size_t> (0, matches.size() - 1) (r))];
}

void HellgateAudioProcessor::rndLead()
{
    pushUndoSnapshot();
    loadFactoryPreset (pickRandomFactoryInCategory ("Brutal Leads & Saws"));
    setCurrentPresetMeta (Hellgate::PresetManager::generateCyberName() + " Lead", "Brutal Leads & Saws", { "Brutal", "Hypersaw", "Cold" });
}

void HellgateAudioProcessor::rndMysticalLead()
{
    pushUndoSnapshot();
    loadFactoryPreset (pickRandomFactoryInCategory ("Dark & Mystical Leads"));
    setCurrentPresetMeta (Hellgate::PresetManager::generateCyberName() + " Mystic", "Dark & Mystical Leads", { "Mystical", "Analog", "Cold" });
}

void HellgateAudioProcessor::rndBass()
{
    pushUndoSnapshot();
    loadFactoryPreset (pickRandomFactoryInCategory ("Industrial & EBM Basses"));
    setCurrentPresetMeta (Hellgate::PresetManager::generateCyberName() + " Bass", "Industrial & EBM Basses", { "Analog", "Brutal", "Cold" });
}

void HellgateAudioProcessor::rndReverseBass()
{
    pushUndoSnapshot();
    loadFactoryPreset (pickRandomFactoryInCategory ("Reverse & Sub Basses"));
    setCurrentPresetMeta (Hellgate::PresetManager::generateCyberName() + " RevBass", "Reverse & Sub Basses", { "Hardstyle", "Analog", "Brutal" });
}

void HellgateAudioProcessor::rndAcid()
{
    pushUndoSnapshot();
    loadFactoryPreset (pickRandomFactoryInCategory ("Acid 303 & Diode"));
    setCurrentPresetMeta (Hellgate::PresetManager::generateCyberName() + " 303", "Acid 303 & Diode", { "Acid", "Analog", "Brutal" });
}

void HellgateAudioProcessor::rndCyberPad()
{
    pushUndoSnapshot();
    loadFactoryPreset (pickRandomFactoryInCategory ("Dark & Mystical Pads"));
    setCurrentPresetMeta (Hellgate::PresetManager::generateCyberName() + " Pad", "Dark & Mystical Pads", { "Pad", "Mystical", "Analog" });
}

void HellgateAudioProcessor::rndGatePad()
{
    pushUndoSnapshot();
    // Non-destructive: keeps your current synth sound intact and applies a fresh Trance Gate pattern!
    setParamPlain ("kitMode", 0.0f);
    setParamPlain ("gateOn", 1.0f);
    if (apvts.getRawParameterValue ("gateDepth")->load() < 50.0f)
        setParamPlain ("gateDepth", 88.0f);
    tranceGate.randomize();
}

void HellgateAudioProcessor::rndDarkPad()
{
    pushUndoSnapshot();
    loadFactoryPreset (pickRandomFactoryInCategory ("Gothic Choirs & Drones"));
    setCurrentPresetMeta (Hellgate::PresetManager::generateCyberName() + " Choir", "Gothic Choirs & Drones", { "Choir", "Mystical", "Cold" });
}

void HellgateAudioProcessor::rndArpSeq()
{
    pushUndoSnapshot();
    // Non-destructive: keeps your current synth sound intact and applies a fresh Dark Pitch Sequence!
    const int sc  = static_cast<int> (apvts.getRawParameterValue ("seqScale")->load());
    const int nSt = juce::jlimit (2, 16, static_cast<int> (apvts.getRawParameterValue ("seqSteps")->load()));
    setParamPlain ("kitMode", 0.0f);
    setParamPlain ("seqOn", 1.0f);
    synthSeq.randomize (sc, nSt);
}

void HellgateAudioProcessor::rndCyberFx()
{
    pushUndoSnapshot();
    loadFactoryPreset (pickRandomFactoryInCategory ("Cyber & Dark FX"));
    setCurrentPresetMeta (Hellgate::PresetManager::generateCyberName() + " FX", "Cyber & Dark FX", { "FX", "Cold", "Brutal" });
}

void HellgateAudioProcessor::rndDrumKit()
{
    pushUndoSnapshot();
    loadFactoryPreset (pickRandomFactoryInCategory ("Aggrotech Drum Kits"));
    setCurrentPresetMeta (Hellgate::PresetManager::generateCyberName() + " Kit", "Aggrotech Drum Kits", { "Drums", "Brutal", "Hardstyle" });
}

void HellgateAudioProcessor::rndDrumKitSoundsOnly()
{
    pushUndoSnapshot();
    std::mt19937 r (std::random_device{}());
    auto rF = [&] (float a, float b) { return std::uniform_real_distribution<float> (a, b) (r); };
    for (int d = 0; d < Hellgate::kNumDrumPads; ++d)
    {
        const juce::String dp = "D" + juce::String (d) + "_";
        setParamPlain (dp + "model", static_cast<float> (std::uniform_int_distribution<int> (0, 49) (r)));
        setParamPlain (dp + "pitch", (d <= 1) ? rF (45, 55) : rF (36, 64));
        setParamPlain (dp + "decay", (d == 0) ? rF (40, 66) : (d == 1 ? rF (46, 74) : rF (25, 62)));
        setParamPlain (dp + "tone",  (d == 1) ? rF (65, 95) : rF (42, 88));
        setParamPlain (dp + "drive", (d == 0) ? rF (18, 55) : rF (12, 45));
    }
}

void HellgateAudioProcessor::rndDrumPad (int padIdx)
{
    if (padIdx < 0 || padIdx >= Hellgate::kNumDrumPads) return;
    pushUndoSnapshot();
    std::mt19937 r (std::random_device{}());
    auto rF = [&] (float a, float b) { return std::uniform_real_distribution<float> (a, b) (r); };
    const juce::String dp = "D" + juce::String (padIdx) + "_";
    setParamPlain (dp + "model", static_cast<float> (std::uniform_int_distribution<int> (0, 49) (r)));
    setParamPlain (dp + "pitch", rF (35, 65));
    setParamPlain (dp + "decay", rF (30, 76));
    setParamPlain (dp + "tone",  rF (45, 95));
    setParamPlain (dp + "drive", rF (15, 65));
}

void HellgateAudioProcessor::rndDrumSeq()
{
    pushUndoSnapshot();
    setParamPlain ("kitMode", 1.0f);
    setParamPlain ("drumSeqOn", 1.0f);
    drumSeq.randomize();
}

void HellgateAudioProcessor::mutatePatch()
{
    pushUndoSnapshot();
    std::mt19937 r (std::random_device{}());
    std::uniform_real_distribution<float> d (-0.08f, 0.08f);
    const bool isKit = apvts.getRawParameterValue ("kitMode")->load() > 0.5f;

    // Strictly musical timbre/tone/space mutation (NEVER touches pitch, semitones, tuning, filter/osc modes, or master volume!)
    static const std::set<juce::String> kMusicalSynthIds {
        "osc1WtPos", "osc1WarpAmt", "osc1Detune", "osc1Spread",
        "osc2WtPos", "osc2Detune", "analogDrift",
        "fltCut", "fltRes", "fltDrive", "fltEnvAmt",
        "ampD", "ampR", "fltD",
        "phaserMix", "chorusMix", "delayMix", "revMix", "revShimmer",
        "analogWarmth", "coldAir"
    };

    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
        {
            const auto id = rp->getParameterID();
            if (isKit)
            {
                if (id.endsWith ("_decay") || id.endsWith ("_tone") || id.endsWith ("_drive"))
                    rp->setValueNotifyingHost (juce::jlimit (0.05f, 0.95f, rp->getValue() + d (r)));
            }
            else if (kMusicalSynthIds.count (id) > 0)
            {
                rp->setValueNotifyingHost (juce::jlimit (0.02f, 0.96f, rp->getValue() + d (r)));
            }
        }
}

void HellgateAudioProcessor::loadFactoryPreset (int factoryIdx)
{
    const auto& table = Hellgate::getFactoryPresetTable();
    if (factoryIdx >= 0 && factoryIdx < static_cast<int> (table.size()))
    {
        const auto& info = table[static_cast<size_t> (factoryIdx)];
        const juce::String cat (info.category);
        const bool isDrumPreset = cat.contains ("Drum");
        const bool isDrumKitOnly = (cat == "Aggrotech Drum Kits");
        const bool isArpPreset  = (cat == "Dark Arps & Sequences");
        const bool isGatePreset = (cat == "Trance Gate & Stutter");

        // Preserve user's active SEQ / ARP, TRANCE GATE, GLITCH SEQ, DRUM SEQ & global locks when auditioning new sounds!
        const bool wasSeqOn     = apvts.getRawParameterValue ("seqOn")->load() > 0.5f;
        const bool wasArpOn     = apvts.getRawParameterValue ("arpOn")->load() > 0.5f;
        const float prevSeqDiv  = apvts.getRawParameterValue ("seqDiv")->load();
        const float prevSeqStp  = apvts.getRawParameterValue ("seqSteps")->load();
        const float prevSeqGt   = apvts.getRawParameterValue ("seqGateLen")->load();
        const float prevSeqSw   = apvts.getRawParameterValue ("seqSwing")->load();
        const float prevSeqSc   = apvts.getRawParameterValue ("seqScale")->load();
        const float prevArpM    = apvts.getRawParameterValue ("arpMode")->load();
        const float prevArpOct  = apvts.getRawParameterValue ("arpOct")->load();
        const float prevGlide   = apvts.getRawParameterValue ("glideOn")->load();

        const bool wasGateOn    = apvts.getRawParameterValue ("gateOn")->load() > 0.5f;
        const float prevGateStp = apvts.getRawParameterValue ("gateSteps")->load();
        const float prevGateDiv = apvts.getRawParameterValue ("gateDiv")->load();
        const float prevGateDep = apvts.getRawParameterValue ("gateDepth")->load();
        const float prevGateLen = apvts.getRawParameterValue ("gateLen")->load();
        const float prevGateSm  = apvts.getRawParameterValue ("gateSmooth")->load();
        const float prevGatePan = apvts.getRawParameterValue ("gatePan")->load();

        const bool wasGlitchOn  = apvts.getRawParameterValue ("glitchOn")->load() > 0.5f;
        const float prevGlStp   = apvts.getRawParameterValue ("glitchSteps")->load();
        const float prevGlDiv   = apvts.getRawParameterValue ("glitchDiv")->load();
        const float prevGlMix   = apvts.getRawParameterValue ("glitchMix")->load();

        const bool wasDrumSeqOn  = apvts.getRawParameterValue ("drumSeqOn")->load() > 0.5f;
        const float prevDrumKey  = apvts.getRawParameterValue ("drumKeyTrig")->load();
        const float prevBeatLock = apvts.getRawParameterValue ("drumBeatLock")->load();
        const bool keepDrumBeat  = (wasDrumSeqOn && isDrumKitOnly) || (prevBeatLock > 0.5f);

        // Snapshot current step patterns so auditioning sounds/kits keeps the user's rhythmic patterns!
        std::array<bool, 16> savedG {}, savedA {};
        std::array<int, 16>  savedP {}, savedGate {}, savedGlitch {};
        std::array<std::array<bool, 16>, Hellgate::kNumDrumPads> savedDrum {};
        if (wasSeqOn && ! isDrumPreset && ! isArpPreset)
            for (int i = 0; i < 16; ++i) { savedG[i] = synthSeq.getGate (i); savedP[i] = synthSeq.getPitch (i); savedA[i] = synthSeq.getAccent (i); }
        if (wasGateOn && ! isDrumPreset && ! isGatePreset)
            for (int i = 0; i < 16; ++i) savedGate[i] = tranceGate.getStep (i);
        if (wasGlitchOn)
            for (int i = 0; i < 16; ++i) savedGlitch[i] = glitchSeq.getStep (i);
        if (keepDrumBeat)
            for (int d = 0; d < Hellgate::kNumDrumPads; ++d)
                for (int s = 0; s < 16; ++s) savedDrum[static_cast<size_t> (d)][static_cast<size_t> (s)] = drumSeq.getHit (d, s);

        setCurrentPresetMeta (info.name, info.category, Hellgate::getFactoryPresetTags (info));
        { const juce::ScopedLock sl (metaLock); currentFactoryIdx = factoryIdx; currentPresetFile = juce::File(); }
        Hellgate::applyCuratedFactoryPreset (info,
            [this] (const juce::String& pid, float v) { setParamPlain (pid, v); },
            tranceGate, synthSeq, drumSeq);

        // Always keep the user's global GLIDE ON/OFF & LOCK BEAT states!
        setParamPlain ("glideOn",      prevGlide);
        setParamPlain ("drumBeatLock", prevBeatLock);

        if (isDrumPreset && (wasDrumSeqOn || prevBeatLock > 0.5f))
            setParamPlain ("drumKeyTrig", prevDrumKey);

        if (keepDrumBeat)
        {
            for (int d = 0; d < Hellgate::kNumDrumPads; ++d)
                for (int s = 0; s < 16; ++s) drumSeq.setHit (d, s, savedDrum[static_cast<size_t> (d)][static_cast<size_t> (s)]);
            if (isDrumPreset && wasDrumSeqOn)
                setParamPlain ("drumSeqOn", 1.0f);
        }

        if (! isDrumPreset && ! isArpPreset && (wasSeqOn || wasArpOn))
        {
            setParamPlain ("seqOn",      wasSeqOn ? 1.0f : 0.0f);
            setParamPlain ("arpOn",      wasArpOn ? 1.0f : 0.0f);
            setParamPlain ("seqDiv",     prevSeqDiv);
            setParamPlain ("seqSteps",   prevSeqStp);
            setParamPlain ("seqGateLen", prevSeqGt);
            setParamPlain ("seqSwing",   prevSeqSw);
            setParamPlain ("seqScale",   prevSeqSc);
            setParamPlain ("arpMode",    prevArpM);
            setParamPlain ("arpOct",     prevArpOct);
            if (wasSeqOn)
                for (int i = 0; i < 16; ++i) synthSeq.setStep (i, savedG[i], savedP[i], savedA[i]);
        }

        if (! isDrumPreset && ! isGatePreset && wasGateOn)
        {
            setParamPlain ("gateOn",     1.0f);
            setParamPlain ("gateSteps",  prevGateStp);
            setParamPlain ("gateDiv",    prevGateDiv);
            setParamPlain ("gateDepth",  prevGateDep);
            setParamPlain ("gateLen",    prevGateLen);
            setParamPlain ("gateSmooth", prevGateSm);
            setParamPlain ("gatePan",    prevGatePan);
            for (int i = 0; i < 16; ++i) tranceGate.setStep (i, savedGate[i]);
        }

        if (wasGlitchOn)
        {
            setParamPlain ("glitchOn",    1.0f);
            setParamPlain ("glitchSteps", prevGlStp);
            setParamPlain ("glitchDiv",   prevGlDiv);
            setParamPlain ("glitchMix",   prevGlMix);
            for (int i = 0; i < 16; ++i) glitchSeq.setStep (i, savedGlitch[i]);
        }
    }
}

void HellgateAudioProcessor::stepPreset (int delta)
{
    const auto all = presetManager.scanAllPresets();
    if (all.empty()) return;
    const auto fCat = getBrowseCategory();
    std::vector<Hellgate::PresetEntry> pool;
    for (const auto& e : all) if (fCat == "All" || e.category == fCat) pool.push_back (e);
    if (pool.empty()) pool = all;
    juce::String cur; int curIdx = -1; juce::File curFile;
    { const juce::ScopedLock sl (metaLock); cur = currentPresetName; curIdx = currentFactoryIdx; curFile = currentPresetFile; }
    int idx = -1;
    for (int i = 0; i < static_cast<int> (pool.size()); ++i)
    {
        const auto& p = pool[static_cast<size_t> (i)];
        if (p.name == cur && (p.isFactory ? (p.factoryIdx == curIdx) : (p.file == curFile))) { idx = i; break; }
    }
    if (idx < 0)
        for (int i = 0; i < static_cast<int> (pool.size()); ++i) if (pool[static_cast<size_t> (i)].name == cur) { idx = i; break; }
    const int n = static_cast<int> (pool.size());
    int next = (idx < 0) ? (delta >= 0 ? 0 : n - 1) : ((idx + delta) % n + n) % n;
    for (int tries = 0; tries < n; ++tries) // an unreadable user file is skipped
    {
        const auto& e = pool[static_cast<size_t> (next)];
        if (e.isFactory) { loadFactoryPreset (e.factoryIdx); return; }
        if (loadHellgatePresetFile (e.file)) return;
        next = ((next + (delta >= 0 ? 1 : -1)) % n + n) % n;
    }
}

bool HellgateAudioProcessor::saveHellgatePreset (const juce::String& name, const juce::String& cat, const juce::StringArray& tags, bool fav)
{
    const auto safe = juce::File::createLegalFileName (name.replace ("#", "").replace ("'", "")).trim();
    if (safe.isEmpty()) return false;
    auto f = Hellgate::PresetManager::getPresetsDir().getChildFile (safe + ".hgate");
    std::unique_ptr<juce::XmlElement> xml (apvts.copyState().createXml());
    if (xml == nullptr) return false;
    auto* m = xml->createNewChildElement ("HellgateMeta");
    m->setAttribute ("name", name); m->setAttribute ("category", cat);
    m->setAttribute ("tags", tags.joinIntoString (",")); m->setAttribute ("favorite", fav ? 1 : 0);
    tranceGate.writeToXml (*xml); synthSeq.writeToXml (*xml); glitchSeq.writeToXml (*xml); drumSeq.writeToXml (*xml);
    if (xml->writeTo (f))
    {
        setCurrentPresetMeta (name, cat, tags);
        const juce::ScopedLock sl (metaLock); currentFactoryIdx = -1; currentPresetFile = f;
        return true;
    }
    return false;
}

bool HellgateAudioProcessor::quickSaveCurrentPreset()
{
    return saveHellgatePreset (Hellgate::PresetManager::generateUnusedCyberName(), getCurrentPresetCategory(), getCurrentPresetTags(), false);
}

bool HellgateAudioProcessor::loadHellgatePresetFile (const juce::File& file)
{
    if (! file.existsAsFile()) return false;
    if (auto xml = juce::XmlDocument::parse (file))
    {
        const bool wasSeqOn     = apvts.getRawParameterValue ("seqOn")->load() > 0.5f;
        const bool wasArpOn     = apvts.getRawParameterValue ("arpOn")->load() > 0.5f;
        const float prevSeqDiv  = apvts.getRawParameterValue ("seqDiv")->load();
        const float prevSeqStp  = apvts.getRawParameterValue ("seqSteps")->load();
        const float prevSeqGt   = apvts.getRawParameterValue ("seqGateLen")->load();
        const float prevSeqSw   = apvts.getRawParameterValue ("seqSwing")->load();
        const float prevSeqSc   = apvts.getRawParameterValue ("seqScale")->load();
        const float prevArpM    = apvts.getRawParameterValue ("arpMode")->load();
        const float prevArpOct  = apvts.getRawParameterValue ("arpOct")->load();
        const float prevGlide   = apvts.getRawParameterValue ("glideOn")->load();

        const bool wasGateOn    = apvts.getRawParameterValue ("gateOn")->load() > 0.5f;
        const float prevGateStp = apvts.getRawParameterValue ("gateSteps")->load();
        const float prevGateDiv = apvts.getRawParameterValue ("gateDiv")->load();
        const float prevGateDep = apvts.getRawParameterValue ("gateDepth")->load();
        const float prevGateLen = apvts.getRawParameterValue ("gateLen")->load();
        const float prevGateSm  = apvts.getRawParameterValue ("gateSmooth")->load();
        const float prevGatePan = apvts.getRawParameterValue ("gatePan")->load();

        const bool wasGlitchOn  = apvts.getRawParameterValue ("glitchOn")->load() > 0.5f;
        const float prevGlStp   = apvts.getRawParameterValue ("glitchSteps")->load();
        const float prevGlDiv   = apvts.getRawParameterValue ("glitchDiv")->load();
        const float prevGlMix   = apvts.getRawParameterValue ("glitchMix")->load();

        const bool wasDrumSeqOn  = apvts.getRawParameterValue ("drumSeqOn")->load() > 0.5f;
        const float prevDrumKey  = apvts.getRawParameterValue ("drumKeyTrig")->load();
        const float prevBeatLock = apvts.getRawParameterValue ("drumBeatLock")->load();

        juce::String loadedCat;
        if (const auto* m = Hellgate::getLastChildByName (*xml, "HellgateMeta"))
        {
            juce::StringArray t; t.addTokens (m->getStringAttribute ("tags"), ",", ""); t.removeEmptyStrings (true);
            loadedCat = m->getStringAttribute ("category", "Brutal Leads & Saws");
            setCurrentPresetMeta (m->getStringAttribute ("name", file.getFileNameWithoutExtension()), loadedCat, t);
        }
        else setCurrentPresetMeta (file.getFileNameWithoutExtension(), "Brutal Leads & Saws", {});
        { const juce::ScopedLock sl (metaLock); currentFactoryIdx = -1; currentPresetFile = file; }

        const bool isDrumPreset  = loadedCat.contains ("Drum");
        const bool isDrumKitOnly = (loadedCat == "Aggrotech Drum Kits");
        const bool isArpPreset   = (loadedCat == "Dark Arps & Sequences");
        const bool isGatePreset  = (loadedCat == "Trance Gate & Stutter");
        const bool keepDrumBeat  = (wasDrumSeqOn && isDrumKitOnly) || (prevBeatLock > 0.5f);

        if (! (wasGateOn && ! isDrumPreset && ! isGatePreset))
            tranceGate.readFromXml (*xml);
        if (! (wasSeqOn && ! isDrumPreset && ! isArpPreset))
            synthSeq.readFromXml (*xml);
        if (! wasGlitchOn)
            glitchSeq.readFromXml (*xml);
        if (! keepDrumBeat)
            drumSeq.readFromXml (*xml);
        apvts.replaceState (Hellgate::getParameterState (*xml));

        setParamPlain ("glideOn",      prevGlide);
        setParamPlain ("drumBeatLock", prevBeatLock);
        if (isDrumPreset && (wasDrumSeqOn || prevBeatLock > 0.5f))
            setParamPlain ("drumKeyTrig", prevDrumKey);
        if (isDrumPreset && keepDrumBeat && wasDrumSeqOn)
            setParamPlain ("drumSeqOn", 1.0f);
        if (! isDrumPreset && ! isArpPreset && (wasSeqOn || wasArpOn))
        {
            setParamPlain ("seqOn",      wasSeqOn ? 1.0f : 0.0f);
            setParamPlain ("arpOn",      wasArpOn ? 1.0f : 0.0f);
            setParamPlain ("seqDiv",     prevSeqDiv);
            setParamPlain ("seqSteps",   prevSeqStp);
            setParamPlain ("seqGateLen", prevSeqGt);
            setParamPlain ("seqSwing",   prevSeqSw);
            setParamPlain ("seqScale",   prevSeqSc);
            setParamPlain ("arpMode",    prevArpM);
            setParamPlain ("arpOct",     prevArpOct);
        }
        if (! isDrumPreset && ! isGatePreset && wasGateOn)
        {
            setParamPlain ("gateOn",     1.0f);
            setParamPlain ("gateSteps",  prevGateStp);
            setParamPlain ("gateDiv",    prevGateDiv);
            setParamPlain ("gateDepth",  prevGateDep);
            setParamPlain ("gateLen",    prevGateLen);
            setParamPlain ("gateSmooth", prevGateSm);
            setParamPlain ("gatePan",    prevGatePan);
        }
        if (wasGlitchOn)
        {
            setParamPlain ("glitchOn",    1.0f);
            setParamPlain ("glitchSteps", prevGlStp);
            setParamPlain ("glitchDiv",   prevGlDiv);
            setParamPlain ("glitchMix",   prevGlMix);
        }
        return true;
    }
    return false;
}

void HellgateAudioProcessor::startMidiLearn (const juce::String& pid) { if (auto* p = apvts.getParameter (pid)) learningParam.store (p, std::memory_order_release); }
void HellgateAudioProcessor::cancelMidiLearn() noexcept { learningParam.store (nullptr, std::memory_order_release); }
bool HellgateAudioProcessor::isLearningParam (const juce::String& pid) const noexcept { auto* p = apvts.getParameter (pid); return p != nullptr && learningParam.load (std::memory_order_acquire) == p; }
juce::String HellgateAudioProcessor::getMidiLearnParamName() const { if (auto* p = learningParam.load (std::memory_order_acquire)) return p->getName (40); return {}; }
int HellgateAudioProcessor::getMidiCcForParam (const juce::String& pid) const noexcept
{
    auto* p = apvts.getParameter (pid); if (p == nullptr) return -1;
    for (int cc = 0; cc < 128; ++cc) if (ccParamMap[static_cast<size_t> (cc)].load (std::memory_order_acquire) == p) return cc;
    return -1;
}
void HellgateAudioProcessor::clearMidiLearnForParam (const juce::String& pid) noexcept
{
    auto* p = apvts.getParameter (pid); if (p == nullptr) return;
    for (auto& slot : ccParamMap) if (slot.load (std::memory_order_acquire) == p) slot.store (nullptr, std::memory_order_release);
}

void HellgateAudioProcessor::pushUiMidiNote (int note, bool isOn, float vel) noexcept
{
    int s1, n1, s2, n2; uiMidiFifo.prepareToWrite (1, s1, n1, s2, n2);
    if (n1 > 0) uiMidiBuf[static_cast<size_t> (s1)] = { static_cast<uint8_t> (note), static_cast<uint8_t> (vel * 127.0f), static_cast<uint8_t> (isOn ? 1 : 0) };
    uiMidiFifo.finishedWrite (n1);
}

void HellgateAudioProcessor::triggerDrumPadFromUi (int padIdx, float vel) noexcept
{
    int s1, n1, s2, n2; uiPadFifo.prepareToWrite (1, s1, n1, s2, n2);
    if (n1 > 0) uiPadBuf[static_cast<size_t> (s1)] = { static_cast<uint8_t> (padIdx), static_cast<uint8_t> (vel * 127.0f), 1 };
    uiPadFifo.finishedWrite (n1);
}

void HellgateAudioProcessor::writeMidiLearnToXml (juce::XmlElement& parent) const
{
    auto* el = parent.createNewChildElement ("MidiLearn");
    for (int cc = 0; cc < 128; ++cc)
        if (auto* p = ccParamMap[static_cast<size_t> (cc)].load (std::memory_order_acquire))
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            {
                auto* m = el->createNewChildElement ("Map");
                m->setAttribute ("cc", cc); m->setAttribute ("id", rp->getParameterID());
            }
}

void HellgateAudioProcessor::readMidiLearnFromXml (const juce::XmlElement& parent)
{
    for (auto& s : ccParamMap) s.store (nullptr, std::memory_order_relaxed);
    if (const auto* el = Hellgate::getLastChildByName (parent, "MidiLearn"))
        for (const auto* m : el->getChildWithTagNameIterator ("Map"))
        {
            const int cc = m->getIntAttribute ("cc", -1);
            if (cc >= 0 && cc < 128)
                if (auto* p = apvts.getParameter (m->getStringAttribute ("id")))
                    ccParamMap[static_cast<size_t> (cc)].store (p, std::memory_order_release);
        }
}

void HellgateAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    std::unique_ptr<juce::XmlElement> xml (apvts.copyState().createXml());
    if (xml != nullptr)
    {
        auto* m = xml->createNewChildElement ("HellgateMeta");
        m->setAttribute ("name", getCurrentPresetName());
        m->setAttribute ("category", getCurrentPresetCategory());
        m->setAttribute ("tags", getCurrentPresetTags().joinIntoString (","));
        { const juce::ScopedLock sl (metaLock); m->setAttribute ("factoryIdx", currentFactoryIdx); }
        tranceGate.writeToXml (*xml); synthSeq.writeToXml (*xml); glitchSeq.writeToXml (*xml); drumSeq.writeToXml (*xml);
        writeMidiLearnToXml (*xml);
        copyXmlToBinary (*xml, destData);
    }
}

void HellgateAudioProcessor::setStateInformation (const void* data, int sizeInBytes) { applyState (data, sizeInBytes, true); }

// Undo and A/B restore the sound only and keep the current MIDI Learn assignments
void HellgateAudioProcessor::applyState (const void* data, int sizeInBytes, bool restoreMidiLearn)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (const auto* m = Hellgate::getLastChildByName (*xml, "HellgateMeta"))
        {
            juce::StringArray t; t.addTokens (m->getStringAttribute ("tags"), ",", ""); t.removeEmptyStrings (true);
            setCurrentPresetMeta (m->getStringAttribute ("name", "Hellgate Patch"),
                                  m->getStringAttribute ("category", "Brutal Leads & Saws"), t);
            const juce::ScopedLock sl (metaLock); // names are not unique, < and > need the index
            currentFactoryIdx = m->getIntAttribute ("factoryIdx", -1); currentPresetFile = juce::File();
        }
        tranceGate.readFromXml (*xml); synthSeq.readFromXml (*xml); glitchSeq.readFromXml (*xml); drumSeq.readFromXml (*xml);
        if (restoreMidiLearn) readMidiLearnFromXml (*xml);
        apvts.replaceState (Hellgate::getParameterState (*xml));
    }
}

juce::AudioProcessorEditor* HellgateAudioProcessor::createEditor() { return new HellgateAudioProcessorEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HellgateAudioProcessor(); }
