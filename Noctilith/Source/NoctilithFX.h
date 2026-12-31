#pragma once

#include <JuceHeader.h>
#include <array>
#include <cmath>
#include <vector>

namespace Noctilith
{

struct NoctilithFXParams
{
    // Master Macros (modulate underlying modules organically!)
    float macroDarkness  = 0.35f; // 0 = bright/open, 1 = deep dark abyss
    float macroCorrupt   = 0.25f; // 0 = clean eerie, 1 = harsh industrial/dissonant madness
    float macroAbyss     = 0.55f; // 0 = dry, 1 = cavernous endless space

    // 1. Dual / Ghost Formant Filter + Filter FM
    bool  filterOn       = true;
    int   filterMode     = 0;     // 0=Dark LP, 1=Hollow BP, 2=Ghost Formant, 3=Cold HP
    float filterCutoffHz = 2800.0f;
    float filterReso     = 1.1f;
    float filterFmAmt    = 0.0f;  // 0..1 audio-rate metallic Filter-FM
    float filterFmHz     = 110.0f;
    float filterModOct   = 0.0f;  // -3..+3 octaves from Chaos/LFO

    // 2. Waterphone / Bowed-Metal Resonator
    bool  resonatorOn    = false;
    float resonatorHz    = 140.0f; // 45..600 Hz
    float resonatorDecay = 0.78f;  // 0.2..0.95
    float resonatorDiss  = 0.45f;  // 0..1 harmonic -> eerie horror inharmonic ratios
    float resonatorMix   = 0.45f;

    // 3. Inharmonic Dissonance (Hilbert Frequency Shifter)
    bool  dissonanceOn   = false;
    float dissonanceHz   = 14.0f;  // -250..+250 Hz
    float dissonanceMix  = 0.45f;

    // 4. Broken Tape / VHS Decay
    bool  tapeOn         = false;
    float tapeWow        = 0.40f;  // 0..1 pitch instability
    float tapeDegrade    = 0.35f;  // 0..1 warmth / lo-fi grit
    float tapeDropout    = 0.20f;  // 0..1 occasional tape signal dips

    // 5. Industrial Drive / Corruption
    bool  driveOn        = false;
    int   driveMode      = 0;      // 0=Dark Tube, 1=Cold Diode, 2=Fold Chaos, 3=Fuzz Scream
    float driveDb        = 12.0f;
    float driveMix       = 0.65f;

    // 6. Abyss Space (Dark Reverb + Freeze + Selectable Shimmer Interval + Space Rotation + Dark Delay)
    float reverbSize     = 0.86f;
    float reverbDamp     = 0.68f;
    float reverbMix      = 0.48f;
    bool  reverbFreeze   = false;  // Freezes the dark cavern cloud infinitely!
    float subShimmer     = 0.35f;  // 0..1 shimmer blend
    int   shimmerMode    = 0;      // 0=-12 ST Sub, 1=-7 ST, 2=+6 ST Tritone, 3=+7 ST, 4=+12 ST Ghost

    float spaceRotRate   = 0.14f;  // Hz (HG Fortune STS-26 style slow stereo rotation)
    float spaceRotDepth  = 0.30f;

    float delayTimeMs    = 460.0f; // 60..1400 ms
    float delayFeedback  = 0.48f;
    float delayMix       = 0.25f;

    float subBoostDb     = 3.0f;   // 0..12 dB subterranean bass weight
    float masterGainDb   = 0.0f;   // -24..+12 dB
};

struct NoctHilbert
{
    static constexpr float kA[4] = { 0.6923878f, 0.9360654322959f, 0.9882295226860f, 0.9987488452737f };
    static constexpr float kB[4] = { 0.4021921162426f, 0.8561710882420f, 0.9722909545651f, 0.9952884791278f };
    float ax1[4] {}, ax2[4] {}, ay1[4] {}, ay2[4] {};
    float bx1[4] {}, bx2[4] {}, by1[4] {}, by2[4] {};
    float prevA = 0.0f;

    void reset() noexcept
    {
        for (int i = 0; i < 4; ++i)
        {
            ax1[i] = ax2[i] = ay1[i] = ay2[i] = 0.0f;
            bx1[i] = bx2[i] = by1[i] = by2[i] = 0.0f;
        }
        prevA = 0.0f;
    }

