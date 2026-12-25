#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <map>

namespace SonicCrypt
{

struct KickForgeDuckerPreset
{
    juce::String name;
    juce::String category;
    juce::String description;
    std::map<juce::String, float> values;
};

inline std::vector<KickForgeDuckerPreset> getKickForgeDuckerFactoryPresets()
{
    return {
        { "Surgical Sweep Carve", "Surgical", "Pure frequency-tracking notch following KickForge's live pitch sweep â€” zero pumping!",
          { { "sourceMode", 0.0f }, { "amount", 1.0f }, { "coreDepthDb", 22.0f }, { "coreQ", 2.1f },
            { "subDepthDb", 18.0f }, { "subQ", 1.6f }, { "clickDepthDb", 10.0f }, { "clickQ", 2.2f },
            { "broadbandBlend", 0.0f }, { "attackMs", 1.2f }, { "releaseMs", 65.0f }, { "sensitivity", 1.15f } } },

        { "Techno Rumble Pocket", "Techno", "Tight deep sub & core carve with 20% broadband groove for rolling warehouse basslines",
          { { "sourceMode", 0.0f }, { "amount", 1.0f }, { "coreDepthDb", 24.0f }, { "coreQ", 1.7f },
            { "subDepthDb", 22.0f }, { "subQ", 1.4f }, { "clickDepthDb", 12.0f }, { "clickQ", 1.9f },
            { "broadbandBlend", 0.20f }, { "attackMs", 1.0f }, { "releaseMs", 85.0f }, { "sensitivity", 1.2f } } },

        { "Psytrance Phase Lock", "Psytrance", "Ultra-fast laser-tight surgical carve so rolling 16th bass never loses upper bite",
          { { "sourceMode", 0.0f }, { "amount", 1.0f }, { "coreDepthDb", 26.0f }, { "coreQ", 2.5f },
            { "subDepthDb", 24.0f }, { "subQ", 1.8f }, { "clickDepthDb", 8.0f }, { "clickQ", 2.4f },
            { "broadbandBlend", 0.0f }, { "attackMs", 0.5f }, { "releaseMs", 38.0f }, { "sensitivity", 1.3f } } },

        { "Sub-Only Phase Guard", "Surgical", "Carves ONLY the fundamental sub frequency â€” leaves bass mids and highs 100% untouched",
          { { "sourceMode", 0.0f }, { "amount", 1.0f }, { "coreDepthDb", 8.0f }, { "coreQ", 2.4f },
            { "subDepthDb", 28.0f }, { "subQ", 1.7f }, { "clickDepthDb", 0.0f }, { "clickQ", 2.0f },
            { "broadbandBlend", 0.0f }, { "attackMs", 1.5f }, { "releaseMs", 75.0f }, { "sensitivity", 1.1f } } },

        { "EBM Sawtooth Clear", "EBM & Dark", "Keeps aggressive distorted EBM basslines upfront while carving exact kick sweep & click",
          { { "sourceMode", 0.0f }, { "amount", 1.0f }, { "coreDepthDb", 20.0f }, { "coreQ", 1.9f },
            { "subDepthDb", 18.0f }, { "subQ", 1.5f }, { "clickDepthDb", 15.0f }, { "clickQ", 1.8f },
            { "broadbandBlend", 0.12f }, { "attackMs", 1.0f }, { "releaseMs", 58.0f }, { "sensitivity", 1.2f } } },

        { "Click Clarity Notch", "Surgical", "Subtle low carve + focused transient dip so kick attack cuts through dense synth buses",
          { { "sourceMode", 0.0f }, { "amount", 1.0f }, { "coreDepthDb", 10.0f }, { "coreQ", 2.2f },
            { "subDepthDb", 8.0f }, { "subQ", 1.8f }, { "clickDepthDb", 18.0f }, { "clickQ", 1.6f },
            { "broadbandBlend", 0.0f }, { "attackMs", 0.6f }, { "releaseMs", 42.0f }, { "sensitivity", 1.25f } } },

        { "Club Hybrid Pump", "Groove", "Balanced 50/50 blend of surgical frequency carving and classic sidechain volume pump",
          { { "sourceMode", 0.0f }, { "amount", 1.0f }, { "coreDepthDb", 16.0f }, { "coreQ", 1.5f },
            { "subDepthDb", 16.0f }, { "subQ", 1.3f }, { "clickDepthDb", 8.0f }, { "clickQ", 2.0f },
            { "broadbandBlend", 0.50f }, { "attackMs", 1.8f }, { "releaseMs", 120.0f }, { "sensitivity", 1.1f } } },

        { "Heavy Industrial Smash", "Groove", "Extreme 30 dB core/sub ducking with strong rhythmic suction",
          { { "sourceMode", 0.0f }, { "amount", 1.0f }, { "coreDepthDb", 30.0f }, { "coreQ", 1.4f },
            { "subDepthDb", 28.0f }, { "subQ", 1.2f }, { "clickDepthDb", 14.0f }, { "clickQ", 1.6f },
            { "broadbandBlend", 0.68f }, { "attackMs", 0.8f }, { "releaseMs", 135.0f }, { "sensitivity", 1.35f } } },

        { "Ext Sidechain Surgical", "External SC", "Live pitch & 3-band tracking from ANY external kick sample via DAW Sidechain input",
          { { "sourceMode", 1.0f }, { "amount", 1.0f }, { "coreDepthDb", 20.0f }, { "coreQ", 1.8f },
            { "subDepthDb", 18.0f }, { "subQ", 1.5f }, { "clickDepthDb", 10.0f }, { "clickQ", 2.0f },
            { "broadbandBlend", 0.10f }, { "attackMs", 1.5f }, { "releaseMs", 75.0f }, { "sensitivity", 1.4f } } },

        { "Ext Sidechain Sub Guard", "External SC", "Tracks external kick low-end via DAW Sidechain to eliminate bass phase mud",
          { { "sourceMode", 1.0f }, { "amount", 1.0f }, { "coreDepthDb", 12.0f }, { "coreQ", 1.9f },
            { "subDepthDb", 24.0f }, { "subQ", 1.5f }, { "clickDepthDb", 4.0f }, { "clickQ", 2.2f },
            { "broadbandBlend", 0.05f }, { "attackMs", 1.8f }, { "releaseMs", 85.0f }, { "sensitivity", 1.5f } } },

        { "Delta Audit (Solo Carve)", "Utility", "Auditions ONLY the exact frequencies being carved out of your bassline",
          { { "sourceMode", 0.0f }, { "amount", 1.0f }, { "coreDepthDb", 22.0f }, { "coreQ", 2.0f },
            { "subDepthDb", 18.0f }, { "subQ", 1.6f }, { "clickDepthDb", 12.0f }, { "clickQ", 2.0f },
            { "broadbandBlend", 0.0f }, { "listenDelta", 1.0f } } },
    };
}

} // namespace SonicCrypt
