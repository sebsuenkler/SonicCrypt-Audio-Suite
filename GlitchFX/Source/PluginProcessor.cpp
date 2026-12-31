#include "PluginProcessor.h"
#include "PluginEditor.h"

AntigravityGlitchFXAudioProcessor::AntigravityGlitchFXAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
#endif
{
}

AntigravityGlitchFXAudioProcessor::~AntigravityGlitchFXAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout AntigravityGlitchFXAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // --- Sequencer & Transport ---
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "seqEnabled", 1 }, "Sequencer Active", true));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "triggerMode", 1 }, "Trigger Mode",
        juce::StringArray { "DAW + Audio", "DAW Only", "Audio Retrig", "Free Run" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "stepDivision", 1 }, "Step Rate",
        juce::StringArray { "1/4", "1/8", "1/16", "1/32" }, 2));

    params.push_back (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "numSteps", 1 }, "Sequence Length", 1, 16, 16));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "swing", 1 }, "Swing",
        juce::NormalisableRange<float> (0.0f, 65.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "fallbackBpm", 1 }, "Internal BPM",
        juce::NormalisableRange<float> (60.0f, 200.0f, 0.5f), 125.0f));

    // --- 1. Trance / Glitch Gate ---
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "gateDepth", 1 }, "Gate Depth",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "gateWidth", 1 }, "Gate Width",
        juce::NormalisableRange<float> (5.0f, 100.0f, 0.1f), 65.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "gateAttack", 1 }, "Gate Attack (ms)",
        juce::NormalisableRange<float> (0.5f, 35.0f, 0.1f, 0.5f), 3.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "gateRelease", 1 }, "Gate Release (ms)",
        juce::NormalisableRange<float> (2.0f, 140.0f, 0.5f, 0.5f), 24.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "gateFilterEnv", 1 }, "Trance Filter Env (%)",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 30.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "gateStereoPan", 1 }, "Gate Ping-Pong (%)",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 20.0f));

    // --- 2. Stutter ---
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "stutterSubdiv", 1 }, "Stutter Speed",
        juce::StringArray { "1x Step", "2x Fast", "4x Micro", "8x Buzz" }, 1));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "stutterMix", 1 }, "Stutter Mix (%)",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "stutterPitchRamp", 1 }, "Stutter Pitch Ramp (ST)",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.5f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "stutterDecay", 1 }, "Stutter Decay (%)",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "stutterWindow", 1 }, "Stutter Window (%)",
        juce::NormalisableRange<float> (1.0f, 40.0f, 0.5f), 8.0f));

    // --- 3. Tape Stop ---
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "tapeStopCurve", 1 }, "Tape Stop Brake",
        juce::NormalisableRange<float> (10.0f, 100.0f, 0.1f), 65.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "tapeMix", 1 }, "Tape Mix (%)",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "tapeSpeed", 1 }, "Tape Brake Speed",
        juce::NormalisableRange<float> (0.4f, 2.0f, 0.02f), 1.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "tapeDirection", 1 }, "Tape Direction",
        juce::StringArray { "Tape Stop", "Tape Spin-Up" }, 0));

    // --- 4. Reverse ---
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverseMix", 1 }, "Reverse Mix (%)",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "reverseLength", 1 }, "Reverse Grain Length",
        juce::StringArray { "1/4 Step", "1/2 Step", "1 Step", "2 Steps" }, 2));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverseSpeed", 1 }, "Reverse Speed",
        juce::NormalisableRange<float> (0.5f, 2.0f, 0.05f), 1.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverseFade", 1 }, "Reverse Fade (%)",
        juce::NormalisableRange<float> (2.0f, 45.0f, 0.5f), 8.0f));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "reverseStereoSwap", 1 }, "Reverse L/R Swap", false));

    // --- 5. Pitch Shift ---
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "pitchSemitones", 1 }, "Pitch Shift (ST)",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 1.0f), 12.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "pitchFineCents", 1 }, "Pitch Fine (Cents)",
        juce::NormalisableRange<float> (-100.0f, 100.0f, 1.0f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "pitchGrainMs", 1 }, "Pitch Grain (ms)",
        juce::NormalisableRange<float> (15.0f, 100.0f, 0.5f), 38.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "pitchMix", 1 }, "Pitch Mix (%)",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "pitchGlide", 1 }, "Pitch Glide (%)",
        juce::NormalisableRange<float> (-100.0f, 100.0f, 1.0f), 0.0f));

    // --- 6. Ring Mod ---
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "ringModFreq", 1 }, "Ring Mod Freq (Hz)",
        juce::NormalisableRange<float> (30.0f, 2500.0f, 1.0f, 0.4f), 280.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "ringModSweep", 1 }, "Ring Sweep (%)",
        juce::NormalisableRange<float> (-100.0f, 100.0f, 1.0f), 35.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "ringModWave", 1 }, "Ring Waveform",
        juce::StringArray { "Sine", "Triangle", "Square", "Saw" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "ringModMix", 1 }, "Ring Mod Mix (%)",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 80.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "ringModStereo", 1 }, "Ring Stereo Detune (Hz)",
        juce::NormalisableRange<float> (0.0f, 50.0f, 0.5f), 0.0f));

    // --- 7. Bitcrusher / Lo-Fi ---
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "crushBits", 1 }, "Bit Depth",
        juce::NormalisableRange<float> (2.0f, 16.0f, 0.1f), 7.5f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "crushDownsample", 1 }, "Downsample",
        juce::NormalisableRange<float> (1.0f, 48.0f, 0.1f, 0.5f), 6.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "crushMix", 1 }, "Crush Mix (%)",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "crushJitter", 1 }, "Clock Jitter (%)",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "crushGlobal", 1 }, "Crush Always On", false));

    // --- 8. Multi-Mode Distortion ---
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "distMode", 1 }, "Distortion Type",
        juce::StringArray { "Tube Warmth", "Brutal Clip", "Wavefolder", "Rectify Fuzz" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "distDrive", 1 }, "Distortion Drive (dB)",
        juce::NormalisableRange<float> (0.0f, 36.0f, 0.1f), 12.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "distStepBoost", 1 }, "Step Drive Accent (dB)",
        juce::NormalisableRange<float> (0.0f, 24.0f, 0.1f), 12.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "distMix", 1 }, "Distortion Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 75.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "distAsym", 1 }, "Dist Asymmetry (%)",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 20.0f));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "distGlobal", 1 }, "Dist Always On", false));

    // --- 9. Filter & Wobble ---
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "wobbleFilterType", 1 }, "Wobble Filter Type",
        juce::StringArray { "Lowpass", "Bandpass", "Highpass" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "toneFilter", 1 }, "DJ Tone Filter (LP/HP)",
        juce::NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filterReso", 1 }, "Filter Resonance",
        juce::NormalisableRange<float> (0.5f, 4.0f, 0.01f), 0.9f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filterWobble", 1 }, "Step Filter Wobble (%)",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 80.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "filterWobbleRate", 1 }, "Wobble Rate",
        juce::StringArray { "0.5x Slow", "1x Step", "2x Double", "4x Fast" }, 1));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "filterWobbleShape", 1 }, "Wobble Shape",
        juce::StringArray { "Sine Arch", "Saw Down", "Saw Up" }, 0));

    // --- 10. Comb / Delay ---
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "combDelayMs", 1 }, "Comb Delay (ms)",
        juce::NormalisableRange<float> (1.5f, 45.0f, 0.1f, 0.5f), 11.5f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "combFeedback", 1 }, "Comb Feedback (%)",
        juce::NormalisableRange<float> (0.0f, 94.0f, 0.1f), 74.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "combMix", 1 }, "Comb Mix (%)",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 65.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "combStereoSpread", 1 }, "Comb Stereo Spread (%)",
        juce::NormalisableRange<float> (0.0f, 50.0f, 0.5f), 15.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "combDamp", 1 }, "Comb Damping (%)",
        juce::NormalisableRange<float> (0.0f, 90.0f, 0.5f), 25.0f));

    // --- 11. Granular Synthesis Cloud ---
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "granularMode", 1 }, "Granular Mode",
        juce::StringArray { "Forward Cloud", "Reverse Cloud", "Octave Shimmer", "Frozen Spray" }, 2));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "granularDensity", 1 }, "Grain Density (Hz)",
        juce::NormalisableRange<float> (4.0f, 60.0f, 0.5f, 0.6f), 22.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "granularSizeMs", 1 }, "Grain Size (ms)",
        juce::NormalisableRange<float> (12.0f, 180.0f, 1.0f, 0.6f), 65.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "granularSpray", 1 }, "Grain Spray (%)",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 45.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "granularPitchSt", 1 }, "Grain Pitch (ST)",
        juce::NormalisableRange<float> (-12.0f, 24.0f, 1.0f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "granularMix", 1 }, "Granular Mix (%)",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 85.0f));

    // --- 12. Hilbert Bode Frequency Shifter ---
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "freqShiftHz", 1 }, "Freq Shift (Hz)",
        juce::NormalisableRange<float> (-600.0f, 600.0f, 1.0f), 110.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "freqShiftStereo", 1 }, "Freq Stereo Barberpole (%)",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 55.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "freqShiftFeedback", 1 }, "Freq Shift Feedback (%)",
        juce::NormalisableRange<float> (0.0f, 85.0f, 0.5f), 35.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "freqShiftSweep", 1 }, "Freq Step Sweep (%)",
        juce::NormalisableRange<float> (-100.0f, 100.0f, 1.0f), 25.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "freqShiftMix", 1 }, "Freq Shift Mix (%)",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 80.0f));

    // --- Master ---
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "dryWet", 1 }, "Master Dry/Wet",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "outputGain", 1 }, "Output Gain (dB)",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f));

    return { params.begin(), params.end() };
}

