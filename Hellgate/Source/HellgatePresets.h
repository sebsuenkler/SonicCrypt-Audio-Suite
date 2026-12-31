#pragma once

#include "HellgateDSP.h"
#include <JuceHeader.h>
#include <functional>
#include <random>
#include <set>
#include <string>
#include <vector>

namespace Hellgate
{

struct FactoryPresetInfo
{
    int index = 0;
    const char* name = "";
    const char* category = "";
    uint8_t subStyle = 0;
    bool isFavoriteDefault = false;
};

struct PresetEntry
{
    juce::String name;
    juce::String category;
    juce::StringArray tags;
    bool isFavorite = false;
    bool isFactory  = true;
    int  factoryIdx = -1;
    juce::File file;
};

inline const juce::StringArray& getPresetCategories()
{
    static const juce::StringArray cats {
        "All",
        "Brutal Leads & Saws",
        "Dark & Mystical Leads",
        "Industrial & EBM Basses",
        "Reverse & Sub Basses",
        "Acid 303 & Diode",
        "Dark & Mystical Pads",
        "Trance Gate & Stutter",
        "Gothic Choirs & Drones",
        "Dark Arps & Sequences",
        "Cyber & Dark FX",
        "Aggrotech Drum Kits",
        "Aggrotech Drum Beats"
    };
    return cats;
}

inline const juce::StringArray& getPresetTagPool()
{
    static const juce::StringArray tags {
        "Brutal", "Mystical", "Cold", "Analog", "Wavetable", "Hypersaw",
        "Hardstyle", "Acid", "Pad", "TranceGate", "Choir", "Arp", "FX", "Drums"
    };
    return tags;
}

inline juce::StringArray getFactoryPresetTags (const FactoryPresetInfo& info)
{
    juce::StringArray t;
    const juce::String cat (info.category);
    if      (cat == "Brutal Leads & Saws")     { t.add ("Brutal"); t.add ("Hypersaw"); t.add ("Cold"); }
    else if (cat == "Dark & Mystical Leads")   { t.add ("Mystical"); t.add ("Analog"); t.add ("Cold"); }
    else if (cat == "Industrial & EBM Basses") { t.add ("Analog"); t.add ("Brutal"); t.add ("Cold"); }
    else if (cat == "Reverse & Sub Basses")    { t.add ("Hardstyle"); t.add ("Analog"); t.add ("Brutal"); }
    else if (cat == "Acid 303 & Diode")        { t.add ("Acid"); t.add ("Analog"); t.add ("Brutal"); }
    else if (cat == "Dark & Mystical Pads")    { t.add ("Pad"); t.add ("Mystical"); t.add ("Wavetable"); }
    else if (cat == "Trance Gate & Stutter")   { t.add ("TranceGate"); t.add ("Pad"); t.add ("Cold"); }
    else if (cat == "Gothic Choirs & Drones")  { t.add ("Choir"); t.add ("Mystical"); t.add ("Cold"); }
    else if (cat == "Dark Arps & Sequences")   { t.add ("Arp"); t.add ("Cold"); t.add ("Wavetable"); }
    else if (cat == "Cyber & Dark FX")         { t.add ("FX"); t.add ("Cold"); t.add ("Brutal"); }
    else if (cat == "Aggrotech Drum Kits")     { t.add ("Drums"); t.add ("Brutal"); t.add ("Hardstyle"); }
    else                                       { t.add ("Drums"); t.add ("Brutal"); t.add ("Arp"); }
    return t;
}

inline const std::vector<FactoryPresetInfo>& getFactoryPresetTable()
{
    static const std::vector<FactoryPresetInfo> kTable = []()
    {
        std::vector<FactoryPresetInfo> v;
        v.reserve (3050);
        int idx = 0;

        auto addGen = [&] (const char* cat, int count,
                           const std::vector<const char*>& adj,
                           const std::vector<const char*>& noun,
                           const std::vector<const char*>& flagships)
        {
            static std::vector<std::string> storage;
            if (storage.capacity() < 3600) storage.reserve (3600);
            for (int i = 0; i < count; ++i)
            {
                const char* ptr = nullptr;
                if (i < static_cast<int> (flagships.size()))
                    ptr = flagships[static_cast<size_t> (i)];
                else
                {
                    const int k = i - static_cast<int> (flagships.size());
                    const char* a = adj[static_cast<size_t> (k % static_cast<int> (adj.size()))];
                    const char* n = noun[static_cast<size_t> ((k / static_cast<int> (adj.size()) + k * 3) % static_cast<int> (noun.size()))];
                    const int cyc = k / static_cast<int> (adj.size() * noun.size());
                    std::string nm = std::string (a) + " " + std::string (n);
                    if (cyc > 0) nm += " " + std::to_string (cyc + 1);
                    storage.push_back (std::move (nm));
                    ptr = storage.back().c_str();
                }
                v.push_back ({ idx++, ptr, cat, static_cast<uint8_t> (i % 12), (i % 35 == 0) });
            }
        };

        // 300+280+300+240+260+280+260+240+280+220+170+170 = EXACTLY 3,000 FACTORY PRESETS!
        // ZERO band or artist names anywhere!
        addGen ("Brutal Leads & Saws", 300,
            { "Crimson", "Razor", "Brutal", "Cold", "Serrated", "Iron", "Toxic", "Venom", "Cyber", "Blood", "Savage", "Lethal", "Frozen", "Steel", "Biohazard", "Black", "Dark", "Neon", "Obsidian", "Harsh" },
            { "Hypersaw", "Sync Ripper", "Saw Blade", "Fold Lead", "Club Cut", "Electro Scream", "Stab Lead", "Detune Edge", "War Saw", "Steel Lead", "Buzz Lead", "Riot Saw", "K35 Scream" },
            { "Crimson Flagship Hypersaw", "K35 Scream Sync Ripper", "Brutal Saw-Fold Hybrid", "Industrial K35 Club Stab", "Cold Digital Buzz Saw", "Phased Hellectro Hypersaw" });

        addGen ("Dark & Mystical Leads", 280,
            { "Mystical", "Nocturnal", "Haunted", "Velvet", "Shadow", "Spectral", "Cursed", "Midnight", "Gothic", "Abyssal", "Ethereal", "Silver", "Phantom", "Cathedral", "Frost", "Eclipse", "Lunar", "Mournful" },
            { "Ice Lead", "Dark Bell", "Organ Lead", "Choir Lead", "Shadow String", "Ladder Lead", "Glass Lead", "Cello Lead", "Cathedral Lead", "Frost Voice", "Nocturne", "Mystic Saw" },
            { "Spectral Ice Glass Lead", "Cathedral Pipe Organ Lead", "Nocturnal Bowed Violin", "Mystical Phased Choir Lead", "Velvet Analog Ladder Lead", "Haunted Metal Bell Lead" });

        addGen ("Industrial & EBM Basses", 300,
            { "Analog", "Rolling", "Heavy", "Cold", "Dark", "Driven", "Iron", "Deep", "Tight", "Gritty", "Concrete", "Cyber", "Hollow", "Sub", "Shadow", "Steel", "Biting", "Raw" },
            { "EBM Bass", "Ladder Bass", "Octave Bass", "PWM Bass", "Reese Bass", "Club Sub", "Saw Bass", "Pulse Bass", "K35 Growl", "Seq Bass", "Sub Monster", "Dark Low", "Club Drive" },
            { "Analog Ladder EBM Bass", "K35 Screaming Industrial Bass", "Deep Phased Reese Low", "Cold Analog PWM Bass", "Sub-Monster Club Punch", "Metallic FM EBM Pluck" });

        addGen ("Reverse & Sub Basses", 240,
            { "Reverse", "Rolling", "Offbeat", "Pumping", "Hard", "Deep", "Distorted", "Dark", "Club", "Heavy", "Driving", "Cyber", "Bouncing", "Raw", "Sub", "Floor" },
            { "Reverse Bass", "Offbeat Sub", "Tail Bass", "Saw Swell", "Pump Bass", "Rave Sub", "Bounce Low", "Club Swell", "Hard Sub", "Floor Bass", "Reverse Drive" },
            { "Classic Offbeat Reverse Bass", "Rolling Club Sub Swell", "Analog Overdriven Reverse", "Dark Pumping Tail Bass", "Deep Floor Bounce Sub", "Cyber K35 Reverse Saw" });

        addGen ("Acid 303 & Diode", 260,
            { "Diode", "Liquid", "Acid", "Squelch", "Resonant", "Overdriven", "Dark", "Club", "Tube", "Bubbling", "Sharp", "Classic", "Neon", "Rave", "Deep", "Cyber", "303" },
            { "Acid Saw", "303 Square", "Diode Squelch", "Acid Lead", "303 Bass", "Reso Line", "Tube Acid", "Club 303", "Dark Acid", "Liquid 303", "Slide Acid", "Acid Seq" },
            { "Classic 303 Diode Saw Squelch", "Hollow 303 Transistor Square", "Tube Overdriven Acid Line", "Phrygian 8-Step Acid 303", "Dark Club Diode Bass", "Liquid Slide 303" });

        addGen ("Dark & Mystical Pads", 280,
            { "Velvet", "Crimson", "Cyber", "Nocturnal", "Warm", "Analog", "Midnight", "Shadow", "Lush", "Obsidian", "Frost", "Gothic", "Ethereal", "Deep", "Evolving", "Lunar", "Mystical" },
            { "Dark Pad", "Frost Pad", "Analog Strings", "Velvet Wash", "Night Pad", "Ice Halo", "Cathedral Pad", "Gothic Strings", "Horizon Pad", "Shimmer Pad", "Space Wash", "Phaser Pad" },
            { "Cyber Frost Ice Pad", "Warm Phased Velvet Pad", "Nocturnal Bowed Strings", "Spectral Shimmer Halo", "Haunting Ghost Night Pad", "Dark Brass Cathedral Swell" });

        addGen ("Trance Gate & Stutter", 260,
            { "Gated", "Rhythmic", "Dark", "Crimson", "Cyber", "Gothic", "Choir", "Stutter", "Hypnotic", "Club", "Nocturnal", "Industrial", "Blood", "Abyssal", "Shadow", "Rave", "Frost" },
            { "Trance Gate", "Choir Gate", "Pad Chopper", "Stereo Gate", "Strings Gate", "Rave Gate", "Pulse Pad", "Cyber Gate", "Dark Gate", "Gate Hook", "Club Chop", "Stutter Wash" },
            { "Classic 16-Step Trance Gate", "Dark Choir 8-Step Stutter", "Cyber Frost 4-Step Chopper", "Syncopated 12-Step Gate", "Crimson Hypersaw Gate", "Phased Gothic Organ Gate" });

        addGen ("Gothic Choirs & Drones", 240,
            { "Gothic", "Cursed", "Cathedral", "Abyssal", "Frozen", "Nocturnal", "Haunted", "Obsidian", "Crimson", "Shadow", "Spectral", "Funeral", "Cyber", "Void", "Midnight", "Dark" },
            { "Dark Choir", "Formant Wash", "Crypt Drone", "Cathedral Choir", "Ghost Whisper", "Comb Drone", "Nightmare Wash", "Doom Organ", "Black Mist", "Choir Shimmer", "Abyss Drone" },
            { "Cathedral Shimmer Choir", "3-Band Gothic Formant Wash", "Cold Comb Crypt Drone", "Haunting Phased Ghost", "Dark Pipe Organ Swell", "Abyssal Void Drone" });

        addGen ("Dark Arps & Sequences", 280,
            { "16th", "Relentless", "Dark", "Cyber", "Driving", "Aggro", "Cold", "Phrygian", "Acid", "Toxic", "Hypnotic", "Gothic", "Nocturnal", "Steel", "2-Step", "4-Step", "8-Step" },
            { "Club Arp", "Octave Seq", "Dark Sequence", "Electro Line", "Saw Arp", "Bass Hook", "Sync Arp", "Pulse Line", "K35 Seq", "Hellectro Riff", "Hard Arp", "Driving Seq" },
            { "Phrygian 16th Hellectro Riff", "2-Step EBM Octave Hammer", "4-Step Dark Bass Hook", "8-Step Gothic Minor Seq", "Brutal K35 Sync Arp", "Locrian Tritone Assault" });

        addGen ("Cyber & Dark FX", 220,
            { "Nuclear", "Cyber", "Rave", "Laser", "Biohazard", "Alarm", "Sub", "Industrial", "Sweeping", "Dark", "Plasma", "Club", "Frost", "Radioactive", "Vortex", "Strobe" },
            { "Siren", "Riser Sweep", "Downlifter", "Impact Drop", "Laser Zap", "Klaxon Alarm", "Noise Uplifter", "Comb Sweep", "Sci-Fi Hit", "Sub Bomb", "Strobe FX", "Club Riser" },
            { "Air-Raid Club Siren", "Dark Phased Uplifter", "Cyber Laser Downlifter", "Sub-Bass Impact Bomb", "Icy Comb Filter Sweep", "White-Noise Tension Riser" });

        addGen ("Aggrotech Drum Kits", 170,
            { "Harsh", "White-Noise", "Hard", "Overdriven", "Club", "Industrial", "Distorted", "Cyber", "Brutal", "Aggro", "Dark", "Blood", "Concrete", "Heavy", "Raw", "909" },
            { "Aggrotech Kit", "Noise Snare Kit", "Hard Club Kit", "Dark Electro Kit", "Club Stomp Kit", "Harsh EBM Kit", "Industrial Kit", "Cyber Drum Kit", "Assault Kit", "909 Aggro Kit" },
            { "White-Noise Snare Club Kit", "Overdriven Tok+Tail Kit", "Brutal 909 Industrial Kit", "Dark EBM Stomp Kit", "Harsh Distortion Club Kit", "Cyber Piezo Assault Kit" });

        addGen ("Aggrotech Drum Beats", 170,
            { "4/4", "Relentless", "Overdriven", "Harsh", "Club", "Distorted", "Cyber", "Industrial", "Dark", "Aggro", "Brutal", "Stomp", "Assault", "Raw", "Floor", "EBM" },
            { "Club Stomp Beat", "White-Noise Groove", "Hard Club 4/4", "EBM Drive", "Industrial Break", "Distorted Beat", "Dancefloor Beat", "Harsh March", "Club Assault", "Rave Stomp" },
            { "Classic 4/4 Stomp Beat", "Overdriven Snare 4/4", "Dark EBM 4/4 Drive", "Industrial Turnaround 4/4", "Brutal Club Assault", "White-Noise Snare Groove" });

        return v;
    }();
    return kTable;
}

inline void applyCuratedFactoryPreset (const FactoryPresetInfo& info,
                                       const std::function<void (const juce::String&, float)>& setP,
                                       HellgateTranceGate& gate,
                                       HellgateSynthSeq& synthSeq,
                                       AggroDrumSeq& drumSeq)
{
    std::mt19937 rng (static_cast<uint32_t> (info.index * 2654435761u ^ 0x48454C4Cu));
    auto rF = [&] (float a, float b) { return std::uniform_real_distribution<float> (a, b) (rng); };
    auto rI = [&] (int a, int b)     { return std::uniform_int_distribution<int> (a, b) (rng); };

    const juce::String cat (info.category);
    const int s = info.subStyle;

    // Clean, balanced studio baseline
    setP ("kitMode", 0.0f);
    setP ("drumSeqOn", 0.0f);
    setP ("drumKeyTrig", 1.0f);
    setP ("seqOn", 0.0f);
    setP ("arpOn", 0.0f);
    setP ("seqSteps", 16.0f); setP ("seqGateLen", 62.0f); setP ("seqSwing", 0.0f); setP ("seqScale", 0.0f);
    setP ("gateOn", 0.0f); setP ("gateSteps", 16.0f);
    setP ("gateDepth", 88.0f); setP ("gateLen", 62.0f); setP ("gateSmooth", 14.0f); setP ("gatePan", 45.0f);
    setP ("glitchOn", 0.0f); setP ("glitchSteps", 16.0f); setP ("glitchMix", 100.0f);

    setP ("osc1Wave", 0.0f); setP ("osc1Unison", 5.0f); setP ("osc1WtPos", 35.0f);
    setP ("osc1WarpMode", 0.0f); setP ("osc1WarpAmt", 0.0f);
    setP ("osc1Detune", 42.0f); setP ("osc1Spread", 78.0f); setP ("osc1Mix", 92.0f);

    setP ("osc2Wave", 0.0f); setP ("osc2Unison", 3.0f); setP ("osc2WtPos", 25.0f);
    setP ("osc2Semi", 0.0f); setP ("osc2Fine", 8.0f); setP ("osc2Detune", 30.0f); setP ("osc2Mix", 62.0f);

    setP ("fmAmt", 0.0f); setP ("ringModAmt", 0.0f); setP ("subMix", 25.0f); setP ("noiseMix", 0.0f); setP ("analogDrift", 22.0f);

    setP ("fltMode", 0.0f); // Warm Analog LP 24dB
    setP ("fltCut", 3600.0f); setP ("fltRes", 1.25f); setP ("fltDrive", 22.0f); setP ("fltEnvAmt", 38.0f);
    setP ("fltKeyTrack", 40.0f); setP ("oscRetrig", 0.0f);
    setP ("pitchEnvAmt", 0.0f);
    setP ("ampA", 0.004f); setP ("ampD", 0.35f); setP ("ampS", 82.0f); setP ("ampR", 0.28f);
    setP ("fltA", 0.004f); setP ("fltD", 0.25f); setP ("fltS", 28.0f); setP ("fltR", 0.25f);

    setP ("lfoSync", 1.0f); setP ("lfoDiv", 5.0f); setP ("lfoRate", 1.5f);
    setP ("lfo1Wave", 0.0f); setP ("lfo1Retrig", 0.0f); setP ("lfo1Dest1", 1.0f); setP ("lfo1Dest2", 5.0f);
    setP ("lfoAmt", 0.0f); setP ("lfoPitchAmt", 0.0f);
    setP ("lfo2Wave", 1.0f); setP ("lfo2Sync", 1.0f); setP ("lfo2Div", 6.0f); setP ("lfo2Rate", 2.0f); setP ("lfo2Retrig", 0.0f);
    setP ("lfo2Dest1", 5.0f); setP ("lfo2Amt1", 0.0f); setP ("lfo2Dest2", 9.0f); setP ("lfo2Amt2", 0.0f);
    setP ("modEnvA", 0.004f); setP ("modEnvD", 0.25f); setP ("modEnvDest", 3.0f); setP ("modEnvAmt", 0.0f);
    setP ("monoLegato", 0.0f); setP ("glideMs", 0.0f); setP ("pbRange", 2.0f);
    setP ("mwDest", 0.0f); setP ("mwAmt", 60.0f); setP ("velToFlt", 25.0f);

    setP ("distOn", 0.0f); setP ("distMode", 0.0f); setP ("distDrive", 2.5f); setP ("distMix", 15.0f);
    setP ("phaserMix", 0.0f);
    setP ("chorusMix", 20.0f);
    setP ("delaySync", 1.0f); setP ("delayDiv", 3.0f); setP ("delayFb", 32.0f); setP ("delayMix", 18.0f);
    setP ("revSize", 60.0f); setP ("revDamp", 45.0f); setP ("revShimmer", 0.0f); setP ("revMix", 18.0f);
    setP ("analogWarmth", 15.0f); setP ("coldAir", 0.0f);
    setP ("lowCutHz", 20.0f); setP ("eqLowDb", 0.0f); setP ("eqMidDb", 0.0f); setP ("eqHighDb", 0.0f); setP ("duckAmt", 0.0f);
    setP ("chordMode", 0.0f);
    setP ("macroDarkCold", 0.0f); setP ("macroAggro", 0.0f); setP ("macroMotion", 0.0f); setP ("macroSpace", 0.0f);
    setP ("bassMono", 1.0f); setP ("pumpAmt", 18.0f); setP ("masterGain", 0.0f);

    //==========================================================================
    // 1. BRUTAL LEADS & SAWS (14x JP-8000 Hypersaws, K35 Scream LP, VA+WT Hybrids & Dark Phaser!)
    //==========================================================================
    if (cat == "Brutal Leads & Saws")
    {
        const int a = s % 6;
        if (a == 0) // Flagship 14-Voice JP-8000 / Sylenth1 Pure Linear Hypersaw Wall (ZERO intermod harshness!)
        {
            setP ("osc1Wave", 3.0f); setP ("osc1Unison", 7.0f); setP ("osc1WtPos", rF (30, 78));
            setP ("osc1Detune", rF (56, 76)); setP ("osc1Spread", rF (88, 100)); setP ("osc1Mix", 96.0f);
            setP ("osc2Wave", (s % 2 == 0) ? 3.0f : 0.0f); setP ("osc2Unison", 7.0f); setP ("osc2Semi", 12.0f);
            setP ("osc2WtPos", rF (25, 65)); setP ("osc2Detune", rF (50, 72)); setP ("osc2Mix", rF (64, 82));
            setP ("noiseMix", rF (2, 6));
            setP ("fltMode", 1.0f); // Crisp Silk LP 12dB wide open for glassy JP-8000 shimmer!
            setP ("fltCut", rF (13500, 18000)); setP ("fltRes", rF (0.85f, 1.25f)); setP ("fltDrive", rF (0, 14));
            setP ("distOn", 0.0f); // Pure linear 14-voice Hypersaw (no harsh intermodulation clipping!)
            setP ("revSize", rF (70, 84)); setP ("revMix", rF (20, 32)); setP ("pumpAmt", rF (22, 34));
        }
        else if (a == 1) // Screaming K35 Hard-Sync Hellectro Ripper
        {
            setP ("osc1Wave", 7.0f); setP ("osc1Unison", 5.0f); setP ("osc1WtPos", rF (30, 74));
            setP ("osc1Detune", rF (40, 60));
            setP ("osc2Wave", 3.0f); setP ("osc2Unison", 5.0f); setP ("osc2Semi", -12.0f); setP ("osc2Mix", rF (52, 74));
            setP ("modEnvDest", 5.0f); setP ("modEnvA", 0.002f); setP ("modEnvD", rF (0.14f, 0.36f)); setP ("modEnvAmt", rF (28, 54));
            setP ("fltMode", 5.0f); // K35 Scream LP!
            setP ("fltCut", rF (5200, 11000)); setP ("fltRes", rF (1.6f, 2.5f)); setP ("fltDrive", rF (12, 24)); setP ("fltEnvAmt", rF (30, 56));
            setP ("distOn", 1.0f); setP ("distMode", 0.0f); setP ("distDrive", rF (2.0f, 4.5f)); setP ("distMix", rF (14, 24));
        }
        else if (a == 2) // Biting PWM + Brutal Saw-Fold Hybrid Lead
        {
            setP ("osc1Wave", 1.0f); setP ("osc1Unison", 7.0f); setP ("osc1WtPos", rF (35, 80));
            setP ("osc1Detune", rF (46, 68));
            setP ("osc2Wave", 10.0f); setP ("osc2Unison", 5.0f); setP ("osc2WtPos", rF (20, 62)); setP ("osc2Semi", 0.0f); setP ("osc2Mix", rF (52, 74));
            setP ("lfo2Wave", 0.0f); setP ("lfo2Div", 5.0f); setP ("lfo2Dest1", 5.0f); setP ("lfo2Amt1", rF (18, 36));
            setP ("fltMode", 1.0f); setP ("fltCut", rF (7500, 14500)); setP ("fltRes", rF (1.0f, 1.7f)); setP ("fltDrive", rF (8, 20)); setP ("fltEnvAmt", rF (26, 50));
            setP ("distOn", 1.0f); setP ("distMode", 0.0f); setP ("distDrive", rF (2.0f, 4.2f)); setP ("distMix", rF (12, 22));
            setP ("phaserMix", rF (14, 26));
        }
        else if (a == 3) // Punchy Aggrotech K35 Club Stab
        {
            setP ("osc1Wave", 3.0f); setP ("osc1Unison", 7.0f); setP ("osc1WtPos", rF (30, 75));
            setP ("osc1Detune", rF (50, 72));
            setP ("osc2Wave", 11.0f); setP ("osc2Unison", 5.0f); setP ("osc2Semi", 7.0f); setP ("osc2Mix", rF (44, 66));
            setP ("fltMode", 5.0f); // K35 Scream LP!
            setP ("fltCut", rF (2800, 7200)); setP ("fltRes", rF (1.4f, 2.3f)); setP ("fltDrive", rF (10, 22)); setP ("fltEnvAmt", rF (48, 76));
            setP ("ampD", rF (0.20f, 0.44f)); setP ("ampS", rF (48, 76));
            setP ("distOn", 1.0f); setP ("distMode", 0.0f); setP ("distDrive", rF (2.0f, 4.5f)); setP ("distMix", rF (14, 24));
        }
        else if (a == 4) // Cold Digital Buzz + Octave Hypersaw Razor
        {
            setP ("osc1Wave", 18.0f); setP ("osc1Unison", 5.0f); setP ("osc1WtPos", rF (20, 68));
            setP ("osc1Detune", rF (44, 64));
            setP ("osc2Wave", 3.0f); setP ("osc2Unison", 7.0f); setP ("osc2Semi", 12.0f); setP ("osc2Mix", rF (62, 82));
            setP ("fltMode", 1.0f); setP ("fltCut", rF (9500, 16500)); setP ("fltRes", rF (0.9f, 1.5f)); setP ("fltDrive", rF (6, 18));
            setP ("distOn", 0.0f);
        }
        else // Phased Hellectro Hypersaw Anthem (6-Stage Dark Stereo Phaser, 100% clean linear!)
        {
            setP ("osc1Wave", 3.0f); setP ("osc1Unison", 7.0f); setP ("osc1WtPos", rF (35, 82));
            setP ("osc1Detune", rF (54, 74)); setP ("osc1Spread", rF (88, 100)); setP ("osc1Mix", 96.0f);
            setP ("osc2Wave", 0.0f); setP ("osc2Unison", 7.0f); setP ("osc2Semi", 0.0f); setP ("osc2Detune", rF (48, 70)); setP ("osc2Mix", rF (70, 86));
            setP ("noiseMix", rF (2, 6));
            setP ("fltMode", 1.0f); setP ("fltCut", rF (13000, 18000)); setP ("fltRes", rF (0.85f, 1.25f)); setP ("fltDrive", rF (0, 14));
            setP ("distOn", 0.0f);
            setP ("phaserMix", rF (24, 42));
            setP ("revSize", rF (72, 86)); setP ("revMix", rF (22, 34)); setP ("pumpAmt", rF (22, 34));
        }
        setP ("subMix", rF (10, 22)); setP ("analogDrift", rF (10, 20)); setP ("glideMs", (s % 3 == 0) ? rF (18, 42) : 0.0f);
        setP ("fltKeyTrack", 50.0f); setP ("oscRetrig", (a == 3) ? 1.0f : 0.0f);
        setP ("lowCutHz", rF (85, 115)); setP ("analogWarmth", rF (0, 10)); setP ("coldAir", rF (18, 36));
        setP ("chorusMix", (a == 0 || a == 5) ? 0.0f : rF (0, 10)); setP ("delayMix", rF (12, 20));
    }
    //==========================================================================
    // 2. DARK & MYSTICAL LEADS (True [WT] + [VA] Hybrids, 6-Stage Phaser & Cathedral Shimmer!)
    //==========================================================================
    else if (cat == "Dark & Mystical Leads")
    {
        const int a = s % 6;
        if (a == 0) // Spectral Resonant Ice Lead ([WT] 20 + [VA] 2)
        {
            setP ("osc1Wave", 20.0f); setP ("osc1Unison", 5.0f); setP ("osc1WtPos", rF (25, 80));
            setP ("osc2Wave", 2.0f); setP ("osc2Unison", 3.0f); setP ("osc2Semi", -12.0f); setP ("osc2Mix", rF (48, 72));
            setP ("fltMode", 1.0f); setP ("fltCut", rF (2600, 7200)); setP ("fltRes", rF (0.9f, 1.7f));
            setP ("revShimmer", rF (16, 36)); setP ("revSize", rF (72, 88)); setP ("revMix", rF (26, 44));
        }
        else if (a == 1) // Cathedral Gothic Pipe Organ Lead ([WT] 5 + [VA] 11)
        {
            setP ("osc1Wave", 5.0f); setP ("osc1Unison", 5.0f); setP ("osc1WtPos", rF (25, 78));
            setP ("osc2Wave", 11.0f); setP ("osc2Unison", 3.0f); setP ("osc2Semi", 12.0f); setP ("osc2Mix", rF (34, 58));
            setP ("fltMode", 0.0f); setP ("fltCut", rF (2200, 6200)); setP ("fltRes", rF (0.9f, 1.6f));
            setP ("phaserMix", rF (16, 34));
            setP ("revShimmer", rF (12, 28)); setP ("revSize", rF (75, 90)); setP ("revMix", rF (28, 48));
        }
        else if (a == 2) // Nocturnal Bowed Dark Strings Lead ([WT] 16 + [VA] 0)
        {
            setP ("osc1Wave", 16.0f); setP ("osc1Unison", 5.0f); setP ("osc1WtPos", rF (20, 75));
            setP ("osc2Wave", 0.0f); setP ("osc2Unison", 3.0f); setP ("osc2WtPos", rF (15, 45)); setP ("osc2Mix", rF (42, 66));
            setP ("ampA", rF (0.04f, 0.16f)); setP ("ampR", rF (0.45f, 1.0f));
            setP ("fltMode", 0.0f); setP ("fltCut", rF (2000, 5600)); setP ("fltRes", rF (1.0f, 1.8f));
            setP ("lfo1Wave", 0.0f); setP ("lfoSync", 0.0f); setP ("lfoRate", rF (4.2f, 5.8f)); setP ("lfo1Dest2", 3.0f); setP ("lfoPitchAmt", rF (4, 9));
            setP ("revShimmer", rF (12, 28)); setP ("revMix", rF (28, 46));
        }
        else if (a == 3) // Mystical Phased Choir Lead ([WT] 6 + [WT] 8)
        {
            setP ("osc1Wave", 6.0f); setP ("osc1Unison", 5.0f); setP ("osc1WtPos", rF (15, 80));
            setP ("osc2Wave", 8.0f); setP ("osc2Unison", 3.0f); setP ("osc2Mix", rF (48, 72));
            setP ("fltMode", 0.0f); setP ("fltCut", rF (2000, 5400));
            setP ("phaserMix", rF (22, 42));
            setP ("revShimmer", rF (18, 38)); setP ("revSize", rF (76, 92)); setP ("revMix", rF (30, 50));
        }
        else if (a == 4) // Velvet Analog Glide Lead ([VA] 0 + [VA] 1)
        {
            setP ("osc1Wave", 0.0f); setP ("osc1Unison", 5.0f); setP ("osc1WtPos", rF (35, 85));
            setP ("osc2Wave", 1.0f); setP ("osc2Unison", 3.0f); setP ("osc2WtPos", rF (25, 65)); setP ("osc2Mix", rF (48, 72));
            setP ("fltMode", 0.0f); setP ("fltCut", rF (1800, 5200)); setP ("fltRes", rF (1.2f, 2.2f)); setP ("fltDrive", rF (12, 26));
            setP ("glideMs", rF (28, 66)); setP ("analogDrift", rF (20, 40));
            setP ("revMix", rF (24, 42));
        }
        else // Haunted Dark Metal Bell Lead ([WT] 9 + [WT] 17)
        {
            setP ("osc1Wave", 9.0f); setP ("osc1Unison", 3.0f); setP ("osc1WtPos", rF (15, 65));
            setP ("osc2Wave", 17.0f); setP ("osc2Unison", 3.0f); setP ("osc2Semi", 12.0f); setP ("osc2Mix", rF (42, 66));
            setP ("ampD", rF (0.45f, 1.1f)); setP ("ampS", rF (30, 60)); setP ("ampR", rF (0.55f, 1.3f));
            setP ("fltMode", 1.0f); setP ("fltCut", rF (2400, 6800));
            setP ("revShimmer", rF (20, 42)); setP ("revSize", rF (76, 92)); setP ("revMix", rF (32, 52));
        }
        setP ("distOn", 0.0f); setP ("lowCutHz", rF (75, 105));
        setP ("analogWarmth", rF (8, 22)); setP ("coldAir", rF (14, 32));
        setP ("chorusMix", rF (22, 44)); setP ("delayMix", rF (20, 38));
    }
    //==========================================================================
    // 3. INDUSTRIAL & EBM BASSES (Beefy Sine/Square Sub + Analog Ladder & K35 Scream!)
    //==========================================================================
    else if (cat == "Industrial & EBM Basses")
    {
        const int a = s % 6;
        setP ("osc1Unison", (a == 2) ? 5.0f : (a == 0 ? 1.0f : 3.0f));
        setP ("osc2Unison", 1.0f);
        if (a == 0) { setP ("osc1Wave", 0.0f);  setP ("osc2Wave", 11.0f); setP ("fltMode", 0.0f); } // Classic EBM Saw + Hollow Square
        else if (a == 1) { setP ("osc1Wave", 13.0f); setP ("osc2Wave", 10.0f); setP ("fltMode", 5.0f); } // K35 Screaming Industrial Bass!
        else if (a == 2) { setP ("osc1Wave", 14.0f); setP ("osc2Wave", 12.0f); setP ("fltMode", 0.0f); setP ("phaserMix", rF (18, 36)); } // Deep Phased Reese Growl
        else if (a == 3) { setP ("osc1Wave", 1.0f);  setP ("osc2Wave", 19.0f); setP ("fltMode", 0.0f); setP ("lfo2Dest1", 5.0f); setP ("lfo2Amt1", rF (18, 42)); } // SH-101/Virus PWM Bass
        else if (a == 4) { setP ("osc1Wave", 19.0f); setP ("osc2Wave", 15.0f); setP ("fltMode", 0.0f); } // Sub-Monster Club Punch
        else { setP ("osc1Wave", 0.0f); setP ("osc2Wave", 21.0f); setP ("fltMode", 5.0f); setP ("fmAmt", rF (12, 28)); } // Metallic FM + K35 EBM Pluck
        setP ("osc1WtPos", rF (15, 72)); setP ("osc1Detune", (a == 2) ? rF (28, 52) : rF (8, 22)); setP ("osc1Spread", (a == 2) ? rF (35, 65) : rF (6, 22));
        setP ("osc2Semi", (s % 3 == 0) ? -12.0f : 0.0f); setP ("osc2Mix", rF (55, 82));
        setP ("subMix", rF (60, 90));
        setP ("fltCut", rF (380, 1550)); setP ("fltRes", (a == 1 || a == 5) ? rF (1.6f, 2.7f) : rF (1.1f, 2.2f));
        setP ("fltDrive", rF (16, 36)); setP ("fltEnvAmt", rF (58, 88));
        setP ("fltKeyTrack", 35.0f); setP ("oscRetrig", (a == 2) ? 0.0f : 1.0f);
        setP ("ampA", 0.002f); setP ("ampD", rF (0.16f, 0.38f)); setP ("ampS", rF (52, 85)); setP ("ampR", rF (0.06f, 0.18f));
        setP ("fltA", 0.002f); setP ("fltD", rF (0.10f, 0.28f)); setP ("fltS", rF (12, 32)); setP ("fltR", rF (0.06f, 0.18f));
        setP ("distOn", (a == 1 || a == 5 || s % 2 == 0) ? 1.0f : 0.0f); setP ("distMode", 0.0f); setP ("distDrive", rF (2.5f, 6.0f)); setP ("distMix", rF (16, 32));
        setP ("chorusMix", (a == 2) ? rF (16, 32) : 0.0f); setP ("delayMix", 0.0f); setP ("revMix", rF (0, 6));
        setP ("lowCutHz", 20.0f); setP ("analogWarmth", rF (22, 42)); setP ("coldAir", 0.0f);
    }
    //==========================================================================
    // 4. REVERSE & SUB BASSES
    //==========================================================================
    else if (cat == "Reverse & Sub Basses")
    {
        setP ("gateOn", (s % 2 == 0) ? 1.0f : 0.0f);
        if (s % 2 == 0)
        {
            gate.loadPreset (2);
            setP ("gateSteps", (s % 4 == 0) ? 4.0f : 8.0f); // Tight 4-step or 8-step offbeat pump!
            setP ("gateDiv", 1.0f); setP ("gateDepth", rF (75, 96)); setP ("gateLen", rF (58, 82)); setP ("gateSmooth", rF (22, 48)); setP ("gatePan", 8.0f);
        }
        setP ("osc1Wave", (s % 2 == 0) ? 19.0f : 0.0f); setP ("osc1Unison", 3.0f); setP ("osc1WtPos", rF (25, 75));
        setP ("osc1Detune", rF (12, 28)); setP ("osc1Spread", rF (10, 28));
        setP ("osc2Wave", 11.0f); setP ("osc2Unison", 1.0f); setP ("osc2Semi", -12.0f); setP ("osc2Mix", rF (58, 84));
        setP ("subMix", rF (74, 96));
        setP ("fltMode", (s % 3 == 2) ? 5.0f : 0.0f);
        setP ("fltCut", rF (300, 1150)); setP ("fltRes", rF (1.2f, 2.3f)); setP ("fltDrive", rF (16, 34)); setP ("fltEnvAmt", rF (52, 84));
        setP ("ampA", rF (0.018f, 0.070f)); setP ("ampD", rF (0.28f, 0.55f)); setP ("ampS", rF (74, 92)); setP ("ampR", rF (0.08f, 0.22f));
        setP ("fltA", rF (0.025f, 0.10f)); setP ("fltD", rF (0.18f, 0.42f)); setP ("fltS", rF (25, 52)); setP ("fltR", rF (0.08f, 0.20f));
        setP ("distOn", 1.0f); setP ("distMode", 0.0f); setP ("distDrive", rF (2.8f, 6.2f)); setP ("distMix", rF (16, 32));
        setP ("chorusMix", 0.0f); setP ("delayMix", 0.0f); setP ("revMix", rF (0, 6)); setP ("pumpAmt", rF (20, 32));
        setP ("lowCutHz", 20.0f); setP ("analogWarmth", rF (24, 44)); setP ("coldAir", 0.0f);
    }
    //==========================================================================
    // 5. ACID 303 & DIODE (Authentic 4x OS ZDF 18dB/oct Diode-Ladder + Mono Slide!)
    //==========================================================================
    else if (cat == "Acid 303 & Diode")
    {
        const bool isSq = (s % 2 == 1);
        const bool isSeq = (s % 4 == 3);
        if (isSeq)
        {
            static constexpr int kAcidSteps[3] = { 8, 16, 4 };
            setP ("seqOn", 1.0f); setP ("seqDiv", 1.0f);
            setP ("seqSteps", static_cast<float> (kAcidSteps[(info.index / 4) % 3]));
            setP ("seqGateLen", rF (48, 62)); setP ("seqScale", (s % 8 == 3) ? 0.0f : 3.0f);
            synthSeq.loadPreset (3);
        }
        setP ("osc1Wave", 4.0f); // [VA] Acid 303 Saw->Sq!
        setP ("osc1Unison", 1.0f); setP ("osc1WtPos", isSq ? rF (82, 100) : rF (0, 18));
        setP ("osc1Detune", 0.0f); setP ("osc1Spread", 0.0f); setP ("osc1Mix", 100.0f);
        setP ("osc2Mix", 0.0f); setP ("subMix", 0.0f); setP ("noiseMix", 0.0f); setP ("analogDrift", rF (8, 22));
        setP ("fltMode", 2.0f); // TRUE 4x OS TB-303 Diode 18dB!
        setP ("fltCut", rF (135, 520)); setP ("fltRes", rF (3.35f, 4.55f)); setP ("fltDrive", rF (28, 68)); setP ("fltEnvAmt", rF (72, 100));
        setP ("ampA", 0.001f); setP ("ampD", rF (0.22f, 0.52f)); setP ("ampS", isSeq ? 35.0f : rF (55, 85)); setP ("ampR", rF (0.06f, 0.16f));
        setP ("fltA", 0.001f); setP ("fltD", rF (0.14f, 0.42f)); setP ("fltS", 0.0f); setP ("fltR", rF (0.06f, 0.15f));
        setP ("monoLegato", 1.0f); setP ("glideMs", rF (48, 88)); setP ("pbRange", 12.0f);
        setP ("distOn", 1.0f); setP ("distMode", 0.0f); setP ("distDrive", rF (3.0f, 8.0f)); setP ("distMix", rF (20, 42));
        setP ("chorusMix", 0.0f); setP ("delayMix", rF (14, 30)); setP ("revSize", rF (42, 60)); setP ("revMix", rF (10, 20));
        setP ("lowCutHz", 20.0f); setP ("analogWarmth", rF (22, 42)); setP ("coldAir", 0.0f);
    }
    //==========================================================================
    // 6. DARK & MYSTICAL PADS (Normal Sustained Pads - NO Trance Gate! Lush 6-Stage Phaser!)
    //==========================================================================
    else if (cat == "Dark & Mystical Pads")
    {
        const int a = s % 6;
        static constexpr int kPadWt1[6] = { 8, 2, 16, 20, 17, 22 }; // Cyber Frost, Warm Tri-Saw, Bowed Strings, Resonant Spectral, Haunting Ghost, Dark Brass
        static constexpr int kPadWt2[6] = { 6, 0, 6,  8,  16, 5  }; // Mystical Choir, Analog Saw, Choir, Frost, Bowed Strings, Gothic Pipe Organ
        setP ("gateOn", 0.0f);
        setP ("osc1Wave", static_cast<float> (kPadWt1[a])); setP ("osc1Unison", 5.0f); setP ("osc1WtPos", rF (20, 78));
        setP ("osc1Detune", rF (28, 62)); setP ("osc1Spread", rF (78, 100)); setP ("osc1Mix", 90.0f);
        setP ("osc2Wave", static_cast<float> (kPadWt2[a])); setP ("osc2Unison", 3.0f); setP ("osc2WtPos", rF (18, 72));
        setP ("osc2Semi", (a % 3 == 0) ? -12.0f : (a % 3 == 1 ? 12.0f : 0.0f)); setP ("osc2Mix", rF (48, 78));
        setP ("analogDrift", rF (28, 55));
        setP ("fltMode", (a == 0 || a == 3) ? 1.0f : 0.0f);
        setP ("fltCut", rF (1400, 4800)); setP ("fltRes", rF (0.8f, 1.55f)); setP ("fltDrive", rF (8, 22)); setP ("fltEnvAmt", rF (14, 36));
        setP ("lowCutHz", rF (55, 85));
        setP ("lfo1Wave", 1.0f); setP ("lfoSync", 1.0f); setP ("lfoDiv", 7.0f); setP ("lfo1Dest1", 1.0f); setP ("lfoAmt", rF (12, 28));
        setP ("lfo2Wave", 0.0f); setP ("lfo2Sync", 1.0f); setP ("lfo2Div", 6.0f); setP ("lfo2Dest1", 5.0f); setP ("lfo2Amt1", rF (18, 42));
        setP ("lfo2Dest2", 9.0f); setP ("lfo2Amt2", rF (12, 28));
        setP ("ampA", rF (0.30f, 1.25f)); setP ("ampD", rF (0.7f, 1.8f)); setP ("ampS", rF (84, 96)); setP ("ampR", rF (1.1f, 2.6f));
        setP ("fltA", rF (0.40f, 1.5f)); setP ("fltD", rF (0.8f, 2.2f)); setP ("fltS", rF (48, 82)); setP ("fltR", rF (1.0f, 2.4f));
        setP ("distOn", 0.0f);
        setP ("phaserMix", rF (20, 46));
        setP ("chorusMix", rF (36, 62)); setP ("delayMix", rF (18, 34));
        setP ("revSize", rF (76, 92)); setP ("revDamp", rF (35, 58)); setP ("revShimmer", (a == 0 || a == 3 || a == 4) ? rF (16, 38) : rF (0, 14)); setP ("revMix", rF (34, 54));
        setP ("analogWarmth", rF (20, 42)); setP ("coldAir", rF (6, 22));
    }
    //==========================================================================
    // 7. TRANCE GATE & STUTTER (Varied 4/8/12/16 Step Gate Lengths + Phaser!)
    //==========================================================================
    else if (cat == "Trance Gate & Stutter")
    {
        static constexpr int kGateStepChoices[6] = { 16, 8, 4, 12, 16, 8 };
        setP ("gateOn", 1.0f);
        setP ("gateSteps", static_cast<float> (kGateStepChoices[s % 6]));
        setP ("gateDiv", (s % 3 == 2) ? 2.0f : 1.0f);
        setP ("gateDepth", rF (78, 100)); setP ("gateLen", rF (44, 74)); setP ("gateSmooth", rF (8, 26)); setP ("gatePan", rF (35, 88));
        if (info.index % 8 < 6) gate.loadPreset (info.index % 6); else gate.randomize (static_cast<uint32_t> (info.index) + 1u);
        static constexpr int kGateWt[4] = { 3, 6, 8, 5 }; // JP-8000 Hypersaw, Mystical Choir, Cyber Frost, Gothic Pipe Organ
        setP ("osc1Wave", static_cast<float> (kGateWt[s % 4])); setP ("osc1Unison", 7.0f); setP ("osc1WtPos", rF (25, 82));
        setP ("osc1Detune", rF (42, 76)); setP ("osc1Spread", rF (78, 100));
        setP ("osc2Wave", static_cast<float> (kGateWt[(s + 1) % 4])); setP ("osc2Unison", 3.0f); setP ("osc2Semi", (s % 3 == 0) ? 7.0f : 12.0f); setP ("osc2Mix", rF (50, 82));
        setP ("fltMode", (s % 2 == 0) ? 1.0f : 0.0f); setP ("fltCut", rF (2600, 9800)); setP ("fltRes", rF (1.0f, 2.0f));
        setP ("lowCutHz", rF (85, 135));
        setP ("ampA", rF (0.01f, 0.12f)); setP ("ampD", 0.5f); setP ("ampS", 95.0f); setP ("ampR", rF (0.35f, 1.1f));
        setP ("phaserMix", rF (18, 42));
        setP ("chorusMix", (s % 4 == 0) ? 0.0f : rF (32, 58)); setP ("delayMix", rF (24, 42));
        setP ("revSize", rF (72, 90)); setP ("revShimmer", (s % 2 == 1) ? rF (15, 38) : 0.0f); setP ("revMix", rF (28, 50));
        setP ("coldAir", rF (24, 52));
    }
    //==========================================================================
    // 8. GOTHIC CHOIRS & DRONES (3-Band Formant + Cold Comb + 6-Stage Phaser + Shimmer!)
    //==========================================================================
    else if (cat == "Gothic Choirs & Drones")
    {
        const int a = s % 5;
        setP ("osc1Wave", static_cast<float> (a == 0 ? 6 : (a == 1 ? 17 : (a == 2 ? 9 : (a == 3 ? 5 : 8)))));
        setP ("osc1Unison", 5.0f); setP ("osc1WtPos", rF (20, 80)); setP ("osc1Detune", rF (32, 70)); setP ("osc1Spread", rF (80, 100));
        setP ("osc2Wave", static_cast<float> (a % 2 == 0 ? 16 : 6)); setP ("osc2Unison", 3.0f); setP ("osc2Semi", (a == 2) ? -12.0f : 7.0f); setP ("osc2Mix", rF (45, 78));
        setP ("fltMode", static_cast<float> (a == 1 ? 6 : (a == 2 ? 7 : 0))); // Formant Vowel, Cold Comb Drone, or Analog Ladder!
        setP ("fltCut", (a == 2) ? rF (180, 950) : rF (1200, 4800)); setP ("fltRes", rF (1.2f, 2.6f));
        setP ("lowCutHz", rF (85, 135));
        setP ("lfo1Wave", 1.0f); setP ("lfoDiv", 7.0f); setP ("lfo1Dest1", 1.0f); setP ("lfoAmt", rF (14, 38));
        setP ("lfo2Wave", 0.0f); setP ("lfo2Div", 7.0f); setP ("lfo2Dest1", 5.0f); setP ("lfo2Amt1", rF (20, 48));
        setP ("ampA", rF (0.35f, 1.5f)); setP ("ampD", rF (0.8f, 2.0f)); setP ("ampS", rF (84, 98)); setP ("ampR", rF (1.2f, 3.2f));
        setP ("distMode", 0.0f); setP ("distDrive", rF (2, 6)); setP ("distMix", rF (8, 22));
        setP ("phaserMix", rF (24, 54));
        setP ("chorusMix", rF (42, 72)); setP ("delayMix", rF (22, 42));
        setP ("revSize", rF (80, 96)); setP ("revShimmer", rF (22, 58)); setP ("revMix", rF (44, 68));
        setP ("analogWarmth", rF (25, 50)); setP ("coldAir", rF (28, 60));
    }
    //==========================================================================
    // 9. DARK ARPS & SEQUENCES (Varied 2/4/8/16 Steps, Tight Gate %, Swing, Dark Scales & K35!)
    //==========================================================================
    else if (cat == "Dark Arps & Sequences")
    {
        const int a = s % 6;
        const bool useArp = (a == 4);
        setP ("arpOn", useArp ? 1.0f : 0.0f);
        setP ("seqOn", useArp ? 0.0f : 1.0f);
        setP ("arpMode", static_cast<float> (s % 4));
        setP ("arpOct", static_cast<float> (1 + (s % 3)));
        setP ("seqDiv", 1.0f);

        if (a == 1) // 2-Step EBM Octave Bass Hammer ([0, +12])!
        {
            setP ("seqSteps", 2.0f); setP ("seqScale", 2.0f); setP ("seqGateLen", rF (42, 55)); setP ("seqSwing", 0.0f);
            synthSeq.loadPreset (2);
            synthSeq.setStep (0, true, 0, true);
            synthSeq.setStep (1, true, (info.index % 3 == 0) ? 7 : 12, false);
        }
        else if (a == 2) // 4-Step Dark Phrygian / Bass Hook!
        {
            setP ("seqSteps", 4.0f); setP ("seqScale", 0.0f); setP ("seqGateLen", rF (45, 60)); setP ("seqSwing", rF (0, 10));
            synthSeq.loadPreset (0);
            synthSeq.setStep (0, true, 0, true);
            synthSeq.setStep (1, true, (info.index % 2 == 0) ? 12 : 0, false);
            synthSeq.setStep (2, true, 1, false);
            synthSeq.setStep (3, true, (info.index % 2 == 0) ? 7 : 3, false);
        }
        else if (a == 3) // 8-Step Gothic Harmonic Minor Riff!
        {
            setP ("seqSteps", 8.0f); setP ("seqScale", 1.0f); setP ("seqGateLen", rF (48, 64)); setP ("seqSwing", rF (0, 16));
            synthSeq.loadPreset (1);
        }
        else // 16-Step Full Hellectro / Locrian / Acid Sequence or Club Arp!
        {
            const int sc = (a == 5) ? 3 : 0; // Locrian Tritone or Dark Phrygian
            setP ("seqSteps", 16.0f); setP ("seqScale", static_cast<float> (sc));
            setP ("seqGateLen", rF (44, 68)); setP ("seqSwing", (s >= 6) ? rF (6, 18) : 0.0f);
            if (info.index % 7 < 6) synthSeq.loadPreset (a == 5 ? 4 : (info.index % 6));
            else                    synthSeq.randomize (sc, 16, static_cast<uint32_t> (info.index) + 1u);
        }

        static constexpr int kArpWt[6] = { 3, 0, 1, 10, 7, 18 }; // Hypersaw, Analog Saw, PWM, Brutal Saw-Fold, Hard-Sync, Digital Cold Buzz
        setP ("osc1Wave", static_cast<float> (kArpWt[a])); setP ("osc1Unison", (a == 0 || a == 4) ? 5.0f : 3.0f); setP ("osc1WtPos", rF (20, 75));
        setP ("osc2Wave", static_cast<float> (kArpWt[(a + 2) % 6])); setP ("osc2Unison", 1.0f); setP ("osc2Semi", (a == 1 || a == 2) ? 0.0f : 12.0f); setP ("osc2Mix", rF (48, 76));
        setP ("subMix", (a == 1 || a == 2) ? rF (55, 82) : rF (25, 48));
        setP ("fltMode", (a == 4 || a == 5) ? 5.0f : ((a == 3) ? 1.0f : 0.0f)); // K35 Scream LP, Silk LP, or Warm Analog LP!
        setP ("fltCut", (a == 1 || a == 2) ? rF (550, 1850) : rF (950, 4200));
        setP ("fltRes", rF (1.3f, 2.5f)); setP ("fltDrive", rF (16, 34)); setP ("fltEnvAmt", rF (54, 86));
        setP ("fltKeyTrack", 45.0f); setP ("oscRetrig", 1.0f);
        setP ("ampA", 0.002f); setP ("ampD", rF (0.14f, 0.30f)); setP ("ampS", rF (28, 60)); setP ("ampR", rF (0.07f, 0.20f));
        setP ("fltA", 0.002f); setP ("fltD", rF (0.10f, 0.24f)); setP ("fltS", rF (10, 28)); setP ("fltR", rF (0.07f, 0.18f));
        setP ("distOn", 1.0f); setP ("distMode", (a == 5) ? 3.0f : 1.0f); setP ("distDrive", rF (3.0f, 6.5f)); setP ("distMix", rF (16, 32));
        setP ("phaserMix", (a == 3 || a == 4) ? rF (14, 30) : 0.0f);
        setP ("chorusMix", 0.0f); setP ("delayMix", (a == 1) ? rF (8, 16) : rF (18, 34)); setP ("revMix", (a == 1) ? rF (6, 12) : rF (14, 26));
        setP ("lowCutHz", 20.0f); setP ("analogWarmth", rF (18, 34)); setP ("coldAir", rF (10, 28));
    }
    //==========================================================================
    // 10. CYBER & DARK FX
    //==========================================================================
    else if (cat == "Cyber & Dark FX")
    {
        const int fx = s % 5; // 0:Siren, 1:Pitch Riser, 2:Laser Downlifter, 3:Sub Impact Bomb, 4:Icy Comb/Noise Sweep
        setP ("osc1Wave", static_cast<float> (fx == 3 ? 23 : (fx == 0 ? 11 : (fx == 4 ? 18 : 3))));
        setP ("osc1Unison", (fx == 3) ? 1.0f : 5.0f); setP ("osc1WtPos", rF (20, 85));
        setP ("osc2Wave", static_cast<float> (fx == 0 ? 1 : 9)); setP ("osc2Unison", 3.0f);
        setP ("osc2Semi", (fx == 0) ? 7.0f : ((fx == 3) ? -12.0f : 0.0f)); setP ("osc2Mix", fx == 4 ? 30.0f : rF (45, 78));
        setP ("noiseMix", (fx == 4) ? rF (70, 96) : ((fx == 1 || fx == 2 || fx == 3) ? rF (28, 62) : rF (5, 18)));
        setP ("lfoSync", 0.0f);
        if (fx == 0) { setP ("lfoRate", rF (1.4f, 4.0f)); setP ("lfo1Dest2", 3.0f); setP ("lfoPitchAmt", rF (45, 85)); }
        else if (fx == 1) { setP ("pitchEnvAmt", -20.0f); setP ("fltA", rF (1.0f, 2.6f)); setP ("fltD", 2.5f); setP ("fltS", 100.0f); setP ("ampA", rF (0.4f, 1.6f)); setP ("fltEnvAmt", 85.0f); }
        else if (fx == 2) { setP ("pitchEnvAmt", 22.0f); setP ("fltA", 0.002f); setP ("fltD", rF (0.5f, 1.8f)); setP ("fltS", 0.0f); setP ("ampD", rF (0.6f, 2.0f)); setP ("ampS", 0.0f); setP ("fltEnvAmt", 75.0f); }
        else if (fx == 3) { setP ("pitchEnvAmt", 16.0f); setP ("subMix", 95.0f); setP ("fltCut", rF (180, 750)); setP ("fltD", rF (0.3f, 0.9f)); setP ("ampD", rF (1.0f, 2.6f)); setP ("ampS", 0.0f); }
        else              { setP ("fltMode", 7.0f); setP ("fltCut", rF (180, 1200)); setP ("fltRes", rF (2.4f, 4.0f)); setP ("fltA", rF (0.8f, 2.2f)); setP ("fltEnvAmt", 85.0f); setP ("ampA", rF (0.3f, 1.2f)); }
        if (fx != 4) { setP ("fltMode", (fx == 0) ? 5.0f : 0.0f); setP ("fltCut", (fx == 3) ? rF (180, 700) : rF (900, 4800)); setP ("fltRes", rF (1.6f, 3.0f)); }
        setP ("distOn", 1.0f); setP ("distMode", 1.0f); setP ("distDrive", rF (3, 8)); setP ("distMix", rF (15, 35));
        setP ("phaserMix", (fx == 1 || fx == 4) ? rF (30, 62) : rF (0, 20));
        setP ("delayMix", rF (26, 48)); setP ("delayFb", rF (42, 68)); setP ("revSize", rF (76, 95)); setP ("revShimmer", (fx == 1 || fx == 4) ? rF (25, 55) : 0.0f); setP ("revMix", rF (34, 60));
    }
    //==========================================================================
    // 12 & 13. AGGROTECH DRUM KITS & BEATS (400 Drum Models!)
    //==========================================================================
    else
    {
        setP ("kitMode", 1.0f);
        setP ("drumSeqOn", (cat == "Aggrotech Drum Beats") ? 1.0f : 0.0f);
        setP ("drumKeyTrig", 1.0f);
        setP ("distOn", (s % 3 == 0) ? 1.0f : 0.0f); setP ("distMode", 1.0f); setP ("distDrive", rF (2, 6)); setP ("distMix", rF (10, 24));
        setP ("chorusMix", 0.0f); setP ("delayMix", 0.0f); setP ("revSize", rF (32, 54)); setP ("revShimmer", 0.0f); setP ("revMix", rF (6, 16));
        setP ("analogWarmth", rF (22, 48)); setP ("coldAir", rF (15, 35)); setP ("pumpAmt", rF (20, 42));

        for (int d = 0; d < kNumDrumPads; ++d)
        {
            const juce::String dp = "D" + juce::String (d) + "_";
            setP (dp + "model", static_cast<float> (d == 1 && (s % 4 == 0) ? (rI (0, 4) * 10) : rI (0, 49)));
            setP (dp + "mute", 0.0f); setP (dp + "solo", 0.0f);
            setP (dp + "pitch", (d <= 1) ? rF (46, 54) : rF (40, 60));
            setP (dp + "decay", (d == 0) ? rF (42, 62) : (d == 1 ? rF (48, 72) : rF (25, 58)));
            setP (dp + "tone",  (d == 1) ? rF (68, 92) : rF (45, 82));
            setP (dp + "drive", (d == 0) ? rF (18, 48) : (d == 1 ? rF (15, 38) : rF (10, 35)));
            setP (dp + "level", (d <= 1) ? rF (90, 98) : rF (55, 76));
            setP (dp + "pan",   (d <= 1) ? 0.0f : rF (-35, 35));
        }

        if (cat == "Aggrotech Drum Beats")
        {
            if (info.index % 6 < 4) drumSeq.loadPattern (info.index % 4);
            else                    drumSeq.randomize (static_cast<uint32_t> (info.index) + 1u);
        }
    }

    // Unified Studio Mix-Ready Loudness Calibration (~ -6 dBFS across all 13 categories!)
    // Ensures Drum Beats, Basses, Acid 303, Leads, Pads & Choirs sit together cleanly in a DAW mix.
    if      (cat == "Brutal Leads & Saws")     setP ("masterGain", -0.5f);
    else if (cat == "Dark & Mystical Leads")   setP ("masterGain",  0.0f);
    else if (cat == "Industrial & EBM Basses") setP ("masterGain",  1.0f);
    else if (cat == "Reverse & Sub Basses")    setP ("masterGain",  0.5f);
    else if (cat == "Acid 303 & Diode")        setP ("masterGain",  1.2f);
    else if (cat == "Dark & Mystical Pads")    setP ("masterGain", -2.5f);
    else if (cat == "Trance Gate & Stutter")   setP ("masterGain", -1.5f);
    else if (cat == "Gothic Choirs & Drones")  setP ("masterGain", -2.5f);
    else if (cat == "Dark Arps & Sequences")   setP ("masterGain",  0.5f);
    else if (cat == "Cyber & Dark FX")         setP ("masterGain", -1.5f);
    else                                       setP ("masterGain", -1.2f); // Aggrotech Drum Kits & Beats
}

class PresetManager
{
public:
    static juce::File getPresetsDir()
    {
        auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                       .getChildFile ("SonicCrypt")
                       .getChildFile ("Hellgate")
                       .getChildFile ("Presets");
        if (! dir.exists()) dir.createDirectory();
        return dir;
    }

