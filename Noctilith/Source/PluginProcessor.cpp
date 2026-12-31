#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    // Everything stored next to the parameters. Must not end up in apvts.state, or later saves contain stale copies
    void removeCustomStateChildren (juce::XmlElement& xml)
    {
        for (const char* name : { "GrimoireMeta", "RitualSeq", "SampleLayers", "CustomWavetables", "MidiLearn", "LayerFlags" })
            xml.deleteAllChildElementsWithTagName (name);
    }
}

NoctilithAudioProcessor::NoctilithAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor (BusesProperties()
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "NoctilithState", createParameterLayout())
#endif
{
    for (auto& e : magicEyeLevels)
        e.store (0.0f);
    for (auto& lk : layerLocked)
        lk.store (false);
    for (auto& sl : layerSoloed)
        sl.store (false);
    for (auto& cc : ccParamMap)
        cc.store (nullptr, std::memory_order_relaxed);
    for (auto& n : liveActiveNotes)
        n.store (false, std::memory_order_relaxed);

    for (int l = 0; l < Noctilith::kNumLayers; ++l)
    {
        const juce::String pre = "L" + juce::String (l) + "_";
        auto& lp = layerParams[static_cast<size_t> (l)];
        lp.on       = apvts.getRawParameterValue (pre + "on");
        lp.engine   = apvts.getRawParameterValue (pre + "engine");
        lp.wt       = apvts.getRawParameterValue (pre + "wt");
        lp.noise    = apvts.getRawParameterValue (pre + "noise");
        lp.smpMode  = apvts.getRawParameterValue (pre + "smpMode");
        lp.level    = apvts.getRawParameterValue (pre + "level");
        lp.morph    = apvts.getRawParameterValue (pre + "morph");
        lp.semi     = apvts.getRawParameterValue (pre + "semi");
        lp.detune   = apvts.getRawParameterValue (pre + "detune");
        lp.pan      = apvts.getRawParameterValue (pre + "pan");
        lp.rev      = apvts.getRawParameterValue (pre + "rev");
        lp.key      = apvts.getRawParameterValue (pre + "key");
        lp.smpStart = apvts.getRawParameterValue (pre + "smpStart");
        lp.smpEnd   = apvts.getRawParameterValue (pre + "smpEnd");
    }
    for (int m = 0; m < 6; ++m)
    {
        const juce::String mp = "mod" + juce::String (m) + "_";
        auto& ptrs = modParams[static_cast<size_t> (m)];
        ptrs.src = apvts.getRawParameterValue (mp + "src");
        ptrs.dst = apvts.getRawParameterValue (mp + "dst");
        ptrs.amt = apvts.getRawParameterValue (mp + "amt");
    }

    loadFactoryPreset (0);
}

NoctilithAudioProcessor::~NoctilithAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout NoctilithAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    // --- Ritual Cockpit Macros & X/Y Morph Orb ---
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "morphX", 1 }, "Ritual X", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "morphY", 1 }, "Ritual Y", juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "xyDepth", 1 }, "X/Y Morph Depth", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 85.0f));

    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "macroDarkness", 1 }, "Macro: Darkness", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 32.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "macroCorrupt", 1 }, "Macro: Corrupt", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 20.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "macroDrift", 1 }, "Macro: Drift", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 45.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "macroAbyss", 1 }, "Macro: Abyss", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 58.0f));

    // --- Drone Hold Mode ---
    p.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "droneOn", 1 }, "Drone Latch", false));
    p.push_back (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "droneRoot", 1 }, "Drone Root Note", 24, 60, 36)); // C1..C4 (default C2=36)
    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "droneInterval", 1 }, "Drone Interval",
        juce::StringArray { "Unison (Single)", "Fifth (+7)", "Tritone (+6)", "Minor 2nd (+1)", "Sub Oct (-12)" }, 2));

    // --- 4 Independent Sound Layers (A=0, B=1, C=2, D=3) ---
    const char* layerLabels[4] = { "A", "B", "C", "D" };
    const int defEngine[4]     = { 0, 0, 2, 3 }; // WT, WT, Noise/Foley, Sub-FM
    const int defWT[4]         = { 0, 12, 7, 1 };
    const float defSemi[4]     = { 0.0f, 7.0f, 0.0f, -12.0f };
    const float defPan[4]      = { -0.35f, 0.35f, 0.0f, 0.0f };

    for (int l = 0; l < Noctilith::kNumLayers; ++l)
    {
        const juce::String pre = "L" + juce::String (l) + "_";
        const juce::String lbl = "Layer " + juce::String (layerLabels[l]) + " ";

        p.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { pre + "on", 1 }, lbl + "Enabled", true));
        p.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { pre + "engine", 1 }, lbl + "Engine",
            juce::StringArray { "Wavetable", "Sample/Gran", "Noise/Foley", "Sub/FM" }, defEngine[l]));
        p.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { pre + "wt", 1 }, lbl + "Wavetable",
            Noctilith::getWavetableNames(), defWT[l]));
        p.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { pre + "noise", 1 }, lbl + "Noise Mode",
            Noctilith::getNoiseModeNames(), l % Noctilith::kNumNoiseModes));
        p.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { pre + "smpMode", 1 }, lbl + "Sample Mode",
            juce::StringArray { "XFade Loop", "Granular", "One-Shot" }, 0));
        p.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { pre + "level", 1 }, lbl + "Level", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 82.0f));
        p.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { pre + "morph", 1 }, lbl + "Morph", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 35.0f));
        p.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { pre + "semi", 1 }, lbl + "Pitch (ST)", juce::NormalisableRange<float> (-24.0f, 24.0f, 1.0f), defSemi[l]));
        p.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { pre + "detune", 1 }, lbl + "Detune (ct)", juce::NormalisableRange<float> (-50.0f, 50.0f, 0.5f), (l == 1 ? 8.0f : 0.0f)));
        p.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { pre + "pan", 1 }, lbl + "Pan", juce::NormalisableRange<float> (-100.0f, 100.0f, 1.0f), defPan[l] * 100.0f));
        p.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { pre + "rev", 1 }, lbl + "Reverse", false));
        p.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { pre + "key", 1 }, lbl + "Keytrack", true));
        p.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { pre + "smpStart", 1 }, lbl + "Sample Start", juce::NormalisableRange<float> (0.0f, 0.95f, 0.001f), 0.0f));
        p.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { pre + "smpEnd", 1 }, lbl + "Sample End", juce::NormalisableRange<float> (0.05f, 1.0f, 0.001f), 1.0f));
    }

    // --- Amp ADSR ---
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "envAttack", 1 }, "Attack (s)", juce::NormalisableRange<float> (0.005f, 6.0f, 0.005f, 0.45f), 0.65f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "envDecay", 1 }, "Decay (s)", juce::NormalisableRange<float> (0.02f, 6.0f, 0.01f, 0.45f), 1.4f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "envSustain", 1 }, "Sustain (%)", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 88.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "envRelease", 1 }, "Release (s)", juce::NormalisableRange<float> (0.05f, 10.0f, 0.01f, 0.45f), 3.2f));

    // --- Tab 2: Corrupt & Filter ---
    p.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "filterOn", 1 }, "Filter Active", true));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "filterMode", 1 }, "Filter Mode",
        juce::StringArray { "Dark Lowpass", "Hollow Bandpass", "Ghost Formant", "Cold Highpass" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filterCutoff", 1 }, "Filter Cutoff (Hz)", juce::NormalisableRange<float> (60.0f, 16000.0f, 1.0f, 0.35f), 2600.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filterReso", 1 }, "Filter Resonance", juce::NormalisableRange<float> (0.5f, 4.2f, 0.02f), 1.15f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filterFmAmt", 1 }, "Filter FM (%)", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filterFmHz", 1 }, "Filter FM Freq (Hz)", juce::NormalisableRange<float> (20.0f, 600.0f, 1.0f, 0.5f), 95.0f));

    p.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "resOn", 1 }, "Waterphone Resonator", false));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "resHz", 1 }, "Resonator Pitch (Hz)", juce::NormalisableRange<float> (45.0f, 520.0f, 0.5f, 0.5f), 132.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "resDecay", 1 }, "Resonator Decay (%)", juce::NormalisableRange<float> (20.0f, 94.0f, 0.5f), 78.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "resDiss", 1 }, "Resonator Horror (%)", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 55.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "resMix", 1 }, "Resonator Mix (%)", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 42.0f));

    p.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "dissOn", 1 }, "Inharmonic Shift", false));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "dissHz", 1 }, "Inharmonic Hz", juce::NormalisableRange<float> (-220.0f, 220.0f, 0.5f), 12.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "dissMix", 1 }, "Inharmonic Mix (%)", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 40.0f));

    p.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "tapeOn", 1 }, "Broken Tape", false));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "tapeWow", 1 }, "Tape Wow/Flutter", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 38.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "tapeDegrade", 1 }, "Tape Degrade", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 30.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "tapeDropout", 1 }, "Tape Dropouts", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 18.0f));

    p.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "driveOn", 1 }, "Industrial Drive", false));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "driveMode", 1 }, "Drive Type",
        juce::StringArray { "Dark Tube", "Cold Diode", "Fold Chaos", "Fuzz Scream" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "driveDb", 1 }, "Drive (dB)", juce::NormalisableRange<float> (0.0f, 34.0f, 0.2f), 12.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "driveMix", 1 }, "Drive Mix (%)", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 60.0f));

    // --- Tab 3: Chaos & Modulation ---
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "orbitRate", 1 }, "X/Y Orbit Rate (Hz)", juce::NormalisableRange<float> (0.01f, 2.0f, 0.005f, 0.45f), 0.09f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "orbitDepth", 1 }, "X/Y Orbit Depth (%)", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 52.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lfo1Rate", 1 }, "LFO 1 Filter (Hz)", juce::NormalisableRange<float> (0.02f, 8.0f, 0.01f, 0.4f), 0.14f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lfo1ToFilter", 1 }, "LFO 1 -> Filter (%)", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 32.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lfo2Rate", 1 }, "LFO 2 Morph (Hz)", juce::NormalisableRange<float> (0.02f, 6.0f, 0.01f, 0.4f), 0.11f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lfo2ToMorph", 1 }, "LFO 2 -> Morph (%)", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 45.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "chaosDepth", 1 }, "Chaos Drift (%)", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 38.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "uncannyDetune", 1 }, "Uncanny Detune (%)", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 18.0f));

    // --- 6-Slot Free Modulation Matrix ---
    const juce::StringArray modSources { "Off", "LFO 1", "LFO 2", "Chaos Drift", "Modwheel CC1", "Velocity" };
    const juce::StringArray modTargets {
        "Filter Cutoff", "Filter FM", "Layer Morph", "Ritual X", "Ritual Y",
        "Waterphone Hz", "Inharmonic Hz", "Tape Wow", "Shimmer Amt", "Space Rotation"
    };
    const int defSrc[6]   = { 3, 4, 0, 0, 0, 0 }; // Slot 0: Chaos -> Waterphone/Morph, Slot 1: Modwheel -> Filter
    const int defDst[6]   = { 2, 0, 5, 6, 7, 8 };
    const float defAmt[6] = { 22.0f, 45.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    for (int m = 0; m < 6; ++m)
    {
        const juce::String mp = "mod" + juce::String (m) + "_";
        p.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { mp + "src", 1 }, "Mod " + juce::String (m + 1) + " Src", modSources, defSrc[m]));
        p.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { mp + "dst", 1 }, "Mod " + juce::String (m + 1) + " Dst", modTargets, defDst[m]));
        p.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { mp + "amt", 1 }, "Mod " + juce::String (m + 1) + " Amt",
            juce::NormalisableRange<float> (-100.0f, 100.0f, 1.0f), defAmt[m]));
    }

    // --- Tab 4: Ritual Sequencer / Dark Arpeggiator ---
    p.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "seqOn", 1 }, "Ritual Seq Active", false));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "seqArpMode", 1 }, "Arp Mode",
        juce::StringArray { "Step Offset", "Chord Up", "Chord Down", "Random Walk", "Chaos Drift", "Chord Pulse" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "seqRate", 1 }, "Seq Rate",
        juce::StringArray { "1/2 Slow", "1/4 Ritual", "1/8 Pulse", "1/16 Dark" }, 2));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "seqScale", 1 }, "Dark Scale",
        juce::StringArray { "Chromatic Horror", "Phrygian", "Locrian", "Diminished", "Whole-Tone", "Tritone Ritual" }, 1));
    p.push_back (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "seqSteps", 1 }, "Seq Length", 1, 16, 16));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "seqBpm", 1 }, "Fallback BPM", juce::NormalisableRange<float> (45.0f, 180.0f, 0.5f), 90.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "seqDetune", 1 }, "Step Micro-Detune (ct)", juce::NormalisableRange<float> (0.0f, 45.0f, 0.5f), 6.0f));

    // --- Tab 5: Abyss Space ---
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbSize", 1 }, "Abyss Size (%)", juce::NormalisableRange<float> (15.0f, 98.0f, 0.5f), 88.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbDamp", 1 }, "Abyss Damp (%)", juce::NormalisableRange<float> (15.0f, 95.0f, 0.5f), 68.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbMix", 1 }, "Abyss Mix (%)", juce::NormalisableRange<float> (0.0f, 95.0f, 0.5f), 50.0f));
    p.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "reverbFreeze", 1 }, "Abyss Freeze", false));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "subShimmer", 1 }, "Shimmer Amount (%)", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 38.0f));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "shimmerMode", 1 }, "Shimmer Interval",
        juce::StringArray { "-12 ST Sub", "-7 ST Dark 5th", "+6 ST Tritone", "+7 ST Fifth", "+12 ST Ghost" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "spaceRotRate", 1 }, "Space Rot Hz", juce::NormalisableRange<float> (0.02f, 2.5f, 0.01f, 0.45f), 0.14f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "spaceRotDepth", 1 }, "Space Rot (%)", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 32.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "delayTime", 1 }, "Dark Delay (ms)", juce::NormalisableRange<float> (60.0f, 1400.0f, 1.0f, 0.5f), 480.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "delayFb", 1 }, "Delay Feedback (%)", juce::NormalisableRange<float> (0.0f, 86.0f, 0.5f), 46.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "delayMix", 1 }, "Delay Mix (%)", juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 26.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "subBoost", 1 }, "Sub Enhancer (dB)", juce::NormalisableRange<float> (0.0f, 12.0f, 0.2f), 3.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "masterGain", 1 }, "Master Gain (dB)", juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f));

    return { p.begin(), p.end() };
}

const juce::String NoctilithAudioProcessor::getName() const { return JucePlugin_Name; }
bool NoctilithAudioProcessor::acceptsMidi() const { return true; }
bool NoctilithAudioProcessor::producesMidi() const { return false; }
bool NoctilithAudioProcessor::isMidiEffect() const { return false; }
double NoctilithAudioProcessor::getTailLengthSeconds() const { return 8.0; }
int NoctilithAudioProcessor::getNumPrograms() { return 1; }
int NoctilithAudioProcessor::getCurrentProgram() { return 0; }
void NoctilithAudioProcessor::setCurrentProgram (int) {}
const juce::String NoctilithAudioProcessor::getProgramName (int) { return {}; }
void NoctilithAudioProcessor::changeProgramName (int, const juce::String&) {}

void NoctilithAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = (sampleRate > 1000.0) ? sampleRate : 44100.0;
    for (int i = 0; i < kMaxVoices; ++i)
        voices[static_cast<size_t> (i)].prepare (currentSampleRate, static_cast<uint32_t> (i + 1));

    fxChain.prepare (currentSampleRate, samplesPerBlock);
    prevDroneOn = false;
    activeDroneNote1 = activeDroneNote2 = -1;
    lastSeqSubTrigger = -1;
    activeSeqNotes.clear();
    heldMidiNotes.clear();
    sustainDown = false; sustainedKeys.fill (false);
    activeSeqNotes.reserve (128);
    heldMidiNotes.reserve (128);
    prevSeqOn = false;
    arpChordIndex = 0;
    rampMorphX = -1.0f;
}

void NoctilithAudioProcessor::releaseResources()
{
    for (auto& v : voices) v.reset();
    fxChain.reset();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool NoctilithAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}
#endif

void NoctilithAudioProcessor::triggerNoteOn (int midiNote, float velocity, bool isDrone,
                                             const Noctilith::SynthVoiceParams& vp,
                                             const std::array<std::shared_ptr<const Noctilith::SampleAsset>, Noctilith::kNumLayers>& samples,
                                             float microDetuneCents)
{
    const int startIdx = isDrone ? 8 : 0;
    const int endIdx   = isDrone ? kMaxVoices : 8;

    // Free voice first, then the oldest one that is only fading out, and a held note only if there is nothing else
    Noctilith::NoctilithVoice* chosen = nullptr;
    uint64_t oldestAge = 0;
    bool chosenReleasing = false;

    for (int i = startIdx; i < endIdx; ++i)
    {
        auto& v = voices[static_cast<size_t> (i)];
        if (! v.isActive())
        {
            chosen = &v;
            break;
        }
        const bool rel = v.isReleasing();
        if (chosen == nullptr || (rel && ! chosenReleasing) || (rel == chosenReleasing && v.getAge() >= oldestAge))
        {
            oldestAge = v.getAge();
            chosen = &v;
            chosenReleasing = rel;
        }
    }

    if (chosen != nullptr)
        chosen->startNote (midiNote, velocity, isDrone, vp, samples, microDetuneCents);
}

void NoctilithAudioProcessor::triggerNoteOff (int midiNote, bool isDrone)
{
    const int startIdx = isDrone ? 8 : 0;
    const int endIdx   = isDrone ? kMaxVoices : 8;

    for (int i = startIdx; i < endIdx; ++i)
    {
        auto& v = voices[static_cast<size_t> (i)];
        if (v.isActive() && (midiNote < 0 || v.getMidiNote() == midiNote))
            v.stopNote (true);
    }
}

// Note-offs that arrive while bypassed would be lost and leave the notes hanging afterwards
void NoctilithAudioProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    buffer.clear();
    for (auto& v : voices) v.reset();
    heldMidiNotes.clear();
    sustainDown = false; sustainedKeys.fill (false);
    activeSeqNotes.clear();
    lastSeqSubTrigger = -1;
    prevDroneOn = false; // a latched drone starts again afterwards
}

void NoctilithAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0)
        return;

    // 1. Snapshot Layer Samples & Custom Wavetables (once per block)
    std::array<std::shared_ptr<const Noctilith::SampleAsset>, Noctilith::kNumLayers> blockSamples;
    std::array<std::shared_ptr<const Noctilith::CustomWavetableAsset>, Noctilith::kNumLayers> blockCustomWts;
    for (int l = 0; l < Noctilith::kNumLayers; ++l)
    {
        blockSamples[static_cast<size_t> (l)]   = samplePool.getLayerSample (l);
        blockCustomWts[static_cast<size_t> (l)] = wavetableBank.getCustomWavetableForLayer (l);
    }

    // Drain Lock-Free On-Screen Mini-Keyboard MIDI Events into midiMessages
    uint32_t uiReadIdx = uiMidiRead.load (std::memory_order_relaxed);
    const uint32_t uiWriteIdx = uiMidiWrite.load (std::memory_order_acquire);
    int uiEventPos = 0; // releases go to the block end, so a quick click inside one block still sounds
    while (uiReadIdx != uiWriteIdx)
    {
        const auto ev = uiMidiQueue[uiReadIdx % kUiMidiQueueSize];
        if (ev.isOn != 0)
            midiMessages.addEvent (juce::MidiMessage::noteOn (1, static_cast<int> (ev.note), static_cast<juce::uint8> (ev.vel)), uiEventPos);
        else
        {
            uiEventPos = numSamples - 1;
            midiMessages.addEvent (juce::MidiMessage::noteOff (1, static_cast<int> (ev.note)), uiEventPos);
        }
        ++uiReadIdx;
    }
    uiMidiRead.store (uiReadIdx, std::memory_order_release);

    // 2. Gather Synth & FX Parameters
    const float macroDrift = apvts.getRawParameterValue ("macroDrift")->load() * 0.01f;
    const float baseMorphX = apvts.getRawParameterValue ("morphX")->load();
    const float baseMorphY = apvts.getRawParameterValue ("morphY")->load();

    // Advance slow organic LFOs & Chaos Random-Walk once per block
    const double blockSec = static_cast<double> (numSamples) / currentSampleRate;
    const double orbitRate = static_cast<double> (apvts.getRawParameterValue ("orbitRate")->load());
    const float  orbitDepth = apvts.getRawParameterValue ("orbitDepth")->load() * 0.01f * (0.25f + 0.95f * macroDrift);
    const double lfo1Rate  = static_cast<double> (apvts.getRawParameterValue ("lfo1Rate")->load());
    const double lfo2Rate  = static_cast<double> (apvts.getRawParameterValue ("lfo2Rate")->load());
    const float  chaosAmt  = apvts.getRawParameterValue ("chaosDepth")->load() * 0.01f * (0.3f + 0.9f * macroDrift);

    orbitPhase = std::fmod (orbitPhase + orbitRate * blockSec, 1.0);
    orbitPhaseY = std::fmod (orbitPhaseY + orbitRate * 1.618 * blockSec, 1.0); // own phase: no jump when X wraps
    lfo1Phase  = std::fmod (lfo1Phase  + lfo1Rate  * blockSec, 1.0);
    lfo2Phase  = std::fmod (lfo2Phase  + lfo2Rate  * blockSec, 1.0);

    // Smooth Chaos Random-Walk (changes target organically every ~0.8 - 2.5 sec)
    chaosCounter += numSamples;
    if (chaosCounter >= static_cast<int> (currentSampleRate * 1.1))
    {
        chaosCounter = 0;
        modRng = modRng * 1664525u + 1013904223u;
        chaosTarget = (static_cast<float> ((modRng >> 8) & 0xFFFFu) / 32767.5f) - 1.0f;
    }
    const float chaosSmooth = static_cast<float> (std::exp (-blockSec / 0.25)); // same speed at every block size
    chaosValue = chaosValue * chaosSmooth + chaosTarget * (1.0f - chaosSmooth);

    const float lfo1Val = static_cast<float> (std::sin (lfo1Phase * juce::MathConstants<double>::twoPi));
    const float lfo2Val = static_cast<float> (std::sin (lfo2Phase * juce::MathConstants<double>::twoPi));

    // Evaluate 6-Slot Free Modulation Matrix (0..9 destinations)
    const float srcVals[6] = { 0.0f, lfo1Val, lfo2Val, chaosValue, midiModWheel, lastMidiVelocity };
    std::array<float, 10> modDest {};
    for (int m = 0; m < 6; ++m)
    {
        const auto& ptrs = modParams[static_cast<size_t> (m)];
        const int srcIdx = juce::jlimit (0, 5, static_cast<int> (ptrs.src->load()));
        const int dstIdx = juce::jlimit (0, 9, static_cast<int> (ptrs.dst->load()));
        const float amt  = ptrs.amt->load() * 0.01f;
        if (srcIdx > 0 && std::abs (amt) > 0.001f)
            modDest[static_cast<size_t> (dstIdx)] += srcVals[srcIdx] * amt;
    }

    // Lissajous figure-8 eldritch orbit + Mod Matrix Ritual X/Y!
    const float orbX = static_cast<float> (std::sin (orbitPhase * juce::MathConstants<double>::twoPi)) * 0.45f * orbitDepth
                     + chaosValue * 0.16f * chaosAmt + modDest[3] * 0.5f;
    const float orbY = static_cast<float> (std::sin (orbitPhaseY * juce::MathConstants<double>::twoPi)) * 0.45f * orbitDepth
                     - chaosValue * 0.14f * chaosAmt + modDest[4] * 0.5f;

    const float effMorphX = juce::jlimit (0.0f, 1.0f, baseMorphX + orbX);
    const float effMorphY = juce::jlimit (0.0f, 1.0f, baseMorphY + orbY);

    liveMorphX.store (effMorphX, std::memory_order_relaxed);
    liveMorphY.store (effMorphY, std::memory_order_relaxed);

    magicEyeLevels[0].store ((1.0f - effMorphX) * (1.0f - effMorphY), std::memory_order_relaxed);
    magicEyeLevels[1].store (effMorphX          * (1.0f - effMorphY), std::memory_order_relaxed);
    magicEyeLevels[2].store ((1.0f - effMorphX) * effMorphY,          std::memory_order_relaxed);
    magicEyeLevels[3].store (effMorphX          * effMorphY,          std::memory_order_relaxed);

    Noctilith::SynthVoiceParams vp;
    vp.morphX         = effMorphX;
    vp.morphY         = effMorphY;
    vp.xyDepth        = apvts.getRawParameterValue ("xyDepth")->load() * 0.01f;
    vp.attackSec      = apvts.getRawParameterValue ("envAttack")->load();
    vp.decaySec       = apvts.getRawParameterValue ("envDecay")->load();
    vp.sustain        = apvts.getRawParameterValue ("envSustain")->load() * 0.01f;
    vp.releaseSec     = apvts.getRawParameterValue ("envRelease")->load();
    vp.uncannyDetune  = apvts.getRawParameterValue ("uncannyDetune")->load() * 0.01f * (0.4f + 0.8f * macroDrift);
    vp.morphModOffset = lfo2Val * (apvts.getRawParameterValue ("lfo2ToMorph")->load() * 0.0045f)
                      + chaosValue * chaosAmt * 0.18f + modDest[2] * 0.45f;

    vp.pitchBendSemi = pitchBendSemi;

    // Ramp the block-rate modulation per sample (one step per block is audible with large buffers)
    const float morphXT = vp.morphX, morphYT = vp.morphY, morphModT = vp.morphModOffset;
    if (rampMorphX < 0.0f) { rampMorphX = morphXT; rampMorphY = morphYT; rampMorphMod = morphModT; }
    const float invBlock = 1.0f / static_cast<float> (numSamples);
    const float morphXStep = (morphXT - rampMorphX) * invBlock, morphYStep = (morphYT - rampMorphY) * invBlock, morphModStep = (morphModT - rampMorphMod) * invBlock;
    vp.morphX = rampMorphX; vp.morphY = rampMorphY; vp.morphModOffset = rampMorphMod;
    rampMorphX = morphXT; rampMorphY = morphYT; rampMorphMod = morphModT;

    vp.anySolo = false;
    for (int l = 0; l < Noctilith::kNumLayers; ++l)
    {
        const auto& ptrs = layerParams[static_cast<size_t> (l)];
        auto& lp = vp.layers[static_cast<size_t> (l)];
        lp.enabled        = ptrs.on->load() > 0.5f;
        lp.solo           = isLayerSoloed (l);
        if (lp.solo) vp.anySolo = true;
        lp.engineType     = static_cast<int> (ptrs.engine->load());
        lp.wavetableIdx   = static_cast<int> (ptrs.wt->load());
        lp.noiseModeIdx   = static_cast<int> (ptrs.noise->load());
        lp.samplePlayMode = static_cast<int> (ptrs.smpMode->load());
        lp.level          = ptrs.level->load() * 0.01f;
        lp.morph          = ptrs.morph->load() * 0.01f;
        lp.semi           = ptrs.semi->load();
        lp.detuneCents    = ptrs.detune->load();
        lp.pan            = ptrs.pan->load() * 0.01f;
        lp.reverse        = ptrs.rev->load() > 0.5f;
        lp.keytrack       = ptrs.key->load() > 0.5f;
        lp.sampleStart    = ptrs.smpStart->load();
        lp.sampleEnd      = ptrs.smpEnd->load();
    }

    // 3. Handle Drone Latch Switch (Root + Sinister Interval)
    const bool droneOn     = apvts.getRawParameterValue ("droneOn")->load() > 0.5f;
    const int  droneRoot   = static_cast<int> (apvts.getRawParameterValue ("droneRoot")->load());
    const int  droneIntIdx = static_cast<int> (apvts.getRawParameterValue ("droneInterval")->load());
    static constexpr int kDroneIntervals[5] = { 0, 7, 6, 1, -12 };
    const int targetDrone2 = (droneIntIdx == 0) ? -1 : juce::jlimit (12, 96, droneRoot + kDroneIntervals[juce::jlimit (0, 4, droneIntIdx)]);

    if (droneOn && (! prevDroneOn || activeDroneNote1 != droneRoot || activeDroneNote2 != targetDrone2))
    {
        triggerNoteOff (-1, true);
        activeDroneNote1 = droneRoot;
        activeDroneNote2 = targetDrone2;
        triggerNoteOn (activeDroneNote1, 0.85f, true, vp, blockSamples);
        if (activeDroneNote2 >= 0)
            triggerNoteOn (activeDroneNote2, 0.68f, true, vp, blockSamples);
    }
    else if (! droneOn && prevDroneOn)
    {
        triggerNoteOff (-1, true);
        activeDroneNote1 = activeDroneNote2 = -1;
    }
    prevDroneOn = droneOn;

    const bool seqOn = apvts.getRawParameterValue ("seqOn")->load() > 0.5f;
    if (seqOn != prevSeqOn)
    {
        // Keys held across the switch would never get their note-off
        triggerNoteOff (-1, false);
        activeSeqNotes.clear();
        prevSeqOn = seqOn;
    }
    if (panicRequested.exchange (false, std::memory_order_acq_rel))
    {
        heldMidiNotes.clear();
        sustainedKeys.fill (false);
        triggerNoteOff (-1, false);
    }

    // Transport for the sequencer
    double bpm = static_cast<double> (apvts.getRawParameterValue ("seqBpm")->load());
    bool hostPlaying = false;
    double hostPpq = seqPpqAccum;

    if (auto* ph = getPlayHead())
    {
        if (const auto pos = ph->getPosition())
        {
            if (const auto hb = pos->getBpm())
                if (*hb > 20.0 && *hb < 400.0) bpm = *hb;
            hostPlaying = pos->getIsPlaying();
            if (hostPlaying)
                if (const auto hp = pos->getPpqPosition()) hostPpq = *hp;
        }
    }
    const double ppqPerSample = (bpm / 60.0) / currentSampleRate;

    // 5. Ritual Dark Sequencer & True Chord Arpeggiator (with Ratchets & Micro-Detune!)
    // Evaluated at sample position pos, returns the number of samples until it has to run again
    const auto updateSequencer = [&] (int pos) -> int
    {
        const bool seqShouldRun = seqOn && (hostPlaying || ! heldMidiNotes.empty() || droneOn);
        if (seqShouldRun)
        {
            static constexpr double kRatePpq[4] = { 2.0, 1.0, 0.5, 0.25 };
            const int arpMode   = static_cast<int> (apvts.getRawParameterValue ("seqArpMode")->load());
            const int rateIdx   = static_cast<int> (apvts.getRawParameterValue ("seqRate")->load());
            const int scaleIdx  = static_cast<int> (apvts.getRawParameterValue ("seqScale")->load());
            const int seqLen    = juce::jlimit (1, 16, static_cast<int> (apvts.getRawParameterValue ("seqSteps")->load()));
            const float microDt = apvts.getRawParameterValue ("seqDetune")->load();
            const double stepPpq = kRatePpq[juce::jlimit (0, 3, rateIdx)];

            const double curPpq = hostPlaying ? hostPpq + static_cast<double> (pos) * ppqPerSample : seqPpqAccum;
            if (curPpq < -1.0e-6) // host count-in: step 1 belongs to position 0
            {
                for (int n : activeSeqNotes)
                    triggerNoteOff (n, false);
                activeSeqNotes.clear();
                lastSeqSubTrigger = -1;
                return juce::jlimit (1, numSamples - pos, static_cast<int> (std::ceil (-curPpq / ppqPerSample)));
            }

            const double stepFloat = juce::jmax (0.0, curPpq) / stepPpq + 1.0e-6; // rounding guard at step edges
            const juce::int64 absoluteStep = static_cast<juce::int64> (std::floor (stepFloat));
            const int curStep = static_cast<int> (absoluteStep % seqLen);
            const double stepFrac = stepFloat - std::floor (stepFloat);
            liveSeqStep.store (curStep, std::memory_order_relaxed);

            const auto& st = ritualSeq.getStep (curStep);
            const int rat = juce::jlimit (1, 3, st.ratchet.load (std::memory_order_relaxed));
            const int subIdx = juce::jlimit (0, rat - 1, static_cast<int> (stepFrac * static_cast<double> (rat)));
            const juce::int64 combinedTriggerId = absoluteStep * 4 + subIdx; // absolute, so a 1-step sequence repeats too

            if (combinedTriggerId != lastSeqSubTrigger)
            {
                lastSeqSubTrigger = combinedTriggerId;

                for (int n : activeSeqNotes)
                    triggerNoteOff (n, false);
                activeSeqNotes.clear();

                if (st.active.load (std::memory_order_relaxed))
                {
                    modRng = modRng * 1664525u + 1013904223u;
                    const float rProb = static_cast<float> ((modRng >> 8) & 0xFFFFu) / 65535.0f;
                    if (rProb <= st.probability.load (std::memory_order_relaxed))
                    {
                        modRng = modRng * 1664525u + 1013904223u;
                        const float dtRand = ((static_cast<float> ((modRng >> 8) & 0xFFFFu) / 32767.5f) - 1.0f) * microDt;
                        const float vel = st.accent.load() ? 0.96f : 0.70f;
                        const int qOff = Noctilith::RitualSeqData::quantizeToDarkScale (st.pitchOffset.load(), scaleIdx);

                        if (arpMode == 5 && ! heldMidiNotes.empty()) // Chord Pulse!
                        {
                            for (int chordNote : heldMidiNotes)
                            {
                                const int n = juce::jlimit (18, 96, chordNote + (qOff / 12) * 12);
                                triggerNoteOn (n, vel, false, vp, blockSamples, dtRand);
                                activeSeqNotes.push_back (n);
                            }
                        }
                        else
                        {
                            int chosenNote = heldMidiNotes.empty() ? droneRoot : heldMidiNotes[0];
                            if (! heldMidiNotes.empty())
                            {
                                const int nHeld = static_cast<int> (heldMidiNotes.size());
                                if (arpMode == 1) // Chord Up
                                {
                                    arpChordIndex = (arpChordIndex + 1) % nHeld;
                                    chosenNote = heldMidiNotes[static_cast<size_t> (arpChordIndex)] + qOff;
                                }
                                else if (arpMode == 2) // Chord Down
                                {
                                    arpChordIndex = (arpChordIndex - 1 + nHeld) % nHeld;
                                    chosenNote = heldMidiNotes[static_cast<size_t> (arpChordIndex)] + qOff;
                                }
                                else if (arpMode == 3) // Random Walk
                                {
                                    modRng = modRng * 1664525u + 1013904223u;
                                    arpChordIndex = (arpChordIndex + ((modRng & 1u) ? 1 : (nHeld - 1))) % nHeld;
                                    chosenNote = heldMidiNotes[static_cast<size_t> (arpChordIndex)] + qOff;
                                }
                                else if (arpMode == 4) // Chaos Drift
                                {
                                    modRng = modRng * 1664525u + 1013904223u;
                                    const int rIdx = static_cast<int> ((modRng >> 8) % static_cast<uint32_t> (nHeld));
                                    const int octShift = (static_cast<int> ((modRng >> 16) % 3u) - 1) * 12;
                                    chosenNote = heldMidiNotes[static_cast<size_t> (rIdx)] + octShift + qOff;
                                }
                                else // Step Offset
                                {
                                    chosenNote = heldMidiRootNote + qOff;
                                }
                            }
                            else
                            {
                                chosenNote = droneRoot + qOff;
                            }

                            const int clampedNote = juce::jlimit (18, 96, chosenNote);
                            triggerNoteOn (clampedNote, vel, false, vp, blockSamples, dtRand);
                            activeSeqNotes.push_back (clampedNote);
                        }
                    }
                }
            }

            const double nextEdge = static_cast<double> (absoluteStep) + static_cast<double> (subIdx + 1) / static_cast<double> (rat);
            return juce::jlimit (1, numSamples - pos, static_cast<int> (std::ceil ((nextEdge - stepFloat) * stepPpq / ppqPerSample)));
        }
        else
        {
            if (! activeSeqNotes.empty())
            {
                for (int n : activeSeqNotes)
                    triggerNoteOff (n, false);
                activeSeqNotes.clear();
            }
            lastSeqSubTrigger = -1;
            if (! hostPlaying) seqPpqAccum = 0.0; // the next key starts at step 1, not somewhere inside the pattern
            liveSeqStep.store (-1, std::memory_order_relaxed);
        }
        return numSamples - pos;
    };

    // 6. Render Active Voices up to a sample position, so notes start and stop exactly where they belong
    float* outL = buffer.getWritePointer (0);
    float* outR = (buffer.getNumChannels() > 1) ? buffer.getWritePointer (1) : outL;
    const float driftWave = lfo2Val * 0.6f + chaosValue * 0.4f;
    int renderPos = 0;

    const auto renderUpTo = [&] (int endPos)
    {
        while (renderPos < endPos)
        {
            const int segmentEnd = juce::jmin (endPos, renderPos + updateSequencer (renderPos));
            if (! hostPlaying && seqOn && (droneOn || ! heldMidiNotes.empty()))
                seqPpqAccum += static_cast<double> (segmentEnd - renderPos) * ppqPerSample; // no wrap: 64 beats are no whole number of e.g. 12-step patterns

            for (int i = renderPos; i < segmentEnd; ++i)
            {
                float sL = 0.0f, sR = 0.0f;
                vp.morphX += morphXStep; vp.morphY += morphYStep; vp.morphModOffset += morphModStep;
                for (auto& v : voices)
                    if (v.isActive())
                        v.renderSample (sL, sR, vp, wavetableBank, blockCustomWts, blockSamples, driftWave);

                outL[i] = sL;
                if (outR != outL) outR[i] = sR;
            }
            renderPos = segmentEnd;
        }
    };

    // 4. Process Incoming MIDI Events (Poly + Modwheel CC1 + Velocity + Chord Arp tracking!)
    const auto releaseKey = [&] (int note)
    {
        heldMidiNotes.erase (std::remove (heldMidiNotes.begin(), heldMidiNotes.end(), note), heldMidiNotes.end());
        if (! seqOn)
            triggerNoteOff (note, false);
    };
    for (const auto metadata : midiMessages)
    {
        renderUpTo (juce::jlimit (0, numSamples, metadata.samplePosition));

        const auto msg = metadata.getMessage();
        if (msg.isAllNotesOff() || msg.isAllSoundOff()) // are controllers too, so test them first
        {
            sustainedKeys.fill (false);
            heldMidiNotes.clear();
            triggerNoteOff (-1, false);
        }
        else if (msg.isPitchWheel())
        {
            pitchBendSemi = static_cast<float> (msg.getPitchWheelValue() - 8192) / 8192.0f * 2.0f;
            vp.pitchBendSemi = pitchBendSemi;
        }
        else if (msg.isController() && msg.getControllerNumber() < 120) // 120..127 are channel mode messages
        {
            const int ccNum = msg.getControllerNumber();
            const float normVal = static_cast<float> (msg.getControllerValue()) / 127.0f;

            if (ccNum == 1)
                midiModWheel = normVal;
            else if (ccNum == 64)
            {
                sustainDown = msg.getControllerValue() >= 64;
                if (! sustainDown)
                    for (int k = 0; k < 128; ++k)
                        if (sustainedKeys[static_cast<size_t> (k)]) { sustainedKeys[static_cast<size_t> (k)] = false; releaseKey (k); }
            }

            if (ccNum >= 0 && ccNum < 128)
            {
                if (auto* targetLearn = learningParam.exchange (nullptr, std::memory_order_acq_rel))
                {
                    // Remove any old CC bound to this same parameter, then bind new CC
                    for (int c = 0; c < 128; ++c)
                        if (ccParamMap[static_cast<size_t> (c)].load (std::memory_order_relaxed) == targetLearn)
                            ccParamMap[static_cast<size_t> (c)].store (nullptr, std::memory_order_release);

                    ccParamMap[static_cast<size_t> (ccNum)].store (targetLearn, std::memory_order_release);
                    targetLearn->setValueNotifyingHost (normVal);
                }
                else if (auto* mappedParam = ccParamMap[static_cast<size_t> (ccNum)].load (std::memory_order_acquire))
                {
                    mappedParam->setValueNotifyingHost (normVal);
                }
            }
        }
        else if (msg.isNoteOn())
        {
            const int note = msg.getNoteNumber();
            if (sustainedKeys[static_cast<size_t> (note)]) { sustainedKeys[static_cast<size_t> (note)] = false; releaseKey (note); } // struck again with the pedal down
            heldMidiRootNote = note;
            lastMidiVelocity = msg.getFloatVelocity();
            if (std::find (heldMidiNotes.begin(), heldMidiNotes.end(), note) == heldMidiNotes.end())
            {
                heldMidiNotes.push_back (note);
                std::sort (heldMidiNotes.begin(), heldMidiNotes.end());
            }
            if (! seqOn)
                triggerNoteOn (note, msg.getFloatVelocity(), false, vp, blockSamples);
        }
        else if (msg.isNoteOff())
        {
            if (sustainDown) sustainedKeys[static_cast<size_t> (msg.getNoteNumber())] = true;
            else             releaseKey (msg.getNoteNumber());
        }
    }
    renderUpTo (numSamples);

    if (hostPlaying && seqOn)
        seqPpqAccum = hostPpq + static_cast<double> (numSamples) * ppqPerSample;

    int activeCount = 0;
    std::array<bool, 128> noteFlags {};
    for (const auto& v : voices)
    {
        if (v.isActive())
        {
            ++activeCount;
            const int mn = v.getMidiNote();
            if (mn >= 0 && mn < 128)
                noteFlags[static_cast<size_t> (mn)] = true;
        }
    }
    for (int n = 0; n < 128; ++n)
        liveActiveNotes[static_cast<size_t> (n)].store (noteFlags[static_cast<size_t> (n)], std::memory_order_relaxed);
    activeVoiceCount.store (activeCount, std::memory_order_relaxed);

    // 7. Process Corrupt & Filter + Abyss Space FX Chain
    Noctilith::NoctilithFXParams fp;
    fp.macroDarkness  = apvts.getRawParameterValue ("macroDarkness")->load() * 0.01f;
    fp.macroCorrupt   = apvts.getRawParameterValue ("macroCorrupt")->load() * 0.01f;
    fp.macroAbyss     = apvts.getRawParameterValue ("macroAbyss")->load() * 0.01f;

    fp.filterOn       = apvts.getRawParameterValue ("filterOn")->load() > 0.5f;
    fp.filterMode     = static_cast<int> (apvts.getRawParameterValue ("filterMode")->load());
    fp.filterCutoffHz = apvts.getRawParameterValue ("filterCutoff")->load();
    fp.filterReso     = apvts.getRawParameterValue ("filterReso")->load();
    fp.filterFmAmt    = juce::jlimit (0.0f, 1.0f, apvts.getRawParameterValue ("filterFmAmt")->load() * 0.01f + modDest[1] * 0.6f);
    fp.filterFmHz     = apvts.getRawParameterValue ("filterFmHz")->load();
    fp.filterModOct   = lfo1Val * (apvts.getRawParameterValue ("lfo1ToFilter")->load() * 0.025f)
                      + chaosValue * chaosAmt * 0.85f + modDest[0] * 3.0f;

    fp.resonatorOn    = apvts.getRawParameterValue ("resOn")->load() > 0.5f;
    fp.resonatorHz    = juce::jlimit (45.0f, 520.0f, apvts.getRawParameterValue ("resHz")->load() * std::pow (2.0f, modDest[5] * 1.5f));
    fp.resonatorDecay = apvts.getRawParameterValue ("resDecay")->load() * 0.01f;
    fp.resonatorDiss  = apvts.getRawParameterValue ("resDiss")->load() * 0.01f;
    fp.resonatorMix   = apvts.getRawParameterValue ("resMix")->load() * 0.01f;

    fp.dissonanceOn   = apvts.getRawParameterValue ("dissOn")->load() > 0.5f;
    fp.dissonanceHz   = juce::jlimit (-220.0f, 220.0f, apvts.getRawParameterValue ("dissHz")->load() + modDest[6] * 140.0f);
    fp.dissonanceMix  = apvts.getRawParameterValue ("dissMix")->load() * 0.01f;

    fp.tapeOn         = apvts.getRawParameterValue ("tapeOn")->load() > 0.5f;
    fp.tapeWow        = juce::jlimit (0.0f, 1.0f, apvts.getRawParameterValue ("tapeWow")->load() * 0.01f + modDest[7] * 0.65f);
    fp.tapeDegrade    = apvts.getRawParameterValue ("tapeDegrade")->load() * 0.01f;
    fp.tapeDropout    = apvts.getRawParameterValue ("tapeDropout")->load() * 0.01f;

    fp.driveOn        = apvts.getRawParameterValue ("driveOn")->load() > 0.5f;
    fp.driveMode      = static_cast<int> (apvts.getRawParameterValue ("driveMode")->load());
    fp.driveDb        = apvts.getRawParameterValue ("driveDb")->load();
    fp.driveMix       = apvts.getRawParameterValue ("driveMix")->load() * 0.01f;

    fp.reverbSize     = apvts.getRawParameterValue ("reverbSize")->load() * 0.01f;
    fp.reverbDamp     = apvts.getRawParameterValue ("reverbDamp")->load() * 0.01f;
    fp.reverbMix      = apvts.getRawParameterValue ("reverbMix")->load() * 0.01f;
    fp.reverbFreeze   = apvts.getRawParameterValue ("reverbFreeze")->load() > 0.5f;
    fp.subShimmer     = juce::jlimit (0.0f, 1.0f, apvts.getRawParameterValue ("subShimmer")->load() * 0.01f + modDest[8] * 0.7f);
    fp.shimmerMode    = static_cast<int> (apvts.getRawParameterValue ("shimmerMode")->load());

    fp.spaceRotRate   = apvts.getRawParameterValue ("spaceRotRate")->load();
    fp.spaceRotDepth  = juce::jlimit (0.0f, 1.0f, apvts.getRawParameterValue ("spaceRotDepth")->load() * 0.01f + modDest[9] * 0.7f);

    fp.delayTimeMs    = apvts.getRawParameterValue ("delayTime")->load();
    fp.delayFeedback  = apvts.getRawParameterValue ("delayFb")->load() * 0.01f;
    fp.delayMix       = apvts.getRawParameterValue ("delayMix")->load() * 0.01f;

    fp.subBoostDb     = apvts.getRawParameterValue ("subBoost")->load();
    fp.masterGainDb   = apvts.getRawParameterValue ("masterGain")->load();

    fxChain.processBlock (buffer, fp);

    // 8. Feed Output Waveform Scope & Stereo Peak Meters
    float pkL = 0.0f, pkR = 0.0f;
    const int decim = juce::jmax (1, static_cast<int> (currentSampleRate / 1600.0));
    for (int i = 0; i < numSamples; ++i)
    {
        pkL = juce::jmax (pkL, std::abs (outL[i]));
        pkR = juce::jmax (pkR, std::abs (outR[i]));
        if (++scopeDecim >= decim)
        {
            scopeDecim = 0;
            const int wIdx = scopeWriteIdx.load (std::memory_order_relaxed);
            scopeRing[static_cast<size_t> (wIdx)] = 0.5f * (outL[i] + outR[i]);
            scopeWriteIdx.store ((wIdx + 1) % kScopeSize, std::memory_order_relaxed);
        }
    }
    outputPeakL.store (juce::jmax (pkL, outputPeakL.load (std::memory_order_relaxed) * 0.86f), std::memory_order_relaxed);
    outputPeakR.store (juce::jmax (pkR, outputPeakR.load (std::memory_order_relaxed) * 0.86f), std::memory_order_relaxed);
}