    void process (float x, float& outI, float& outQ) noexcept
    {
        float sA = x, sB = x;
        for (int i = 0; i < 4; ++i)
        {
            const float cA = kA[i] * kA[i];
            const float yA = cA * (sA + ay2[i]) - ax2[i];
            ax2[i] = ax1[i]; ax1[i] = sA; ay2[i] = ay1[i]; ay1[i] = yA; sA = yA;

            const float cB = kB[i] * kB[i];
            const float yB = cB * (sB + by2[i]) - bx2[i];
            bx2[i] = bx1[i]; bx1[i] = sB; by2[i] = by1[i]; by1[i] = yB; sB = yB;
        }
        outI = prevA;
        prevA = sA;
        outQ = sB;
    }
};

class NoctilithFXChain
{
public:
    // Surge XT / HIIR 3+3 Polyphase Allpass 2:1 Halfband Downsampler (0.000 dB flat to 19.5 kHz, -75 dB stopband!)
    struct HalfbandDown2
    {
        static constexpr float kEven[3] = { 0.0565134f, 0.3715150f, 0.7453129f };
        static constexpr float kOdd[3]  = { 0.1932325f, 0.5637269f, 0.9032844f };
        float zE[3] {}, zO[3] {};
        void reset() noexcept { for (int i = 0; i < 3; ++i) { zE[i] = 0.0f; zO[i] = 0.0f; } }
        inline float process2 (float x0, float x1) noexcept
        {
            // HIIR polyphase alignment: A_even gets newer sample x1, z^-1 * A_odd gets earlier sample x0!
            float e = x1, o = x0;
            for (int i = 0; i < 3; ++i)
            {
                const float ye = kEven[i] * e + zE[i]; zE[i] = e - kEven[i] * ye; e = ye;
                const float yo = kOdd[i]  * o + zO[i]; zO[i] = o - kOdd[i]  * yo; o = yo;
            }
            return 0.5f * (e + o);
        }
    };

    // Surge XT Pre-EQ Biquad Peaking Filter (pushes upper-mids into saturation for open dark-gothic bite!)
    struct PeakBiquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;
        void reset() noexcept { z1 = z2 = 0.0f; }
        void setPeak (double sr, float freqHz, float q, float gainDb) noexcept
        {
            const float A = std::pow (10.0f, gainDb / 40.0f);
            const float w0 = juce::MathConstants<float>::twoPi * juce::jlimit (40.0f, static_cast<float> (sr * 0.42), freqHz) / static_cast<float> (sr);
            const float sn = std::sin (w0), cs = std::cos (w0);
            const float alpha = sn / (2.0f * q);
            const float invA0 = 1.0f / (1.0f + alpha / A);
            b0 = (1.0f + alpha * A) * invA0;
            b1 = (-2.0f * cs) * invA0;
            b2 = (1.0f - alpha * A) * invA0;
            a1 = (-2.0f * cs) * invA0;
            a2 = (1.0f - alpha / A) * invA0;
        }
        inline float process (float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };

    void prepare (double sr, int maxBlockSize)
    {
        sampleRate = (sr > 1000.0) ? sr : 44100.0;

        juce::dsp::ProcessSpec spec;
        spec.sampleRate = sampleRate;
        spec.maximumBlockSize = static_cast<juce::uint32> (juce::jmax (64, maxBlockSize));
        spec.numChannels = 2;

        mainFilter.prepare (spec);
        formantFilterA.prepare (spec);
        formantFilterB.prepare (spec);
        formantFilterA.setType (juce::dsp::StateVariableTPTFilterType::bandpass);
        formantFilterB.setType (juce::dsp::StateVariableTPTFilterType::bandpass);

        reverb.prepare (spec);
        reverb.reset();
        reverbSendBuf.setSize (2, static_cast<int> (spec.maximumBlockSize));

        // Resonator comb buffers (up to 60 ms each)
        resBufSize = juce::jmax (256, static_cast<int> (sampleRate * 0.065));
        for (auto& b : resBuf)
            b.assign (static_cast<size_t> (resBufSize), 0.0f);
        resWritePos.fill (0);
        resDamp.fill (0.0f);

        // Tape wow/flutter buffer (60 ms)
        tapeBufSize = juce::jmax (256, static_cast<int> (sampleRate * 0.06));
        tapeBufL.assign (static_cast<size_t> (tapeBufSize), 0.0f);
        tapeBufR.assign (static_cast<size_t> (tapeBufSize), 0.0f);
        tapeWritePos = 0;

        // Sub-shimmer pitch-down (-12 ST) buffer (200 ms)
        shimBufSize = juce::jmax (512, static_cast<int> (sampleRate * 0.20));
        shimBufL.assign (static_cast<size_t> (shimBufSize), 0.0f);
        shimBufR.assign (static_cast<size_t> (shimBufSize), 0.0f);
        shimWritePos = 0;
        shimPhase = 0.0;

        // Dark Ping-Pong Delay buffer (1.6 seconds)
        delayBufSize = juce::jmax (1024, static_cast<int> (sampleRate * 1.65));
        delayBufL.assign (static_cast<size_t> (delayBufSize), 0.0f);
        delayBufR.assign (static_cast<size_t> (delayBufSize), 0.0f);
        delayWritePos = 0;
        delayDampL = delayDampR = 0.0f;

        subShelfL = subShelfR = 0.0f;
        limiterEnv = 0.0f;
        fmPhase = 0.0;
        dissPhaseL = dissPhaseR = 0.0;
        tapeLfo1 = tapeLfo2 = 0.0;
        tapeDropEnv = 1.0f;
        tapeDropTarget = 1.0f;
        tapeDropHold = 0;
        tapeDropWait = 1.0;
        driveDcX1L = driveDcY1L = driveDcX1R = driveDcY1R = 0.0f;
        rotPhase = 0.0;
        hilbertL.reset();
        hilbertR.reset();
        preEqL.setPeak (sampleRate, 2800.0f, 0.85f, 3.5f); preEqL.reset();
        preEqR.setPeak (sampleRate, 2800.0f, 0.85f, 3.5f); preEqR.reset();
        hb1L.reset(); hb2L.reset(); hb1R.reset(); hb2R.reset();
        distFbL = distFbR = 0.0f;
        rng = 0xCAFEBABEu;
        rampReady = false; // take over the first values directly
        delayRunning = reverbRunning = false;
    }

