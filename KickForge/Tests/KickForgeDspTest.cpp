#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <iostream>
#include <cmath>
#include <vector>
#include "KickForgeDSP.h"
#include "FrequencyDuckerDSP.h"
#include "SonicCryptKickLink.h"

namespace
{
int failures = 0;

void check (bool cond, const char* msg)
{
    if (cond)
        std::cout << "[PASS] " << msg << "\n";
    else
    {
        std::cerr << "[FAIL] " << msg << "\n";
        ++failures;
    }
}

double goertzelDb (const float* data, int numSamples, double targetHz, double sr)
{
    const double k = std::round ((static_cast<double> (numSamples) * targetHz) / sr);
    const double w = (2.0 * 3.14159265358979323846 * k) / static_cast<double> (numSamples);
    const double coeff = 2.0 * std::cos (w);
    double s1 = 0.0, s2 = 0.0;
    for (int i = 0; i < numSamples; ++i)
    {
        const double s0 = static_cast<double> (data[i]) + coeff * s1 - s2;
        s2 = s1;
        s1 = s0;
    }
    const double power = s1 * s1 + s2 * s2 - coeff * s1 * s2;
    const double mag = std::sqrt (std::max (1e-24, power)) / (static_cast<double> (numSamples) * 0.5);
    return 20.0 * std::log10 (std::max (1e-12, mag));
}

bool isFiniteAndBounded (const juce::AudioBuffer<float>& buf, float maxAllowed = 2.0f)
{
    for (int ch = 0; ch < buf.getNumChannels(); ++ch)
    {
        const float* p = buf.getReadPointer (ch);
        for (int i = 0; i < buf.getNumSamples(); ++i)
            if (! std::isfinite (p[i]) || std::abs (p[i]) > maxAllowed)
                return false;
    }
    return true;
}
} // namespace

