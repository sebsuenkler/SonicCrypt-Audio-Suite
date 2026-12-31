#pragma once

#include <JuceHeader.h>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace HellgateVox
{

struct VoxParams
{
    // 1. Pre-Stage (Whisper-to-Scream Foundation)
    float inputDb      = 6.0f;
    float gateThresh   = -55.0f;
    float hpfHz        = 110.0f;
    float biteDb       = 6.0f;    // 2.2 kHz harsh presence boost
    float smashComp    = 0.65f;   // Heavy aggrotech vocal smash compressor

    // 2. 16-Band Cyber Vocoder & Ring Mod
    float vocoderMix   = 0.0f;
    int   vocCarrier   = 0;       // 0:Hypersaw, 1:Pulse, 2:Harsh Noise+Saw
    float vocPitchMidi = 45.0f;   // A2 default (or MIDI note overrides!)
    float ringModHz    = 140.0f;
    float ringModMix   = 0.0f;

    // 3. Demon Pitch-Shifter & Stereo Doubler
    float pitchSemi    = -12.0f;  // -12..+12 semitones
    float pitchMix     = 0.35f;
    float doublerMix   = 0.45f;   // Chaotic micro-detuned stereo spread

    // 4. Cascaded Aggro Distortion
    float tubeDriveDb  = 14.0f;
    int   harshMode    = 0;       // 0:Hard Clip, 1:Wavefolder, 2:Rectifier
    float harshAmt     = 0.55f;
    float bitcrushAmt  = 0.15f;
    float postToneHz   = 7500.0f;

    // 5. Space & Output
    float slapMs       = 95.0f;
    float slapFb       = 0.32f;
    float slapMix      = 0.22f;
    float revSize      = 0.58f;
    float revMix       = 0.20f;
    float dryWet       = 1.0f;
    float outDb        = 0.0f;
};

//==============================================================================
// Simple 2-pole SVF Bandpass for 16-Band Vocoder
//==============================================================================
struct BandpassSVF
{
    float ic1 = 0.0f, ic2 = 0.0f;
    float g = 0.1f, k = 0.25f, a1 = 0.5f, a2 = 0.1f, a3 = 0.01f;

    void setFreqQ (double sr, float hz, float q) noexcept
    {
        const float fc = juce::jlimit (60.0f, static_cast<float> (sr * 0.42), hz);
        g = std::tan (juce::MathConstants<float>::pi * fc / static_cast<float> (sr));
        k = 1.0f / juce::jmax (0.5f, q);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    void reset() noexcept { ic1 = ic2 = 0.0f; }

    float processBP (float x) noexcept
    {
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        return v1;
    }
};

//==============================================================================
// Real-Time Dual-Window Delay Pitch Shifter (Zero-Latency Demon Sub-Octave!)
//==============================================================================
class DemonPitchShifter
{
public:
    void prepare (double sr)
    {
        sampleRate = (sr > 1000.0) ? sr : 44100.0;
        buf.assign (8192, 0.0f);
        wPos = 0; ph = 0.0;
    }

    float processSample (float in, float semitones) noexcept
    {
        buf[static_cast<size_t> (wPos)] = in;
        const double ratio = std::pow (2.0, static_cast<double> (semitones) / 12.0);
        const double winSmp = juce::jlimit (512.0, 7400.0, sampleRate * 0.038);
        const double inc = (1.0 - ratio) / winSmp;
        ph += inc;
        if (ph >= 1.0) ph -= 1.0;
        if (ph <  0.0) ph += 1.0;

        auto readTap = [&] (double p) -> float
        {
            const double dly = p * winSmp + 4.0;
            double rPos = static_cast<double> (wPos) - dly;
            while (rPos < 0.0) rPos += 8192.0;
            const int i0 = static_cast<int> (rPos) & 8191;
            const int i1 = (i0 + 1) & 8191;
            const float fr = static_cast<float> (rPos - std::floor (rPos));
            const float tri = 1.0f - std::abs (2.0f * static_cast<float> (p) - 1.0f);
            return (buf[static_cast<size_t> (i0)] + fr * (buf[static_cast<size_t> (i1)] - buf[static_cast<size_t> (i0)])) * tri;
        };

        double ph2 = ph + 0.5; if (ph2 >= 1.0) ph2 -= 1.0;
        const float out = readTap (ph) + readTap (ph2);
        wPos = (wPos + 1) & 8191;
        return out;
    }

private:
    double sampleRate = 44100.0;
    std::vector<float> buf;
    int wPos = 0;
    double ph = 0.0;
};

//==============================================================================
// Complete Aggrotech Vocal FX & 16-Band Vocoder Engine
//==============================================================================
class HellgateVoxEngine
{
public:
    static constexpr int kVocBands = 16;

    void prepare (double sr, int maxBlock)
    {
        sampleRate = (sr > 1000.0) ? sr : 44100.0;
        static constexpr float kBandHz[kVocBands] = {
            130, 185, 255, 350, 480, 650, 880, 1180,
            1580, 2100, 2780, 3680, 4850, 6400, 8400, 11000
        };
        for (int b = 0; b < kVocBands; ++b)
        {
            anaBP[static_cast<size_t> (b)].setFreqQ (sampleRate, kBandHz[b], 4.2f);
            synBP[static_cast<size_t> (b)].setFreqQ (sampleRate, kBandHz[b], 4.2f);
            bandEnv[static_cast<size_t> (b)] = 0.0f;
        }
        biteBP.setFreqQ (sampleRate, 2250.0f, 1.35f);
        pitchShifter.prepare (sampleRate);
        dblBufL.assign (8192, 0.0f); dblBufR.assign (8192, 0.0f);
        dlyL.assign (static_cast<size_t> (sampleRate * 1.5) + 64, 0.0f);
        dlyR.assign (static_cast<size_t> (sampleRate * 1.5) + 64, 0.0f);
        const size_t blk = static_cast<size_t> (juce::jmax (2048, maxBlock));
        dryBufL.assign (blk, 0.0f); dryBufR.assign (blk, 0.0f);
        revTmpL.assign (blk, 0.0f); revTmpR.assign (blk, 0.0f);
        dblW = dlyW = 0;
        dblPh = ringPh = carPh1 = carPh2 = carPh3 = 0.0;
        hpfL = hpfR = lpfL = lpfR = gateEnv = compEnv = srrL = srrR = srrCnt = limEnv = 0.0f;
        dcL = dcR = 0.0f;
        reverb.prepare (sampleRate);

        // Per-sample coefficients, voiced at 44.1 kHz and time-scaled for every other sample rate
        const double rs = 44100.0 / sampleRate;
        auto atk = [rs] (double c) { return static_cast<float> (1.0 - std::pow (1.0 - c, rs)); };
        auto rel = [rs] (double c) { return static_cast<float> (std::pow (c, rs)); };
        gateAtk = atk (0.04); gateRel = rel (0.996);
        compAtk = atk (0.06); compRel = rel (0.9992);
        vocAtk  = atk (0.12);
        limAtk  = atk (0.45); limRel  = rel (0.9990);

        for (auto* s : { &smIn, &smBite, &smTube, &smOut, &smSmash, &smVoc, &smRing, &smPitch, &smDbl, &smHarsh, &smCrush, &smSlapFb, &smSlapMix, &smRev, &smDryWet })
            s->reset (sampleRate, 0.02);
        slapFadeInc = static_cast<float> (1.0 / (0.02 * sampleRate));
        slapFade = 0.0f;
        slapFading = false;
        snapSmoothing = true;
    }

    float getLastGainReduction() const noexcept { return lastGR; }

    void processBlock (float* L, float* R, int n, const VoxParams& target, float midiNoteOverride) noexcept
    {
        VoxParams p = target; // Levels and mixes are replaced by their 20 ms ramps per sample below
        const float inGainT  = std::pow (10.0f, p.inputDb / 20.0f);
        const float gateLin  = std::pow (10.0f, p.gateThresh / 20.0f);
        const float biteT    = std::pow (10.0f, p.biteDb / 20.0f) - 1.0f;
        const float tubeT    = std::pow (10.0f, p.tubeDriveDb / 20.0f);
        const float outT     = std::pow (10.0f, p.outDb / 20.0f);

        const float hpfA = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * juce::jlimit (30.0f, 450.0f, p.hpfHz) / static_cast<float> (sampleRate));
        const float lpfA = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * juce::jlimit (600.0f, 18000.0f, p.postToneHz) / static_cast<float> (sampleRate));
        const float envRel = std::exp (-1.0f / (static_cast<float> (sampleRate) * 0.028f));
        const float dcA    = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 10.0f / static_cast<float> (sampleRate));
        const float srrScale = static_cast<float> (sampleRate / 44100.0);

        const double carNote = (midiNoteOverride > 0.0f) ? static_cast<double> (midiNoteOverride) : static_cast<double> (p.vocPitchMidi);
        const double carHz   = 440.0 * std::pow (2.0, (carNote - 69.0) / 12.0);
        const int dlyLen = static_cast<int> (dlyL.size());
        const int dSmpL  = juce::jlimit (32, dlyLen - 8, static_cast<int> (p.slapMs * 0.001 * sampleRate));
        const int dSmpR  = juce::jlimit (32, dlyLen - 8, static_cast<int> (p.slapMs * 0.001 * sampleRate * 1.28));

        if (static_cast<int> (dryBufL.size()) < n)
        {
            dryBufL.resize (static_cast<size_t> (n), 0.0f);
            dryBufR.resize (static_cast<size_t> (n), 0.0f);
        }
        float grTrack = 0.0f;

        auto setRamp = [this] (juce::SmoothedValue<float>& s, float v)
        {
            if (snapSmoothing) s.setCurrentAndTargetValue (v); else s.setTargetValue (v);
        };
        setRamp (smIn, inGainT);                setRamp (smBite, biteT);               setRamp (smTube, tubeT);
        setRamp (smOut, outT);                  setRamp (smSmash, target.smashComp);   setRamp (smVoc, target.vocoderMix);
        setRamp (smRing, target.ringModMix);    setRamp (smPitch, target.pitchMix);    setRamp (smDbl, target.doublerMix);
        setRamp (smHarsh, target.harshAmt);     setRamp (smCrush, target.bitcrushAmt); setRamp (smSlapFb, target.slapFb);
        setRamp (smSlapMix, target.slapMix);    setRamp (smRev, target.revMix);        setRamp (smDryWet, target.dryWet);
        if (snapSmoothing) { slapCurL = slapNewL = dSmpL; slapCurR = slapNewR = dSmpR; }
        snapSmoothing = false;

        for (int i = 0; i < n; ++i)
        {
            const float inGain   = smIn.getNextValue();
            const float biteGain = smBite.getNextValue();
            const float tubeGain = smTube.getNextValue();
            p.smashComp   = smSmash.getNextValue();
            p.vocoderMix  = smVoc.getNextValue();
            p.ringModMix  = smRing.getNextValue();
            p.pitchMix    = smPitch.getNextValue();
            p.doublerMix  = smDbl.getNextValue();
            p.harshAmt    = smHarsh.getNextValue();
            p.bitcrushAmt = smCrush.getNextValue();
            p.slapFb      = smSlapFb.getNextValue();
            p.slapMix     = smSlapMix.getNextValue();

            dryBufL[static_cast<size_t> (i)] = L[i];
            dryBufR[static_cast<size_t> (i)] = R[i];

            // 1. Pre-Stage: Input Gain -> Noise Gate -> HPF -> 2.2kHz Presence Bite -> Heavy Smash Compressor
            float l = L[i] * inGain;
            float r = R[i] * inGain;
            const float pk = juce::jmax (std::abs (l), std::abs (r));
            const float gTgt = (pk > gateLin) ? 1.0f : 0.0f;
            gateEnv = gTgt > gateEnv ? (gateEnv + gateAtk * (gTgt - gateEnv)) : (gateEnv * gateRel);
            l *= gateEnv; r *= gateEnv;

            hpfL += hpfA * (l - hpfL); l -= hpfL;
            hpfR += hpfA * (r - hpfR); r -= hpfR;

            const float mono = 0.5f * (l + r);
            const float bite = biteBP.processBP (mono) * biteGain * 0.75f;
            l += bite; r += bite;

            // Smash Compressor
            const float cPk = juce::jmax (std::abs (l), std::abs (r));
            compEnv = cPk > compEnv ? (compEnv + compAtk * (cPk - compEnv)) : (compEnv * compRel);
            const float thresh = 0.14f;
            const float over = juce::jmax (0.0f, compEnv - thresh);
            const float gr = 1.0f / (1.0f + over * p.smashComp * 18.0f);
            const float makeup = 1.0f + p.smashComp * 2.2f;
            grTrack = juce::jmax (grTrack, 1.0f - gr);
            l *= gr * makeup; r *= gr * makeup;
            const float voxMono = 0.5f * (l + r);

            // 2. 16-Band Cyber Vocoder
            if (p.vocoderMix > 0.005f)
            {
                carPh1 += carHz / sampleRate;         if (carPh1 >= 1.0) carPh1 -= 1.0;
                carPh2 += (carHz * 1.007) / sampleRate; if (carPh2 >= 1.0) carPh2 -= 1.0;
                carPh3 += (carHz * 0.993) / sampleRate; if (carPh3 >= 1.0) carPh3 -= 1.0;
                rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
                const float wn = static_cast<float> (rng & 0xffffu) / 32767.5f - 1.0f;

                float car = 0.0f;
                if (p.vocCarrier == 0) car = static_cast<float> ((2.0 * carPh1 - 1.0) + (2.0 * carPh2 - 1.0) + (2.0 * carPh3 - 1.0)) * 0.45f;
                else if (p.vocCarrier == 1) car = (carPh1 < 0.35 ? 1.0f : -1.0f) * 0.85f;
                else car = static_cast<float> (2.0 * carPh1 - 1.0) * 0.65f + wn * 0.45f;

                float vocSum = 0.0f;
                for (int b = 0; b < kVocBands; ++b)
                {
                    const float aVal = std::abs (anaBP[static_cast<size_t> (b)].processBP (voxMono));
                    float& env = bandEnv[static_cast<size_t> (b)];
                    env = (aVal > env) ? (env + vocAtk * (aVal - env)) : (env * envRel);
                    vocSum += synBP[static_cast<size_t> (b)].processBP (car) * env * 5.2f;
                }
                l = l * (1.0f - p.vocoderMix) + vocSum * p.vocoderMix;
                r = r * (1.0f - p.vocoderMix) + vocSum * p.vocoderMix;
            }

            // 3. Harsh Ring Modulator
            if (p.ringModMix > 0.005f)
            {
                ringPh += static_cast<double> (p.ringModHz) / sampleRate;
                if (ringPh >= 1.0) ringPh -= 1.0;
                const float rm = std::sin (static_cast<float> (ringPh * juce::MathConstants<double>::twoPi));
                l = l * (1.0f - p.ringModMix) + (l * rm * 1.45f) * p.ringModMix;
                r = r * (1.0f - p.ringModMix) + (r * rm * 1.45f) * p.ringModMix;
            }

            // 4. Demon Pitch-Shifter (-12..+12 st) & Chaotic Stereo Doubler
            if (p.pitchMix > 0.005f)
            {
                const float shifted = pitchShifter.processSample (0.5f * (l + r), p.pitchSemi);
                l = l * (1.0f - p.pitchMix * 0.45f) + shifted * p.pitchMix * 0.95f;
                r = r * (1.0f - p.pitchMix * 0.45f) + shifted * p.pitchMix * 0.95f;
            }

            dblBufL[static_cast<size_t> (dblW)] = l;
            dblBufR[static_cast<size_t> (dblW)] = r;
            if (p.doublerMix > 0.005f)
            {
                dblPh += 1.35 / sampleRate; if (dblPh >= 1.0) dblPh -= 1.0;
                const int dL = (dblW - static_cast<int> ((16.0f + 5.0f * std::sin (static_cast<float> (dblPh * 6.283))) * 0.001f * sampleRate) + 8192) & 8191;
                const int dR = (dblW - static_cast<int> ((23.0f + 6.0f * std::cos (static_cast<float> (dblPh * 6.283))) * 0.001f * sampleRate) + 8192) & 8191;
                l = l * (1.0f - p.doublerMix * 0.35f) + dblBufL[static_cast<size_t> (dL)] * p.doublerMix * 0.72f;
                r = r * (1.0f - p.doublerMix * 0.35f) + dblBufR[static_cast<size_t> (dR)] * p.doublerMix * 0.72f;
            }
            dblW = (dblW + 1) & 8191;

            // 5. Cascaded Aggro Distortion (Tube -> Hard Clip/Wavefolder/Rectifier -> Bitcrush/SRR -> Post Tone)
            l = std::tanh (l * tubeGain);
            r = std::tanh (r * tubeGain);

            if (p.harshAmt > 0.005f)
            {
                auto harsh = [&] (float x) -> float
                {
                    const float g = x * (1.0f + p.harshAmt * 5.5f);
                    if (p.harshMode == 0) return juce::jlimit (-1.0f, 1.0f, g);
                    if (p.harshMode == 1) return std::sin (juce::jlimit (-6.0f, 6.0f, g * 1.4f));
                    return std::tanh (std::abs (g) * 1.4f - 0.35f) + 0.33637554f; // tanh (0.35): silence in = silence out
                };
                l = l * (1.0f - p.harshAmt * 0.7f) + harsh (l) * p.harshAmt;
                r = r * (1.0f - p.harshAmt * 0.7f) + harsh (r) * p.harshAmt;
            }

            if (p.bitcrushAmt > 0.01f)
            {
                const float step = juce::jmax (1.0f, (1.0f + p.bitcrushAmt * 12.0f) * srrScale);
                srrCnt += 1.0f;
                if (srrCnt >= step)
                {
                    srrCnt -= step;
                    const float q = std::pow (2.0f, juce::jmax (3.0f, 11.0f - p.bitcrushAmt * 7.5f));
                    srrL = std::round (l * q) / q;
                    srrR = std::round (r * q) / q;
                }
                l = l * (1.0f - p.bitcrushAmt * 0.75f) + srrL * p.bitcrushAmt * 0.75f;
                r = r * (1.0f - p.bitcrushAmt * 0.75f) + srrR * p.bitcrushAmt * 0.75f;
            }

            // The rectifier folds the signal to one side: 10 Hz DC blocker (tracks always, acts in Rectifier mode only)
            dcL += dcA * (l - dcL);
            dcR += dcA * (r - dcR);
            if (p.harshMode == 2) { l -= dcL; r -= dcR; }

            lpfL += lpfA * (l - lpfL); l = lpfL;
            lpfR += lpfA * (r - lpfR); r = lpfR;

            // Studio Unity-Gain Calibration (-9.5 dB post-distortion trim so 0 dB Output sits cleanly at -9 to -6 dBFS in a DAW mix!)
            constexpr float kPostDistTrim = 0.335f;
            l *= kPostDistTrim;
            r *= kPostDistTrim;

            // 6. Metallic Slapback / Stereo Delay
            if (p.slapMix > 0.005f)
            {
                // A new slap time is crossfaded in over 20 ms instead of jumping the read position
                if (! slapFading && (dSmpL != slapCurL || dSmpR != slapCurR))
                {
                    slapFading = true; slapFade = 0.0f;
                    slapNewL = dSmpL; slapNewR = dSmpR;
                }
                float tL = dlyL[static_cast<size_t> ((dlyW - slapCurL + dlyLen) % dlyLen)];
                float tR = dlyR[static_cast<size_t> ((dlyW - slapCurR + dlyLen) % dlyLen)];
                if (slapFading)
                {
                    slapFade = juce::jmin (1.0f, slapFade + slapFadeInc);
                    tL += slapFade * (dlyL[static_cast<size_t> ((dlyW - slapNewL + dlyLen) % dlyLen)] - tL);
                    tR += slapFade * (dlyR[static_cast<size_t> ((dlyW - slapNewR + dlyLen) % dlyLen)] - tR);
                    if (slapFade >= 1.0f) { slapFading = false; slapCurL = slapNewL; slapCurR = slapNewR; }
                }
                dlyL[static_cast<size_t> (dlyW)] = juce::jlimit (-1.5f, 1.5f, l + tR * p.slapFb);
                dlyR[static_cast<size_t> (dlyW)] = juce::jlimit (-1.5f, 1.5f, r + tL * p.slapFb);
                l += tL * p.slapMix; r += tR * p.slapMix;
            }
            else { dlyL[static_cast<size_t> (dlyW)] = 0.0f; dlyR[static_cast<size_t> (dlyW)] = 0.0f; }
            dlyW = (dlyW + 1) % dlyLen;

            L[i] = l; R[i] = r;
        }

        // 7. Dattorro / Vital Modulated Figure-8 Dark Industrial Cathedral Reverb (Pre-Delay + 4 Diffusers + Modulated Tank!)
        if (target.revMix > 0.005f || smRev.isSmoothing())
        {
            reverbRunning = true;
            if (static_cast<int> (revTmpL.size()) < n)
            {
                revTmpL.resize (static_cast<size_t> (n), 0.0f);
                revTmpR.resize (static_cast<size_t> (n), 0.0f);
            }
            for (int i = 0; i < n; ++i)
            {
                revTmpL[static_cast<size_t> (i)] = L[i];
                revTmpR[static_cast<size_t> (i)] = R[i];
            }
            reverb.processStereo (revTmpL.data(), revTmpR.data(), n, p.revSize, 0.56f);
            for (int i = 0; i < n; ++i)
            {
                const float revMix = smRev.getNextValue();
                const float dryG = 1.0f - revMix * 0.22f;
                const float wetG = revMix * 0.72f;
                L[i] = L[i] * dryG + revTmpL[static_cast<size_t> (i)] * wetG;
                R[i] = R[i] * dryG + revTmpR[static_cast<size_t> (i)] * wetG;
            }
        }

        else if (reverbRunning)
        {
            reverb.reset(); // otherwise the old tail is heard when the mix is turned up again
            reverbRunning = false;
        }

        // 8. Dry/Wet & Clean Transparent Safety Limiter (0% color below -1 dBFS)
        for (int i = 0; i < n; ++i)
        {
            const float outGain = smOut.getNextValue();
            const float dryWet  = smDryWet.getNextValue();
            float l = (dryBufL[static_cast<size_t> (i)] * (1.0f - dryWet) + L[i] * dryWet) * outGain;
            float r = (dryBufR[static_cast<size_t> (i)] * (1.0f - dryWet) + R[i] * dryWet) * outGain;
            const float absPk = juce::jmax (std::abs (l), std::abs (r));
            limEnv = (absPk > limEnv) ? (limEnv + limAtk * (absPk - limEnv)) : (limEnv * limRel);
            if (limEnv > 0.89f)
            {
                const float g = 0.89f / limEnv;
                l *= g;
                r *= g;
            }
            L[i] = juce::jlimit (-0.98f, 0.98f, l);
            R[i] = juce::jlimit (-0.98f, 0.98f, r);
        }
        lastGR = grTrack;
    }