    void reset()
    {
        mainFilter.reset();
        formantFilterA.reset();
        formantFilterB.reset();
        reverb.reset();
        for (auto& b : resBuf) std::fill (b.begin(), b.end(), 0.0f);
        std::fill (tapeBufL.begin(), tapeBufL.end(), 0.0f);
        std::fill (tapeBufR.begin(), tapeBufR.end(), 0.0f);
        std::fill (shimBufL.begin(), shimBufL.end(), 0.0f);
        std::fill (shimBufR.begin(), shimBufR.end(), 0.0f);
        std::fill (delayBufL.begin(), delayBufL.end(), 0.0f);
        std::fill (delayBufR.begin(), delayBufR.end(), 0.0f);
        hilbertL.reset();
        hilbertR.reset();
        preEqL.reset(); preEqR.reset();
        hb1L.reset(); hb2L.reset(); hb1R.reset(); hb2R.reset();
        distFbL = distFbR = 0.0f;
        driveDcX1L = driveDcY1L = driveDcX1R = driveDcY1R = 0.0f;
        limiterEnv = 0.0f;
    }

    void processBlock (juce::AudioBuffer<float>& buffer, const NoctilithFXParams& p) noexcept
    {
        const int numSamples = buffer.getNumSamples();
        float* left  = buffer.getWritePointer (0);
        float* right = (buffer.getNumChannels() > 1) ? buffer.getWritePointer (1) : left;

        // Effective macro-influenced parameters
        const float darkFactor = juce::jlimit (0.0f, 1.0f, p.macroDarkness);
        const float corrupt    = juce::jlimit (0.0f, 1.0f, p.macroCorrupt);
        const float abyss      = juce::jlimit (0.0f, 1.0f, p.macroAbyss);

        // Configure dark reverb parameters once per block
        juce::dsp::Reverb::Parameters rp;
        rp.roomSize   = juce::jlimit (0.15f, 0.98f, p.reverbSize * (0.65f + 0.35f * abyss));
        rp.damping    = juce::jlimit (0.15f, 0.95f, p.reverbDamp * (0.6f + 0.4f * darkFactor));
        rp.width      = 1.0f;
        rp.freezeMode = p.reverbFreeze ? 1.0f : 0.0f;
        rp.wetLevel   = 1.0f;
        rp.dryLevel   = 0.0f;
        reverb.setParameters (rp);

        // Temporary buffer for reverb send (dry + Sub-Shimmer -12 ST!)
        reverbSendBuf.setSize (2, numSamples, false, false, true);
        float* revL = reverbSendBuf.getWritePointer (0);
        float* revR = reverbSendBuf.getWritePointer (1);

        const float subGain = juce::Decibels::decibelsToGain (p.subBoostDb) - 1.0f;
        const float subAlpha = std::exp (-2.0f * juce::MathConstants<float>::pi * 75.0f / static_cast<float> (sampleRate));
        const float outGain = juce::Decibels::decibelsToGain (p.masterGainDb);
        // Linear ramps over the block: one value per block makes audible steps, more so with large buffers
        const float invN = 1.0f / static_cast<float> (juce::jmax (1, numSamples));
        const float cutT = std::log2 (juce::jmax (1.0f, p.filterCutoffHz)) - darkFactor * 3.8f + p.filterModOct;
        if (! rampReady) { rampCutOct = cutT; rampOutGain = outGain; rampReady = true; }
        const float cutStep  = (cutT - rampCutOct) * invN;
        const float gainStep = (outGain - rampOutGain) * invN;

        const float dropFade = 1.0f - std::exp (-1.0f / static_cast<float> (sampleRate * 0.006)); // 6 ms dropout fades
        const float driveDcR = 1.0f - juce::MathConstants<float>::twoPi * 10.0f / static_cast<float> (sampleRate); // 10 Hz

        for (int i = 0; i < numSamples; ++i)
        {
            float sL = left[i];
            float sR = right[i];

            // --- 1. Dual / Ghost Formant Filter + Filter-FM ---
            if (p.filterOn)
            {
                // Macro DARKNESS pulls cutoff downwards smoothly
                double baseCut = std::pow (2.0, static_cast<double> (rampCutOct + cutStep * static_cast<float> (i + 1)));

                // Audio-rate Filter FM (HG Fortune STS-26 metallic grit!)
                const float effFm = juce::jlimit (0.0f, 1.0f, p.filterFmAmt + corrupt * 0.22f);
                if (effFm > 0.01f)
                {
                    fmPhase = std::fmod (fmPhase + static_cast<double> (p.filterFmHz) / sampleRate, 1.0);
                    const double fmOsc = std::sin (fmPhase * juce::MathConstants<double>::twoPi);
                    baseCut *= std::pow (2.0, fmOsc * static_cast<double> (effFm) * 2.2);
                }

                const float cut = juce::jlimit (45.0f, static_cast<float> (sampleRate * 0.44), static_cast<float> (baseCut));
                const float q   = juce::jlimit (0.5f, 4.5f, p.filterReso + corrupt * 0.5f);

                if (p.filterMode == 2) // Ghost Formant Filter (OO -> AA -> EE eerie choir cavities!)
                {
                    const float normMorph = juce::jlimit (0.0f, 1.0f, std::log2 (cut / 180.0f) / 6.0f);
                    const float f1 = 280.0f + normMorph * 520.0f;
                    const float f2 = 750.0f + normMorph * 1650.0f;
                    formantFilterA.setCutoffFrequency (juce::jlimit (120.0f, 2000.0f, f1));
                    formantFilterA.setResonance (2.0f + q * 0.35f);
                    formantFilterB.setCutoffFrequency (juce::jlimit (400.0f, 4500.0f, f2));
                    formantFilterB.setResonance (2.1f + q * 0.35f);

                    const float faL = formantFilterA.processSample (0, sL);
                    const float fbL = formantFilterB.processSample (0, sL);
                    const float faR = formantFilterA.processSample (1, sR);
                    const float fbR = formantFilterB.processSample (1, sR);
                    sL = sL * 0.20f + (faL * 0.42f + fbL * 0.32f);
                    sR = sR * 0.20f + (faR * 0.42f + fbR * 0.32f);
                }
                else
                {
                    if (p.filterMode == 1)
                        mainFilter.setType (juce::dsp::StateVariableTPTFilterType::bandpass);
                    else if (p.filterMode == 3)
                        mainFilter.setType (juce::dsp::StateVariableTPTFilterType::highpass);
                    else
                        mainFilter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);

                    mainFilter.setCutoffFrequency (cut);
                    mainFilter.setResonance (q);
                    sL = mainFilter.processSample (0, sL);
                    sR = mainFilter.processSample (1, sR);
                }
            }

            // --- 2. Waterphone / Bowed-Metal Resonator (4 Inharmonic Strings) ---
            if (p.resonatorOn && p.resonatorMix > 0.001f)
            {
                static constexpr float kHarmRatios[4] = { 1.0f, 1.5f, 2.0f, 3.0f };
                static constexpr float kHorrorRatios[4] = { 1.0f, 1.4142f, 2.137f, 2.891f }; // Tritone & metallic clang!

                const float monoIn = 0.5f * (sL + sR);
                float resSumL = 0.0f, resSumR = 0.0f;

                for (int r = 0; r < 4; ++r)
                {
                    const float ratio = kHarmRatios[r] * (1.0f - p.resonatorDiss) + kHorrorRatios[r] * p.resonatorDiss;
                    const float freq  = juce::jlimit (40.0f, 2200.0f, p.resonatorHz * ratio);
                    const int dLen    = juce::jlimit (12, resBufSize - 2, static_cast<int> (sampleRate / freq));
                    auto& buf = resBuf[static_cast<size_t> (r)];
                    int wPos  = resWritePos[static_cast<size_t> (r)];
                    const int rPos = (wPos - dLen + resBufSize) % resBufSize;

                    float d = buf[static_cast<size_t> (rPos)];
                    resDamp[static_cast<size_t> (r)] = d * 0.62f + resDamp[static_cast<size_t> (r)] * 0.38f;
                    d = resDamp[static_cast<size_t> (r)];

                    buf[static_cast<size_t> (wPos)] = std::tanh (monoIn * 0.35f + d * juce::jlimit (0.1f, 0.94f, p.resonatorDecay));
                    resWritePos[static_cast<size_t> (r)] = (wPos + 1) % resBufSize;

                    if (r % 2 == 0) { resSumL += d * 0.55f; resSumR += d * 0.25f; }
                    else            { resSumL += d * 0.25f; resSumR += d * 0.55f; }
                }

                const float rMix = juce::jlimit (0.0f, 1.0f, p.resonatorMix);
                sL = sL * (1.0f - rMix * 0.40f) + resSumL * rMix * 0.55f;
                sR = sR * (1.0f - rMix * 0.40f) + resSumR * rMix * 0.55f;
            }

            // --- 3. Inharmonic Dissonance (Hilbert Frequency Shifter) ---
            if (p.dissonanceOn && p.dissonanceMix > 0.001f)
            {
                const double shiftHz = static_cast<double> (p.dissonanceHz) * (1.0 + static_cast<double> (corrupt) * 0.8);
                dissPhaseL = std::fmod (dissPhaseL + shiftHz / sampleRate, 1.0);
                if (dissPhaseL < 0.0) dissPhaseL += 1.0;
                dissPhaseR = std::fmod (dissPhaseR - shiftHz * 0.85 / sampleRate, 1.0);
                if (dissPhaseR < 0.0) dissPhaseR += 1.0;

                float iL = 0.0f, qL = 0.0f, iR = 0.0f, qR = 0.0f;
                hilbertL.process (sL, iL, qL);
                hilbertR.process (sR, iR, qR);

                const float dL = iL * static_cast<float> (std::cos (dissPhaseL * juce::MathConstants<double>::twoPi))
                               + qL * static_cast<float> (std::sin (dissPhaseL * juce::MathConstants<double>::twoPi));
                const float dR = iR * static_cast<float> (std::cos (dissPhaseR * juce::MathConstants<double>::twoPi))
                               + qR * static_cast<float> (std::sin (dissPhaseR * juce::MathConstants<double>::twoPi));

                const float dm = juce::jlimit (0.0f, 1.0f, p.dissonanceMix);
                sL = sL * (1.0f - dm) + dL * dm;
                sR = sR * (1.0f - dm) + dR * dm;
            }

            // --- 4. Broken Tape / VHS Decay (Wow, Flutter & Dropouts) ---
            if (p.tapeOn)
            {
                tapeBufL[static_cast<size_t> (tapeWritePos)] = sL;
                tapeBufR[static_cast<size_t> (tapeWritePos)] = sR;

                tapeLfo1 = std::fmod (tapeLfo1 + 0.65 / sampleRate, 1.0);
                tapeLfo2 = std::fmod (tapeLfo2 + 4.30 / sampleRate, 1.0);
                const float wow = static_cast<float> (std::sin (tapeLfo1 * juce::MathConstants<double>::twoPi) * 0.7
                                                    + std::sin (tapeLfo2 * juce::MathConstants<double>::twoPi) * 0.3);
                const float effWow = juce::jlimit (0.0f, 1.0f, p.tapeWow + corrupt * 0.25f);
                const double delaySmp = 120.0 + (1.0 + wow) * static_cast<double> (effWow) * (sampleRate * 0.008);

                const auto readTape = [&] (const std::vector<float>& buf, double dSmp)
                {
                    double rpIdx = static_cast<double> (tapeWritePos) - dSmp;
                    while (rpIdx < 0.0) rpIdx += static_cast<double> (tapeBufSize);
                    const int i0 = static_cast<int> (rpIdx) % tapeBufSize;
                    const int i1 = (i0 + 1) % tapeBufSize;
                    const float fr = static_cast<float> (rpIdx - std::floor (rpIdx));
                    return buf[static_cast<size_t> (i0)] + fr * (buf[static_cast<size_t> (i1)] - buf[static_cast<size_t> (i0)]);
                };

                sL = readTape (tapeBufL, delaySmp);
                sR = readTape (tapeBufR, delaySmp * 1.06);
                tapeWritePos = (tapeWritePos + 1) % tapeBufSize;

                // Random tape dropouts
                if (p.tapeDropout > 0.01f)
                {
                    if (tapeDropHold > 0)
                    {
                        if (--tapeDropHold == 0)
                            tapeDropTarget = 1.0f;
                    }
                    else
                    {
                        // On average one dropout every 0.5 s at 100 %, 2.5 s at 20 %
                        tapeDropWait -= static_cast<double> (p.tapeDropout) / (0.5 * sampleRate);
                        if (tapeDropWait <= 0.0)
                        {
                            tapeDropWait   = 0.3 + 1.4 * static_cast<double> (nextRand01());
                            tapeDropHold   = juce::jmax (1, static_cast<int> (sampleRate * (0.025 + 0.095 * static_cast<double> (nextRand01()))));
                            tapeDropTarget = 0.15f + 0.45f * nextRand01();
                        }
                    }
                    tapeDropEnv += (tapeDropTarget - tapeDropEnv) * dropFade;
                    sL *= tapeDropEnv;
                    sR *= tapeDropEnv;
                }

                // Warm VHS saturation & subtle dust (clean, non-harsh)
                if (p.tapeDegrade > 0.01f)
                {
                    const float deg = p.tapeDegrade;
                    const float drv = 1.0f + deg * 0.95f;
                    sL = std::tanh (sL * drv) / drv + (nextRand01() - 0.5f) * deg * 0.008f;
                    sR = std::tanh (sR * drv) / drv + (nextRand01() - 0.5f) * deg * 0.008f;
                }
            }

            // --- 5. Surge XT Pre-EQ -> 4x OS Zero-Order-Hold Industrial Drive -> Polyphase Halfband Downsample ---
            const float effDriveDb = p.driveOn
                ? (p.driveDb + corrupt * 6.0f)
                : ((corrupt > 0.75f) ? (corrupt - 0.75f) * 24.0f : 0.0f);
            if ((p.driveOn || corrupt > 0.75f) && effDriveDb > 0.5f)
            {
                const float g = juce::Decibels::decibelsToGain (effDriveDb);
                const float comp = 1.0f / std::pow (g, 0.62f);
                const float inL = preEqL.process (sL);
                const float inR = preEqR.process (sR);
                float osL[4], osR[4];
                for (int s = 0; s < 4; ++s)
                {
                    distFbL = applyDrive ((inL + 0.05f * distFbL) * g, p.driveMode) * comp;
                    distFbR = applyDrive ((inR + 0.05f * distFbR) * g, p.driveMode) * comp;
                    osL[s] = distFbL;
                    osR[s] = distFbR;
                }
                float dL = hb2L.process2 (hb1L.process2 (osL[0], osL[1]), hb1L.process2 (osL[2], osL[3]));
                float dR = hb2R.process2 (hb1R.process2 (osR[0], osR[1]), hb1R.process2 (osR[2], osR[3]));
                if (p.driveMode == 3) // Fuzz Scream rectifies: remove the DC it creates
                {
                    driveDcY1L = dL - driveDcX1L + driveDcR * driveDcY1L;
                    driveDcX1L = dL;
                    dL = driveDcY1L;
                    driveDcY1R = dR - driveDcX1R + driveDcR * driveDcY1R;
                    driveDcX1R = dR;
                    dR = driveDcY1R;
                }
                const float dMix = p.driveOn ? juce::jlimit (0.0f, 1.0f, p.driveMix) : juce::jlimit (0.0f, 0.65f, (corrupt - 0.75f) * 2.2f);
                sL = sL * (1.0f - dMix) + dL * dMix;
                sR = sR * (1.0f - dMix) + dR * dMix;
            }

            // --- 6. HG Fortune Space Rotation (Slow Psychoacoustic Stereo Rotation) ---
            if (p.spaceRotDepth > 0.01f)
            {
                rotPhase = std::fmod (rotPhase + static_cast<double> (p.spaceRotRate) / sampleRate, 1.0);
                const float angle = static_cast<float> (std::sin (rotPhase * juce::MathConstants<double>::twoPi)) * p.spaceRotDepth * 0.72f;
                const float c = std::cos (angle);
                const float s = std::sin (angle);
                const float rL = sL * c - sR * s;
                const float rR = sL * s + sR * c;
                sL = rL;
                sR = rR;
            }

            // --- 7. Dark Ping-Pong Delay ---
            if (delayBufSize > 64 && p.delayMix > 0.001f)
            {
                delayRunning = true;
                const int dSmpL = juce::jlimit (64, delayBufSize - 2, static_cast<int> (p.delayTimeMs * 0.001 * sampleRate));
                const int dSmpR = juce::jlimit (64, delayBufSize - 2, static_cast<int> (dSmpL * 0.75));
                const int rL = (delayWritePos - dSmpL + delayBufSize) % delayBufSize;
                const int rR = (delayWritePos - dSmpR + delayBufSize) % delayBufSize;

                delayDampL = delayBufL[static_cast<size_t> (rL)] * 0.45f + delayDampL * 0.55f;
                delayDampR = delayBufR[static_cast<size_t> (rR)] * 0.45f + delayDampR * 0.55f;

                const float fb = juce::jlimit (0.0f, 0.86f, p.delayFeedback);
                delayBufL[static_cast<size_t> (delayWritePos)] = std::tanh (sL + delayDampR * fb);
                delayBufR[static_cast<size_t> (delayWritePos)] = std::tanh (sR + delayDampL * fb);
                delayWritePos = (delayWritePos + 1) % delayBufSize;

                const float dm = juce::jlimit (0.0f, 1.0f, p.delayMix) * (0.4f + 0.6f * abyss);
                sL += delayDampL * dm * 0.52f;
                sR += delayDampR * dm * 0.52f;
            }

            else if (delayRunning) // otherwise the old echoes are heard when the mix is turned up again
            {
                std::fill (delayBufL.begin(), delayBufL.end(), 0.0f);
                std::fill (delayBufR.begin(), delayBufR.end(), 0.0f);
                delayDampL = delayDampR = 0.0f;
                delayRunning = false;
            }

            // --- 8. Prepare Selectable Shimmer Pitch-Shift Send for Abyss Reverb ---
            shimBufL[static_cast<size_t> (shimWritePos)] = sL;
            shimBufR[static_cast<size_t> (shimWritePos)] = sR;

            float subOctL = 0.0f, subOctR = 0.0f;
            if (p.subShimmer > 0.01f && shimBufSize > 128)
            {
                static constexpr double kShimSemis[5] = { -12.0, -7.0, 6.0, 7.0, 12.0 };
                const double ratio = std::pow (2.0, kShimSemis[juce::jlimit (0, 4, p.shimmerMode)] / 12.0);
                const double grainSmp = sampleRate * 0.068;
                shimPhase = std::fmod (shimPhase + (1.0 - ratio) / grainSmp, 1.0);
                if (shimPhase < 0.0) shimPhase += 1.0;

                const double phA = shimPhase;
                const double phB = std::fmod (shimPhase + 0.5, 1.0);
                const float wA = static_cast<float> (0.5 * (1.0 - std::cos (juce::MathConstants<double>::twoPi * phA)));
                const float wB = static_cast<float> (0.5 * (1.0 - std::cos (juce::MathConstants<double>::twoPi * phB)));

                auto readShim = [&] (const std::vector<float>& b, double delay)
                {
                    double idx = static_cast<double> (shimWritePos) - delay - 2.0;
                    while (idx < 0.0) idx += static_cast<double> (shimBufSize);
                    const int i0 = static_cast<int> (idx) % shimBufSize;
                    const int i1 = (i0 + 1) % shimBufSize;
                    const float f = static_cast<float> (idx - std::floor (idx));
                    return b[static_cast<size_t> (i0)] + f * (b[static_cast<size_t> (i1)] - b[static_cast<size_t> (i0)]);
                };

                subOctL = readShim (shimBufL, phA * grainSmp) * wA + readShim (shimBufL, phB * grainSmp) * wB;
                subOctR = readShim (shimBufR, phA * grainSmp) * wA + readShim (shimBufR, phB * grainSmp) * wB;
            }
            shimWritePos = (shimWritePos + 1) % shimBufSize;

            const float shAmt = juce::jlimit (0.0f, 1.0f, p.subShimmer);
            revL[i] = p.reverbFreeze ? 0.0f : (sL * 0.68f + subOctL * shAmt * 0.48f);
            revR[i] = p.reverbFreeze ? 0.0f : (sR * 0.68f + subOctR * shAmt * 0.48f);

            left[i]  = sL;
            if (right != left)
                right[i] = sR;
        }