const juce::String AntigravityGlitchFXAudioProcessor::getName() const { return JucePlugin_Name; }

bool AntigravityGlitchFXAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool AntigravityGlitchFXAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool AntigravityGlitchFXAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double AntigravityGlitchFXAudioProcessor::getTailLengthSeconds() const { return 0.0; }
int AntigravityGlitchFXAudioProcessor::getNumPrograms() { return 1; }
int AntigravityGlitchFXAudioProcessor::getCurrentProgram() { return 0; }
void AntigravityGlitchFXAudioProcessor::setCurrentProgram (int) {}
const juce::String AntigravityGlitchFXAudioProcessor::getProgramName (int) { return {}; }
void AntigravityGlitchFXAudioProcessor::changeProgramName (int, const juce::String&) {}

void AntigravityGlitchFXAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = (sampleRate > 1000.0) ? sampleRate : 44100.0;
    audioGateTriggered = false;
    audioSilenceSamples = 0;
    internalPpqPosition = 0.0;
    heldStepIndex = 0;
    heldStepPhase = 0.0;
    dspEngine.prepare (currentSampleRate, samplesPerBlock, getTotalNumOutputChannels());
}

void AntigravityGlitchFXAudioProcessor::releaseResources()
{
    audioGateTriggered = false;
    audioSilenceSamples = 0;
    dspEngine.reset();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool AntigravityGlitchFXAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

void AntigravityGlitchFXAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples             = buffer.getNumSamples();

    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, numSamples);

    Antigravity::GlitchParameters p;
    const bool seqMasterParam = apvts.getRawParameterValue ("seqEnabled")->load() > 0.5f;
    const int  triggerMode    = static_cast<int> (apvts.getRawParameterValue ("triggerMode")->load());
    p.seqEnabled              = seqMasterParam;
    p.stepDivision      = static_cast<int> (apvts.getRawParameterValue ("stepDivision")->load());
    p.numActiveSteps    = juce::jlimit (1, 16, static_cast<int> (apvts.getRawParameterValue ("numSteps")->load()));
    p.swingAmount       = apvts.getRawParameterValue ("swing")->load() * 0.01f;

    // 1. Trance / Glitch Gate
    p.gateDepth         = apvts.getRawParameterValue ("gateDepth")->load() * 0.01f;
    p.gateWidth         = apvts.getRawParameterValue ("gateWidth")->load() * 0.01f;
    p.gateAttackMs      = apvts.getRawParameterValue ("gateAttack")->load();
    p.gateReleaseMs     = apvts.getRawParameterValue ("gateRelease")->load();
    p.gateFilterEnv     = apvts.getRawParameterValue ("gateFilterEnv")->load() * 0.01f;
    p.gateStereoPan     = apvts.getRawParameterValue ("gateStereoPan")->load() * 0.01f;

    // 2. Stutter
    p.stutterSubdiv     = static_cast<int> (apvts.getRawParameterValue ("stutterSubdiv")->load());
    p.stutterMix        = apvts.getRawParameterValue ("stutterMix")->load() * 0.01f;
    p.stutterPitchRamp  = apvts.getRawParameterValue ("stutterPitchRamp")->load();
    p.stutterDecay      = apvts.getRawParameterValue ("stutterDecay")->load() * 0.01f;
    p.stutterWindow     = apvts.getRawParameterValue ("stutterWindow")->load() * 0.01f;

    // 3. Tape Stop
    p.tapeStopCurve     = apvts.getRawParameterValue ("tapeStopCurve")->load() * 0.01f;
    p.tapeMix           = apvts.getRawParameterValue ("tapeMix")->load() * 0.01f;
    p.tapeSpeed         = apvts.getRawParameterValue ("tapeSpeed")->load();
    p.tapeDirection     = static_cast<int> (apvts.getRawParameterValue ("tapeDirection")->load());

    // 4. Reverse
    p.reverseMix        = apvts.getRawParameterValue ("reverseMix")->load() * 0.01f;
    p.reverseLength     = static_cast<int> (apvts.getRawParameterValue ("reverseLength")->load());
    p.reverseSpeed      = apvts.getRawParameterValue ("reverseSpeed")->load();
    p.reverseFade       = apvts.getRawParameterValue ("reverseFade")->load() * 0.01f;
    p.reverseStereoSwap = apvts.getRawParameterValue ("reverseStereoSwap")->load() > 0.5f;

    // 5. Pitch Shift
    p.pitchSemitones    = apvts.getRawParameterValue ("pitchSemitones")->load();
    p.pitchFineCents    = apvts.getRawParameterValue ("pitchFineCents")->load();
    p.pitchGrainMs      = apvts.getRawParameterValue ("pitchGrainMs")->load();
    p.pitchMix          = apvts.getRawParameterValue ("pitchMix")->load() * 0.01f;
    p.pitchGlide        = apvts.getRawParameterValue ("pitchGlide")->load() * 0.01f;

    // 6. Ring Mod
    p.ringModFreq       = apvts.getRawParameterValue ("ringModFreq")->load();
    p.ringModSweep      = apvts.getRawParameterValue ("ringModSweep")->load() * 0.01f;
    p.ringModWave       = static_cast<int> (apvts.getRawParameterValue ("ringModWave")->load());
    p.ringModMix        = apvts.getRawParameterValue ("ringModMix")->load() * 0.01f;
    p.ringModStereo     = apvts.getRawParameterValue ("ringModStereo")->load();

    // 7. Bitcrush
    p.crushBitDepth     = apvts.getRawParameterValue ("crushBits")->load();
    p.crushDownsample   = apvts.getRawParameterValue ("crushDownsample")->load();
    p.crushMix          = apvts.getRawParameterValue ("crushMix")->load() * 0.01f;
    p.crushJitter       = apvts.getRawParameterValue ("crushJitter")->load() * 0.01f;
    p.crushGlobalOn     = apvts.getRawParameterValue ("crushGlobal")->load() > 0.5f;

    // 8. Distortion
    p.distMode          = static_cast<int> (apvts.getRawParameterValue ("distMode")->load());
    p.distDriveDb       = apvts.getRawParameterValue ("distDrive")->load();
    p.distStepBoostDb   = apvts.getRawParameterValue ("distStepBoost")->load();
    p.distMix           = apvts.getRawParameterValue ("distMix")->load() * 0.01f;
    p.distAsym          = apvts.getRawParameterValue ("distAsym")->load() * 0.01f;
    p.distGlobalOn      = apvts.getRawParameterValue ("distGlobal")->load() > 0.5f;

    // 9. Filter & Wobble
    p.wobbleFilterType  = static_cast<int> (apvts.getRawParameterValue ("wobbleFilterType")->load());
    p.toneFilter        = apvts.getRawParameterValue ("toneFilter")->load() * 0.01f;
    p.filterReso        = apvts.getRawParameterValue ("filterReso")->load();
    p.filterWobbleDepth = apvts.getRawParameterValue ("filterWobble")->load() * 0.01f;
    p.filterWobbleRate  = static_cast<int> (apvts.getRawParameterValue ("filterWobbleRate")->load());
    p.filterWobbleShape = static_cast<int> (apvts.getRawParameterValue ("filterWobbleShape")->load());

    // 10. Comb / Delay
    p.combDelayMs        = apvts.getRawParameterValue ("combDelayMs")->load();
    p.combFeedback       = apvts.getRawParameterValue ("combFeedback")->load() * 0.01f;
    p.combMix            = apvts.getRawParameterValue ("combMix")->load() * 0.01f;
    p.combStereoSpread   = apvts.getRawParameterValue ("combStereoSpread")->load() * 0.01f;
    p.combDamp           = apvts.getRawParameterValue ("combDamp")->load() * 0.01f;

    // 11. Granular Synthesis Cloud
    p.granularMode       = static_cast<int> (apvts.getRawParameterValue ("granularMode")->load());
    p.granularDensity    = apvts.getRawParameterValue ("granularDensity")->load();
    p.granularSizeMs     = apvts.getRawParameterValue ("granularSizeMs")->load();
    p.granularSpray      = apvts.getRawParameterValue ("granularSpray")->load() * 0.01f;
    p.granularPitchSt    = apvts.getRawParameterValue ("granularPitchSt")->load();
    p.granularMix        = apvts.getRawParameterValue ("granularMix")->load() * 0.01f;

    // 12. Frequency Shifter
    p.freqShiftHz        = apvts.getRawParameterValue ("freqShiftHz")->load();
    p.freqShiftStereo    = apvts.getRawParameterValue ("freqShiftStereo")->load() * 0.01f;
    p.freqShiftFeedback  = apvts.getRawParameterValue ("freqShiftFeedback")->load() * 0.01f;
    p.freqShiftSweep     = apvts.getRawParameterValue ("freqShiftSweep")->load() * 0.01f;
    p.freqShiftMix       = apvts.getRawParameterValue ("freqShiftMix")->load() * 0.01f;

    // Master
    p.dryWetMix         = apvts.getRawParameterValue ("dryWet")->load() * 0.01f;
    p.outputGainDb      = apvts.getRawParameterValue ("outputGain")->load();

    // Query DAW PlayHead for BPM and PPQ position
    double bpm = static_cast<double> (apvts.getRawParameterValue ("fallbackBpm")->load());
    bool hostPlaying = false;
    double blockStartPpq = internalPpqPosition;

    if (auto* currentPlayHead = getPlayHead())
    {
        if (const auto posInfo = currentPlayHead->getPosition())
        {
            if (const auto hostBpm = posInfo->getBpm())
            {
                if (*hostBpm > 20.0 && *hostBpm < 400.0)
                    bpm = *hostBpm;
            }
            hostPlaying = posInfo->getIsPlaying();
            if (hostPlaying)
            {
                if (const auto hostPpq = posInfo->getPpqPosition())
                    blockStartPpq = *hostPpq;
            }
        }
    }

    const bool synthTestOn  = testLoopEnabled.load (std::memory_order_relaxed);
    const bool allowAudioTrig = (triggerMode == 0 || triggerMode == 2); // DAW + Audio, or Audio Retrig
    const bool freeRunMode    = (triggerMode == 3);

    currentBpmAtomic.store (static_cast<float> (bpm), std::memory_order_relaxed);

    static constexpr double kStepPpqTable[4] = { 1.0, 0.5, 0.25, 0.125 };
    const double stepLengthPpq = kStepPpqTable[juce::jlimit (0, 3, p.stepDivision)];
    const double ppqPerSample  = (bpm / 60.0) / currentSampleRate;
    const double stepDurationSamples = stepLengthPpq / ppqPerSample;

    float* leftChan  = buffer.getWritePointer (0);
    float* rightChan = (totalNumOutputChannels > 1) ? buffer.getWritePointer (1) : nullptr;

    float maxInPeak  = 0.0f;
    float maxOutPeak = 0.0f;

    const int scopeDecimate = juce::jmax (1, static_cast<int> (currentSampleRate / 1800.0));
    constexpr float kAudioTrigThreshold = 0.002f; // ~ -54 dB (ignores digital silence / denormals)
    const int silenceHoldSamples = juce::jmax (128, static_cast<int> (currentSampleRate * 0.30));

    bool anySampleRunning = false;
    bool anySampleAudioTriggered = false;
    const bool usingHostClock = (hostPlaying && triggerMode != 2);

    auto midiIt = midiMessages.cbegin();
    const auto midiEnd = midiMessages.cend();

    for (int i = 0; i < numSamples; ++i)
    {
        float sL = leftChan[i];
        float sR = (rightChan != nullptr) ? rightChan[i] : sL;
        if (! std::isfinite (sL)) sL = 0.0f; // one NaN / Inf from another plugin would stay in the filters forever
        if (! std::isfinite (sR)) sR = 0.0f;

        // Pre-effect raw dry input level for audio-input triggering (e.g. Renoise live keyboard/MIDI preview)
        const float rawInAbs = juce::jmax (std::abs (sL), std::abs (sR));

        // MIDI Note-On triggers from Step 1, exactly at its position in the block
        while (midiIt != midiEnd && (*midiIt).samplePosition <= i)
        {
            if (allowAudioTrig && (*midiIt).getMessage().isNoteOn())
            {
                audioGateTriggered  = true;
                audioSilenceSamples = 0;
                internalPpqPosition = 0.0;
                if (! usingHostClock)
                    dspEngine.forceStepStart();
            }
            ++midiIt;
        }

        if (allowAudioTrig)
        {
            if (rawInAbs > kAudioTrigThreshold)
            {
                if (! audioGateTriggered)
                {
                    audioGateTriggered = true;
                    internalPpqPosition = 0.0; // Start fresh on Step 1 on new note/audio hit!
                    if (! usingHostClock)
                        dspEngine.forceStepStart();
                }
                audioSilenceSamples = 0;
            }
            else if (audioGateTriggered)
            {
                if (++audioSilenceSamples >= silenceHoldSamples)
                {
                    audioGateTriggered = false;
                    audioSilenceSamples = 0;
                    internalPpqPosition = 0.0;
                }
            }
        }
        else
        {
            audioGateTriggered = false;
            audioSilenceSamples = 0;
        }

        const bool useAudioTriggerNow = allowAudioTrig && audioGateTriggered && (! usingHostClock);
        const bool clockRunningNow = usingHostClock || useAudioTriggerNow || freeRunMode || synthTestOn;

        p.seqEnabled = seqMasterParam && clockRunningNow;

        int stepIndex = heldStepIndex;
        double stepPhase = heldStepPhase;
        juce::int64 absoluteStep = -1; // -1 = clock stopped, so the next start is a new step
        double stepLengthSamples = stepDurationSamples;

        if (clockRunningNow)
        {
            anySampleRunning = true;
            if (useAudioTriggerNow)
                anySampleAudioTriggered = true;

            double currentPpq = 0.0;
            if (usingHostClock)
            {
                currentPpq = blockStartPpq + static_cast<double> (i) * ppqPerSample;
                internalPpqPosition = currentPpq + ppqPerSample;
            }
            else
            {
                currentPpq = internalPpqPosition;
                internalPpqPosition += ppqPerSample; // no wrap: 64 beats are no whole number of e.g. 5-step patterns
            }

            double totalStepsFloat = currentPpq / stepLengthPpq;
            if (totalStepsFloat < 0.0)
                totalStepsFloat = 0.0;
            totalStepsFloat += 1.0e-6; // rounding guard: step edges must not depend on where a block starts

            const double pairPos = std::fmod (totalStepsFloat, 2.0);
            const double pairIndex = std::floor (totalStepsFloat / 2.0);
            const double swingSplit = 1.0 + static_cast<double> (p.swingAmount) * 0.5;

            int pairOffsetStep = 0;
            if (pairPos < swingSplit)
            {
                pairOffsetStep = 0;
                stepPhase = pairPos / swingSplit;
            }
            else
            {
                pairOffsetStep = 1;
                stepPhase = (pairPos - swingSplit) / (2.0 - swingSplit);
            }

            absoluteStep = static_cast<juce::int64> (pairIndex) * 2 + pairOffsetStep;
            stepIndex = static_cast<int> (absoluteStep % p.numActiveSteps);
            if (currentPpq < 0.0)
                absoluteStep = -2; // host count-in: step 1 has to start as a new step at position 0
            stepLengthSamples = stepDurationSamples * (pairOffsetStep == 0 ? swingSplit : (2.0 - swingSplit));

            heldStepIndex = stepIndex;
            heldStepPhase = stepPhase;
        }

        if (synthTestOn)
        {
            static constexpr float kBassNotes[16] = {
                55.0f, 55.0f, 110.0f, 55.0f,  65.41f, 55.0f, 82.41f, 73.42f,
                55.0f, 55.0f, 110.0f, 98.0f,  65.41f, 73.42f, 82.41f, 110.0f
            };
            const float freq = kBassNotes[stepIndex & 15];
            testOscPhase1 = std::fmod (testOscPhase1 + freq / currentSampleRate, 1.0);
            testOscPhase2 = std::fmod (testOscPhase2 + (freq * 1.502f) / currentSampleRate, 1.0);

            const float saw = static_cast<float> (2.0 * testOscPhase1 - 1.0);
            const float sub = (testOscPhase2 < 0.5) ? 0.4f : -0.4f;
            const float noteEnv = static_cast<float> (std::exp (-stepPhase * 2.2));

            float drum = 0.0f;
            if ((stepIndex % 4) == 0)
            {
                const float kickPitch = 45.0f + 120.0f * static_cast<float> (std::exp (-stepPhase * 18.0));
                drum += 0.55f * std::sin (static_cast<float> (stepPhase * kickPitch * 0.45)) * static_cast<float> (std::exp (-stepPhase * 5.0));
            }
            if ((stepIndex % 4) == 2)
            {
                noiseState = noiseState * 1664525u + 1013904223u;
                const float white = static_cast<float> (static_cast<int32_t> (noiseState)) / 2147483648.0f;
                drum += 0.22f * white * static_cast<float> (std::exp (-stepPhase * 9.0));
            }

            const float synthSample = (saw * 0.35f + sub * 0.25f) * noteEnv + drum;
            sL += synthSample;
            sR += synthSample;
        }

        maxInPeak = juce::jmax (maxInPeak, std::abs (sL), std::abs (sR));

        dspEngine.processSample (sL, sR, stepIndex, absoluteStep, stepPhase, stepLengthSamples, sequencerData, p);

        leftChan[i] = sL;
        if (rightChan != nullptr)
            rightChan[i] = sR;

        const float outAbs = juce::jmax (std::abs (sL), std::abs (sR));
        maxOutPeak = juce::jmax (maxOutPeak, outAbs);

        if (++scopeSubsampleCounter >= scopeDecimate)
        {
            scopeSubsampleCounter = 0;
            const int wIdx = scopeWriteIdx.load (std::memory_order_relaxed);
            scopeRing[static_cast<size_t> (wIdx)] = { juce::jlimit (0.0f, 1.2f, outAbs), dspEngine.getLastGateEnvelope() };
            scopeWriteIdx.store ((wIdx + 1) % kScopeSize, std::memory_order_relaxed);
        }
    }

    hostSyncedAtomic.store (usingHostClock, std::memory_order_relaxed);
    transportRunningAtomic.store (anySampleRunning, std::memory_order_relaxed);
    audioTriggeredAtomic.store (anySampleAudioTriggered, std::memory_order_relaxed);

    currentStepAtomic.store (anySampleRunning ? heldStepIndex : 0, std::memory_order_relaxed);
    currentStepPhaseAtomic.store (anySampleRunning ? static_cast<float> (heldStepPhase) : 0.0f, std::memory_order_relaxed);

    const float prevIn  = inputLevelAtomic.load (std::memory_order_relaxed);
    const float prevOut = outputLevelAtomic.load (std::memory_order_relaxed);
    inputLevelAtomic.store (juce::jmax (maxInPeak, prevIn * 0.85f), std::memory_order_relaxed);
    outputLevelAtomic.store (juce::jmax (maxOutPeak, prevOut * 0.85f), std::memory_order_relaxed);
}