    static juce::File getFactoryFavsFile() { return getPresetsDir().getChildFile ("factory_favorites.txt"); }

    static std::set<int> loadFactoryFavorites()
    {
        std::set<int> favs;
        auto f = getFactoryFavsFile();
        if (f.existsAsFile())
        {
            juce::StringArray lines; f.readLines (lines);
            for (const auto& l : lines) if (l.trim().isNotEmpty()) favs.insert (l.trim().getIntValue());
        }
        else
        {
            for (const auto& info : getFactoryPresetTable())
                if (info.isFavoriteDefault) favs.insert (info.index);
        }
        return favs;
    }

    static void saveFactoryFavorites (const std::set<int>& favs)
    {
        juce::String s; for (int i : favs) s << i << "\n";
        getFactoryFavsFile().replaceWithText (s);
    }

    static bool toggleFactoryFavorite (int idx)
    {
        auto favs = loadFactoryFavorites();
        const bool on = (favs.count (idx) == 0);
        if (on) favs.insert (idx); else favs.erase (idx);
        saveFactoryFavorites (favs);
        return on;
    }

    static juce::String generateCyberName()
    {
        static const char* const kAdj[] = {
            "Crimson", "Obsidian", "Spectral", "Frozen", "Brutal", "Nocturnal", "Cyber",
            "Blood", "Iron", "Razor", "Lethal", "Abyssal", "Shadow", "Gothic", "Velvet"
        };
        static const char* const kNoun[] = {
            "Gate", "Hypersaw", "Pulse", "Venom", "Stomp", "Riot", "Blade",
            "Protocol", "Vector", "Frost", "Drive", "Diode", "Choir", "Core", "Cathedral"
        };
        std::mt19937 rng (std::random_device{}());
        return juce::String (kAdj[std::uniform_int_distribution<int> (0, 14) (rng)]) + " "
             + juce::String (kNoun[std::uniform_int_distribution<int> (0, 14) (rng)]);
    }