void NoctilithAudioProcessor::setParamPlain (const juce::String& paramId, float plainVal)
{
    if (auto* param = apvts.getParameter (paramId))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 (plainVal));
        param->endChangeGesture();
    }
}

//==============================================================================
// 15-Step Undo History + HG Fortune "LAZY" Randomizers (Respects Layer LOCK!)
//==============================================================================
void NoctilithAudioProcessor::pushUndoSnapshot()
{
    if (undoSuspended)
        return;
    juce::MemoryBlock snap;
    getStateInformation (snap);
    if (snap.getSize() > 0)
    {
        undoStack.push_back (std::move (snap));
        if (undoStack.size() > 15)
            undoStack.erase (undoStack.begin());
    }
}

bool NoctilithAudioProcessor::undoLastChange()
{
    if (undoStack.empty())
        return false;

    auto snap = std::move (undoStack.back());
    undoStack.pop_back();
    restoreSnapshot (snap);
    return true;
}

// Undo and A/B change the sound, but leave layer LOCK / SOLO and the MIDI Learn map as they are now
void NoctilithAudioProcessor::restoreSnapshot (const juce::MemoryBlock& snap)
{
    std::array<bool, Noctilith::kNumLayers> locks {}, solos {};
    for (int l = 0; l < Noctilith::kNumLayers; ++l)
    {
        locks[static_cast<size_t> (l)] = isLayerLocked (l);
        solos[static_cast<size_t> (l)] = isLayerSoloed (l);
    }
    std::array<juce::RangedAudioParameter*, 128> ccMap {};
    for (size_t c = 0; c < ccMap.size(); ++c)
        ccMap[c] = ccParamMap[c].load (std::memory_order_acquire);

    setStateInformation (snap.getData(), static_cast<int> (snap.getSize()));

    for (int l = 0; l < Noctilith::kNumLayers; ++l)
    {
        setLayerLocked (l, locks[static_cast<size_t> (l)]);
        setLayerSoloed (l, solos[static_cast<size_t> (l)]);
    }
    for (size_t c = 0; c < ccMap.size(); ++c)
        ccParamMap[c].store (ccMap[c], std::memory_order_release);
}

void NoctilithAudioProcessor::toggleABSlot()
{
    if (! slotBActive)
    {
        slotAState.reset();
        getStateInformation (slotAState);
        slotBActive = true;
        if (slotBState.getSize() > 0)
            restoreSnapshot (slotBState);
    }
    else
    {
        slotBState.reset();
        getStateInformation (slotBState);
        slotBActive = false;
        if (slotAState.getSize() > 0)
            restoreSnapshot (slotAState);
    }
}

void NoctilithAudioProcessor::copyToOtherABSlot()
{
    juce::MemoryBlock snap;
    getStateInformation (snap);
    if (! slotBActive)
        slotBState = std::move (snap);
    else
        slotAState = std::move (snap);
}

void NoctilithAudioProcessor::lazySources (bool includeSamplesIfAvailable)
{
    pushUndoSnapshot();
    std::mt19937 rng (std::random_device{}());
    auto rF = [&] (float a, float b) { return std::uniform_real_distribution<float> (a, b) (rng); };
    auto rI = [&] (int a, int b)     { return std::uniform_int_distribution<int> (a, b) (rng); };

    const bool hasPool = includeSamplesIfAvailable && (samplePool.getPoolFileCount() > 0);
    static constexpr float kDarkSemis[] = { -12.0f, -12.0f, -5.0f, 0.0f, 0.0f, 0.0f, 6.0f, 7.0f, 12.0f };

    for (int l = 0; l < Noctilith::kNumLayers; ++l)
    {
        if (isLayerLocked (l))
            continue;

        const juce::String pre = "L" + juce::String (l) + "_";
        setParamPlain (pre + "on", 1.0f);

        int eng = 0;
        if (l == 3)
            eng = (rI (0, 1) == 0) ? 3 : 0;
        else if (l == 2)
            eng = hasPool ? (rI (0, 2) == 0 ? 1 : 2) : 2;
        else
            eng = (hasPool && rI (0, 2) == 0) ? 1 : 0;

        if (eng == 1 && hasPool)
            samplePool.loadRandomSampleToLayer (l);

        setParamPlain (pre + "engine",  static_cast<float> (eng));
        setParamPlain (pre + "wt",      static_cast<float> (rI (0, Noctilith::kNumWavetables - 1)));
        setParamPlain (pre + "noise",   static_cast<float> (rI (0, Noctilith::kNumNoiseModes - 1)));
        setParamPlain (pre + "smpMode", static_cast<float> (rI (0, 1)));
        setParamPlain (pre + "level",   rF (55.0f, 95.0f));
        setParamPlain (pre + "morph",   rF (10.0f, 85.0f));
        setParamPlain (pre + "semi",    kDarkSemis[rI (0, 8)]);
        setParamPlain (pre + "detune",  rF (-18.0f, 18.0f));
        setParamPlain (pre + "pan",     rF (-65.0f, 65.0f));
        setParamPlain (pre + "rev",     static_cast<float> (rI (0, 3) == 0 ? 1 : 0));
    }
}

void NoctilithAudioProcessor::lazySampleLayers()
{
    if (samplePool.getPoolFileCount() == 0)
        return;

    pushUndoSnapshot();
    std::mt19937 rng (std::random_device{}());
    auto rF = [&] (float a, float b) { return std::uniform_real_distribution<float> (a, b) (rng); };
    auto rI = [&] (int a, int b)     { return std::uniform_int_distribution<int> (a, b) (rng); };

    std::array<bool, Noctilith::kNumLayers> locks;
    for (int l = 0; l < Noctilith::kNumLayers; ++l) locks[static_cast<size_t> (l)] = isLayerLocked (l);
    samplePool.randomizeAllSampleLayers (locks);

    static constexpr float kSmpSemis[] = { 0.0f, 0.0f, 0.0f, -5.0f, 7.0f };
    for (int l = 0; l < Noctilith::kNumLayers; ++l)
    {
        if (isLayerLocked (l))
            continue;

        const juce::String pre = "L" + juce::String (l) + "_";
        setParamPlain (pre + "on",      1.0f);
        setParamPlain (pre + "engine",  1.0f);
        setParamPlain (pre + "smpMode", static_cast<float> (rI (0, 1)));
        setParamPlain (pre + "level",   rF (72.0f, 96.0f));
        setParamPlain (pre + "morph",   rF (12.0f, 78.0f));
        setParamPlain (pre + "key",     (l == 3) ? 1.0f : 0.0f); // Keep L0..L2 at natural pitch/speed!
        setParamPlain (pre + "semi",    (l == 3) ? -12.0f : kSmpSemis[rI (0, 4)]);
        setParamPlain (pre + "detune",  rF (-10.0f, 10.0f));
        setParamPlain (pre + "pan",     (l % 2 == 0) ? rF (-65.0f, -15.0f) : rF (15.0f, 65.0f));
        setParamPlain (pre + "rev",     static_cast<float> (rI (0, 3) == 0 ? 1 : 0));
    }

    setCurrentPresetMeta (Noctilith::PresetGrimoire::generateEldritchName(), "Dark Pad", { "SampleLayer", "Evolving", "Lovecraft" });
}

void NoctilithAudioProcessor::lazyDarkCorrupt()
{
    pushUndoSnapshot();
    std::mt19937 rng (std::random_device{}());
    auto rF = [&] (float a, float b) { return std::uniform_real_distribution<float> (a, b) (rng); };
    auto rI = [&] (int a, int b)     { return std::uniform_int_distribution<int> (a, b) (rng); };

    setParamPlain ("filterOn",     1.0f);
    setParamPlain ("filterMode",   static_cast<float> (rI (0, 2))); // LP, BP, or Ghost Formant
    setParamPlain ("filterCutoff", rF (350.0f, 4800.0f));
    setParamPlain ("filterReso",   rF (0.8f, 2.5f));
    setParamPlain ("filterFmAmt",  rI (0, 2) == 0 ? rF (12.0f, 55.0f) : 0.0f);
    setParamPlain ("filterFmHz",   rF (40.0f, 240.0f));

    const bool useRes  = (rI (0, 1) == 0);
    const bool useDiss = (rI (0, 1) == 0);
    const bool useTape = (rI (0, 1) == 0);
    const bool useDrv  = (rI (0, 2) == 0);

    setParamPlain ("resOn",    useRes ? 1.0f : 0.0f);
    setParamPlain ("resHz",    rF (65.0f, 280.0f));
    setParamPlain ("resDecay", rF (55.0f, 86.0f));
    setParamPlain ("resDiss",  rF (25.0f, 92.0f));
    setParamPlain ("resMix",   rF (22.0f, 58.0f));

    setParamPlain ("dissOn",   useDiss ? 1.0f : 0.0f);
    setParamPlain ("dissHz",   rF (-45.0f, 45.0f));
    setParamPlain ("dissMix",  rF (20.0f, 55.0f));

    setParamPlain ("tapeOn",      useTape ? 1.0f : 0.0f);
    setParamPlain ("tapeWow",     rF (18.0f, 68.0f));
    setParamPlain ("tapeDegrade", rF (15.0f, 55.0f));
    setParamPlain ("tapeDropout", rF (5.0f, 35.0f));

    setParamPlain ("driveOn",   useDrv ? 1.0f : 0.0f);
    setParamPlain ("driveMode", static_cast<float> (rI (0, 2)));
    setParamPlain ("driveDb",   rF (6.0f, 20.0f));
    setParamPlain ("driveMix",  rF (30.0f, 70.0f));
}

void NoctilithAudioProcessor::lazyMotion()
{
    pushUndoSnapshot();
    std::mt19937 rng (std::random_device{}());
    auto rF = [&] (float a, float b) { return std::uniform_real_distribution<float> (a, b) (rng); };

    setParamPlain ("morphX",        rF (0.2f, 0.8f));
    setParamPlain ("morphY",        rF (0.2f, 0.8f));
    setParamPlain ("orbitRate",     rF (0.03f, 0.35f));
    setParamPlain ("orbitDepth",    rF (30.0f, 88.0f));
    setParamPlain ("lfo1Rate",      rF (0.04f, 0.65f));
    setParamPlain ("lfo1ToFilter",  rF (18.0f, 65.0f));
    setParamPlain ("lfo2Rate",      rF (0.03f, 0.45f));
    setParamPlain ("lfo2ToMorph",   rF (25.0f, 75.0f));
    setParamPlain ("chaosDepth",    rF (20.0f, 75.0f));
    setParamPlain ("uncannyDetune", rF (8.0f, 42.0f));
}

void NoctilithAudioProcessor::lazySpace()
{
    pushUndoSnapshot();
    std::mt19937 rng (std::random_device{}());
    auto rF = [&] (float a, float b) { return std::uniform_real_distribution<float> (a, b) (rng); };
    auto rI = [&] (int a, int b)     { return std::uniform_int_distribution<int> (a, b) (rng); };

    setParamPlain ("reverbFreeze",  0.0f);
    setParamPlain ("reverbSize",    rF (72.0f, 96.0f));
    setParamPlain ("reverbDamp",    rF (45.0f, 85.0f));
    setParamPlain ("reverbMix",     rF (35.0f, 72.0f));
    setParamPlain ("subShimmer",    rF (15.0f, 72.0f));
    setParamPlain ("shimmerMode",   static_cast<float> (rI (0, 4)));
    setParamPlain ("spaceRotRate",  rF (0.05f, 0.45f));
    setParamPlain ("spaceRotDepth", rF (15.0f, 65.0f));
    setParamPlain ("delayTime",     rF (220.0f, 920.0f));
    setParamPlain ("delayFb",       rF (25.0f, 65.0f));
    setParamPlain ("delayMix",      rF (12.0f, 42.0f));
}

void NoctilithAudioProcessor::lazyAll()
{
    pushUndoSnapshot();
    std::mt19937 rng (std::random_device{}());
    auto rF = [&] (float a, float b) { return std::uniform_real_distribution<float> (a, b) (rng); };

    undoSuspended = true; // one snapshot for the whole click
    lazySources (true);
    lazyDarkCorrupt();
    lazyMotion();
    lazySpace();
    undoSuspended = false;

    ritualSeq.randomize();

    setParamPlain ("macroDarkness", rF (15.0f, 60.0f));
    setParamPlain ("macroCorrupt",  rF (10.0f, 55.0f));
    setParamPlain ("macroDrift",    rF (30.0f, 80.0f));
    setParamPlain ("macroAbyss",    rF (45.0f, 85.0f));

    setCurrentPresetMeta (Noctilith::PresetGrimoire::generateEldritchName(),
                          "Drone",
                          { "Lovecraft", "Evolving" });
}