        // Process Dark Abyss Cavern Reverb block
        const float effRevMix = juce::jlimit (0.0f, 0.92f, p.reverbMix * (0.25f + 0.95f * abyss));
        if (effRevMix > 0.002f)
        {
            juce::dsp::AudioBlock<float> revBlock (reverbSendBuf);
            juce::dsp::ProcessContextReplacing<float> revCtx (revBlock);
            reverb.process (revCtx);
            reverbRunning = true;
        }
        else if (reverbRunning)
        {
            reverb.reset(); // same for the reverb tail
            reverbRunning = false;
        }
        rampCutOct = cutT;

        // Mix Reverb + Sub-Bass Enhancer + Transparent Envelope-Following Master Limiter
        const float limAttack  = std::exp (-1.0f / static_cast<float> (sampleRate * 0.0006));
        const float limRelease = std::exp (-1.0f / static_cast<float> (sampleRate * 0.140));
        constexpr float kLimCeiling = 0.93f;

        for (int i = 0; i < numSamples; ++i)
        {
            float sL = left[i]  * (1.0f - effRevMix * 0.24f) + revL[i] * effRevMix * 0.86f;
            float sR = right[i] * (1.0f - effRevMix * 0.24f) + revR[i] * effRevMix * 0.86f;

            if (subGain > 0.01f)
            {
                subShelfL = subAlpha * subShelfL + (1.0f - subAlpha) * sL;
                subShelfR = subAlpha * subShelfR + (1.0f - subAlpha) * sR;
                sL += subShelfL * subGain * 0.26f;
                sR += subShelfR * subGain * 0.26f;
            }

            rampOutGain += gainStep;
            sL *= rampOutGain;
            sR *= rampOutGain;

            const float peak = juce::jmax (std::abs (sL), std::abs (sR));
            if (peak > limiterEnv)
                limiterEnv = limAttack * limiterEnv + (1.0f - limAttack) * peak;
            else
                limiterEnv = limRelease * limiterEnv + (1.0f - limRelease) * peak;

            const float limGain = (limiterEnv > kLimCeiling) ? (kLimCeiling / limiterEnv) : 1.0f;
            left[i] = softLimit (sL * limGain);
            if (right != left)
                right[i] = softLimit (sR * limGain);
        }
    }

private:
    static float applyDrive (float x, int mode) noexcept
    {
        switch (mode)
        {
            case 1: return juce::jlimit (-0.88f, 0.88f, x * 1.25f);
            case 2: return std::tanh (std::sin (x * 1.4f) * 1.3f);
            case 3: return std::tanh ((std::abs (x) * 1.3f - 0.3f * x) * 1.4f);
            default: return std::tanh (x);
        }
    }

