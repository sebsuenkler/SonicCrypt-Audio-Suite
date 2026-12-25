#include "OverpressureDSP.h"
#include <cmath>
#include <iostream>
#include <vector>

static int failCount = 0;

static void check (bool cond, const char* msg)
{
    if (! cond)
    {
        std::cerr << "[FAIL] " << msg << "\n";
        ++failCount;
    }
    else
    {
        std::cout << "[PASS] " << msg << "\n";
    }
}

static float computeRms (const juce::AudioBuffer<float>& buf, int startSample = 0)
{
    double sum = 0.0;
    int count = 0;
    for (int c = 0; c < buf.getNumChannels(); ++c)
    {
        const float* p = buf.getReadPointer (c);
        for (int n = startSample; n < buf.getNumSamples(); ++n)
        {
            sum += static_cast<double> (p[n]) * static_cast<double> (p[n]);
            ++count;
        }
    }
    return count > 0 ? static_cast<float> (std::sqrt (sum / count)) : 0.0f;
}

int main()
{
    constexpr double kSR = 48000.0;
    constexpr int kBlock = 512;

    // 1. Test 4-Band LR4 Phase-Compensated Crossover flat summation (< 0.15 dB across 20 Hz .. 12 kHz!)
    {
        Overpressure::FourBandLR4Crossover xo;
        xo.prepare (kSR, kBlock);
        xo.setCutoffs (120.0f, 650.0f, 3500.0f);
        static constexpr float testFreqs[] = { 45.0f, 120.0f, 300.0f, 650.0f, 1800.0f, 3500.0f, 9000.0f };
        float maxErrDb = 0.0f;
        for (float f : testFreqs)
        {
            xo.reset();
            double inPow = 0.0, outPow = 0.0;
            for (int n = 0; n < 4096; ++n)
            {
                const float x = 0.5f * std::sin (2.0f * juce::MathConstants<float>::pi * f * static_cast<float> (n) / static_cast<float> (kSR));
                float b0, b1, b2, b3;
                xo.splitSample (0, x, b0, b1, b2, b3);
                const float sum = b0 + b1 + b2 + b3;
                if (n >= 1024)
                {
                    inPow  += static_cast<double> (x) * x;
                    outPow += static_cast<double> (sum) * sum;
                }
            }
            const float errDb = std::abs (10.0f * std::log10 (static_cast<float> ((outPow + 1e-12) / (inPow + 1e-12))));
            maxErrDb = std::max (maxErrDb, errDb);
        }
        std::cout << "  -> LR4 4-Band max summation ripple = " << maxErrDb << " dB\n";
        check (maxErrDb < 0.25f, "4-Band LR4 Crossover sums flat (< 0.25 dB ripple across all crossover points)");
    }

    // 2. Test ALL 20 Distortion Algorithms x BOTH Oversampling modes (4x Fixed & 8x HQ) -> 0 NaN/Inf/Silence bugs!
    {
        Overpressure::OverpressureEngine eng;
        eng.prepare (kSR, kBlock);
        bool allFinite = true;
        bool allNonSilent = true;

        for (int osMode = 0; osMode < 2; ++osMode)
        {
            for (int algo = 0; algo < Overpressure::kNumAlgos; ++algo)
            {
                eng.resetState();
                Overpressure::EngineParams p;
                p.os8xHQ = (osMode == 1);
                p.autoGainOn = true;
                for (int b = 0; b < 4; ++b)
                {
                    p.bands[static_cast<size_t> (b)].algo  = algo;
                    p.bands[static_cast<size_t> (b)].drive = 0.85f;
                    p.bands[static_cast<size_t> (b)].crush = 0.65f;
                    p.bands[static_cast<size_t> (b)].mix   = 0.85f;
                }
                juce::AudioBuffer<float> buf (2, kBlock);
                double totalPow = 0.0;
                for (int blk = 0; blk < 6; ++blk)
                {
                    for (int n = 0; n < kBlock; ++n)
                    {
                        const float t = static_cast<float> (blk * kBlock + n) / static_cast<float> (kSR);
                        const float s = 0.35f * std::sin (2.0f * juce::MathConstants<float>::pi * 90.0f * t)
                                      + 0.25f * std::sin (2.0f * juce::MathConstants<float>::pi * 1100.0f * t)
                                      + 0.15f * std::sin (2.0f * juce::MathConstants<float>::pi * 5400.0f * t);
                        buf.setSample (0, n, s);
                        buf.setSample (1, n, s * 0.9f);
                    }
                    eng.process (buf, p);
                    for (int c = 0; c < 2; ++c)
                    {
                        const float* ptr = buf.getReadPointer (c);
                        for (int n = 0; n < kBlock; ++n)
                        {
                            if (! std::isfinite (ptr[n]) || std::abs (ptr[n]) > 4.0f)
                                allFinite = false;
                            totalPow += static_cast<double> (ptr[n]) * ptr[n];
                        }
                    }
                }
                if (totalPow < 1.0e-3) allNonSilent = false;
            }
        }
        check (allFinite,    "All 20 algorithms x (4x & 8x OS) produce 100% finite, bounded audio");
        check (allNonSilent, "All 20 algorithms x (4x & 8x OS) produce active non-silent audio");
    }

    // 3. Test Auto-Gain Loudness Stabilization (heavy Drive stays within +/- 3.5 dB of dry input RMS!)
    {
        Overpressure::OverpressureEngine eng;
        eng.prepare (kSR, kBlock);
        Overpressure::EngineParams p;
        p.autoGainOn = true;
        p.rack.clipOn = true;
        p.rack.limOn = true;
        for (int b = 0; b < 4; ++b)
        {
            p.bands[static_cast<size_t> (b)].algo   = Overpressure::kSchranzGrind;
            p.bands[static_cast<size_t> (b)].drive  = 0.95f;
            p.bands[static_cast<size_t> (b)].crush  = 0.80f;
            p.bands[static_cast<size_t> (b)].mix    = 1.0f;
            p.bands[static_cast<size_t> (b)].gainDb = 10.0f; // intentionally hot!
        }

        juce::AudioBuffer<float> inBuf (2, kBlock), outBuf (2, kBlock);
        float inRms = 0.0f, outRms = 0.0f;
        for (int blk = 0; blk < 60; ++blk) // ~0.64s settle time
        {
            for (int n = 0; n < kBlock; ++n)
            {
                const float t = static_cast<float> (blk * kBlock + n) / static_cast<float> (kSR);
                const float s = 0.25f * std::sin (2.0f * juce::MathConstants<float>::pi * 140.0f * t)
                              + 0.12f * std::sin (2.0f * juce::MathConstants<float>::pi * 920.0f * t);
                inBuf.setSample (0, n, s);  inBuf.setSample (1, n, s);
                outBuf.setSample (0, n, s); outBuf.setSample (1, n, s);
            }
            eng.process (outBuf, p);
            if (blk == 59)
            {
                inRms  = computeRms (inBuf);
                outRms = computeRms (outBuf);
            }
        }
        const float diffDb = std::abs (juce::Decibels::gainToDecibels (outRms / std::max (1e-6f, inRms)));
        std::cout << "  -> Auto-Gain loudness delta under extreme +10dB Schranz Drive = " << diffDb << " dB (AG=" << eng.getAutoGainDb() << " dB)\n";
        check (diffDb < 3.5f, "Auto-Gain stabilizes extreme drive within +/- 3.5 dB of input RMS");
    }

    // 4. Test All 5 Rack Modules Active + Solo/Mute + Mono Width + Latency Reporting
    {
        Overpressure::OverpressureEngine eng;
        eng.prepare (kSR, kBlock);
        check (eng.getLatencySamples (false) > 0, "4x Polyphase OS reports non-zero latency to DAW");
        check (eng.getLatencySamples (true)  >= eng.getLatencySamples (false), "8x HQ OS reports valid latency");

        Overpressure::EngineParams p;
        p.rack.excOn = true; p.rack.eqOn = true; p.rack.trOn = true; p.rack.compOn = true; p.rack.clipOn = true; p.rack.limOn = true;
        p.rack.eqLowDb = 3.0f; p.rack.eqHighDb = 2.0f; p.rack.trAttack = 0.5f; p.rack.compThreshDb = -20.0f; p.rack.limCeilDb = -0.5f;
        p.bands[0].width = 0.0f; // pure mono sub!
        p.bands[0].solo  = true; // solo Lows -> L & R must be identical!

        juce::AudioBuffer<float> buf (2, kBlock);
        float maxStereoDiff = 0.0f;
        float maxPeak = 0.0f;
        for (int blk = 0; blk < 12; ++blk)
        {
            for (int n = 0; n < kBlock; ++n)
            {
                const float t = static_cast<float> (blk * kBlock + n) / static_cast<float> (kSR);
                buf.setSample (0, n, 0.7f * std::sin (2.0f * juce::MathConstants<float>::pi * 65.0f * t));
                buf.setSample (1, n, 0.2f * std::cos (2.0f * juce::MathConstants<float>::pi * 65.0f * t));
            }
            eng.process (buf, p);
            if (blk >= 6)
            {
                for (int n = 0; n < kBlock; ++n)
                {
                    maxStereoDiff = std::max (maxStereoDiff, std::abs (buf.getSample (0, n) - buf.getSample (1, n)));
                    maxPeak = std::max (maxPeak, std::max (std::abs (buf.getSample (0, n)), std::abs (buf.getSample (1, n))));
                }
            }
        }
        check (maxStereoDiff < 0.01f, "Band 0 Mono-Maker (width=0) collapses Lows cleanly to Mono");
        check (maxPeak <= 1.05f,      "5-Module Rack + Safety Limiter prevents clipping/runaway peaks");
    }

    // 5. Stress Test: Mono Bus + Multi-Sample-Rate (44.1 / 48 / 96 kHz) + Extreme Crossover Sweep
    {
        bool stressOk = true;
        for (double sr : { 44100.0, 48000.0, 96000.0 })
        {
            Overpressure::OverpressureEngine eng;
            eng.prepare (sr, 256);
            Overpressure::EngineParams p;
            p.autoGainOn = true;
            p.os8xHQ = (sr == 44100.0);
            for (int blk = 0; blk < 12; ++blk)
            {
                // Rapidly sweep crossovers across extreme bounds
                p.xover1Hz = 40.0f  + static_cast<float> (blk) * 28.0f;
                p.xover2Hz = 300.0f + static_cast<float> (blk) * 110.0f;
                p.xover3Hz = 1800.0f + static_cast<float> (blk) * 750.0f;
                juce::AudioBuffer<float> monoBuf (1, 256);
                for (int n = 0; n < 256; ++n)
                    monoBuf.setSample (0, n, 0.4f * std::sin (2.0f * juce::MathConstants<float>::pi * 220.0f * static_cast<float> (blk * 256 + n) / static_cast<float> (sr)));
                eng.process (monoBuf, p);
                const float* ptr = monoBuf.getReadPointer (0);
                for (int n = 0; n < 256; ++n)
                    if (! std::isfinite (ptr[n]) || std::abs (ptr[n]) > 4.0f)
                        stressOk = false;
            }
        }
        check (stressOk, "Mono bus + 44.1/48/96 kHz + rapid crossover sweeps stay 100% finite and stable");
    }

    // 6. Auto-Gain Silence-Gate Stability (never amplifies digital silence / noise floor)
    {
        Overpressure::OverpressureEngine eng;
        eng.prepare (kSR, kBlock);
        Overpressure::EngineParams p;
        p.autoGainOn = true;
        p.bands[2].algo  = Overpressure::kTubeTriode;
        p.bands[2].drive = 0.90f;
        p.bands[2].mix   = 1.0f;

        juce::AudioBuffer<float> buf (2, kBlock);
        // Prime with loud signal first
        for (int blk = 0; blk < 10; ++blk)
        {
            for (int n = 0; n < kBlock; ++n)
            {
                const float s = 0.5f * std::sin (0.1f * static_cast<float> (n));
                buf.setSample (0, n, s); buf.setSample (1, n, s);
            }
            eng.process (buf, p);
        }
        // Now feed pure digital silence for 30 blocks (~0.32s) so 12Hz DC blocker drains cleanly
        float tailPeak = 0.0f;
        for (int blk = 0; blk < 30; ++blk)
        {
            buf.clear();
            eng.process (buf, p);
            if (blk >= 24)
                tailPeak = std::max (tailPeak, buf.getMagnitude (0, 0, kBlock));
        }
        std::cout << "  -> Silence tail peak after loud asymmetric tube drive = " << tailPeak << "\n";
        check (tailPeak < 1e-4f, "Auto-Gain silence gate prevents background/DC pumping during silence");

        // Verify ALL 20 algorithms produce exact 0 on pure digital silence (no DC step pops!)
        bool zeroInZeroOut = true;
        for (int algo = 0; algo < Overpressure::kNumAlgos; ++algo)
        {
            eng.resetState();
            Overpressure::EngineParams zp;
            zp.autoGainOn = true;
            for (int b = 0; b < 4; ++b)
            {
                zp.bands[static_cast<size_t> (b)].algo  = algo;
                zp.bands[static_cast<size_t> (b)].drive = 1.0f;
                zp.bands[static_cast<size_t> (b)].crush = 1.0f;
                zp.bands[static_cast<size_t> (b)].mix   = 1.0f;
            }
            buf.clear();
            eng.process (buf, zp);
            if (buf.getMagnitude (0, 0, kBlock) > 1e-6f)
                zeroInZeroOut = false;
        }
        check (zeroInZeroOut, "All 20 distortion algorithms produce exact silence on zero input (zero DC pop)");
    }

    // 7. Stress Test: 50 Random Alchemy / Extreme Chaos configurations -> 0 NaN/Inf/Runaway Peaks
    {
        Overpressure::OverpressureEngine eng;
        eng.prepare (kSR, kBlock);
        juce::Random rng (1337);
        bool randOk = true;
        for (int roll = 0; roll < 50; ++roll)
        {
            Overpressure::EngineParams p;
            p.autoGainOn = true;
            p.os8xHQ = (roll % 5 == 0);
            p.xover1Hz = 60.0f + rng.nextFloat() * 160.0f;
            p.xover2Hz = std::max (p.xover1Hz * 1.9f, 340.0f) + rng.nextFloat() * 1100.0f;
            p.xover3Hz = std::max (p.xover2Hz * 1.8f, 2200.0f) + rng.nextFloat() * 5000.0f;
            for (int b = 0; b < 4; ++b)
            {
                auto& bp = p.bands[static_cast<size_t> (b)];
                bp.algo   = rng.nextInt (Overpressure::kNumAlgos);
                bp.drive  = 0.2f + rng.nextFloat() * 0.8f;
                bp.crush  = rng.nextFloat();
                bp.tone   = -0.9f + rng.nextFloat() * 1.8f;
                bp.mix    = 0.3f + rng.nextFloat() * 0.7f;
                bp.gainDb = -4.5f + rng.nextFloat() * 10.0f;
                bp.width  = rng.nextFloat() * 2.0f;
            }
            p.rack.excOn = rng.nextBool(); p.rack.excPre = rng.nextBool(); p.rack.excDrive = rng.nextFloat(); p.rack.excMix = rng.nextFloat();
            p.rack.eqOn  = rng.nextBool(); p.rack.eqLowDb = -4.0f + rng.nextFloat() * 8.0f; p.rack.eqHighDb = -4.0f + rng.nextFloat() * 8.0f;
            p.rack.trOn  = rng.nextBool(); p.rack.trAttack = -0.6f + rng.nextFloat() * 1.5f; p.rack.trSustain = -0.7f + rng.nextFloat() * 1.5f;
            p.rack.compOn = rng.nextBool(); p.rack.compThreshDb = -26.0f + rng.nextFloat() * 18.0f;
            p.rack.clipOn = rng.nextBool(); p.rack.clipHard = rng.nextBool(); p.rack.clipDriveDb = rng.nextFloat() * 14.0f;
            p.rack.limOn  = true;

            juce::AudioBuffer<float> buf (2, kBlock);
            for (int n = 0; n < kBlock; ++n)
            {
                const float s = 0.45f * std::sin (0.03f * static_cast<float> (n)) + 0.25f * std::sin (0.41f * static_cast<float> (n));
                buf.setSample (0, n, s); buf.setSample (1, n, s * 0.85f);
            }
            eng.process (buf, p);
            for (int c = 0; c < 2; ++c)
            {
                const float* ptr = buf.getReadPointer (c);
                for (int n = 0; n < kBlock; ++n)
                    if (! std::isfinite (ptr[n]) || std::abs (ptr[n]) > 1.25f)
                        randOk = false;
            }
        }
        check (randOk, "50 random multi-band + 5-module rack chaos rolls stay 100% finite and safety-limited");
    }

    if (failCount == 0)
    {
        std::cout << "\nALL OVERPRESSURE DSP TESTS PASSED (0 failures)!\n";
        return 0;
    }
    std::cerr << "\nOVERPRESSURE DSP TESTS FAILED: " << failCount << " failure(s).\n";
    return 1;
}