private:
    struct DattorroVoxReverb
    {
        struct DelayRing
        {
            std::vector<float> buf;
            int mask = 0, w = 0;
            void init (int minSmp) { int p2 = 64; while (p2 < minSmp + 64) p2 <<= 1; buf.assign (static_cast<size_t> (p2), 0.0f); mask = p2 - 1; w = 0; }
            void reset() noexcept { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; }
            inline void push (float x) noexcept { buf[static_cast<size_t> (w)] = x; w = (w + 1) & mask; }
            inline float readInt (int d) const noexcept { return buf[static_cast<size_t> ((w - d) & mask)]; }
            inline float readFrac (float d) const noexcept
            {
                const int d0 = static_cast<int> (d);
                const float fr = d - static_cast<float> (d0);
                const float a = buf[static_cast<size_t> ((w - d0) & mask)];
                const float b = buf[static_cast<size_t> ((w - d0 - 1) & mask)];
                return a + fr * (b - a);
            }
            inline float processAllpass (float x, int d, float g) noexcept
            {
                const float z = buf[static_cast<size_t> ((w - d) & mask)];
                const float v = x - g * z;
                buf[static_cast<size_t> (w)] = v;
                w = (w + 1) & mask;
                return z + g * v;
            }
            inline float processModAllpass (float x, float d, float g) noexcept
            {
                const float z = readFrac (d);
                const float v = x - g * z;
                buf[static_cast<size_t> (w)] = v;
                w = (w + 1) & mask;
                return z + g * v;
            }
        };

        double sr = 44100.0;
        DelayRing preDelay, inAp[4], modApL, modApR, ap2L, ap2R, dly1L, dly2L, dly1R, dly2R;
        int lenInAp[4] {}, baseAp2L = 200, baseAp2R = 300, baseD1L = 600, baseD2L = 500, baseD1R = 580, baseD2R = 450;
        float baseModL = 100.0f, baseModR = 135.0f;
        int tapL[6] {}, tapR[6] {};
        float inLp = 0.0f, dampL = 0.0f, dampR = 0.0f, hpL = 0.0f, hpR = 0.0f, tankFbL = 0.0f, tankFbR = 0.0f;
        double lfoPh1 = 0.0, lfoPh2 = 0.25;

        void prepare (double sampleRateIn)
        {
            sr = (sampleRateIn > 1000.0) ? sampleRateIn : 44100.0;
            const auto ms2s = [this] (double ms) { return juce::jmax (8, static_cast<int> (std::round (ms * 0.001 * sr))); };
            preDelay.init (ms2s (45.0));
            static constexpr double kInMs[4] = { 4.771, 3.595, 12.734, 9.307 };
            for (int i = 0; i < 4; ++i) { lenInAp[i] = ms2s (kInMs[i]); inAp[i].init (lenInAp[i] + 16); }
            baseModL = static_cast<float> (ms2s (22.580)); baseModR = static_cast<float> (ms2s (30.510));
            modApL.init (static_cast<int> (baseModL) + ms2s (4.0)); modApR.init (static_cast<int> (baseModR) + ms2s (4.0));
            baseD1L = ms2s (149.625); baseD1R = ms2s (141.695);
            baseAp2L = ms2s (60.481); baseAp2R = ms2s (89.244);
            baseD2L = ms2s (125.000); baseD2R = ms2s (106.280);
            dly1L.init (static_cast<int> (baseD1L * 1.35)); dly1R.init (static_cast<int> (baseD1R * 1.35));
            ap2L.init  (static_cast<int> (baseAp2L * 1.35)); ap2R.init  (static_cast<int> (baseAp2R * 1.35));
            dly2L.init (static_cast<int> (baseD2L * 1.35)); dly2R.init (static_cast<int> (baseD2R * 1.35));
            tapL[0] = ms2s (8.9);  tapL[1] = ms2s (99.8);  tapL[2] = ms2s (64.2); tapL[3] = ms2s (67.0); tapL[4] = ms2s (66.8); tapL[5] = ms2s (35.8);
            tapR[0] = ms2s (11.8); tapR[1] = ms2s (121.7); tapR[2] = ms2s (41.2); tapR[3] = ms2s (89.7); tapR[4] = ms2s (70.8); tapR[5] = ms2s (11.2);
            reset();
        }

        void reset() noexcept
        {
            preDelay.reset(); for (auto& a : inAp) a.reset();
            modApL.reset(); modApR.reset(); ap2L.reset(); ap2R.reset();
            dly1L.reset(); dly2L.reset(); dly1R.reset(); dly2R.reset();
            inLp = dampL = dampR = hpL = hpR = tankFbL = tankFbR = 0.0f;
            lfoPh1 = 0.0; lfoPh2 = 0.25;
        }

        void processStereo (float* L, float* R, int n, float size01, float damp01) noexcept
        {
            const float srF = static_cast<float> (sr);
            const float sz = juce::jlimit (0.05f, 0.96f, size01);
            const float decay = 0.35f + 0.53f * std::pow (sz, 0.78f);
            const float scale = 0.60f + 0.56f * sz;
            const int preSmp = juce::jmax (4, static_cast<int> ((16.0f + 12.0f * sz) * 0.001f * srF));
            const float inLpA = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 8200.0f / srF);
            const float dampA = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * (9200.0f * std::pow (0.14f, damp01)) / srF);
            const float hpA   = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 110.0f / srF);
            const float modExc = 1.1f * 0.001f * srF;
            const int d1L = juce::jmax (16, static_cast<int> (baseD1L * scale)), d1R = juce::jmax (16, static_cast<int> (baseD1R * scale));
            const int a2L = juce::jmax (16, static_cast<int> (baseAp2L * scale)), a2R = juce::jmax (16, static_cast<int> (baseAp2R * scale));
            const int d2L = juce::jmax (16, static_cast<int> (baseD2L * scale)), d2R = juce::jmax (16, static_cast<int> (baseD2R * scale));

            for (int i = 0; i < n; ++i)
            {
                preDelay.push ((L[i] + R[i]) * 0.5f + 1e-20f);
                inLp += inLpA * (preDelay.readInt (preSmp) - inLp);
                float diff = inAp[0].processAllpass (inLp, lenInAp[0], 0.75f);
                diff = inAp[1].processAllpass (diff, lenInAp[1], 0.75f);
                diff = inAp[2].processAllpass (diff, lenInAp[2], 0.625f);
                diff = inAp[3].processAllpass (diff, lenInAp[3], 0.625f);

                lfoPh1 += 0.64 / sr; if (lfoPh1 >= 1.0) lfoPh1 -= 1.0;
                lfoPh2 += 0.43 / sr; if (lfoPh2 >= 1.0) lfoPh2 -= 1.0;
                const float mL = std::sin (static_cast<float> (lfoPh1 * juce::MathConstants<double>::twoPi)) * modExc;
                const float mR = std::cos (static_cast<float> (lfoPh2 * juce::MathConstants<double>::twoPi)) * modExc;

                float tL = modApL.processModAllpass (diff + tankFbR * decay, baseModL + mL, -0.70f);
                dly1L.push (tL); tL = dly1L.readInt (d1L);
                dampL += dampA * (tL - dampL); hpL += hpA * (dampL - hpL);
                tL = ap2L.processAllpass ((dampL - hpL) * decay, a2L, 0.50f);
                dly2L.push (tL);

                float tR = modApR.processModAllpass (diff + tankFbL * decay, baseModR + mR, -0.70f);
                dly1R.push (tR); tR = dly1R.readInt (d1R);
                dampR += dampA * (tR - dampR); hpR += hpA * (dampR - hpR);
                tR = ap2R.processAllpass ((dampR - hpR) * decay, a2R, 0.50f);
                dly2R.push (tR);

                tankFbL = std::tanh (dly2L.readInt (d2L) * 0.90f) / 0.90f;
                tankFbR = std::tanh (dly2R.readInt (d2R) * 0.90f) / 0.90f;

                const float outL = (dly1R.readInt (juce::jmin (d1R, tapL[0])) + dly1R.readInt (juce::jmin (d1R, tapL[1]))
                                  - ap2R.readInt  (juce::jmin (a2R, tapL[2])) + dly2R.readInt (juce::jmin (d2R, tapL[3]))
                                  - dly1L.readInt (juce::jmin (d1L, tapL[4])) - dly2L.readInt (juce::jmin (d2L, tapL[5]))) * 0.48f;
                const float outR = (dly1L.readInt (juce::jmin (d1L, tapR[0])) + dly1L.readInt (juce::jmin (d1L, tapR[1]))
                                  - ap2L.readInt  (juce::jmin (a2L, tapR[2])) + dly2L.readInt (juce::jmin (d2L, tapR[3]))
                                  - dly1R.readInt (juce::jmin (d1R, tapR[4])) - dly2R.readInt (juce::jmin (d2R, tapR[5]))) * 0.48f;
                L[i] = std::isfinite (outL) ? outL : 0.0f;
                R[i] = std::isfinite (outR) ? outR : 0.0f;
            }
        }
    };

    double sampleRate = 44100.0;
    std::array<BandpassSVF, kVocBands> anaBP, synBP;
    std::array<float, kVocBands> bandEnv {};
    BandpassSVF biteBP;
    DemonPitchShifter pitchShifter;
    std::vector<float> dblBufL, dblBufR, dlyL, dlyR, dryBufL, dryBufR, revTmpL, revTmpR;
    int dblW = 0, dlyW = 0;
    double dblPh = 0.0, ringPh = 0.0, carPh1 = 0.0, carPh2 = 0.0, carPh3 = 0.0;
    float hpfL = 0.0f, hpfR = 0.0f, lpfL = 0.0f, lpfR = 0.0f;
    float gateEnv = 0.0f, compEnv = 0.0f, srrL = 0.0f, srrR = 0.0f, srrCnt = 0.0f, limEnv = 0.0f, lastGR = 0.0f;
    float dcL = 0.0f, dcR = 0.0f;
    float gateAtk = 0.04f, gateRel = 0.996f, compAtk = 0.06f, compRel = 0.9992f, vocAtk = 0.12f, limAtk = 0.45f, limRel = 0.9990f;
    juce::SmoothedValue<float> smIn, smBite, smTube, smOut, smSmash, smVoc, smRing, smPitch, smDbl, smHarsh, smCrush, smSlapFb, smSlapMix, smRev, smDryWet;
    bool  snapSmoothing = true, slapFading = false;
    float slapFade = 0.0f, slapFadeInc = 0.001f;
    int   slapCurL = 32, slapCurR = 32, slapNewL = 32, slapNewR = 32;
    uint32_t rng = 0x1337beefu;
    DattorroVoxReverb reverb;
    bool reverbRunning = false;
};

} // namespace HellgateVox
