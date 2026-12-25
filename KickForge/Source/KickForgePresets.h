#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <map>

namespace SonicCrypt
{

struct KickForgePreset
{
    juce::String name;
    juce::String category;
    juce::String description;
    std::map<juce::String, float> values;
};

inline std::vector<KickForgePreset> getKickForgeFactoryPresets()
{
    return {
        // --- HARD TECHNO & INDUSTRIAL ---
        { "Warehouse Rumble G1", "Hard Techno", "Deep Berghain warehouse kick with auto-ducked 1/16 industrial rumble",
          { { "coreShape", 1.0f }, { "pitchStartHz", 820.0f }, { "pitchMidHz", 145.0f }, { "subRootHz", 49.0f },
            { "pitchTime1Ms", 12.0f }, { "pitchTime2Ms", 65.0f }, { "coreHoldMs", 28.0f }, { "coreDecayMs", 310.0f },
            { "punchFreqHz", 155.0f }, { "punchLevel", 0.55f }, { "punchDrive", 0.55f },
            { "clickMode", 5.0f }, { "clickFreqHz", 3800.0f }, { "clickDecayMs", 11.0f }, { "clickLevel", 0.50f },
            { "rumbleLevel", 0.58f }, { "rumbleCutoffHz", 125.0f }, { "rumbleDecay", 0.68f }, { "rumbleDrive", 0.65f },
            { "rumbleDuck", 0.88f }, { "rumbleSync", 1.0f }, { "driveMode", 2.0f }, { "masterDrive", 0.42f }, { "masterClip", 0.35f } } },

        { "Schranz Hammer F1", "Hard Techno", "Relentless clipped industrial schranz punch at 43.7 Hz",
          { { "coreShape", 3.0f }, { "pitchStartHz", 1250.0f }, { "pitchMidHz", 190.0f }, { "subRootHz", 43.7f },
            { "pitchTime1Ms", 9.0f }, { "pitchTime2Ms", 48.0f }, { "coreHoldMs", 35.0f }, { "coreDecayMs", 240.0f },
            { "punchFreqHz", 195.0f }, { "punchLevel", 0.72f }, { "punchDrive", 0.82f },
            { "clickMode", 3.0f }, { "clickFreqHz", 4400.0f }, { "clickDecayMs", 9.0f }, { "clickLevel", 0.62f },
            { "rumbleLevel", 0.48f }, { "rumbleCutoffHz", 145.0f }, { "rumbleDrive", 0.80f }, { "rumbleDuck", 0.90f },
            { "driveMode", 3.0f }, { "masterDrive", 0.68f }, { "masterClip", 0.55f }, { "masterTone", 0.18f } } },

        { "Industrial Piston A1", "Hard Techno", "Metallic FM transient slamming into an overdriven 55 Hz core",
          { { "coreShape", 2.0f }, { "pitchStartHz", 1100.0f }, { "pitchMidHz", 170.0f }, { "subRootHz", 55.0f },
            { "pitchTime1Ms", 11.0f }, { "pitchTime2Ms", 52.0f }, { "coreHoldMs", 22.0f }, { "coreDecayMs", 260.0f },
            { "punchFreqHz", 180.0f }, { "punchLevel", 0.60f }, { "punchDrive", 0.70f },
            { "clickMode", 3.0f }, { "clickFreqHz", 5200.0f }, { "clickDecayMs", 16.0f }, { "clickLevel", 0.68f },
            { "rumbleLevel", 0.40f }, { "rumbleCutoffHz", 115.0f }, { "rumbleSync", 3.0f },
            { "driveMode", 3.0f }, { "masterDrive", 0.55f }, { "masterClip", 0.45f } } },

        { "Dark Bunker 145", "Hard Techno", "Tight fast-decay peak-time techno kick built for 145+ BPM",
          { { "coreShape", 1.0f }, { "pitchStartHz", 950.0f }, { "pitchMidHz", 160.0f }, { "subRootHz", 51.9f },
            { "pitchTime1Ms", 10.0f }, { "pitchTime2Ms", 42.0f }, { "coreHoldMs", 18.0f }, { "coreDecayMs", 205.0f },
            { "punchFreqHz", 170.0f }, { "punchDecayMs", 55.0f }, { "punchLevel", 0.58f },
            { "clickMode", 5.0f }, { "clickFreqHz", 4100.0f }, { "clickDecayMs", 8.0f }, { "clickLevel", 0.55f },
            { "rumbleLevel", 0.42f }, { "rumbleCutoffHz", 110.0f }, { "rumbleDecay", 0.52f }, { "rumbleDuck", 0.92f },
            { "driveMode", 1.0f }, { "masterDrive", 0.48f }, { "masterClip", 0.40f } } },

        { "Gabber Overdrive", "Hard Techno", "Brutal wavefolded distortion kick with huge midrange crunch",
          { { "coreShape", 3.0f }, { "pitchStartHz", 1600.0f }, { "pitchMidHz", 240.0f }, { "subRootHz", 49.0f },
            { "pitchTime1Ms", 14.0f }, { "pitchTime2Ms", 85.0f }, { "coreHoldMs", 60.0f }, { "coreDecayMs", 360.0f },
            { "punchFreqHz", 220.0f }, { "punchLevel", 0.75f }, { "punchDrive", 0.95f },
            { "clickMode", 5.0f }, { "clickFreqHz", 5500.0f }, { "clickLevel", 0.65f },
            { "rumbleLevel", 0.15f }, { "driveMode", 4.0f }, { "masterDrive", 0.78f }, { "masterClip", 0.72f } } },

        // --- EBM / DARKWAVE / SYNTHPOP ---
        { "EBM Concrete E1", "EBM & Dark", "Dry muscular 41.2 Hz EBM stomper that slices through sawtooth basslines",
          { { "coreShape", 2.0f }, { "pitchStartHz", 560.0f }, { "pitchMidHz", 130.0f }, { "subRootHz", 41.2f },
            { "pitchTime1Ms", 13.0f }, { "pitchTime2Ms", 58.0f }, { "coreHoldMs", 24.0f }, { "coreDecayMs", 250.0f },
            { "punchFreqHz", 145.0f }, { "punchLevel", 0.64f }, { "punchDrive", 0.48f },
            { "clickMode", 2.0f }, { "clickFreqHz", 2600.0f }, { "clickDecayMs", 13.0f }, { "clickLevel", 0.48f },
            { "rumbleLevel", 0.0f }, { "driveMode", 1.0f }, { "masterDrive", 0.36f }, { "masterClip", 0.30f } } },

        { "Darkwave 80s Punch", "EBM & Dark", "Analog Linn/Oberheim style thump with crisp rim transient",
          { { "coreShape", 1.0f }, { "pitchStartHz", 420.0f }, { "pitchMidHz", 125.0f }, { "subRootHz", 55.0f },
            { "pitchTime1Ms", 16.0f }, { "pitchTime2Ms", 62.0f }, { "coreHoldMs", 14.0f }, { "coreDecayMs", 215.0f },
            { "punchFreqHz", 135.0f }, { "punchLevel", 0.55f }, { "punchDrive", 0.25f },
            { "clickMode", 2.0f }, { "clickFreqHz", 2200.0f }, { "clickDecayMs", 15.0f }, { "clickLevel", 0.52f },
            { "rumbleLevel", 0.0f }, { "driveMode", 1.0f }, { "masterDrive", 0.24f }, { "masterTone", 0.10f } } },

        { "Gothic Cathedral Sub", "EBM & Dark", "Cavernous slow-decay sub kick with dark diffused tail",
          { { "coreShape", 0.0f }, { "pitchStartHz", 380.0f }, { "pitchMidHz", 95.0f }, { "subRootHz", 43.7f },
            { "pitchTime1Ms", 20.0f }, { "pitchTime2Ms", 90.0f }, { "coreHoldMs", 40.0f }, { "coreDecayMs", 480.0f },
            { "punchFreqHz", 115.0f }, { "punchLevel", 0.35f },
            { "clickMode", 1.0f }, { "clickFreqHz", 1800.0f }, { "clickDecayMs", 22.0f }, { "clickLevel", 0.30f },
            { "rumbleLevel", 0.38f }, { "rumbleCutoffHz", 105.0f }, { "rumbleDecay", 0.78f }, { "rumbleSync", 2.0f },
            { "driveMode", 1.0f }, { "masterDrive", 0.22f } } },

        { "Aggrotech Laser", "EBM & Dark", "Ultra-fast high-start pitch zap with surgical transient snap",
          { { "coreShape", 3.0f }, { "pitchStartHz", 1850.0f }, { "pitchMidHz", 210.0f }, { "subRootHz", 51.9f },
            { "pitchTime1Ms", 7.0f }, { "pitchTime2Ms", 38.0f }, { "coreHoldMs", 15.0f }, { "coreDecayMs", 220.0f },
            { "punchFreqHz", 190.0f }, { "punchLevel", 0.58f }, { "punchDrive", 0.65f },
            { "clickMode", 5.0f }, { "clickFreqHz", 6200.0f }, { "clickDecayMs", 7.0f }, { "clickLevel", 0.64f },
            { "rumbleLevel", 0.0f }, { "driveMode", 2.0f }, { "masterDrive", 0.52f }, { "masterClip", 0.48f } } },

        // --- PSYTRANCE & TRANCE ---
        { "Psytrance Laser F#1", "Psytrance", "Razor-clean 46.25 Hz phase-locked psy kick built to pair with KickForge Ducker",
          { { "coreShape", 0.0f }, { "pitchStartHz", 1400.0f }, { "pitchMidHz", 175.0f }, { "subRootHz", 46.25f },
            { "pitchTime1Ms", 6.5f }, { "pitchTime2Ms", 34.0f }, { "pitchCurve", 0.45f },
            { "coreAttackMs", 0.2f }, { "coreHoldMs", 12.0f }, { "coreDecayMs", 165.0f }, { "coreAmpCurve", 1.1f },
            { "punchFreqHz", 150.0f }, { "punchDecayMs", 42.0f }, { "punchLevel", 0.25f },
            { "clickMode", 0.0f }, { "clickFreqHz", 4800.0f }, { "clickDecayMs", 5.0f }, { "clickLevel", 0.42f },
            { "rumbleLevel", 0.0f }, { "driveMode", 0.0f }, { "masterDrive", 0.14f }, { "masterClip", 0.22f } } },

        { "Full-On Snap G1", "Psytrance", "Tight rolling 49 Hz kick with crisp 5 kHz top click",
          { { "coreShape", 0.0f }, { "pitchStartHz", 1650.0f }, { "pitchMidHz", 190.0f }, { "subRootHz", 49.0f },
            { "pitchTime1Ms", 6.0f }, { "pitchTime2Ms", 29.0f }, { "pitchCurve", 0.42f },
            { "coreHoldMs", 10.0f }, { "coreDecayMs", 145.0f },
            { "punchLevel", 0.20f }, { "clickMode", 0.0f }, { "clickFreqHz", 5200.0f }, { "clickDecayMs", 4.5f }, { "clickLevel", 0.48f },
            { "rumbleLevel", 0.0f }, { "driveMode", 0.0f }, { "masterDrive", 0.18f }, { "masterClip", 0.25f } } },

        { "Uplifting Trance F1", "Psytrance", "Warm round chest-hitting trance kick with smooth body",
          { { "coreShape", 1.0f }, { "pitchStartHz", 720.0f }, { "pitchMidHz", 135.0f }, { "subRootHz", 43.7f },
            { "pitchTime1Ms", 11.0f }, { "pitchTime2Ms", 55.0f }, { "coreHoldMs", 20.0f }, { "coreDecayMs", 240.0f },
            { "punchFreqHz", 140.0f }, { "punchLevel", 0.44f }, { "punchDrive", 0.22f },
            { "clickMode", 1.0f }, { "clickFreqHz", 3600.0f }, { "clickDecayMs", 10.0f }, { "clickLevel", 0.36f },
            { "rumbleLevel", 0.0f }, { "driveMode", 1.0f }, { "masterDrive", 0.22f }, { "masterClip", 0.20f } } },

        // --- HOUSE & CLASSIC MACHINES ---
        { "Classic 909 Punch", "House & Analog", "Iconic TR-909 inspired punchy mid-chest kick",
          { { "coreShape", 1.0f }, { "pitchStartHz", 520.0f }, { "pitchMidHz", 145.0f }, { "subRootHz", 52.0f },
            { "pitchTime1Ms", 12.0f }, { "pitchTime2Ms", 60.0f }, { "coreHoldMs", 18.0f }, { "coreDecayMs", 230.0f },
            { "punchFreqHz", 155.0f }, { "punchDecayMs", 70.0f }, { "punchLevel", 0.50f }, { "punchDrive", 0.30f },
            { "clickMode", 0.0f }, { "clickFreqHz", 2900.0f }, { "clickDecayMs", 9.0f }, { "clickLevel", 0.46f },
            { "rumbleLevel", 0.0f }, { "driveMode", 1.0f }, { "masterDrive", 0.28f }, { "masterClip", 0.24f } } },

        { "Deep 808 Sub Boom", "House & Analog", "Long singing 808 sub bass kick with MIDI Keytrack enabled",
          { { "coreShape", 0.0f }, { "pitchStartHz", 240.0f }, { "pitchMidHz", 85.0f }, { "subRootHz", 41.2f }, { "keytrack", 1.0f },
            { "pitchTime1Ms", 14.0f }, { "pitchTime2Ms", 45.0f }, { "coreHoldMs", 90.0f }, { "coreDecayMs", 880.0f }, { "coreAmpCurve", 1.35f },
            { "punchLevel", 0.12f }, { "clickMode", 0.0f }, { "clickFreqHz", 1900.0f }, { "clickDecayMs", 6.0f }, { "clickLevel", 0.22f },
            { "rumbleLevel", 0.0f }, { "driveMode", 1.0f }, { "masterDrive", 0.26f }, { "masterClip", 0.15f } } },

        { "Tech House Knock", "House & Analog", "Short bouncy club kick leaving huge room for rolling basslines",
          { { "coreShape", 1.0f }, { "pitchStartHz", 620.0f }, { "pitchMidHz", 150.0f }, { "subRootHz", 55.0f },
            { "pitchTime1Ms", 10.0f }, { "pitchTime2Ms", 42.0f }, { "coreHoldMs", 14.0f }, { "coreDecayMs", 185.0f },
            { "punchFreqHz", 160.0f }, { "punchDecayMs", 55.0f }, { "punchLevel", 0.56f },
            { "clickMode", 4.0f }, { "clickFreqHz", 3200.0f }, { "clickDecayMs", 8.0f }, { "clickLevel", 0.44f },
            { "rumbleLevel", 0.0f }, { "driveMode", 1.0f }, { "masterDrive", 0.30f }, { "masterClip", 0.28f } } },

        { "Melodic House Warmth", "House & Analog", "Silky low-mid warmth with subtle vinyl transient",
          { { "coreShape", 0.0f }, { "pitchStartHz", 360.0f }, { "pitchMidHz", 110.0f }, { "subRootHz", 49.0f },
            { "pitchTime1Ms", 15.0f }, { "pitchTime2Ms", 68.0f }, { "coreHoldMs", 22.0f }, { "coreDecayMs", 290.0f },
            { "punchFreqHz", 125.0f }, { "punchLevel", 0.34f }, { "punchDrive", 0.15f },
            { "clickMode", 4.0f }, { "clickFreqHz", 2400.0f }, { "clickDecayMs", 12.0f }, { "clickLevel", 0.32f },
            { "rumbleLevel", 0.0f }, { "driveMode", 1.0f }, { "masterDrive", 0.18f } } },

        // --- BASS MUSIC / DNB / TRAP ---
        { "DnB Neuro Thump", "Bass & Trap", "Ultra-tight high-punch 65 Hz DnB kick that sits cleanly above reese subs",
          { { "coreShape", 2.0f }, { "pitchStartHz", 980.0f }, { "pitchMidHz", 195.0f }, { "subRootHz", 65.4f },
            { "pitchTime1Ms", 7.0f }, { "pitchTime2Ms", 28.0f }, { "coreHoldMs", 10.0f }, { "coreDecayMs", 130.0f },
            { "punchFreqHz", 190.0f }, { "punchDecayMs", 45.0f }, { "punchLevel", 0.68f }, { "punchDrive", 0.55f },
            { "clickMode", 5.0f }, { "clickFreqHz", 4500.0f }, { "clickDecayMs", 7.0f }, { "clickLevel", 0.56f },
            { "rumbleLevel", 0.0f }, { "driveMode", 2.0f }, { "masterDrive", 0.44f }, { "masterClip", 0.46f } } },

        { "Trap Clipping 808", "Bass & Trap", "Keytracked distorted trap sub with hard-clipping upper harmonics",
          { { "coreShape", 3.0f }, { "pitchStartHz", 310.0f }, { "pitchMidHz", 95.0f }, { "subRootHz", 38.9f }, { "keytrack", 1.0f },
            { "pitchTime1Ms", 12.0f }, { "pitchTime2Ms", 40.0f }, { "coreHoldMs", 120.0f }, { "coreDecayMs", 950.0f },
            { "punchLevel", 0.22f }, { "clickMode", 0.0f }, { "clickFreqHz", 2500.0f }, { "clickLevel", 0.28f },
            { "rumbleLevel", 0.0f }, { "driveMode", 2.0f }, { "masterDrive", 0.58f }, { "masterClip", 0.50f } } },

        { "Dubstep Stomp G1", "Bass & Trap", "Massive chest-slamming 100 Hz mid punch with tight tail",
          { { "coreShape", 2.0f }, { "pitchStartHz", 1050.0f }, { "pitchMidHz", 180.0f }, { "subRootHz", 55.0f },
            { "pitchTime1Ms", 8.0f }, { "pitchTime2Ms", 36.0f }, { "coreHoldMs", 14.0f }, { "coreDecayMs", 160.0f },
            { "punchFreqHz", 175.0f }, { "punchLevel", 0.72f }, { "punchDrive", 0.62f },
            { "clickMode", 1.0f }, { "clickFreqHz", 5000.0f }, { "clickDecayMs", 11.0f }, { "clickLevel", 0.54f },
            { "rumbleLevel", 0.0f }, { "driveMode", 2.0f }, { "masterDrive", 0.50f }, { "masterClip", 0.52f } } },

        { "Clean Sine Calibration", "Utility", "Pure 50 Hz sine kick for testing KickForge Ducker frequency tracking",
          { { "coreShape", 0.0f }, { "pitchStartHz", 450.0f }, { "pitchMidHz", 120.0f }, { "subRootHz", 50.0f },
            { "pitchTime1Ms", 14.0f }, { "pitchTime2Ms", 65.0f }, { "coreHoldMs", 30.0f }, { "coreDecayMs", 340.0f },
            { "punchLevel", 0.0f }, { "clickLevel", 0.15f }, { "rumbleLevel", 0.0f },
            { "driveMode", 0.0f }, { "masterDrive", 0.0f }, { "masterClip", 0.0f } } },
    };
}

} // namespace SonicCrypt