//==============================================================================
// 40 Curated Factory Presets across all 7 Categories
//==============================================================================
void NoctilithAudioProcessor::loadFactoryPreset (int idx)
{
    // Everything back to its default first (except the user's drone, tempo and master level settings) ...
    static const juce::StringArray keptParams { "droneOn", "droneRoot", "droneInterval", "seqBpm", "masterGain" };
    for (auto* raw : getParameters())
        if (auto* param = dynamic_cast<juce::RangedAudioParameter*> (raw))
            if (! keptParams.contains (param->paramID) && std::abs (param->getValue() - param->getDefaultValue()) > 1.0e-6f)
                setParamPlain (param->paramID, param->convertFrom0to1 (param->getDefaultValue()));
    ritualSeq.loadDarkPattern (0);
    currentFactoryIdx = idx;
    currentPresetFile = juce::File();

    // ... then the baseline safe values, so switching presets never leaks stale state
    setParamPlain ("seqOn", 0.0f);
    setParamPlain ("seqArpMode", 0.0f);
    setParamPlain ("seqDetune", 6.0f);
    setParamPlain ("filterOn", 1.0f);
    setParamPlain ("filterMode", 0.0f);
    setParamPlain ("filterCutoff", 2600.0f);
    setParamPlain ("filterReso", 1.15f);
    setParamPlain ("filterFmAmt", 0.0f);
    setParamPlain ("filterFmHz", 95.0f);
    setParamPlain ("resOn", 0.0f);
    setParamPlain ("dissOn", 0.0f);
    setParamPlain ("tapeOn", 0.0f);
    setParamPlain ("driveOn", 0.0f);
    setParamPlain ("reverbFreeze", 0.0f);
    setParamPlain ("reverbSize", 88.0f);
    setParamPlain ("reverbDamp", 68.0f);
    setParamPlain ("reverbMix", 50.0f);
    setParamPlain ("subShimmer", 38.0f);
    setParamPlain ("shimmerMode", 0.0f);
    setParamPlain ("spaceRotRate", 0.14f);
    setParamPlain ("spaceRotDepth", 32.0f);
    setParamPlain ("delayTime", 480.0f);
    setParamPlain ("delayFb", 46.0f);
    setParamPlain ("delayMix", 26.0f);
    setParamPlain ("subBoost", 3.0f);
    setParamPlain ("macroDarkness", 32.0f);
    setParamPlain ("macroCorrupt", 20.0f);
    setParamPlain ("macroDrift", 45.0f);
    setParamPlain ("macroAbyss", 58.0f);
    setParamPlain ("morphX", 0.5f);
    setParamPlain ("morphY", 0.5f);
    setParamPlain ("xyDepth", 82.0f);
    setParamPlain ("orbitRate", 0.09f);
    setParamPlain ("orbitDepth", 52.0f);
    setParamPlain ("chaosDepth", 38.0f);
    setParamPlain ("uncannyDetune", 18.0f);
    setParamPlain ("envAttack", 0.65f);
    setParamPlain ("envDecay", 1.4f);
    setParamPlain ("envSustain", 88.0f);
    setParamPlain ("envRelease", 3.2f);
    for (int l = 0; l < 4; ++l)
    {
        const juce::String pre = "L" + juce::String (l) + "_";
        setParamPlain (pre + "on", 1.0f);
        setParamPlain (pre + "morph", 35.0f);
        setParamPlain (pre + "semi", 0.0f);
        setParamPlain (pre + "detune", (l == 1) ? 8.0f : 0.0f);
        setParamPlain (pre + "rev", 0.0f);
        setParamPlain (pre + "key", 1.0f);
        setParamPlain (pre + "smpStart", 0.0f);
        setParamPlain (pre + "smpEnd", 1.0f);
        wavetableBank.clearCustomWavetableForLayer (l);
    }
    for (int m = 0; m < 6; ++m)
    {
        const juce::String mp = "mod" + juce::String (m) + "_";
        setParamPlain (mp + "src", (m == 0) ? 3.0f : (m == 1 ? 4.0f : 0.0f));
        setParamPlain (mp + "dst", (m == 0) ? 2.0f : (m == 1 ? 0.0f : static_cast<float> (m + 3)));
        setParamPlain (mp + "amt", (m == 0) ? 22.0f : (m == 1 ? 45.0f : 0.0f));
    }

    switch (idx)
    {
        case 0: // Sunken Cathedral of R'lyeh (Classic Lovecraftian Drone)
            setCurrentPresetMeta ("Sunken Cathedral of R'lyeh", "Drone", { "Lovecraft", "Subterranean", "Evolving" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 0);  setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 85);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 18); setParamPlain ("L1_semi", 7);   setParamPlain ("L1_level", 75);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 0); setParamPlain ("L2_level", 55);
            setParamPlain ("L3_engine", 3); setParamPlain ("L3_semi", -12); setParamPlain ("L3_level", 88);
            setParamPlain ("macroDarkness", 35); setParamPlain ("macroCorrupt", 18); setParamPlain ("macroDrift", 52); setParamPlain ("macroAbyss", 68);
            setParamPlain ("filterMode", 0); setParamPlain ("filterCutoff", 2400); setParamPlain ("filterReso", 1.1f);
            setParamPlain ("tapeOn", 1); setParamPlain ("tapeWow", 28); setParamPlain ("tapeDegrade", 22);
            setParamPlain ("reverbSize", 92); setParamPlain ("reverbMix", 58); setParamPlain ("subShimmer", 55);
            setParamPlain ("envAttack", 0.9f); setParamPlain ("envRelease", 4.2f);
            break;

        case 1: // Waterphone Hallway (Chilling Horror Movie Metallic Shimmer)
            setCurrentPresetMeta ("Waterphone Hallway", "Horror FX", { "Metallic", "Lovecraft", "Evolving" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 7);  setParamPlain ("L0_semi", 12);  setParamPlain ("L0_level", 85);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 6);  setParamPlain ("L1_semi", 6);   setParamPlain ("L1_level", 80);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 5); setParamPlain ("L2_level", 70);
            setParamPlain ("L3_engine", 0); setParamPlain ("L3_wt", 25); setParamPlain ("L3_semi", 0);   setParamPlain ("L3_level", 65);
            setParamPlain ("resOn", 1); setParamPlain ("resHz", 165); setParamPlain ("resDecay", 84); setParamPlain ("resDiss", 85); setParamPlain ("resMix", 55);
            setParamPlain ("dissOn", 1); setParamPlain ("dissHz", 18); setParamPlain ("dissMix", 42);
            setParamPlain ("shimmerMode", 2); // +6 ST Tritone Horror Shimmer!
            setParamPlain ("macroDarkness", 22); setParamPlain ("macroCorrupt", 28); setParamPlain ("macroAbyss", 78);
            setParamPlain ("reverbSize", 94); setParamPlain ("reverbMix", 64); setParamPlain ("subShimmer", 42);
            setParamPlain ("envAttack", 0.6f); setParamPlain ("envRelease", 5.0f);
            break;

        case 2: // Whispering Crypt Winds (Haunting Ghost Formants & Tape)
            setCurrentPresetMeta ("Whispering Crypt Winds", "Dark Pad", { "Whisper", "Tape", "Evolving" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 12); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 88);
            setParamPlain ("L1_engine", 2); setParamPlain ("L1_noise", 4); setParamPlain ("L1_level", 82);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 6); setParamPlain ("L2_level", 65); // Cave Water Drips!
            setParamPlain ("L3_engine", 3); setParamPlain ("L3_semi", -12); setParamPlain ("L3_level", 60);
            setParamPlain ("filterMode", 2); setParamPlain ("filterCutoff", 1600); setParamPlain ("filterReso", 1.8f);
            setParamPlain ("tapeOn", 1); setParamPlain ("tapeWow", 52); setParamPlain ("tapeDegrade", 35); setParamPlain ("tapeDropout", 28);
            setParamPlain ("macroDarkness", 30); setParamPlain ("macroDrift", 68); setParamPlain ("macroAbyss", 72);
            setParamPlain ("spaceRotDepth", 55); setParamPlain ("reverbMix", 60); setParamPlain ("subShimmer", 30);
            break;

        case 3: // Geiger Reactor Meltdown (Harsh Industrial Noise Texture)
            setCurrentPresetMeta ("Geiger Reactor Meltdown", "Noise / Industrial", { "Harsh", "Metallic", "Subterranean" });
            setParamPlain ("L0_engine", 2); setParamPlain ("L0_noise", 1); setParamPlain ("L0_level", 90);
            setParamPlain ("L1_engine", 2); setParamPlain ("L1_noise", 8); setParamPlain ("L1_level", 85); // Numbers Station!
            setParamPlain ("L2_engine", 0); setParamPlain ("L2_wt", 30); setParamPlain ("L2_semi", -12); setParamPlain ("L2_level", 80);
            setParamPlain ("L3_engine", 3); setParamPlain ("L3_semi", -12); setParamPlain ("L3_morph", 80); setParamPlain ("L3_level", 90);
            setParamPlain ("filterMode", 0); setParamPlain ("filterCutoff", 3800); setParamPlain ("filterFmAmt", 45); setParamPlain ("filterFmHz", 130);
            setParamPlain ("driveOn", 1); setParamPlain ("driveMode", 2); setParamPlain ("driveDb", 20); setParamPlain ("driveMix", 72);
            setParamPlain ("dissOn", 1); setParamPlain ("dissHz", -36); setParamPlain ("dissMix", 48);
            setParamPlain ("macroDarkness", 18); setParamPlain ("macroCorrupt", 65); setParamPlain ("macroAbyss", 50);
            break;

        case 4: // Phrygian Blood Ritual (Dark Sequenced Ostinato)
            setCurrentPresetMeta ("Phrygian Blood Ritual", "Ritual Arp", { "Ritual", "Lovecraft", "Metallic" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 24); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 90);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 20); setParamPlain ("L1_semi", -12); setParamPlain ("L1_level", 82);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 9); setParamPlain ("L2_level", 55); // Heartbeat Throb!
            setParamPlain ("L3_engine", 3); setParamPlain ("L3_semi", -12); setParamPlain ("L3_level", 75);
            setParamPlain ("seqOn", 1); setParamPlain ("seqRate", 2); setParamPlain ("seqScale", 1);
            ritualSeq.loadDarkPattern (0);
            setParamPlain ("envAttack", 0.02f); setParamPlain ("envDecay", 0.55f); setParamPlain ("envSustain", 35.0f); setParamPlain ("envRelease", 1.2f);
            setParamPlain ("driveOn", 1); setParamPlain ("driveMode", 0); setParamPlain ("driveDb", 10); setParamPlain ("driveMix", 45);
            setParamPlain ("delayMix", 42); setParamPlain ("delayFb", 55); setParamPlain ("reverbMix", 48);
            break;

        case 5: // Abyssal Choir Monolith (Subterranean Bass + Dark Choir)
            setCurrentPresetMeta ("Abyssal Choir Monolith", "Sub Abyss", { "Subterranean", "Whisper", "Lovecraft" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 14); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 88);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 4);  setParamPlain ("L1_semi", -12); setParamPlain ("L1_level", 95);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 7); setParamPlain ("L2_level", 65);
            setParamPlain ("L3_engine", 3); setParamPlain ("L3_semi", -12); setParamPlain ("L3_level", 95);
            setParamPlain ("subBoost", 8.5f); setParamPlain ("subShimmer", 70.0f); setParamPlain ("reverbSize", 95.0f); setParamPlain ("reverbMix", 62.0f);
            setParamPlain ("macroDarkness", 42); setParamPlain ("macroAbyss", 80);
            setParamPlain ("envAttack", 1.1f); setParamPlain ("envRelease", 4.8f);
            break;

        case 6: // Obsidian Monolith Drone
            setCurrentPresetMeta ("Obsidian Monolith Drone", "Drone", { "Subterranean", "Evolving" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 3);  setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 90);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 5);  setParamPlain ("L1_semi", -12); setParamPlain ("L1_level", 85);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 7); setParamPlain ("L2_level", 55);
            setParamPlain ("L3_engine", 3); setParamPlain ("L3_semi", -12); setParamPlain ("L3_level", 92);
            setParamPlain ("macroDarkness", 48); setParamPlain ("macroDrift", 62); setParamPlain ("macroAbyss", 74);
            setParamPlain ("subBoost", 7.0f); setParamPlain ("subShimmer", 65.0f); setParamPlain ("reverbMix", 64.0f);
            setParamPlain ("envAttack", 1.4f); setParamPlain ("envRelease", 5.5f);
            break;

        case 7: // Subterranean Foghorn
            setCurrentPresetMeta ("Subterranean Foghorn", "Drone", { "Subterranean", "Lovecraft", "Harsh" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 4);  setParamPlain ("L0_semi", -12); setParamPlain ("L0_level", 95);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 21); setParamPlain ("L1_semi", 0);   setParamPlain ("L1_level", 82);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 0); setParamPlain ("L2_level", 65);
            setParamPlain ("L3_engine", 3); setParamPlain ("L3_semi", -12); setParamPlain ("L3_level", 90);
            setParamPlain ("driveOn", 1); setParamPlain ("driveMode", 0); setParamPlain ("driveDb", 14); setParamPlain ("driveMix", 55);
            setParamPlain ("reverbSize", 96); setParamPlain ("reverbMix", 68); setParamPlain ("subShimmer", 50);
            setParamPlain ("macroDarkness", 38); setParamPlain ("macroAbyss", 82);
            break;

        case 8: // Deep Trench Breathing
            setCurrentPresetMeta ("Deep Trench Breathing", "Drone", { "Subterranean", "Whisper", "Evolving" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 15); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 80);
            setParamPlain ("L1_engine", 2); setParamPlain ("L1_noise", 6); setParamPlain ("L1_level", 75);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 9); setParamPlain ("L2_level", 68);
            setParamPlain ("L3_engine", 3); setParamPlain ("L3_semi", -12); setParamPlain ("L3_level", 85);
            setParamPlain ("filterMode", 2); setParamPlain ("filterCutoff", 1100); setParamPlain ("filterReso", 1.9f);
            setParamPlain ("spaceRotDepth", 68); setParamPlain ("reverbMix", 65); setParamPlain ("subShimmer", 55);
            break;

        case 9: // Cello Cluster Elegy
            setCurrentPresetMeta ("Cello Cluster Elegy", "Dark Pad", { "Evolving", "Tape", "Lovecraft" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 9);  setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 90);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 9);  setParamPlain ("L1_semi", 1);   setParamPlain ("L1_level", 72);
            setParamPlain ("L2_engine", 0); setParamPlain ("L2_wt", 16); setParamPlain ("L2_semi", -12); setParamPlain ("L2_level", 78);
            setParamPlain ("L3_engine", 2); setParamPlain ("L3_noise", 3); setParamPlain ("L3_level", 48);
            setParamPlain ("tapeOn", 1); setParamPlain ("tapeWow", 44); setParamPlain ("tapeDegrade", 32);
            setParamPlain ("macroDarkness", 32); setParamPlain ("macroAbyss", 70);
            setParamPlain ("envAttack", 1.2f); setParamPlain ("envRelease", 4.5f);
            break;

        case 10: // Broken Harmonium Vault
            setCurrentPresetMeta ("Broken Harmonium Vault", "Dark Pad", { "Tape", "Evolving" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 19); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 88);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 18); setParamPlain ("L1_semi", -12); setParamPlain ("L1_level", 75);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 3); setParamPlain ("L2_level", 62);
            setParamPlain ("L3_engine", 0); setParamPlain ("L3_wt", 17); setParamPlain ("L3_semi", 7);   setParamPlain ("L3_level", 58);
            setParamPlain ("tapeOn", 1); setParamPlain ("tapeWow", 62); setParamPlain ("tapeDropout", 36); setParamPlain ("tapeDegrade", 42);
            setParamPlain ("reverbMix", 58); setParamPlain ("shimmerMode", 1); setParamPlain ("subShimmer", 32);
            break;

        case 11: // Spectral Choir of Leng
            setCurrentPresetMeta ("Spectral Choir of Leng", "Dark Pad", { "Whisper", "Lovecraft", "Evolving" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 13); setParamPlain ("L0_semi", 12);  setParamPlain ("L0_level", 82);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 12); setParamPlain ("L1_semi", 0);   setParamPlain ("L1_level", 88);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 4); setParamPlain ("L2_level", 65);
            setParamPlain ("L3_engine", 0); setParamPlain ("L3_wt", 14); setParamPlain ("L3_semi", -12); setParamPlain ("L3_level", 78);
            setParamPlain ("shimmerMode", 4); setParamPlain ("subShimmer", 48); setParamPlain ("reverbSize", 95); setParamPlain ("reverbMix", 66);
            setParamPlain ("spaceRotDepth", 60); setParamPlain ("envAttack", 1.5f); setParamPlain ("envRelease", 5.2f);
            break;

        case 12: // Bowed Iron Asylum
            setCurrentPresetMeta ("Bowed Iron Asylum", "Horror FX", { "Metallic", "Harsh", "Lovecraft" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 6);  setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 90);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 8);  setParamPlain ("L1_semi", 6);   setParamPlain ("L1_level", 84);
            setParamPlain ("L2_engine", 0); setParamPlain ("L2_wt", 11); setParamPlain ("L2_semi", 12);  setParamPlain ("L2_level", 72);
            setParamPlain ("L3_engine", 2); setParamPlain ("L3_noise", 5); setParamPlain ("L3_level", 78);
            setParamPlain ("resOn", 1); setParamPlain ("resHz", 195); setParamPlain ("resDecay", 88); setParamPlain ("resDiss", 92); setParamPlain ("resMix", 60);
            setParamPlain ("filterFmAmt", 38); setParamPlain ("filterFmHz", 160);
            setParamPlain ("shimmerMode", 2); setParamPlain ("subShimmer", 45);
            break;

        case 13: // Cursed Musicbox Attic
            setCurrentPresetMeta ("Cursed Musicbox Attic", "Horror FX", { "Metallic", "Tape", "Lovecraft" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 29); setParamPlain ("L0_semi", 12);  setParamPlain ("L0_level", 92);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 27); setParamPlain ("L1_semi", 12);  setParamPlain ("L1_level", 75);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 3); setParamPlain ("L2_level", 64);
            setParamPlain ("L3_engine", 0); setParamPlain ("L3_wt", 25); setParamPlain ("L3_semi", 0);   setParamPlain ("L3_level", 55);
            setParamPlain ("tapeOn", 1); setParamPlain ("tapeWow", 74); setParamPlain ("tapeDegrade", 45); setParamPlain ("tapeDropout", 32);
            setParamPlain ("envAttack", 0.01f); setParamPlain ("envDecay", 0.85f); setParamPlain ("envSustain", 15.0f); setParamPlain ("envRelease", 3.4f);
            setParamPlain ("delayMix", 45); setParamPlain ("reverbMix", 62);
            break;

        case 14: // Numbers Station 1974
            setCurrentPresetMeta ("Numbers Station 1974", "Noise / Industrial", { "Tape", "Harsh", "Whisper" });
            setParamPlain ("L0_engine", 2); setParamPlain ("L0_noise", 8); setParamPlain ("L0_level", 94);
            setParamPlain ("L1_engine", 2); setParamPlain ("L1_noise", 1); setParamPlain ("L1_level", 76);
            setParamPlain ("L2_engine", 0); setParamPlain ("L2_wt", 32); setParamPlain ("L2_semi", 0);   setParamPlain ("L2_level", 65);
            setParamPlain ("L3_engine", 2); setParamPlain ("L3_noise", 2); setParamPlain ("L3_level", 70);
            setParamPlain ("filterMode", 1); setParamPlain ("filterCutoff", 1450); setParamPlain ("filterReso", 2.2f);
            setParamPlain ("tapeOn", 1); setParamPlain ("tapeWow", 48); setParamPlain ("tapeDropout", 45);
            setParamPlain ("delayMix", 38); setParamPlain ("delayFb", 60);
            break;

        case 15: // Plasma Chamber Static
            setCurrentPresetMeta ("Plasma Chamber Static", "Noise / Industrial", { "Harsh", "Metallic" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 35); setParamPlain ("L0_semi", -12); setParamPlain ("L0_level", 90);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 33); setParamPlain ("L1_semi", 0);   setParamPlain ("L1_level", 85);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 2); setParamPlain ("L2_level", 82);
            setParamPlain ("L3_engine", 0); setParamPlain ("L3_wt", 34); setParamPlain ("L3_semi", -12); setParamPlain ("L3_level", 88);
            setParamPlain ("driveOn", 1); setParamPlain ("driveMode", 3); setParamPlain ("driveDb", 22); setParamPlain ("driveMix", 68);
            setParamPlain ("dissOn", 1); setParamPlain ("dissHz", 62); setParamPlain ("dissMix", 55);
            setParamPlain ("macroCorrupt", 62);
            break;

        case 16: // Locrian Bone Ostinato
            setCurrentPresetMeta ("Locrian Bone Ostinato", "Ritual Arp", { "Ritual", "Tape", "Lovecraft" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 22); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 88);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 10); setParamPlain ("L1_semi", 7);   setParamPlain ("L1_level", 75);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 6); setParamPlain ("L2_level", 52);
            setParamPlain ("L3_engine", 3); setParamPlain ("L3_semi", -12); setParamPlain ("L3_level", 80);
            setParamPlain ("seqOn", 1); setParamPlain ("seqArpMode", 1); setParamPlain ("seqRate", 3); setParamPlain ("seqScale", 2);
            ritualSeq.loadDarkPattern (1);
            setParamPlain ("envAttack", 0.015f); setParamPlain ("envDecay", 0.42f); setParamPlain ("envSustain", 22.0f); setParamPlain ("envRelease", 1.1f);
            setParamPlain ("tapeOn", 1); setParamPlain ("tapeWow", 30); setParamPlain ("delayMix", 44);
            break;

        case 17: // Tritone Bell Procession
            setCurrentPresetMeta ("Tritone Bell Procession", "Ritual Arp", { "Ritual", "Metallic", "Subterranean" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 26); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 90);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 28); setParamPlain ("L1_semi", -12); setParamPlain ("L1_level", 85);
            setParamPlain ("L2_engine", 0); setParamPlain ("L2_wt", 24); setParamPlain ("L2_semi", 6);   setParamPlain ("L2_level", 72);
            setParamPlain ("L3_engine", 3); setParamPlain ("L3_semi", -12); setParamPlain ("L3_level", 78);
            setParamPlain ("seqOn", 1); setParamPlain ("seqArpMode", 3); setParamPlain ("seqRate", 1); setParamPlain ("seqScale", 5);
            ritualSeq.loadDarkPattern (2);
            setParamPlain ("envAttack", 0.01f); setParamPlain ("envDecay", 0.9f); setParamPlain ("envSustain", 18.0f); setParamPlain ("envRelease", 2.8f);
            setParamPlain ("shimmerMode", 0); setParamPlain ("subShimmer", 55); setParamPlain ("reverbMix", 60);
            break;

        case 18: // Ghost Soprano Theremin
            setCurrentPresetMeta ("Ghost Soprano Theremin", "Eerie Lead", { "Whisper", "Tape", "Lovecraft" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 23); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 92);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 13); setParamPlain ("L1_semi", 0);   setParamPlain ("L1_level", 78);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 4); setParamPlain ("L2_level", 42);
            setParamPlain ("L3_engine", 0); setParamPlain ("L3_wt", 25); setParamPlain ("L3_semi", 12);  setParamPlain ("L3_level", 48);
            setParamPlain ("uncannyDetune", 42); setParamPlain ("tapeOn", 1); setParamPlain ("tapeWow", 55);
            setParamPlain ("envAttack", 0.14f); setParamPlain ("envRelease", 2.4f); setParamPlain ("delayMix", 40); setParamPlain ("reverbMix", 55);
            break;

        case 19: // Frozen Bone Flute
            setCurrentPresetMeta ("Frozen Bone Flute", "Eerie Lead", { "Whisper", "Evolving" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 22); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 92);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 17); setParamPlain ("L1_semi", 12);  setParamPlain ("L1_level", 72);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 0); setParamPlain ("L2_level", 48);
            setParamPlain ("L3_engine", 0); setParamPlain ("L3_wt", 27); setParamPlain ("L3_semi", 7);   setParamPlain ("L3_level", 44);
            setParamPlain ("shimmerMode", 4); setParamPlain ("subShimmer", 52); setParamPlain ("reverbSize", 94); setParamPlain ("reverbMix", 62);
            setParamPlain ("envAttack", 0.12f); setParamPlain ("envRelease", 3.0f);
            break;

        case 20: // Sunken Hull Pressure (Creaking Deep-Sea Steel + Sub Tectonic Rumble)
            setCurrentPresetMeta ("Sunken Hull Pressure", "Drone", { "Subterranean", "Metallic", "Lovecraft" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 39); setParamPlain ("L0_semi", -12); setParamPlain ("L0_level", 92);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 40); setParamPlain ("L1_semi", 0);   setParamPlain ("L1_level", 85);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 5); setParamPlain ("L2_level", 68);
            setParamPlain ("L3_engine", 3); setParamPlain ("L3_semi", -12); setParamPlain ("L3_level", 90);
            setParamPlain ("resOn", 1); setParamPlain ("resHz", 84); setParamPlain ("resDecay", 88); setParamPlain ("resDiss", 68); setParamPlain ("resMix", 48);
            setParamPlain ("mod2_src", 3); setParamPlain ("mod2_dst", 5); setParamPlain ("mod2_amt", 34); // Chaos -> Waterphone Hz
            setParamPlain ("macroDarkness", 45); setParamPlain ("macroAbyss", 78); setParamPlain ("subBoost", 6.5f);
            setParamPlain ("reverbSize", 96); setParamPlain ("reverbMix", 65); setParamPlain ("subShimmer", 55);
            setParamPlain ("envAttack", 1.5f); setParamPlain ("envRelease", 5.5f);
            break;

        case 21: // Hurdy Gurdy Plague Drone (Medieval Folk-Horror Cranking Drone)
            setCurrentPresetMeta ("Hurdy Gurdy Plague Drone", "Drone", { "Lovecraft", "Tape", "Evolving" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 42); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 94);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 42); setParamPlain ("L1_semi", 7);   setParamPlain ("L1_detune", 16); setParamPlain ("L1_level", 76);
            setParamPlain ("L2_engine", 0); setParamPlain ("L2_wt", 9);  setParamPlain ("L2_semi", -12); setParamPlain ("L2_level", 80);
            setParamPlain ("L3_engine", 2); setParamPlain ("L3_noise", 3); setParamPlain ("L3_level", 52);
            setParamPlain ("tapeOn", 1); setParamPlain ("tapeWow", 48); setParamPlain ("tapeDegrade", 38); setParamPlain ("tapeDropout", 22);
            setParamPlain ("driveOn", 1); setParamPlain ("driveMode", 0); setParamPlain ("driveDb", 11); setParamPlain ("driveMix", 42);
            setParamPlain ("filterMode", 0); setParamPlain ("filterCutoff", 2100); setParamPlain ("filterReso", 1.5f);
            setParamPlain ("reverbMix", 56); setParamPlain ("shimmerMode", 1); setParamPlain ("subShimmer", 40);
            setParamPlain ("envAttack", 0.85f); setParamPlain ("envRelease", 4.0f);
            break;

        case 22: // Black Hole Event Horizon (Cosmic Void Gravity Well)
            setCurrentPresetMeta ("Black Hole Event Horizon", "Drone", { "Subterranean", "Lovecraft", "Evolving" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 36); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 90);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 37); setParamPlain ("L1_semi", -12); setParamPlain ("L1_level", 95);
            setParamPlain ("L2_engine", 0); setParamPlain ("L2_wt", 38); setParamPlain ("L2_semi", 6);   setParamPlain ("L2_level", 65);
            setParamPlain ("L3_engine", 2); setParamPlain ("L3_noise", 0); setParamPlain ("L3_level", 60);
            setParamPlain ("dissOn", 1); setParamPlain ("dissHz", -14); setParamPlain ("dissMix", 36);
            setParamPlain ("mod2_src", 1); setParamPlain ("mod2_dst", 9); setParamPlain ("mod2_amt", 52); // LFO1 -> Space Rot
            setParamPlain ("spaceRotRate", 0.08f); setParamPlain ("spaceRotDepth", 72);
            setParamPlain ("reverbSize", 98); setParamPlain ("reverbMix", 74); setParamPlain ("shimmerMode", 0); setParamPlain ("subShimmer", 72);
            setParamPlain ("subBoost", 8.0f); setParamPlain ("macroDarkness", 44); setParamPlain ("macroAbyss", 88);
            setParamPlain ("envAttack", 2.0f); setParamPlain ("envRelease", 6.5f);
            break;

        case 23: // Requiem of the Deep (Cathedral Bass Choir & Sub-Pipe)
            setCurrentPresetMeta ("Requiem of the Deep", "Dark Pad", { "Whisper", "Subterranean", "Lovecraft" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 48); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 92);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 50); setParamPlain ("L1_semi", -12); setParamPlain ("L1_level", 86);
            setParamPlain ("L2_engine", 0); setParamPlain ("L2_wt", 49); setParamPlain ("L2_semi", 7);   setParamPlain ("L2_level", 68);
            setParamPlain ("L3_engine", 2); setParamPlain ("L3_noise", 4); setParamPlain ("L3_level", 48);
            setParamPlain ("filterMode", 2); setParamPlain ("filterCutoff", 1550); setParamPlain ("filterReso", 1.55f);
            setParamPlain ("reverbSize", 96); setParamPlain ("reverbMix", 68); setParamPlain ("shimmerMode", 1); setParamPlain ("subShimmer", 50);
            setParamPlain ("spaceRotDepth", 52); setParamPlain ("macroDarkness", 34); setParamPlain ("macroAbyss", 78);
            setParamPlain ("envAttack", 1.3f); setParamPlain ("envRelease", 5.2f);
            break;

        case 24: // Singing Bowl Sanctuary (Hypnotic Tibetan Metallic Pad)
            setCurrentPresetMeta ("Singing Bowl Sanctuary", "Dark Pad", { "Metallic", "Evolving" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 46); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 92);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 46); setParamPlain ("L1_semi", 12);  setParamPlain ("L1_detune", -14); setParamPlain ("L1_level", 72);
            setParamPlain ("L2_engine", 0); setParamPlain ("L2_wt", 25); setParamPlain ("L2_semi", 7);   setParamPlain ("L2_level", 60);
            setParamPlain ("L3_engine", 2); setParamPlain ("L3_noise", 6); setParamPlain ("L3_level", 45);
            setParamPlain ("resOn", 1); setParamPlain ("resHz", 148); setParamPlain ("resDecay", 82); setParamPlain ("resDiss", 28); setParamPlain ("resMix", 35);
            setParamPlain ("shimmerMode", 3); setParamPlain ("subShimmer", 44); // +7 ST Fifth Shimmer!
            setParamPlain ("reverbSize", 94); setParamPlain ("reverbMix", 64); setParamPlain ("spaceRotDepth", 58);
            setParamPlain ("envAttack", 1.1f); setParamPlain ("envRelease", 5.8f);
            break;

        case 25: // Abyssal Whale Lament (Bioluminescent Deep-Ocean Calls)
            setCurrentPresetMeta ("Abyssal Whale Lament", "Dark Pad", { "Subterranean", "Evolving", "Lovecraft" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 41); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 94);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 36); setParamPlain ("L1_semi", -12); setParamPlain ("L1_level", 82);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 6); setParamPlain ("L2_level", 55);
            setParamPlain ("L3_engine", 3); setParamPlain ("L3_semi", -12); setParamPlain ("L3_level", 78);
            setParamPlain ("filterMode", 0); setParamPlain ("filterCutoff", 1350); setParamPlain ("filterReso", 2.1f);
            setParamPlain ("mod2_src", 2); setParamPlain ("mod2_dst", 2); setParamPlain ("mod2_amt", 58); // LFO2 -> Morph
            setParamPlain ("uncannyDetune", 34); setParamPlain ("reverbSize", 97); setParamPlain ("reverbMix", 72);
            setParamPlain ("shimmerMode", 0); setParamPlain ("subShimmer", 60); setParamPlain ("delayMix", 38);
            setParamPlain ("envAttack", 1.6f); setParamPlain ("envRelease", 6.0f);
            break;

        case 26: // Whispering Nuns Cloister (Eerie Liturgical Formant Pad)
            setCurrentPresetMeta ("Whispering Nuns Cloister", "Dark Pad", { "Whisper", "Tape", "Lovecraft" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 49); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 94);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 13); setParamPlain ("L1_semi", 7);   setParamPlain ("L1_level", 68);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 4); setParamPlain ("L2_level", 84);
            setParamPlain ("L3_engine", 0); setParamPlain ("L3_wt", 48); setParamPlain ("L3_semi", -12); setParamPlain ("L3_level", 72);
            setParamPlain ("filterMode", 2); setParamPlain ("filterCutoff", 1850); setParamPlain ("filterReso", 1.9f);
            setParamPlain ("tapeOn", 1); setParamPlain ("tapeWow", 46); setParamPlain ("tapeDegrade", 36); setParamPlain ("tapeDropout", 25);
            setParamPlain ("shimmerMode", 4); setParamPlain ("subShimmer", 46); setParamPlain ("reverbMix", 66);
            setParamPlain ("envAttack", 1.4f); setParamPlain ("envRelease", 4.8f);
            break;

        case 27: // Banshee Corridor (Shivering Formant Wail + Tritone Shimmer)
            setCurrentPresetMeta ("Banshee Corridor", "Horror FX", { "Whisper", "Harsh", "Lovecraft" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 45); setParamPlain ("L0_semi", 12);  setParamPlain ("L0_level", 90);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 7);  setParamPlain ("L1_semi", 6);   setParamPlain ("L1_level", 78);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 0); setParamPlain ("L2_level", 72);
            setParamPlain ("L3_engine", 0); setParamPlain ("L3_wt", 43); setParamPlain ("L3_semi", 0);   setParamPlain ("L3_level", 70);
            setParamPlain ("dissOn", 1); setParamPlain ("dissHz", 34); setParamPlain ("dissMix", 48);
            setParamPlain ("filterFmAmt", 42); setParamPlain ("filterFmHz", 210);
            setParamPlain ("shimmerMode", 2); setParamPlain ("subShimmer", 62); // +6 ST Tritone Shimmer!
            setParamPlain ("mod2_src", 3); setParamPlain ("mod2_dst", 6); setParamPlain ("mod2_amt", 48); // Chaos -> Inharmonic Hz
            setParamPlain ("reverbSize", 95); setParamPlain ("reverbMix", 70);
            setParamPlain ("envAttack", 0.5f); setParamPlain ("envRelease", 5.5f);
            break;

        case 28: // Broken Air-Raid Siren (Dystopian Warped Fog Siren)
            setCurrentPresetMeta ("Broken Air-Raid Siren", "Horror FX", { "Harsh", "Metallic", "Tape" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 57); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 94);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 57); setParamPlain ("L1_semi", 6);   setParamPlain ("L1_detune", 24); setParamPlain ("L1_level", 75);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 8); setParamPlain ("L2_level", 60);
            setParamPlain ("L3_engine", 2); setParamPlain ("L3_noise", 2); setParamPlain ("L3_level", 65);
            setParamPlain ("tapeOn", 1); setParamPlain ("tapeWow", 82); setParamPlain ("tapeDegrade", 55); setParamPlain ("tapeDropout", 42);
            setParamPlain ("driveOn", 1); setParamPlain ("driveMode", 1); setParamPlain ("driveDb", 16); setParamPlain ("driveMix", 58);
            setParamPlain ("delayTime", 680); setParamPlain ("delayFb", 68); setParamPlain ("delayMix", 48);
            setParamPlain ("reverbSize", 95); setParamPlain ("reverbMix", 66);
            setParamPlain ("envAttack", 0.7f); setParamPlain ("envRelease", 4.5f);
            break;

        case 29: // Haunted Detuned Piano (Silent Hill Abandoned Manor Piano)
            setCurrentPresetMeta ("Haunted Detuned Piano", "Horror FX", { "Tape", "Lovecraft" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 44); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 95);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 44); setParamPlain ("L1_semi", 0);   setParamPlain ("L1_detune", 32); setParamPlain ("L1_level", 76);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 3); setParamPlain ("L2_level", 58);
            setParamPlain ("L3_engine", 0); setParamPlain ("L3_wt", 29); setParamPlain ("L3_semi", 12);  setParamPlain ("L3_level", 46);
            setParamPlain ("tapeOn", 1); setParamPlain ("tapeWow", 64); setParamPlain ("tapeDegrade", 48); setParamPlain ("tapeDropout", 26);
            setParamPlain ("uncannyDetune", 46);
            setParamPlain ("envAttack", 0.01f); setParamPlain ("envDecay", 1.35f); setParamPlain ("envSustain", 14.0f); setParamPlain ("envRelease", 3.6f);
            setParamPlain ("delayTime", 520); setParamPlain ("delayMix", 36); setParamPlain ("reverbSize", 92); setParamPlain ("reverbMix", 62);
            break;

        case 30: // Acid Scrapyard Machine (Corroded Industrial Comb & Metal)
            setCurrentPresetMeta ("Acid Scrapyard Machine", "Noise / Industrial", { "Harsh", "Metallic" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 54); setParamPlain ("L0_semi", -12); setParamPlain ("L0_level", 92);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 33); setParamPlain ("L1_semi", 0);   setParamPlain ("L1_level", 85);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 5); setParamPlain ("L2_level", 82);
            setParamPlain ("L3_engine", 3); setParamPlain ("L3_semi", -12); setParamPlain ("L3_morph", 85); setParamPlain ("L3_level", 88);
            setParamPlain ("resOn", 1); setParamPlain ("resHz", 112); setParamPlain ("resDecay", 84); setParamPlain ("resDiss", 90); setParamPlain ("resMix", 52);
            setParamPlain ("driveOn", 1); setParamPlain ("driveMode", 2); setParamPlain ("driveDb", 24); setParamPlain ("driveMix", 74);
            setParamPlain ("filterFmAmt", 55); setParamPlain ("filterFmHz", 180);
            setParamPlain ("macroCorrupt", 72); setParamPlain ("macroDarkness", 22);
            break;

        case 31: // Bit-Rot Signal Decay (Corrupted Digital Ghost Transmission)
            setCurrentPresetMeta ("Bit-Rot Signal Decay", "Noise / Industrial", { "Harsh", "Tape" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 55); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 92);
            setParamPlain ("L1_engine", 2); setParamPlain ("L1_noise", 8); setParamPlain ("L1_level", 78);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 1); setParamPlain ("L2_level", 72);
            setParamPlain ("L3_engine", 0); setParamPlain ("L3_wt", 59); setParamPlain ("L3_semi", -12); setParamPlain ("L3_level", 74);
            setParamPlain ("tapeOn", 1); setParamPlain ("tapeWow", 70); setParamPlain ("tapeDegrade", 76); setParamPlain ("tapeDropout", 62);
            setParamPlain ("dissOn", 1); setParamPlain ("dissHz", -85); setParamPlain ("dissMix", 52);
            setParamPlain ("mod2_src", 3); setParamPlain ("mod2_dst", 7); setParamPlain ("mod2_amt", 65); // Chaos -> Tape Wow
            setParamPlain ("delayMix", 44); setParamPlain ("delayFb", 62); setParamPlain ("macroCorrupt", 68);
            break;

        case 32: // Nerve Impulse Chamber (Bio-Mechanical Clicking & Sub-Fold)
            setCurrentPresetMeta ("Nerve Impulse Chamber", "Noise / Industrial", { "Harsh", "Lovecraft" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 56); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 92);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 58); setParamPlain ("L1_semi", -12); setParamPlain ("L1_level", 88);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 9); setParamPlain ("L2_level", 76);
            setParamPlain ("L3_engine", 2); setParamPlain ("L3_noise", 1); setParamPlain ("L3_level", 64);
            setParamPlain ("filterMode", 1); setParamPlain ("filterCutoff", 1900); setParamPlain ("filterReso", 2.4f);
            setParamPlain ("filterFmAmt", 62); setParamPlain ("filterFmHz", 260);
            setParamPlain ("driveOn", 1); setParamPlain ("driveMode", 3); setParamPlain ("driveDb", 18); setParamPlain ("driveMix", 60);
            setParamPlain ("spaceRotRate", 0.65f); setParamPlain ("spaceRotDepth", 70);
            break;

        case 33: // Static Monolith Wall (Crushing Harsh Noise / Power Electronics Wall)
            setCurrentPresetMeta ("Static Monolith Wall", "Noise / Industrial", { "Harsh", "Subterranean" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 59); setParamPlain ("L0_semi", -12); setParamPlain ("L0_level", 95);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 58); setParamPlain ("L1_semi", -12); setParamPlain ("L1_level", 92);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 2); setParamPlain ("L2_level", 88);
            setParamPlain ("L3_engine", 2); setParamPlain ("L3_noise", 7); setParamPlain ("L3_level", 85);
            setParamPlain ("driveOn", 1); setParamPlain ("driveMode", 3); setParamPlain ("driveDb", 28); setParamPlain ("driveMix", 82);
            setParamPlain ("subBoost", 9.0f); setParamPlain ("macroCorrupt", 82); setParamPlain ("macroDarkness", 36);
            setParamPlain ("reverbSize", 92); setParamPlain ("reverbMix", 52);
            break;

        case 34: // Rusted Harp Summoning (Gothic Pluck Chord Arpeggiator)
            setCurrentPresetMeta ("Rusted Harp Summoning", "Ritual Arp", { "Ritual", "Metallic", "Lovecraft" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 47); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 94);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 10); setParamPlain ("L1_semi", 12);  setParamPlain ("L1_level", 72);
            setParamPlain ("L2_engine", 0); setParamPlain ("L2_wt", 27); setParamPlain ("L2_semi", 7);   setParamPlain ("L2_level", 58);
            setParamPlain ("L3_engine", 2); setParamPlain ("L3_noise", 3); setParamPlain ("L3_level", 44);
            setParamPlain ("seqOn", 1); setParamPlain ("seqArpMode", 2); setParamPlain ("seqRate", 3); setParamPlain ("seqScale", 3); // Chord Down + Diminished!
            setParamPlain ("seqDetune", 14.0f);
            ritualSeq.loadDarkPattern (1);
            setParamPlain ("envAttack", 0.008f); setParamPlain ("envDecay", 0.52f); setParamPlain ("envSustain", 12.0f); setParamPlain ("envRelease", 2.2f);
            setParamPlain ("tapeOn", 1); setParamPlain ("tapeWow", 36); setParamPlain ("delayTime", 360); setParamPlain ("delayMix", 46);
            setParamPlain ("shimmerMode", 4); setParamPlain ("subShimmer", 36); setParamPlain ("reverbMix", 58);
            break;

        case 35: // Cathedral Sub-Pipe March (Heavy Ritual Organ Chord Pulse)
            setCurrentPresetMeta ("Cathedral Sub-Pipe March", "Ritual Arp", { "Ritual", "Subterranean" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 50); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 94);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 18); setParamPlain ("L1_semi", -12); setParamPlain ("L1_level", 88);
            setParamPlain ("L2_engine", 0); setParamPlain ("L2_wt", 48); setParamPlain ("L2_semi", 7);   setParamPlain ("L2_level", 70);
            setParamPlain ("L3_engine", 3); setParamPlain ("L3_semi", -12); setParamPlain ("L3_level", 86);
            setParamPlain ("seqOn", 1); setParamPlain ("seqArpMode", 5); setParamPlain ("seqRate", 1); setParamPlain ("seqScale", 1); // Chord Pulse!
            ritualSeq.loadDarkPattern (0);
            setParamPlain ("envAttack", 0.03f); setParamPlain ("envDecay", 0.72f); setParamPlain ("envSustain", 42.0f); setParamPlain ("envRelease", 1.8f);
            setParamPlain ("subBoost", 6.0f); setParamPlain ("reverbSize", 94); setParamPlain ("reverbMix", 62);
            setParamPlain ("shimmerMode", 0); setParamPlain ("subShimmer", 48);
            break;

        case 36: // Funeral Bell Sequence (Tolling Iron Bells in Chaos Drift)
            setCurrentPresetMeta ("Funeral Bell Sequence", "Ritual Arp", { "Ritual", "Metallic", "Lovecraft" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 53); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 95);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 28); setParamPlain ("L1_semi", -12); setParamPlain ("L1_level", 84);
            setParamPlain ("L2_engine", 0); setParamPlain ("L2_wt", 46); setParamPlain ("L2_semi", 12);  setParamPlain ("L2_level", 62);
            setParamPlain ("L3_engine", 2); setParamPlain ("L3_noise", 0); setParamPlain ("L3_level", 52);
            setParamPlain ("seqOn", 1); setParamPlain ("seqArpMode", 4); setParamPlain ("seqRate", 0); setParamPlain ("seqScale", 5); // 1/2 Slow Chaos Drift!
            setParamPlain ("seqDetune", 18.0f);
            ritualSeq.loadDarkPattern (2);
            setParamPlain ("envAttack", 0.01f); setParamPlain ("envDecay", 1.8f); setParamPlain ("envSustain", 10.0f); setParamPlain ("envRelease", 4.5f);
            setParamPlain ("reverbSize", 96); setParamPlain ("reverbMix", 68); setParamPlain ("shimmerMode", 1); setParamPlain ("subShimmer", 55);
            setParamPlain ("delayTime", 740); setParamPlain ("delayFb", 58); setParamPlain ("delayMix", 42);
            break;

        case 37: // Musical Saw Phantom (Wavering Bowed-Saw Ghost Lead)
            setCurrentPresetMeta ("Musical Saw Phantom", "Eerie Lead", { "Tape", "Evolving", "Lovecraft" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 43); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 95);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 23); setParamPlain ("L1_semi", 0);   setParamPlain ("L1_detune", 12); setParamPlain ("L1_level", 70);
            setParamPlain ("L2_engine", 0); setParamPlain ("L2_wt", 45); setParamPlain ("L2_semi", 12);  setParamPlain ("L2_level", 46);
            setParamPlain ("L3_engine", 2); setParamPlain ("L3_noise", 3); setParamPlain ("L3_level", 40);
            setParamPlain ("tapeOn", 1); setParamPlain ("tapeWow", 66); setParamPlain ("tapeDegrade", 34);
            setParamPlain ("uncannyDetune", 48);
            setParamPlain ("envAttack", 0.22f); setParamPlain ("envRelease", 2.8f);
            setParamPlain ("delayTime", 440); setParamPlain ("delayMix", 42); setParamPlain ("reverbMix", 60);
            break;

        case 38: // Crypt Accordion Lullaby (Broken Fairground / Gothic Reed Lead)
            setCurrentPresetMeta ("Crypt Accordion Lullaby", "Eerie Lead", { "Tape", "Lovecraft" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 52); setParamPlain ("L0_semi", 0);   setParamPlain ("L0_level", 94);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 19); setParamPlain ("L1_semi", 0);   setParamPlain ("L1_detune", 22); setParamPlain ("L1_level", 76);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 3); setParamPlain ("L2_level", 52);
            setParamPlain ("L3_engine", 0); setParamPlain ("L3_wt", 52); setParamPlain ("L3_semi", -12); setParamPlain ("L3_level", 58);
            setParamPlain ("tapeOn", 1); setParamPlain ("tapeWow", 58); setParamPlain ("tapeDegrade", 44); setParamPlain ("tapeDropout", 28);
            setParamPlain ("filterMode", 0); setParamPlain ("filterCutoff", 2300); setParamPlain ("filterReso", 1.4f);
            setParamPlain ("envAttack", 0.08f); setParamPlain ("envRelease", 2.0f);
            setParamPlain ("delayMix", 34); setParamPlain ("reverbMix", 56);
            break;

        case 39: // War Horn of Leng Sub (Earth-Shaking Lovecraftian Brass Sub-Abyss)
            setCurrentPresetMeta ("War Horn of Leng Sub", "Sub Abyss", { "Subterranean", "Harsh", "Lovecraft" });
            setParamPlain ("L0_engine", 0); setParamPlain ("L0_wt", 51); setParamPlain ("L0_semi", -12); setParamPlain ("L0_level", 96);
            setParamPlain ("L1_engine", 0); setParamPlain ("L1_wt", 40); setParamPlain ("L1_semi", -12); setParamPlain ("L1_level", 92);
            setParamPlain ("L2_engine", 2); setParamPlain ("L2_noise", 7); setParamPlain ("L2_level", 72);
            setParamPlain ("L3_engine", 3); setParamPlain ("L3_semi", -12); setParamPlain ("L3_morph", 45); setParamPlain ("L3_level", 98);
            setParamPlain ("driveOn", 1); setParamPlain ("driveMode", 0); setParamPlain ("driveDb", 14); setParamPlain ("driveMix", 54);
            setParamPlain ("subBoost", 10.0f); setParamPlain ("reverbSize", 96); setParamPlain ("reverbMix", 64);
            setParamPlain ("shimmerMode", 0); setParamPlain ("subShimmer", 74);
            setParamPlain ("macroDarkness", 46); setParamPlain ("macroAbyss", 84);
            setParamPlain ("envAttack", 0.9f); setParamPlain ("envRelease", 5.2f);
            break;

        default:
        {
            const auto& expTable = Noctilith::getExpansionPresetTable();
            const int expIdx = idx - 40;
            if (expIdx >= 0 && expIdx < static_cast<int> (expTable.size()))
            {
                const auto& info = expTable[static_cast<size_t> (expIdx)];
                setCurrentPresetMeta (info.name, info.category, Noctilith::getExpansionPresetTags (info));
                Noctilith::applyCuratedExpansionPreset (info,
                    [this] (const juce::String& pid, float val) { setParamPlain (pid, val); },
                    ritualSeq);
            }
            break;
        }
    }
}