    static float softLimit (float x) noexcept
    {
        const float ax = std::abs (x);
        if (ax <= 0.90f) return x;
        const float lim = 0.90f + 0.10f * std::tanh ((ax - 0.90f) / 0.10f);
        return (x >= 0.0f) ? lim : -lim;
    }

    float nextRand01() noexcept
    {
        rng = rng * 1664525u + 1013904223u;
        return static_cast<float> ((rng >> 8) & 0xFFFFu) / 65535.0f;
    }

    double sampleRate = 44100.0;
    juce::dsp::StateVariableTPTFilter<float> mainFilter;
    juce::dsp::StateVariableTPTFilter<float> formantFilterA, formantFilterB;
    juce::dsp::Reverb reverb;
    juce::AudioBuffer<float> reverbSendBuf;

    int resBufSize = 0;
    std::array<std::vector<float>, 4> resBuf;
    std::array<int, 4> resWritePos {};
    std::array<float, 4> resDamp {};

    int tapeBufSize = 0;
    std::vector<float> tapeBufL, tapeBufR;
    int tapeWritePos = 0;
    double tapeLfo1 = 0.0, tapeLfo2 = 0.0;
    float tapeDropEnv = 1.0f;
    float tapeDropTarget = 1.0f;
    int tapeDropHold = 0;
    double tapeDropWait = 1.0;

    int shimBufSize = 0;
    std::vector<float> shimBufL, shimBufR;
    int shimWritePos = 0;
    double shimPhase = 0.0;

    int delayBufSize = 0;
    std::vector<float> delayBufL, delayBufR;
    int delayWritePos = 0;
    float delayDampL = 0.0f, delayDampR = 0.0f;

    NoctHilbert hilbertL, hilbertR;
    double fmPhase = 0.0;
    double dissPhaseL = 0.0, dissPhaseR = 0.0;
    double rotPhase = 0.0;
    float subShelfL = 0.0f, subShelfR = 0.0f;
    float limiterEnv = 0.0f;
    float distFbL = 0.0f, distFbR = 0.0f;
    float driveDcX1L = 0.0f, driveDcY1L = 0.0f, driveDcX1R = 0.0f, driveDcY1R = 0.0f;
    PeakBiquad preEqL, preEqR;
    HalfbandDown2 hb1L, hb2L, hb1R, hb2R;
    uint32_t rng = 12345u;
    float rampCutOct = 0.0f, rampOutGain = 1.0f;
    bool rampReady = false;
    bool delayRunning = false, reverbRunning = false;
};

} // namespace Noctilith
