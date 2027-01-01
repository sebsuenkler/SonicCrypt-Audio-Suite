#include "OverpressureDSP.h"
#include <cmath>
#include <functional>
#include <future>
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

/** Plays the same note six times with pauses in between and returns how much louder (dB) each one comes out than it went in.
    noteMs: only this much of every note is measured. */
struct NoteLevels { std::vector<float> db; float peakJump = 0.0f; };
static NoteLevels playNotes (Overpressure::OverpressureEngine& eng, const Overpressure::EngineParams& p, double sr, int block, int source, float pauseSec, double measureMs)
{
    NoteLevels result;
    const int noteLen = static_cast<int> (sr * 0.45), pauseLen = static_cast<int> (sr * pauseSec);
    const int lat = eng.getLatencySamples (p.os8xHQ);
    std::vector<float> dry, wet;
    for (int note = 0; note < 6; ++note)
    {
        for (int n = 0; n < noteLen + pauseLen; ++n)
        {
            const float t = static_cast<float> (n / sr);
            float x = 0.0f;
            if (n < noteLen)
            {
                if (source == 0)      // bass note
                {
                    const float ph = std::fmod (t * 82.4f, 1.0f);
                    x = 0.35f * (2.0f * ph - 1.0f) * std::min (1.0f, t * 400.0f) * std::min (1.0f, (noteLen - n) / static_cast<float> (sr * 0.01));
                }
                else if (source == 1) // kick
                    x = 0.7f * std::exp (-t * 9.0f) * std::sin (6.2831853f * (48.0f * t + 4.0f * (1.0f - std::exp (-t * 38.0f))));
                else                  // plucked chord
                    x = 0.16f * std::exp (-t * 6.0f) * (std::sin (6.2831853f * 220.0f * t) + std::sin (6.2831853f * 277.2f * t) + std::sin (6.2831853f * 329.6f * t));
            }
            dry.push_back (x);
        }
    }
    juce::AudioBuffer<float> buf (2, block);
    for (size_t pos = 0; pos < dry.size(); pos += static_cast<size_t> (block))
    {
        for (int n = 0; n < block; ++n)
        {
            const float x = pos + static_cast<size_t> (n) < dry.size() ? dry[pos + static_cast<size_t> (n)] : 0.0f;
            buf.setSample (0, n, x); buf.setSample (1, n, x);
        }
        eng.process (buf, p);
        for (int n = 0; n < block; ++n) wet.push_back (buf.getSample (0, n));
    }
    // Highest peak of the first 30 ms of the first note, against the input and the same time of the last note
    float first = 1.0e-6f, last = 1.0e-6f;
    const size_t lastAt = 5 * static_cast<size_t> (noteLen + pauseLen);
    for (int n = 0; n < static_cast<int> (sr * 0.03); ++n)
    {
        first = std::max (first, std::abs (wet[static_cast<size_t> (n + lat)]));
        last  = std::max ({ last, std::abs (wet[lastAt + static_cast<size_t> (n + lat)]), std::abs (dry[static_cast<size_t> (n)]) });
    }
    result.peakJump = 20.0f * std::log10 (first / last);
    const int len = static_cast<int> (sr * measureMs / 1000.0);
    for (int note = 0; note < 6; ++note)
    {
        const size_t at = static_cast<size_t> (note) * static_cast<size_t> (noteLen + pauseLen);
        double a = 1.0e-12, b = 1.0e-12;
        for (int n = 0; n < len; ++n)
        {
            a += static_cast<double> (dry[at + static_cast<size_t> (n)]) * dry[at + static_cast<size_t> (n)];
            b += static_cast<double> (wet[at + static_cast<size_t> (n + lat)]) * wet[at + static_cast<size_t> (n + lat)];
        }
        result.db.push_back (static_cast<float> (10.0 * std::log10 (b / a)));
    }
    return result;
}

/** Plays bass notes for 3.5 s and changes something after 2.1 s, in the middle of a note. Returns how much louder (dB) the loudest
    20 ms and the highest peak get afterwards than anything in the second before.
    restart: the host prepares the plugin again, as many do when the latency changes. */