void NoctilithAudioProcessor::stepPreset (int delta)
{
    const auto all = grimoire.scanAllPresets();
    if (all.empty())
        return;

    const auto filterCat = getBrowseCategory();
    std::vector<Noctilith::PresetEntry> pool;
    pool.reserve (all.size());
    for (const auto& e : all)
        if (filterCat == "All" || e.category == filterCat)
            pool.push_back (e);

    if (pool.empty())
        pool = all;

    const auto curName = getCurrentPresetName();
    int curIdx = -1;
    for (int pass = 0; pass < 2 && curIdx < 0; ++pass) // exactly the loaded preset first, then the name alone
        for (int i = 0; i < static_cast<int> (pool.size()); ++i)
        {
            const auto& e = pool[static_cast<size_t> (i)];
            if (e.name == curName && (pass == 1 || (e.isFactory ? e.factoryIdx == currentFactoryIdx : e.file == currentPresetFile)))
            {
                curIdx = i;
                break;
            }
        }

    const int count = static_cast<int> (pool.size());
    int nextIdx = (curIdx < 0)
        ? (delta >= 0 ? 0 : count - 1)
        : ((curIdx + delta) % count + count) % count;

    for (int tries = 0; tries < count; ++tries) // an unreadable user file is skipped
    {
        const auto& entry = pool[static_cast<size_t> (nextIdx)];
        if (entry.isFactory) { loadFactoryPreset (entry.factoryIdx); return; }
        if (loadGrimoirePresetFile (entry.file)) return;
        nextIdx = ((nextIdx + (delta >= 0 ? 1 : -1)) % count + count) % count;
    }
}