    // Generated name whose preset file does not exist yet, so a quick save never replaces another preset
    static juce::String generateUnusedCyberName()
    {
        const auto base = generateCyberName();
        auto name = base;
        for (int n = 2; getPresetsDir().getChildFile (name + ".hgate").exists(); ++n) name = base + " " + juce::String (n);
        return name;
    }

    std::vector<PresetEntry> scanAllPresets() const
    {
        std::vector<PresetEntry> list;
        const auto& table = getFactoryPresetTable();
        const auto fFavs = loadFactoryFavorites();
        list.reserve (table.size() + 64);

        for (const auto& f : table)
            list.push_back ({ f.name, f.category, getFactoryPresetTags (f), fFavs.count (f.index) > 0, true, f.index, {} });

        juce::Array<juce::File> files;
        getPresetsDir().findChildFiles (files, juce::File::findFiles, false, "*.hgate");
        files.sort();
        for (const auto& file : files)
        {
            PresetEntry e;
            e.isFactory = false; e.file = file;
            e.name = file.getFileNameWithoutExtension();
            e.category = "Brutal Leads & Saws";
            if (auto xml = juce::XmlDocument::parse (file))
                if (const auto* m = getLastChildByName (*xml, "HellgateMeta"))
                {
                    if (m->getStringAttribute ("name").isNotEmpty()) e.name = m->getStringAttribute ("name");
                    if (m->getStringAttribute ("category").isNotEmpty()) e.category = m->getStringAttribute ("category");
                    e.tags.addTokens (m->getStringAttribute ("tags"), ",", "");
                    e.tags.removeEmptyStrings (true);
                    e.isFavorite = m->getIntAttribute ("favorite", 0) != 0;
                }
            if (e.tags.isEmpty()) e.tags.add ("Dark");
            list.push_back (std::move (e));
        }
        return list;
    }

    static bool toggleUserPresetFavorite (const juce::File& file)
    {
        if (! file.existsAsFile()) return false;
        if (auto xml = juce::XmlDocument::parse (file))
        {
            auto* m = getLastChildByName (*xml, "HellgateMeta");
            if (m == nullptr) m = xml->createNewChildElement ("HellgateMeta");
            m->setAttribute ("favorite", (m->getIntAttribute ("favorite", 0) != 0) ? 0 : 1);
            return xml->writeTo (file);
        }
        return false;
    }

    static bool updateUserPresetMeta (const juce::File& file, const juce::String& newCat, const juce::StringArray& newTags)
    {
        if (! file.existsAsFile()) return false;
        if (auto xml = juce::XmlDocument::parse (file))
        {
            auto* m = getLastChildByName (*xml, "HellgateMeta");
            if (m == nullptr) m = xml->createNewChildElement ("HellgateMeta");
            if (newCat.isNotEmpty() && newCat != "All") m->setAttribute ("category", newCat);
            m->setAttribute ("tags", newTags.joinIntoString (","));
            return xml->writeTo (file);
        }
        return false;
    }
};

} // namespace Hellgate