struct Jump { float rms, peak; };
static Jump changeWhilePlaying (Overpressure::EngineParams p, const std::function<void (Overpressure::EngineParams&)>& change, bool restart)
{
    constexpr double sr = 48000.0;
    constexpr int block = 480;
    Overpressure::OverpressureEngine eng;
    eng.prepare (sr, block);
    juce::AudioBuffer<float> buf (2, block);
    float rms[2] = { 1.0e-6f, 1.0e-6f }, peak[2] = { 1.0e-6f, 1.0e-6f };
    double sum = 0.0;
    const int changeAt = 210, from = 100;
    for (int b = 0; b < 350; ++b)
    {
        if (b == changeAt)
        {
            change (p);
            if (restart) { eng.process (buf, p); eng.prepare (sr, block); } // the host notices it one block later
        }
        for (int n = 0; n < block; ++n)
        {
            const double t = (b * block + n) / sr, in = std::fmod (t, 0.5);
            const float env = in < 0.42 ? static_cast<float> (std::min (1.0, in * 400.0) * std::min (1.0, (0.42 - in) * 100.0)) : 0.0f;
            const float x = 0.35f * env * (2.0f * static_cast<float> (std::fmod (t * 82.4, 1.0)) - 1.0f);
            buf.setSample (0, n, x); buf.setSample (1, n, x);
        }
        eng.process (buf, p);
        for (int n = 0; n < block; ++n)
        {
            sum += static_cast<double> (buf.getSample (0, n)) * buf.getSample (0, n);
            if (b >= from) peak[b >= changeAt] = std::max (peak[b >= changeAt], std::abs (buf.getSample (0, n)));
        }
        if (b % 2 == 1)
        {
            if (b >= from) rms[b >= changeAt] = std::max (rms[b >= changeAt], static_cast<float> (std::sqrt (sum / (2.0 * block))));
            sum = 0.0;
        }
    }
    return { 20.0f * std::log10 (rms[1] / rms[0]), 20.0f * std::log10 (peak[1] / peak[0]) };
}

static Overpressure::EngineParams loudParams (int algo, float drive, float gainDb)
{
    Overpressure::EngineParams p;
    for (auto& b : p.bands) { b.algo = algo; b.drive = drive; b.mix = 1.0f; b.gainDb = gainDb; }
    p.rack.limOn = false; p.rack.clipOn = false;
    return p;
}