bool AntigravityGlitchFXAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* AntigravityGlitchFXAudioProcessor::createEditor()
{
    return new AntigravityGlitchFXAudioProcessorEditor (*this);
}

void AntigravityGlitchFXAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (xml != nullptr)
    {
        xml->setAttribute ("presetName", getCurrentPresetName());
        sequencerData.writeToXml (*xml);
        copyXmlToBinary (*xml, destData);
    }
}

void AntigravityGlitchFXAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr)
    {
        if (xmlState->hasTagName (apvts.state.getType()))
        {
            const auto savedName = xmlState->getStringAttribute ("presetName");
            if (savedName.isNotEmpty())
                setCurrentPresetName (savedName);
            sequencerData.readFromXml (*xmlState);
            xmlState->deleteAllChildElementsWithTagName ("GlitchSequence"); // must not end up in the parameter state
            apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
        }
    }
}

juce::File AntigravityGlitchFXAudioProcessor::getUserPresetsDirectory()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                   .getChildFile ("SonicCrypt")
                   .getChildFile ("GlitchFX")
                   .getChildFile ("Presets");
    if (! dir.exists())
        dir.createDirectory();
    return dir;
}

bool AntigravityGlitchFXAudioProcessor::savePresetToFile (const juce::File& file)
{
    auto targetFile = file;
    if (! targetFile.hasFileExtension (".agfx"))
        targetFile = targetFile.withFileExtension (".agfx");

    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (xml == nullptr)
        return false;

    sequencerData.writeToXml (*xml);
    return xml->writeTo (targetFile);
}