//==============================================================================
// Lock-Free MIDI Learn & On-Screen Mini-Keyboard Helpers
//==============================================================================
void NoctilithAudioProcessor::startMidiLearn (const juce::String& paramId)
{
    if (auto* p = apvts.getParameter (paramId))
        learningParam.store (p, std::memory_order_release);
}

void NoctilithAudioProcessor::cancelMidiLearn() noexcept
{
    learningParam.store (nullptr, std::memory_order_release);
}

bool NoctilithAudioProcessor::isLearningParam (const juce::String& paramId) const noexcept
{
    auto* p = apvts.getParameter (paramId);
    return p != nullptr && learningParam.load (std::memory_order_acquire) == p;
}

juce::String NoctilithAudioProcessor::getMidiLearnParamName() const
{
    if (auto* p = learningParam.load (std::memory_order_acquire))
        return p->getName (32);
    return {};
}

int NoctilithAudioProcessor::getMidiCcForParam (const juce::String& paramId) const noexcept
{
    auto* p = apvts.getParameter (paramId);
    if (p == nullptr) return -1;
    for (int c = 0; c < 128; ++c)
        if (ccParamMap[static_cast<size_t> (c)].load (std::memory_order_acquire) == p)
            return c;
    return -1;
}

void NoctilithAudioProcessor::clearMidiLearnForParam (const juce::String& paramId) noexcept
{
    auto* p = apvts.getParameter (paramId);
    if (p == nullptr) return;
    if (learningParam.load (std::memory_order_acquire) == p)
        learningParam.store (nullptr, std::memory_order_release);
    for (int c = 0; c < 128; ++c)
        if (ccParamMap[static_cast<size_t> (c)].load (std::memory_order_acquire) == p)
            ccParamMap[static_cast<size_t> (c)].store (nullptr, std::memory_order_release);
}