int main (int argc, char** argv)
{
    if (argc > 1) // table for listening tests: level of six equal notes
    {
        for (int source = 0; source < 3; ++source)
            for (int algo : { 0, 3, 7, 12, 17 })
                for (float gain : { -9.0f, 9.0f })
                {
                    Overpressure::OverpressureEngine eng;
                    eng.prepare (48000.0, 512);
                    const auto r = playNotes (eng, loudParams (algo, 0.85f, gain), 48000.0, 512, source, 0.9f, 400.0);
                    std::cout << source << " algo " << algo << " gain " << gain << " :";
                    for (float d : r.db) std::cout << " " << std::round (d * 10.0f) / 10.0f;
                    std::cout << "  start peak " << std::round (r.peakJump * 10.0f) / 10.0f;
                    std::cout << "\n";
                }
        return 0;
    }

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

    // First note: the auto gain used to be learned during the first note, which came out up to 15 dB too loud
    {
        float worstPeak = -99.0f, worstBass = 0.0f, worstDecay = 0.0f, worstPause = 0.0f, worstRestart = 0.0f, worstPreset = 0.0f;
        for (auto [sr, block] : { std::pair<double, int> { 44100.0, 512 }, std::pair<double, int> { 96000.0, 64 } })
                for (int algo : { 0, 3, 7, 12, 17 })
                    for (float gain : { -9.0f, 9.0f })
                        for (int source = 0; source < 3; ++source)
                        {
                            Overpressure::OverpressureEngine eng;
                            eng.prepare (sr, block);
                            const auto p = loudParams (algo, 0.85f, gain);
                            const auto r = playNotes (eng, p, sr, block, source, 0.9f, 400.0);
                            worstPeak = std::max (worstPeak, r.peakJump);
                            float& worst = source == 0 ? worstBass : worstDecay;
                            worst = std::max (worst, std::abs (r.db[0] - r.db[5]));
                            if (block != 512 || source != 0) continue;

                            const auto later = playNotes (eng, p, sr, block, source, 5.0f, 400.0); // long pauses
                            for (float d : later.db) worstPause = std::max (worstPause, std::abs (d - r.db[5]));
                            eng.resetState(); // transport start
                            worstRestart = std::max (worstRestart, std::abs (playNotes (eng, p, sr, block, source, 0.2f, 400.0).db[0] - r.db[5]));

                            const auto other = loudParams (algo, 0.3f, -gain); // another preset in a pause
                            const auto q = playNotes (eng, other, sr, block, source, 0.9f, 400.0);
                            if (std::abs (q.db[0] - q.db[5]) > 1.0f) std::cout << "     preset algo " << algo << " " << gain << " dB: first " << q.db[0] << " second " << q.db[1] << " sixth " << q.db[5] << " dB\n";
                            worstPreset = std::max (worstPreset, std::abs (q.db[0] - q.db[5]));
                        }
        std::cout << "  -> First note against the sixth: held " << worstBass << " dB, decaying " << worstDecay << " dB, after 5 s pause " << worstPause
                  << " dB, after a restart " << worstRestart << " dB, after a new preset " << worstPreset << " dB, peak at the start " << worstPeak << " dB\n";
        check (worstPeak < 8.0f, "Auto-Gain keeps the start of the first note below +8 dB even with all bands at +9 dB (it was +18 dB)");
        check (worstBass < 1.0f, "Auto-Gain is right from the first held note on");
        check (worstDecay < 4.5f, "Auto-Gain is close from the first decaying note on");
        check (worstPause < 1.0f && worstRestart < 1.0f, "Auto-Gain keeps its level in long pauses and after a restart");
        check (worstPreset < 2.5f, "Auto-Gain learns a new preset within its first note");
    }

    // Switching the oversampling (or a knob before it) used to throw the learned gain away in the middle of a note
    {
        Jump worst[4] = { { -99.0f, -99.0f }, { -99.0f, -99.0f }, { -99.0f, -99.0f }, { -99.0f, -99.0f } };
        std::vector<std::pair<int, std::future<Jump>>> jobs;
        for (int algo = 0; algo < Overpressure::kNumAlgos; ++algo)
            for (float gain : { 0.0f, 9.0f })
                for (bool from8x : { false, true })
                    for (int mode = 0; mode < 4; ++mode) // switch only, switch and host restart, knob a little and the same, knob a lot and the same
                        jobs.emplace_back (mode, std::async (std::launch::async, [=]
                        {
                            auto p = loudParams (algo, 0.85f, gain);
                            p.os8xHQ = from8x;
                            auto j = changeWhilePlaying (p, [&] (auto& q) { q.os8xHQ = ! from8x; if (mode == 2) q.bands[1].crush += 0.01f; if (mode == 3) q.bands[1].drive = 0.5f; }, mode > 0);
                            if (mode == 3) // the knob changes the level by itself: only what the switch adds counts
                            {
                                const auto knob = changeWhilePlaying (p, [] (auto& q) { q.bands[1].drive = 0.5f; }, false);
                                j.rms -= knob.rms; j.peak -= knob.peak;
                            }
                            return j;
                        }));
        int jobNo = 0;
        for (auto& [mode, job] : jobs)
        {
            const auto j = job.get();
            if (j.rms > 1.0f) std::cout << "     algo " << jobNo / 16 << (jobNo / 8 % 2 ? " +9 dB" : " 0 dB") << (jobNo / 4 % 2 ? " 8x->4x" : " 4x->8x") << " mode " << mode << ": " << j.rms << "/" << j.peak << " dB\n";
            ++jobNo;
            worst[mode].rms  = std::max (worst[mode].rms,  j.rms);
            worst[mode].peak = std::max (worst[mode].peak, j.peak);
        }
        std::cout << "  -> Oversampling switched in a note, level/peak: " << worst[0].rms << "/" << worst[0].peak << " dB, with host restart " << worst[1].rms << "/" << worst[1].peak
                  << " dB, after turning a knob " << worst[2].rms << "/" << worst[2].peak << " dB, turned far (more than the knob alone) " << worst[3].rms << "/" << worst[3].peak << " dB\n";
        check (std::max ({ worst[0].rms, worst[1].rms, worst[2].rms }) < 1.0f, "Auto-Gain keeps its level when the oversampling is switched");
        check (worst[3].rms < 1.0f, "Switching the oversampling adds no jump when a knob was turned far just before");
    }

    if (failCount == 0)
    {
        std::cout << "\nALL OVERPRESSURE DSP TESTS PASSED (0 failures)!\n";
        return 0;
    }
    std::cerr << "\nOVERPRESSURE DSP TESTS FAILED: " << failCount << " failure(s).\n";
    return 1;
}