bool AntigravityGlitchFXAudioProcessor::loadPresetFromFile (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    std::unique_ptr<juce::XmlElement> xml (juce::XmlDocument::parse (file));
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return false;

    sequencerData.readFromXml (*xml);
    xml->deleteAllChildElementsWithTagName ("GlitchSequence"); // must not end up in the parameter state
    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    return true;
}

juce::Array<juce::File> AntigravityGlitchFXAudioProcessor::getAvailableUserPresets() const
{
    auto dir = getUserPresetsDirectory();
    auto files = dir.findChildFiles (juce::File::findFiles, false, "*.agfx");
    files.sort();
    return files;
}

void AntigravityGlitchFXAudioProcessor::randomizeLaneParameters (Antigravity::EffectLane lane)
{
    std::mt19937 rng (std::random_device{}());
    auto randFloat = [&] (float lo, float hi)
    {
        return std::uniform_real_distribution<float> (lo, hi) (rng);
    };
    auto randInt = [&] (int lo, int hi)
    {
        return std::uniform_int_distribution<int> (lo, hi) (rng);
    };
    auto setParam = [this] (const juce::String& id, float plainValue)
    {
        if (auto* param = apvts.getParameter (id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
            param->endChangeGesture();
        }
    };

    using L = Antigravity::EffectLane;
    switch (lane)
    {
        case L::Gate:
            setParam ("gateDepth",     randFloat (75.0f, 100.0f));
            setParam ("gateWidth",     randFloat (38.0f, 82.0f));
            setParam ("gateAttack",    randFloat (1.0f, 9.0f));
            setParam ("gateRelease",   randFloat (10.0f, 65.0f));
            setParam ("gateFilterEnv", randFloat (0.0f, 75.0f));
            setParam ("gateStereoPan", randFloat (0.0f, 65.0f));
            break;

        case L::Stutter:
        {
            static constexpr float kStutRamps[] = { 0.0f, 0.0f, 0.0f, -5.0f, 7.0f, 12.0f, -12.0f };
            setParam ("stutterSubdiv",    static_cast<float> (randInt (0, 2))); // 1x, 2x, 4x (musical!)
            setParam ("stutterMix",       randFloat (85.0f, 100.0f));
            setParam ("stutterPitchRamp", kStutRamps[randInt (0, 6)]);
            setParam ("stutterDecay",     randFloat (10.0f, 55.0f));
            setParam ("stutterWindow",    randFloat (6.0f, 18.0f));
            break;
        }

        case L::TapeStop:
            setParam ("tapeDirection", static_cast<float> (randInt (0, 1)));
            setParam ("tapeStopCurve", randFloat (40.0f, 85.0f));
            setParam ("tapeSpeed",     randFloat (0.75f, 1.35f));
            setParam ("tapeMix",       randFloat (90.0f, 100.0f));
            break;

        case L::Reverse:
        {
            static constexpr float kRevSpeeds[] = { 0.5f, 1.0f, 1.0f, 1.0f, 2.0f };
            setParam ("reverseLength",     static_cast<float> (randInt (1, 3)));
            setParam ("reverseMix",        randFloat (80.0f, 100.0f));
            setParam ("reverseSpeed",      kRevSpeeds[randInt (0, 4)]);
            setParam ("reverseFade",       randFloat (10.0f, 28.0f));
            setParam ("reverseStereoSwap", static_cast<float> (randInt (0, 1)));
            break;
        }

        case L::PitchShift:
        {
            static constexpr float kMusicalSemis[] = { -12.0f, -7.0f, -5.0f, 5.0f, 7.0f, 12.0f };
            setParam ("pitchSemitones", kMusicalSemis[randInt (0, 5)]);
            setParam ("pitchFineCents", randFloat (-12.0f, 12.0f));
            setParam ("pitchGrainMs",   randFloat (30.0f, 65.0f));
            setParam ("pitchGlide",     randFloat (-35.0f, 35.0f));
            setParam ("pitchMix",       randFloat (65.0f, 95.0f));
            break;
        }

        case L::RingMod:
        {
            // Musical harmonic frequencies (A1..A4) & moderate mix so it adds metallic shimmer instead of noise!
            static constexpr float kRingFreqs[] = { 55.0f, 110.0f, 165.0f, 220.0f, 330.0f, 440.0f };
            setParam ("ringModWave",   static_cast<float> (randInt (0, 1))); // Sine or Triangle
            setParam ("ringModFreq",   kRingFreqs[randInt (0, 5)]);
            setParam ("ringModSweep",  randFloat (-40.0f, 40.0f));
            setParam ("ringModStereo", randFloat (1.0f, 12.0f));
            setParam ("ringModMix",    randFloat (25.0f, 55.0f));
            break;
        }

        case L::Bitcrush:
            setParam ("crushBits",       randFloat (6.0f, 11.5f)); // Retro sampler crunch, not static!
            setParam ("crushDownsample", randFloat (2.0f, 11.0f));
            setParam ("crushJitter",     randFloat (0.0f, 25.0f));
            setParam ("crushMix",        randFloat (60.0f, 90.0f));
            break;

        case L::Distortion:
            setParam ("distMode",      static_cast<float> (randInt (0, 2))); // Tube, Clip, Wavefolder
            setParam ("distDrive",     randFloat (6.0f, 20.0f));
            setParam ("distStepBoost", randFloat (4.0f, 14.0f));
            setParam ("distAsym",      randFloat (10.0f, 55.0f));
            setParam ("distMix",       randFloat (45.0f, 80.0f));
            break;

        case L::FilterMod:
            setParam ("wobbleFilterType",  static_cast<float> (randInt (0, 1))); // Lowpass or Bandpass
            setParam ("filterWobbleRate",  static_cast<float> (randInt (0, 2)));
            setParam ("filterWobbleShape", static_cast<float> (randInt (0, 2)));
            setParam ("filterWobble",      randFloat (50.0f, 90.0f));
            setParam ("filterReso",        randFloat (0.75f, 2.2f));
            break;

        case L::CombDelay:
            setParam ("combDelayMs",      randFloat (6.0f, 26.0f));
            setParam ("combFeedback",     randFloat (40.0f, 72.0f));
            setParam ("combStereoSpread", randFloat (8.0f, 32.0f));
            setParam ("combDamp",         randFloat (35.0f, 68.0f));
            setParam ("combMix",          randFloat (35.0f, 68.0f));
            break;

        case L::Granular:
        {
            static constexpr float kGranSemis[] = { 0.0f, 0.0f, 7.0f, 12.0f, -12.0f };
            setParam ("granularMode",    static_cast<float> (randInt (0, 3)));
            setParam ("granularDensity", randFloat (12.0f, 36.0f));
            setParam ("granularSizeMs",  randFloat (42.0f, 130.0f));
            setParam ("granularSpray",   randFloat (15.0f, 60.0f));
            setParam ("granularPitchSt", kGranSemis[randInt (0, 4)]);
            setParam ("granularMix",     randFloat (55.0f, 88.0f));
            break;
        }

        case L::FreqShift:
            setParam ("freqShiftHz",       randFloat (-140.0f, 140.0f));
            setParam ("freqShiftStereo",   randFloat (30.0f, 100.0f));
            setParam ("freqShiftFeedback", randFloat (8.0f, 38.0f));
            setParam ("freqShiftSweep",    randFloat (-45.0f, 45.0f));
            setParam ("freqShiftMix",      randFloat (30.0f, 65.0f));
            break;

        default:
            break;
    }
}

void AntigravityGlitchFXAudioProcessor::randomizeAllEffectParameters()
{
    for (int l = 0; l < Antigravity::kNumLanes; ++l)
        randomizeLaneParameters (static_cast<Antigravity::EffectLane> (l));
}

juce::String AntigravityGlitchFXAudioProcessor::generateUniqueRandomPresetName()
{
    static const char* const kPrefixes[] = {
        "Cyber", "Neon", "Hyper", "Quantum", "Acid", "ZeroG", "Vapor", "Pulse",
        "Chrome", "Flux", "Nova", "Astro", "Micro", "Shadow", "Laser", "Prism",
        "Turbo", "Glitch", "Solar", "Vortex", "Kinetic", "Vector", "Sub", "Matrix"
    };
    static const char* const kSuffixes[] = {
        "Gate", "Chop", "Cloud", "Drift", "Wave", "Shift", "Crush", "Groove",
        "Break", "Spark", "Morph", "Grain", "Phase", "Stutter", "Swell", "Rift",
        "Echo", "Pulse", "Burst", "Slice", "Beam", "Grid", "Twist", "Drop"
    };

    std::mt19937 rng (std::random_device{}());
    constexpr int numPre = static_cast<int> (std::size (kPrefixes));
    constexpr int numSuf = static_cast<int> (std::size (kSuffixes));

    const auto pre = kPrefixes[std::uniform_int_distribution<int> (0, numPre - 1) (rng)];
    const auto suf = kSuffixes[std::uniform_int_distribution<int> (0, numSuf - 1) (rng)];
    const int  num = std::uniform_int_distribution<int> (100, 999) (rng);

    const juce::String generated = juce::String (pre) + " " + juce::String (suf) + " #" + juce::String (num);
    setCurrentPresetName (generated);
    return generated;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AntigravityGlitchFXAudioProcessor();
}