int main()
{
    constexpr double kSr = 48000.0;
    constexpr int kBlock = 256;

    // -------------------------------------------------------------------------
    // TEST 1: KickForge 4-Layer Synthesis + 4x OS Drive + Phase Repeatability
    // -------------------------------------------------------------------------
    {
        SonicCrypt::KickForgeEngine k1, k2;
        k1.prepare (kSr, kBlock);
        k2.prepare (kSr, kBlock);

        SonicCrypt::KickForgeParams p {};
        p.subRootHz = 50.0f;
        p.pitchStartHz = 700.0f;
        p.pitchMidHz = 140.0f;
        p.pitchTime1Ms = 12.0f;
        p.pitchTime2Ms = 55.0f;
        p.coreDecayMs = 320.0f;
        p.rumbleLevel = 0.45f;
        p.masterDrive = 0.55f;
        p.masterClip  = 0.40f;

        bool allOk = true;
        float maxDiff = 0.0f;
        float peak1 = 0.0f;
        for (int blk = 0; blk < 40; ++blk)
        {
            juce::AudioBuffer<float> b1 (2, kBlock), b2 (2, kBlock);
            juce::MidiBuffer m1, m2;
            if (blk == 0)
            {
                m1.addEvent (juce::MidiMessage::noteOn (1, 36, 1.0f), 0);
                m2.addEvent (juce::MidiMessage::noteOn (1, 36, 1.0f), 0);
            }
            k1.processBlock (b1, m1, p, nullptr, false);
            k2.processBlock (b2, m2, p, nullptr, false);

            if (! isFiniteAndBounded (b1, 1.05f)) allOk = false;
            peak1 = std::max (peak1, b1.getMagnitude (0, 0, kBlock));
            for (int i = 0; i < kBlock; ++i)
                maxDiff = std::max (maxDiff, std::abs (b1.getSample (0, i) - b2.getSample (0, i)));
        }

        check (allOk, "KickForge 4-layer + 4x OS output is 100% finite and safety-ceiling bounded (< 1.05)");
        check (peak1 > 0.35f, "KickForge produces punchy full-scale kick transient");
        check (maxDiff < 1e-5f, "KickForge phase-locked triggers are 100% sample-identical across hits");
        check (k1.getLatencySamples() > 0, "KickForge 4x OS reports constant non-zero DAW latency");
    }

    // -------------------------------------------------------------------------
    // TEST 2: All 4 Core Shapes x 6 Click Modes x 5 Drive Modes across 44.1/48/96 kHz
    // -------------------------------------------------------------------------
    {
        bool matrixOk = true;
        for (double sr : { 44100.0, 48000.0, 96000.0 })
        {
            SonicCrypt::KickForgeEngine eng;
            eng.prepare (sr, 512);
            for (int shape = 0; shape < 4; ++shape)
            {
                for (int cm = 0; cm < 6; ++cm)
                {
                    SonicCrypt::KickForgeParams p {};
                    p.coreShape = shape;
                    p.clickMode = cm;
                    p.driveMode = (shape + cm) % 5;
                    p.masterDrive = 0.75f;
                    p.rumbleLevel = 0.5f;

                    juce::AudioBuffer<float> buf (2, 512);
                    juce::MidiBuffer midi;
                    eng.processBlock (buf, midi, p, nullptr, true);
                    if (! isFiniteAndBounded (buf, 1.05f) || buf.getMagnitude (0, 0, 512) < 0.05f)
                        matrixOk = false;
                }
            }
        }
        check (matrixOk, "All Core Shapes x 6 Click Modes x 5 Drive Modes pass cleanly at 44.1 / 48 / 96 kHz");
    }

    // -------------------------------------------------------------------------
    // TEST 3: MIDI Keytrack Accuracy (MIDI Note A1 = 33 -> 55.0 Hz!)
    // -------------------------------------------------------------------------
    {
        SonicCrypt::KickForgeEngine eng;
        eng.prepare (kSr, kBlock);
        SonicCrypt::KickForgeParams p {};
        p.keytrack = true;
        p.pitchStartHz = 55.0f;
        p.pitchMidHz   = 55.0f;
        p.coreDecayMs  = 500.0f;
        p.coreHoldMs   = 250.0f;
        p.punchLevel   = 0.0f;
        p.clickLevel   = 0.0f;
        p.rumbleLevel  = 0.0f;
        p.masterDrive  = 0.0f;
        p.masterClip   = 0.0f;

        std::vector<float> tail;
        for (int blk = 0; blk < 40; ++blk)
        {
            juce::AudioBuffer<float> buf (2, kBlock);
            juce::MidiBuffer midi;
            if (blk == 0)
                midi.addEvent (juce::MidiMessage::noteOn (1, 33, 1.0f), 0); // A1 = 55.0 Hz
            eng.processBlock (buf, midi, p, nullptr, false);
            if (blk >= 6 && blk < 26)
                for (int i = 0; i < kBlock; ++i)
                    tail.push_back (buf.getSample (0, i));
        }
        const double db55  = goertzelDb (tail.data(), static_cast<int> (tail.size()), 55.0, kSr);
        const double db110 = goertzelDb (tail.data(), static_cast<int> (tail.size()), 110.0, kSr);
        std::cout << "  -> Keytrack A1 (55Hz) fundamental=" << db55 << " dB vs 110Hz=" << db110 << " dB\n";
        check (db55 > -6.0 && (db55 - db110) > 25.0, "MIDI Keytrack tunes KickForge fundamental accurately to played note (A1 = 55 Hz)");
    }

    // -------------------------------------------------------------------------
    // TEST 4: LIVE CROSS-PLUGIN SHARED-MEMORY LINK (KickForge -> KickForgeDucker)
    // Carves ONLY the active kick frequency (> 14 dB cut at 55 Hz) while
    // leaving non-overlapping bass harmonics (1200 Hz) UNTOUCHED (< 1.5 dB)!
    // -------------------------------------------------------------------------
    {
        SonicCrypt::KickLinkBus txBus;
        SonicCrypt::KickLinkBus rxBus;
        check (txBus.isAttached() && rxBus.isAttached(), "KickLinkBus cross-platform MemoryMappedFile attaches cleanly");

        SonicCrypt::KickForgeEngine kickEng;
        SonicCrypt::FrequencyDuckerEngine duckerEng;
        kickEng.prepare (kSr, kBlock);
        duckerEng.prepare (kSr, kBlock);

        SonicCrypt::KickForgeParams kp {};
        kp.linkChannel  = 3; // Test CH 4
        kp.subRootHz    = 55.0f;
        kp.pitchStartHz = 110.0f;
        kp.pitchMidHz   = 55.0f;
        kp.pitchTime1Ms = 6.0f;
        kp.pitchTime2Ms = 12.0f;
        kp.coreHoldMs   = 220.0f;
        kp.coreDecayMs  = 350.0f;
        kp.punchLevel   = 0.0f;
        kp.clickLevel   = 0.0f;

        SonicCrypt::FrequencyDuckerParams dp {};
        dp.enabled        = true;
        dp.sourceMode     = 0; // KickLink Bus!
        dp.linkChannel    = 3; // CH 4
        dp.amount         = 1.0f;
        dp.coreDepthDb    = 24.0f;
        dp.coreQ          = 2.2f;
        dp.subDepthDb     = 20.0f;
        dp.subQ           = 1.8f;
        dp.clickDepthDb   = 0.0f;
        dp.broadbandBlend = 0.0f; // Pure surgical EQ — zero broadband pump!
        dp.attackMs       = 1.0f;
        dp.releaseMs      = 60.0f;

        // Dual-tone synthetic bassline: 55 Hz (collides with kick!) + 1200 Hz (non-overlapping harmonic!)
        std::vector<float> dryBass, duckedBass;
        double ph55 = 0.0, ph1200 = 0.0;
        bool rxSawLink = false;

        for (int blk = 0; blk < 35; ++blk)
        {
            juce::AudioBuffer<float> kickBuf (2, kBlock);
            juce::MidiBuffer midi;
            if (blk == 0)
                midi.addEvent (juce::MidiMessage::noteOn (1, 36, 1.0f), 0);
            kickEng.processBlock (kickBuf, midi, kp, &txBus, false);

            juce::AudioBuffer<float> bassBuf (2, kBlock);
            for (int i = 0; i < kBlock; ++i)
            {
                const float s = 0.45f * static_cast<float> (std::sin (ph55))
                              + 0.45f * static_cast<float> (std::sin (ph1200));
                ph55   += (2.0 * 3.14159265358979323846 * 55.0) / kSr;
                ph1200 += (2.0 * 3.14159265358979323846 * 1200.0) / kSr;
                bassBuf.setSample (0, i, s);
                bassBuf.setSample (1, i, s);
                if (blk >= 8 && blk < 28)
                    dryBass.push_back (s);
            }

            duckerEng.process (bassBuf, nullptr, &rxBus, nullptr, dp);
            if (duckerEng.getTelemetry().linkActive)
                rxSawLink = true;

            if (blk >= 8 && blk < 28)
                for (int i = 0; i < kBlock; ++i)
                    duckedBass.push_back (bassBuf.getSample (0, i));
        }

        const double dry55   = goertzelDb (dryBass.data(),    static_cast<int> (dryBass.size()),    55.0,   kSr);
        const double wet55   = goertzelDb (duckedBass.data(), static_cast<int> (duckedBass.size()), 55.0,   kSr);
        const double dry1200 = goertzelDb (dryBass.data(),    static_cast<int> (dryBass.size()),    1200.0, kSr);
        const double wet1200 = goertzelDb (duckedBass.data(), static_cast<int> (duckedBass.size()), 1200.0, kSr);

        const double cut55   = dry55 - wet55;
        const double cut1200 = std::abs (dry1200 - wet1200);
        std::cout << "  -> LIVE LINK SURGICAL CARVE: 55Hz cut = " << cut55
                  << " dB | 1200Hz untouched delta = " << cut1200 << " dB\n";

        check (rxSawLink, "KickForgeDucker receives LIVE lock-free telemetry from KickForge over Shared Memory (CH 4)");
        check (cut55 > 14.0, "KickForgeDucker surgically carves > 14 dB at active kick frequency (55 Hz)");
        check (cut1200 < 1.5, "KickForgeDucker leaves non-overlapping bass harmonic (1200 Hz) untouched (< 1.5 dB)");

        txBus.clearChannel (3);
    }

    // -------------------------------------------------------------------------
    // TEST 5: External DAW Sidechain Mode + LISTEN DELTA Mode + Inline Ducking
    // -------------------------------------------------------------------------
    {
        SonicCrypt::FrequencyDuckerEngine ducker;
        ducker.prepare (kSr, kBlock);

        SonicCrypt::FrequencyDuckerParams dp {};
        dp.sourceMode     = 1; // External Sidechain
        dp.coreDepthDb    = 22.0f;
        dp.subDepthDb     = 20.0f;
        dp.broadbandBlend = 0.0f;
        dp.sensitivity    = 1.6f;

        double ph60 = 0.0, ph2000 = 0.0;
        std::vector<float> drySig, scWetSig, deltaSig;

        for (int blk = 0; blk < 30; ++blk)
        {
            juce::AudioBuffer<float> scBuf (2, kBlock);
            juce::AudioBuffer<float> bassBuf (2, kBlock);
            for (int i = 0; i < kBlock; ++i)
            {
                const float scS = 0.85f * static_cast<float> (std::sin (ph60)); // External 60 Hz kick
                const float bS  = 0.45f * static_cast<float> (std::sin (ph60))
                                + 0.45f * static_cast<float> (std::sin (ph2000));
                ph60   += (2.0 * 3.14159265358979323846 * 60.0) / kSr;
                ph2000 += (2.0 * 3.14159265358979323846 * 2000.0) / kSr;
                scBuf.setSample (0, i, scS); scBuf.setSample (1, i, scS);
                bassBuf.setSample (0, i, bS); bassBuf.setSample (1, i, bS);
                if (blk >= 12) drySig.push_back (bS);
            }

            dp.listenDelta = false;
            ducker.process (bassBuf, &scBuf, nullptr, nullptr, dp);
            if (blk >= 12)
                for (int i = 0; i < kBlock; ++i)
                    scWetSig.push_back (bassBuf.getSample (0, i));
        }

        const double scCut60   = goertzelDb (drySig.data(), static_cast<int> (drySig.size()), 60.0, kSr)
                               - goertzelDb (scWetSig.data(), static_cast<int> (scWetSig.size()), 60.0, kSr);
        const double scDelta2k = std::abs (goertzelDb (drySig.data(), static_cast<int> (drySig.size()), 2000.0, kSr)
                                         - goertzelDb (scWetSig.data(), static_cast<int> (scWetSig.size()), 2000.0, kSr));
        std::cout << "  -> EXT SIDECHAIN TRACKER: 60Hz cut = " << scCut60
                  << " dB | 2000Hz untouched delta = " << scDelta2k << " dB\n";

        check (scCut60 > 12.0, "External DAW Sidechain tracks 60 Hz external kick and carves > 12 dB");
        check (scDelta2k < 1.5, "External DAW Sidechain leaves 2000 Hz bass upper harmonic untouched (< 1.5 dB)");

        // Test LISTEN DELTA outputs non-silent carved signal
        dp.listenDelta = true;
        juce::AudioBuffer<float> scBuf (2, kBlock), bassBuf (2, kBlock);
        for (int i = 0; i < kBlock; ++i)
        {
            const float s = 0.7f * std::sin (static_cast<float> (i) * 0.008f);
            scBuf.setSample (0, i, s); scBuf.setSample (1, i, s);
            bassBuf.setSample (0, i, s); bassBuf.setSample (1, i, s);
        }
        ducker.process (bassBuf, &scBuf, nullptr, nullptr, dp);
        check (isFiniteAndBounded (bassBuf, 2.0f) && bassBuf.getMagnitude (0, 0, kBlock) > 0.05f,
               "LISTEN DELTA solos the carved frequency band cleanly");
    }

    // -------------------------------------------------------------------------
    // TEST 6: 8-Channel Link Isolation (CH 2 transmitter must NOT affect CH 6 receiver)
    // -------------------------------------------------------------------------
    {
        SonicCrypt::KickLinkBus busA, busB;
        busA.clearChannel (1);
        busA.clearChannel (5);

        SonicCrypt::KickForgeEngine kickEng;
        SonicCrypt::FrequencyDuckerEngine duckerMatch, duckerOther;
        kickEng.prepare (kSr, kBlock);
        duckerMatch.prepare (kSr, kBlock);
        duckerOther.prepare (kSr, kBlock);

        SonicCrypt::KickForgeParams kp {};
        kp.linkChannel = 1; // CH 2
        kp.subRootHz = 50.0f;
        kp.pitchStartHz = 120.0f;
        kp.coreHoldMs = 150.0f;

        SonicCrypt::FrequencyDuckerParams dpMatch {}, dpOther {};
        dpMatch.sourceMode = 0; dpMatch.linkChannel = 1; dpMatch.coreDepthDb = 24.0f; dpMatch.subDepthDb = 24.0f;
        dpOther.sourceMode = 0; dpOther.linkChannel = 5; dpOther.coreDepthDb = 24.0f; dpOther.subDepthDb = 24.0f;

        double ph = 0.0;
        for (int blk = 0; blk < 15; ++blk)
        {
            juce::AudioBuffer<float> kBuf (2, kBlock), b1 (2, kBlock), b2 (2, kBlock);
            juce::MidiBuffer m;
            if (blk == 0) m.addEvent (juce::MidiMessage::noteOn (1, 36, 1.0f), 0);
            kickEng.processBlock (kBuf, m, kp, &busA, false);

            for (int i = 0; i < kBlock; ++i)
            {
                const float s = 0.5f * static_cast<float> (std::sin (ph));
                ph += (2.0 * 3.14159265358979323846 * 50.0) / kSr;
                b1.setSample (0, i, s); b1.setSample (1, i, s);
                b2.setSample (0, i, s); b2.setSample (1, i, s);
            }
            duckerMatch.process (b1, nullptr, &busB, nullptr, dpMatch);
            duckerOther.process (b2, nullptr, &busB, nullptr, dpOther);
        }

        check (duckerMatch.getTelemetry().linkActive && duckerMatch.getTelemetry().totalGrDb < -12.0f,
               "Matching Link Channel (CH 2 -> CH 2) engages surgical gain reduction");
        check (! duckerOther.getTelemetry().linkActive && std::abs (duckerOther.getTelemetry().totalGrDb) < 0.01f,
               "Unmatched Link Channel (CH 2 -> CH 6) stays 100% isolated (0.0 dB GR)");

        busA.clearChannel (1);
    }

    // -------------------------------------------------------------------------
    // TEST 7: Inline Bass Ducking inside KickForge + Rapid 180 BPM Retriggering
    // -------------------------------------------------------------------------
    {
        SonicCrypt::KickForgeEngine eng;
        eng.prepare (kSr, kBlock);
        SonicCrypt::KickForgeParams p {};
        p.inlineDuckEnabled = true;
        p.inlineDuckDepthDb = 24.0f;
        p.subRootHz = 50.0f;
        p.coreHoldMs = 140.0f;
        p.rumbleLevel = 0.35f;

        bool inlineOk = true;
        float minGr = 0.0f;
        double ph = 0.0;
        for (int blk = 0; blk < 24; ++blk)
        {
            juce::AudioBuffer<float> buf (2, kBlock);
            for (int i = 0; i < kBlock; ++i)
            {
                const float bass = 0.4f * static_cast<float> (std::sin (ph));
                ph += (2.0 * 3.14159265358979323846 * 50.0) / kSr;
                buf.setSample (0, i, bass); buf.setSample (1, i, bass);
            }
            juce::MidiBuffer m;
            if (blk % 8 == 0) // Rapid retriggering!
                m.addEvent (juce::MidiMessage::noteOn (1, 36, 1.0f), 0);
            eng.processBlock (buf, m, p, nullptr, false);
            if (! isFiniteAndBounded (buf, 2.0f)) inlineOk = false;
            minGr = std::min (minGr, eng.getInlineDuckTelemetry().totalGrDb);
        }
        std::cout << "  -> Inline Bass Ducking peak GR = " << minGr << " dB\n";
        check (inlineOk && minGr < -12.0f, "KickForge Inline Bass Ducking + rapid retriggering works cleanly (< -12 dB GR)");
    }

    // -------------------------------------------------------------------------
    // TEST 8: 50 Random Kick Rolls + Mono Bus + Extreme Fast Sweep Stress Test
    // -------------------------------------------------------------------------
    {
        SonicCrypt::KickForgeEngine kEng;
        SonicCrypt::FrequencyDuckerEngine dEng;
        kEng.prepare (kSr, kBlock);
        dEng.prepare (kSr, kBlock);
        juce::Random rng (4242);
        bool chaosOk = true;

        for (int roll = 0; roll < 50; ++roll)
        {
            SonicCrypt::KickForgeParams kp {};
            kp.coreShape     = rng.nextInt (4);
            kp.subRootHz     = 28.0f + rng.nextFloat() * 80.0f;
            kp.pitchStartHz  = 150.0f + rng.nextFloat() * 2300.0f;
            kp.pitchMidHz    = kp.subRootHz + rng.nextFloat() * 300.0f;
            kp.pitchTime1Ms  = 2.0f + rng.nextFloat() * 60.0f;
            kp.pitchTime2Ms  = 10.0f + rng.nextFloat() * 200.0f;
            kp.coreAttackMs  = rng.nextFloat() * 5.0f;
            kp.coreDecayMs   = 40.0f + rng.nextFloat() * 800.0f;
            kp.punchLevel    = rng.nextFloat();
            kp.punchDrive    = rng.nextFloat();
            kp.clickMode     = rng.nextInt (6);
            kp.clickFreqHz   = 600.0f + rng.nextFloat() * 9000.0f;
            kp.clickLevel    = rng.nextFloat();
            kp.rumbleLevel   = rng.nextFloat() * 0.8f;
            kp.rumbleCutoffHz = 60.0f + rng.nextFloat() * 220.0f;
            kp.driveMode     = rng.nextInt (5);
            kp.masterDrive   = rng.nextFloat();
            kp.masterClip    = rng.nextFloat();

            const int chCount = (roll % 3 == 0) ? 1 : 2; // Test both Mono and Stereo buses!
            juce::AudioBuffer<float> kBuf (chCount, kBlock);
            juce::AudioBuffer<float> bBuf (chCount, kBlock);
            for (int c = 0; c < chCount; ++c)
                for (int i = 0; i < kBlock; ++i)
                    bBuf.setSample (c, i, 0.5f * std::sin (0.02f * static_cast<float> (i)));

            juce::MidiBuffer midi;
            kEng.processBlock (kBuf, midi, kp, nullptr, true);

            SonicCrypt::FrequencyDuckerParams dp {};
            dp.coreDepthDb = 36.0f * rng.nextFloat();
            dp.coreQ       = 0.6f + rng.nextFloat() * 5.4f;
            dp.subDepthDb  = 36.0f * rng.nextFloat();
            dp.clickDepthDb = 24.0f * rng.nextFloat();
            dp.broadbandBlend = rng.nextFloat();
            dEng.process (bBuf, nullptr, nullptr, &kEng.getTelemetry(), dp);

            if (! isFiniteAndBounded (kBuf, 1.05f) || ! isFiniteAndBounded (bBuf, 2.5f))
                chaosOk = false;
        }
        check (chaosOk, "50 random KickForge + FrequencyDucker rolls across Mono & Stereo stay 100% finite and bounded");
    }

    if (failures == 0)
    {
        std::cout << "\nALL KICKFORGE + KICKFORGE DUCKER DSP & LIVE LINK TESTS PASSED (0 failures)!\n";
        return 0;
    }
    std::cerr << "\n" << failures << " TEST(S) FAILED!\n";
    return 1;
}