void NoctilithAudioProcessor::clearAllMidiLearn() noexcept
{
    learningParam.store (nullptr, std::memory_order_release);
    for (int c = 0; c < 128; ++c)
        ccParamMap[static_cast<size_t> (c)].store (nullptr, std::memory_order_release);
}

void NoctilithAudioProcessor::pushUiMidiNote (int midiNote, bool isNoteOn, float velocity) noexcept
{
    if (midiNote < 0 || midiNote > 127)
        return;
    const uint32_t w = uiMidiWrite.load (std::memory_order_relaxed);
    const uint32_t r = uiMidiRead.load (std::memory_order_acquire);
    if ((w - r) >= (kUiMidiQueueSize - 1))
        return;

    UiMidiEvent ev;
    ev.note = static_cast<uint8_t> (midiNote);
    ev.vel  = static_cast<uint8_t> (juce::jlimit (1, 127, static_cast<int> (velocity * 127.0f)));
    ev.isOn = isNoteOn ? 1 : 0;
    uiMidiQueue[w % kUiMidiQueueSize] = ev;
    uiMidiWrite.store (w + 1, std::memory_order_release);
}

void NoctilithAudioProcessor::writeMidiLearnToXml (juce::XmlElement& parent) const
{
    auto* mlXml = parent.createNewChildElement ("MidiLearn");
    for (int c = 0; c < 128; ++c)
    {
        if (auto* p = ccParamMap[static_cast<size_t> (c)].load (std::memory_order_acquire))
        {
            if (auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (p))
            {
                auto* m = mlXml->createNewChildElement ("Map");
                m->setAttribute ("cc", c);
                m->setAttribute ("param", withId->paramID);
            }
        }
    }
}

void NoctilithAudioProcessor::readMidiLearnFromXml (const juce::XmlElement& parent)
{
    clearAllMidiLearn();
    if (const auto* mlXml = Noctilith::getLastChildByName (parent, "MidiLearn"))
    {
        for (const auto* m : mlXml->getChildWithTagNameIterator ("Map"))
        {
            const int cc = m->getIntAttribute ("cc", -1);
            const auto pid = m->getStringAttribute ("param");
            if (cc >= 0 && cc < 128 && pid.isNotEmpty())
                if (auto* p = apvts.getParameter (pid))
                    ccParamMap[static_cast<size_t> (cc)].store (p, std::memory_order_release);
        }
    }
}

bool NoctilithAudioProcessor::saveGrimoirePreset (const juce::String& name, const juce::String& category,
                                                  const juce::StringArray& tags, bool favorite)
{
    const auto safeName = juce::File::createLegalFileName (name.replace ("#", "")).trim();
    if (safeName.isEmpty())
        return false;

    auto targetFile = Noctilith::PresetGrimoire::getPresetsDir().getChildFile (safeName + ".noct");

    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (xml == nullptr)
        return false;

    auto* meta = xml->createNewChildElement ("GrimoireMeta");
    meta->setAttribute ("name", name);
    meta->setAttribute ("category", category);
    meta->setAttribute ("tags", tags.joinIntoString (","));
    bool keepFavorite = favorite; // saving over a starred preset keeps its star
    if (auto old = juce::XmlDocument::parse (targetFile))
        if (const auto* oldMeta = Noctilith::getLastChildByName (*old, "GrimoireMeta"))
            keepFavorite = keepFavorite || oldMeta->getIntAttribute ("favorite", 0) != 0;
    meta->setAttribute ("favorite", keepFavorite ? 1 : 0);

    ritualSeq.writeToXml (*xml);
    samplePool.writePathsToXml (*xml);
    wavetableBank.writeCustomPathsToXml (*xml);

    if (xml->writeTo (targetFile))
    {
        setCurrentPresetMeta (name, category, tags);
        currentFactoryIdx = -1;
        currentPresetFile = targetFile;
        return true;
    }
    return false;
}

bool NoctilithAudioProcessor::quickSaveCurrentPreset()
{
    auto name = getCurrentPresetName().trim();
    const auto all = grimoire.scanAllPresets();
    bool matchesFactory = false;
    for (const auto& e : all)
    {
        if (e.isFactory && e.name == name)
        {
            matchesFactory = true;
            break;
        }
    }

    if (name.isEmpty() || matchesFactory)
        name = Noctilith::PresetGrimoire::generateEldritchName();

    auto cat = getCurrentPresetCategory();
    if (cat.isEmpty() || cat == "All")
        cat = "Drone";

    auto tags = getCurrentPresetTags();
    if (tags.isEmpty())
        tags.add ("Lovecraft");

    return saveGrimoirePreset (name, cat, tags, false);
}

bool NoctilithAudioProcessor::loadGrimoirePresetFile (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    std::unique_ptr<juce::XmlElement> xml (juce::XmlDocument::parse (file));
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return false;

    if (const auto* meta = Noctilith::getLastChildByName (*xml, "GrimoireMeta"))
    {
        juce::StringArray loadedTags;
        loadedTags.addTokens (meta->getStringAttribute ("tags"), ",", "");
        loadedTags.removeEmptyStrings (true);
        setCurrentPresetMeta (meta->getStringAttribute ("name", file.getFileNameWithoutExtension()),
                              meta->getStringAttribute ("category", "Drone"),
                              loadedTags);
    }
    else
    {
        setCurrentPresetMeta (file.getFileNameWithoutExtension(), "Drone", {});
    }

    ritualSeq.readFromXml (*xml);
    samplePool.readPathsFromXml (*xml);
    wavetableBank.readCustomPathsFromXml (*xml);
    removeCustomStateChildren (*xml);
    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    currentFactoryIdx = -1;
    currentPresetFile = file;
    return true;
}

bool NoctilithAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* NoctilithAudioProcessor::createEditor()
{
    return new NoctilithAudioProcessorEditor (*this);
}

void NoctilithAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (xml != nullptr)
    {
        auto* meta = xml->createNewChildElement ("GrimoireMeta");
        meta->setAttribute ("name", getCurrentPresetName());
        meta->setAttribute ("category", getCurrentPresetCategory());
        meta->setAttribute ("tags", getCurrentPresetTags().joinIntoString (","));

        ritualSeq.writeToXml (*xml);
        samplePool.writePathsToXml (*xml);
        wavetableBank.writeCustomPathsToXml (*xml);
        writeMidiLearnToXml (*xml);

        auto* flags = xml->createNewChildElement ("LayerFlags");
        for (int l = 0; l < Noctilith::kNumLayers; ++l)
        {
            flags->setAttribute ("lock" + juce::String (l), isLayerLocked (l) ? 1 : 0);
            flags->setAttribute ("solo" + juce::String (l), isLayerSoloed (l) ? 1 : 0);
        }
        copyXmlToBinary (*xml, destData);
    }
}

void NoctilithAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
    {
        if (const auto* meta = Noctilith::getLastChildByName (*xml, "GrimoireMeta"))
        {
            juce::StringArray loadedTags;
            loadedTags.addTokens (meta->getStringAttribute ("tags"), ",", "");
            loadedTags.removeEmptyStrings (true);
            setCurrentPresetMeta (meta->getStringAttribute ("name", "Custom"),
                                  meta->getStringAttribute ("category", "Drone"),
                                  loadedTags);
        }
        ritualSeq.readFromXml (*xml);
        samplePool.readPathsFromXml (*xml);
        wavetableBank.readCustomPathsFromXml (*xml);
        readMidiLearnFromXml (*xml);

        const auto* flags = Noctilith::getLastChildByName (*xml, "LayerFlags");
        for (int l = 0; l < Noctilith::kNumLayers; ++l)
        {
            setLayerLocked (l, flags != nullptr && flags->getBoolAttribute ("lock" + juce::String (l), false));
            setLayerSoloed (l, flags != nullptr && flags->getBoolAttribute ("solo" + juce::String (l), false));
        }

        removeCustomStateChildren (*xml);
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NoctilithAudioProcessor();
}
