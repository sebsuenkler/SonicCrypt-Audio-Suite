#pragma once

#include <JuceHeader.h>
#include "DarkWavetables.h"
#include "NoctilithSynth.h"
#include <array>
#include <functional>
#include <vector>

namespace Noctilith
{

static constexpr int kNumFactoryPresets = 500;

struct FactoryPresetInfo
{
    int index = 0;
    const char* name = "";
    const char* category = "Drone";
    uint8_t subStyle = 0;   // 0..7 distinct sound-design archetype within the category
    bool isFavorite = false;
};

//==============================================================================
// 460 Curated Expansion Presets (Indices 40..499) across all 7 Categories
// Combined with Flagships 0..39 = 500 Curated Presets Total:
//   Drone (72), Dark Pad (72), Horror FX (72), Noise / Industrial (71),
//   Ritual Arp (71), Eerie Lead (71), Sub Abyss (71)
//==============================================================================
inline const std::vector<FactoryPresetInfo>& getExpansionPresetTable()
{
    static const std::vector<FactoryPresetInfo> kTable = []()
    {
        std::vector<FactoryPresetInfo> v;
        v.reserve (460);
        int idx = 40;
        auto addCat = [&] (const char* cat, const std::vector<const char*>& names)
        {
            for (size_t i = 0; i < names.size(); ++i)
            {
                const uint8_t style = static_cast<uint8_t> (i % 8);
                const bool fav = (i % 13 == 0);
                v.push_back ({ idx++, names[i], cat, style, fav });
            }
        };

        // --- DRONE: +65 (+7 flagship = 72) ---
        addCat ("Drone", {
            "Caverns of Y'ha-nthlei",       "Iron Lung Monolith",           "Mariana Trench Hum",
            "Drowned Basilica Organ",       "Plague Doctor Harmonium",      "Void Lighthouse Fog",
            "Rusted Bathysphere",           "Submerged Dynamo",             "Frozen Fjord Abyss",
            "Obsidian Spire Wind",          "Catacomb Air Shaft",           "Neutron Gravity Well",
            "Silent Necropolis Vault",      "Tidal Undercroft Drone",       "Ashen Monastery Bells",
            "Brine Corroded Hull",          "Chthonian Earth Groan",        "Distant Reactor Core",
            "Forgotten Mine Shaft",         "Ancient Brass Foghorn",        "Black Glass Resonance",
            "Midnight Cistern Echo",        "Sunken Submarine Sonar",       "Hollow Bone Cavern",
            "Dead Star Orbit",              "Subterranean Aqueduct",        "Sulphur Pit Breath",
            "Mourning Hurdy Gurdy",         "Eternity Pendulum",            "Basalt Pillar Hum",
            "Crypt Bellows Sustained",      "Abyssal Rift Pressure",        "Iron Foundry Ghost",
            "Permafrost Faultline",         "Weeping Gargoyle Wind",        "Drowned Cargo Hold",
            "Dark Matter Horizon",          "Blighted Orchard Drone",       "Sarcophagus Chamber",
            "Cold Steel Silo",              "Leviathan Undercurrent",       "Didgeridoo Ossuary",
            "Fogbound Harbor Horn",         "Sub-Zero Turbine",             "Cursed Bell Foundry",
            "Netherworld Harmonium",        "Tectonic Fault Drone",         "Wormhole Event Drift",
            "Cathedral Crypt Sub-Pipe",     "Ghost Freighter Engine",       "Stagnant Mire Vapor",
            "Obsidian Throat Chant",        "Shattered Lighthouse",         "Sunken Oil Rig",
            "Void Monolith Alignment",      "Pale Moon Tide",               "Reliquary Resonance",
            "Deep Well Acoustics",          "Black Tide Undertow",          "Forgotten Bunker Hum",
            "Cinder Vault Drone",           "Eclipsed Altar",               "Hollow Iron Cylinder",
            "Abyssal Pelagic Zone",         "Threshold of Kadath"
        });

        // --- DARK PAD: +64 (+8 flagship = 72) ---
        addCat ("Dark Pad", {
            "Mellotron Mausoleum",          "Velvet Shroud Strings",        "Drowned Soprano Mist",
            "Moonlit Ossuary Pad",          "Torn Cello Nocturne",          "Nebula Void Wash",
            "Viola da Gamba Lament",        "Ashen Cathedral Mist",         "Spectral Nuns Procession",
            "Sunken Glass Harmonica",       "Cold Northern Aurora",         "Withered Rose Harmonium",
            "Solar Wind Lament",            "Choir of the Forgotten",       "Haunted Conservatory",
            "Dusty Tape Mellotron",         "Deep Ocean Biolume",           "Twilight Crypt Clouds",
            "Obsidian Choir Swell",         "Nyckelharpa Winter Fog",       "Pale Lantern Atmosphere",
            "Mourning Strings Cluster",     "Subterranean Lake Mist",       "Frozen Chapel Organ",
            "Velvet Abyssal Choir",         "Hollow Woodwind Drift",        "Sighing Catacombs",
            "Eerie Tibetan Bowl Wash",      "Ghostly Brass Horizon",        "Distant Funeral Pad",
            "Crumbling Abbey Choir",        "Bleak Horizon Swell",          "Shadowed Nave Strings",
            "Crystalline Ice Vault",        "Liturgy in Black Minor",       "Wandering Spirit Choir",
            "Dusk Over Innsmouth",          "Muffled Underwater Voices",    "Broken Organ Loft",
            "Silken Nightmare Pad",         "Ancient Dust Clouds",          "Resonant Bone Choir",
            "Midnight Sea Fog",             "Sepulchre Warmth",             "Spectral Glass Veil",
            "Weeping Willow Mist",          "Forsaken Cloister Pad",        "Sinking Cathedral Swell",
            "Dark Amber Harmonics",         "Silent Frost Choir",           "Lost Astral Projection",
            "Catacomb Breeze Pad",          "Sorrow of Carcosa",            "Fading Vinyl Choir",
            "Hollow Throat Mist",           "Somber Contrabassoon Pad",     "Lantern in the Mist",
            "Void Velvet Texture",          "Buried Chapel Harmonics",      "Gloom & Stardust",
            "Misty Crypt Reeds",            "Nether Choir Horizon",         "Rusted Strings Elegy",
            "Eclipsed Sanctuary"
        });

        // --- HORROR FX: +66 (+6 flagship = 72) ---
        addCat ("Horror FX", {
            "Asylum Corridor Scrape",       "Poltergeist Musicbox",         "Bowed Steel Sawblade",
            "Possessed Attic Piano",        "Waterphone Stalker",           "Creaking Gallows Rope",
            "Glass Violin Shriek",          "Rosin Nightmare Bow",          "Distant Cellar Whispers",
            "Shivering Crypt Hinges",       "Phantom Footsteps Echo",       "Rusted Swing Set",
            "Spectral Banshee Breath",      "Shattered Mirror Chime",       "Cursed Doll Lullaby",
            "Elevator Cable Snap",          "Drowned Sailor Bell",          "Scratching Behind Walls",
            "Hospital Ward Fluorescent",    "Wailing Fog Siren",            "Twisted Fairground Organ",
            "Unholy Tritone Swell",         "Bowed Cymbal Terror",          "Cold Scalpel Scrape",
            "Inharmonic Ghost Voice",       "Nightmare Carousel",           "Bleeding Tape Loop",
            "Subterranean Roar",            "Broken Grandfather Clock",     "Plague Bell Hallucination",
            "Haunted Ward Intercom",        "Slithering Metal Wire",        "Demonic Throat Rattle",
            "Morgue Drawer Resonance",      "Eerie Porcelain Chime",        "Whispering Ventilation",
            "Stalker Violins Swell",        "Cursed Vinyl Skip",            "Ghost Ship Rigging",
            "Screaming Boiler Pipe",        "Shadow Figure Approach",       "Phantom Choir Stinger",
            "Creeping Tension Cluster",     "Rusted Iron Gate",             "Flickering Projector",
            "Disturbed Grave Echo",         "Chilling Waterphone Bow",      "Madhouse Piano Detune",
            "Frozen Breath Whisper",        "Lurking Abyssal Click",        "Broken Porcelain Doll",
            "Haunted Stairwell Wind",       "Cursed Musicbox Reverse",      "Metallic Flesh Tear",
            "Uncanny Valley Voice",         "Void Riser Swell",             "Shrieking Train Brakes",
            "Sub-Floor Knocking",           "Spectral Radio Ghost",         "Eldritch Tentacle Slither",
            "Apparition Materialize",       "Panic Heartbeat Swell",        "Asylum Restraint Clank",
            "Cursed Tape Warble",           "Bowed Glass Terror",           "Dread Horizon Stinger"
        });

        // --- NOISE / INDUSTRIAL: +64 (+7 flagship = 71) ---
        addCat ("Noise / Industrial", {
            "Chernobyl Dosimeter",          "Hydraulic Press Room",         "Shortwave Spy Broadcast",
            "Rust Grinder Foundry",         "Cathode Ray Meltdown",         "Bio-Mechanical Hive",
            "Broken Transistor Fuzz",       "Nuclear Bunker Klaxon",        "Arc Welder Static",
            "Corroded Pipe Factory",        "Magnetic Tape Chew",           "High-Voltage Substation",
            "Chaos Monolith Crush",         "Radioactive Fallout Wind",     "Scrapyard Crusher",
            "Dead Channel Telemetry",       "Industrial Steam Valve",       "Power Electronics Wall",
            "Glitching Nerve Grid",         "Abattoir Machinery",           "Bunker Air Filtration",
            "Degraded VHS Tracking",        "Overloaded Transformer",       "Toxic Sludge Bubbler",
            "Rusted Conveyor Belt",         "Signal Jammer Pulse",          "Shattered Vacuum Tube",
            "Harsh Diode Scream",           "Subway Tunnel Roar",           "Cold War Radar Sweep",
            "Encrypted Morse Static",       "Furnace Combustion",           "Acid Etched Metal",
            "Bit-Crushed Nightmare",        "Diesel Generator Drone",       "Barbed Wire Tension",
            "Static Storm Front",           "Mangled Cassette Deck",        "Bio-Tube Incubator",
            "Smelting Vat Rumble",          "Corrupted Firmware Hum",       "Concrete Bunker Echo",
            "Electric Chair Arc",           "Distorted Megaphone",          "Sewage Pump Rhythm",
            "Iron Shavings Comb",           "Void Telemetry Burst",         "Folded Sine Destruction",
            "Harsh Industrial Grind",       "Broken Geiger Counter",        "Caged Dynamo Hum",
            "Dark Ambient Powernoise",      "Slag Heap Scrape",             "Shortwave Phantom",
            "Terminal Relay Clicks",        "Pressurized Bulkhead",         "Siren Overdrive Wall",
            "Rotting Reel-to-Reel",         "Cybernetic Heartbeat",         "Ashen Factory Floor",
            "Plasma Cutter Arc",            "Sub-Fold Static Crush",        "Abandoned Powerplant",
            "Monolith Feedback Wall"
        });

        // --- RITUAL ARP: +65 (+6 flagship = 71) ---
        addCat ("Ritual Arp", {
            "Innsmouth Tide Pulse",         "Bone Marimba Ritual",          "Phrygian Crypt March",
            "Locrian Shadow Arp",           "Obsidian Bell Sequence",       "Diminished Altar Steps",
            "Necropolis Pipe Arp",          "Cursed Musicbox Steps",        "Tritone Cult Procession",
            "Rusted Wire Pluck Arp",        "Plague Bell Ostinato",         "Dark Cathedral Chord Pulse",
            "Whole-Tone Void Drift",        "Skull Drum & Bell Arp",        "Iron Gong Cadence",
            "Sunken Temple Sequence",       "Ghostly Harp Arpeggio",        "Subterranean Pulse Matrix",
            "Midnight Coven Chant",         "Chromatic Horror Steps",       "Bowed Cello Ostinato",
            "Clockwork Asylum Arp",         "Drowned Bell Sequence",        "Ritual Dagger Plucks",
            "Eldritch Summoning Steps",     "Cold Glass Chime Arp",         "Catacomb Torch March",
            "Nyckelharpa Folk Arp",         "Occult Organ Chord Pulse",     "Crypt Chime Chaos Drift",
            "Forbidden Tome Sequence",      "Hollow Flute Arpeggio",        "Shadow Walker Bassline",
            "Blood Moon Ostinato",          "Tibet Horn Ritual Pulse",      "Dark Matter Pulsar Arp",
            "Shattered Harp Steps",         "Dystopian Siren Sequence",     "Industrial Piston Arp",
            "Nerve Impulse Sequence",       "Haunted Piano Arpeggio",       "Spectral Choir Chord Arp",
            "Viola da Gamba Ostinato",      "R'lyeh Awakening Pulse",       "Iron Pendulum Sequence",
            "Mourning Bell Cadence",        "Void Telemetry Arpeggio",      "Blighted Village March",
            "Candlelit Crypt Steps",        "Abyssal Sub Ostinato",         "Cursed Reliquary Arp",
            "Dead Star Pulse Matrix",       "Frozen Chime Procession",      "Withered Harp Sequence",
            "Black Liturgy Chords",         "Labyrinth Step Runner",        "Graveyard Fog Pulse",
            "Obsidian Flute Steps",         "Gargoyle Spire Arp",           "Nocturnal Cult Rhythm",
            "Sunken Organ Ostinato",        "Chthonian Heartbeat Arp",      "Phantom Musicbox Walk",
            "Arcane Sigil Sequence",        "Ritual of the Deep"
        });

        // --- EERIE LEAD: +67 (+4 flagship = 71) ---
        addCat ("Eerie Lead", {
            "Phantom Theremin Solo",        "Weeping Musical Saw",          "Haunted Fairground Reed",
            "Hollow Bone Flute Lead",       "Ghost Soprano Voice",          "Detuned Attic Violin",
            "Bass Clarinet Shadow",         "Contrabassoon Solo",           "Tuvan Throat Whistle",
            "Cursed Accordion Waltz",       "Broken Musicbox Melody",       "Singing Glass Solo",
            "Mellotron Flute Ghost",        "Rusted Hurdy Gurdy Lead",      "Banshee Cry Lead",
            "Viola da Gamba Solo",          "Drowned Siren Voice",          "Tape-Warped Organ Lead",
            "Torn Cello Harmonic Lead",     "Ice Cavern Whistle",           "Spectral Theremin Drift",
            "Lonely Crypt Harmonium",       "Bowed Metal Solo",             "Eerie Whistle in Fog",
            "Shadow Puppet Reed",           "Nyckelharpa Melody",           "Pale Lantern Flute",
            "Broken Clarinet Lament",       "Uncanny Vibrato Lead",         "Grief-Stricken Violin",
            "Ghostly Oboe Mirage",          "Vintage Horror Theremin",      "Sunken Cathedral Horn",
            "Whispering Reed Solo",         "Lost Child Musicbox",          "Cold Glass Harmonica",
            "Mourning Sawblade",            "Creaking Bow Lead",            "Distant War Horn Solo",
            "Forbidden Melody Lead",        "Dusty Vinyl Soprano",          "Ashen Wind Flute",
            "Nostalgic Nightmare Lead",     "Hollow Pipe Melancholy",       "Twilight Accordion",
            "Spectral Bird Cry",            "Bowed Glass Melody",           "Melancholy Tape Synth",
            "Subterranean Brass Lead",      "Foggy Pier Clarinet",          "Sorrowful Throat Lead",
            "Haunted Toy Piano",            "Wavering Ghost Sine",          "Dying Transistor Lead",
            "Obsidian Reed Solo",           "Carcosa Ballad Lead",          "Midnight Whistle",
            "Cursed Lullaby Bell",          "Frozen Soprano Solo",          "Weeping Brass Echo",
            "Hollow Skull Flute",           "Gloom Violin Solo",            "Lost Signal Theremin",
            "Dark Fairy Tale Reed",         "Shattered Bow Melody",         "Abyssal Whale Call",
            "Elegy for the Void"
        });

        // --- SUB ABYSS: +69 (+2 flagship = 71) ---
        addCat ("Sub Abyss", {
            "Mariana Sub-Trench",           "Kraken Awakening Bass",        "Black Hole Gravity Sub",
            "Tectonic Plate Shift",         "Leviathan Sub-Groan",          "Sunken Hull Sub-Impact",
            "Cathedral 64ft Pedal",         "Obsidian Earth Sub",           "Void Brass Sub-Wall",
            "Distant Sub-Thunder Bass",     "Sub-Fold Nightmare Bass",      "Dark Matter Sub-Sine",
            "Chthonian Pulse Bass",         "Abyssal Foghorn Sub",          "Deep Mantle Rumble",
            "Bathysphere Crush Sub",        "Iron Reactor Sub-Hum",         "Tibetan Dungchen Sub",
            "R'lyeh Foundation Bass",       "Subterranean Fault Sub",       "Dead Star Gravity Bass",
            "Drowned Organ Pedal",          "Heavy Hydraulic Sub",          "Sub-Zero Glacier Crack",
            "Bunker Blast Sub",             "Netherworld Choir Sub",        "Neutron Core Bass",
            "Sunken Titan Hull",            "Volcanic Vent Sub",            "Eldritch Belly Rumble",
            "Hollow Earth Sub-Drone",       "Crushing Depth Pressure",      "Monolith Infrasound",
            "Plague Horn Sub-Wall",         "Black Tide Sub-Swell",         "Wormhole Gravity Bass",
            "Rusty Turbine Sub",            "Crypt Vault Sub-Pipe",         "Abyssal Heartbeat Sub",
            "Ocean Floor Tremor",           "Dark Tube Sub-Growl",          "FM Abyssal Sub-Reese",
            "Cavernous Fifth Sub",          "Tritone Sub-Monolith",         "Didgeridoo Earth Sub",
            "Contrabassoon Sub-Floor",      "Sunken Cathedral Bass",        "Brine Trench Sub",
            "Iron Foundry Sub-Throb",       "Subterranean River",           "Void Pulse Sub-Engine",
            "Static Monolith Sub",          "Acid Scrapyard Sub",           "Cursed Organ Sub-Pedal",
            "Shadow Colossal Bass",         "Tidal Abyss Sub",              "Forgotten Pit Rumble",
            "Gloom Sub-Harmonic",           "Plasma Core Sub",              "Dread Horizon Sub",
            "Frozen Trench Bass",           "Ashen Earth Sub",              "Necropolis Sub-Choir",
            "Silent Chasm Sub",             "Event Horizon Sub-Fold",       "Deep Cavern Sub-Pipe",
            "Lovecraftian Deep Bass",       "End of All Light Sub",         "Absolute Zero Sub"
        });

        return v;
    }();
    return kTable;
}

inline juce::StringArray getExpansionPresetTags (const FactoryPresetInfo& info)
{
    juce::StringArray tags;
    const juce::String cat (info.category);
    const int s = info.subStyle;

    if (cat == "Drone")
    {
        tags.add ("Subterranean");
        tags.add ((s % 2 == 0) ? "Evolving" : "Lovecraft");
        if (s == 1 || s == 5) tags.add ("Metallic");
        if (s == 2 || s == 6) tags.add ("Tape");
        if (s == 3 || s == 7) tags.add ("Whisper");
    }
    else if (cat == "Dark Pad")
    {
        tags.add ("Evolving");
        tags.add ((s % 3 == 0) ? "Whisper" : "Lovecraft");
        if (s == 1 || s == 4 || s == 7) tags.add ("Tape");
        if (s == 2 || s == 5) tags.add ("Metallic");
        if (s == 3 || s == 6) tags.add ("Subterranean");
    }
    else if (cat == "Horror FX")
    {
        tags.add ("Lovecraft");
        if (s == 0 || s == 2 || s == 5) tags.add ("Metallic");
        if (s == 1 || s == 4 || s == 6) tags.add ("Tape");
        if (s == 3 || s == 7) tags.add ("Harsh");
        if (s % 2 == 0) tags.add ("Whisper");
    }
    else if (cat == "Noise / Industrial")
    {
        tags.add ("Harsh");
        if (s % 2 == 0) tags.add ("Metallic");
        if (s == 1 || s == 3 || s == 6) tags.add ("Tape");
        if (s == 2 || s == 5 || s == 7) tags.add ("Subterranean");
    }
    else if (cat == "Ritual Arp")
    {
        tags.add ("Ritual");
        tags.add ((s % 2 == 0) ? "Lovecraft" : "Metallic");
        if (s == 1 || s == 5) tags.add ("Tape");
        if (s == 3 || s == 7) tags.add ("Subterranean");
    }
    else if (cat == "Eerie Lead")
    {
        tags.add ((s % 2 == 0) ? "Tape" : "Whisper");
        tags.add ("Lovecraft");
        if (s == 1 || s == 4 || s == 7) tags.add ("Evolving");
        if (s == 3 || s == 6) tags.add ("Metallic");
    }
    else // Sub Abyss
    {
        tags.add ("Subterranean");
        tags.add ("Lovecraft");
        if (s == 1 || s == 4 || s == 7) tags.add ("Harsh");
        if (s == 2 || s == 5) tags.add ("Evolving");
        if (s == 3 || s == 6) tags.add ("Whisper");
    }
    return tags;
}

//==============================================================================
// Curated Archetype Sound-Design Applier for Expansion Presets (40..499)
// Deterministic per-preset curated recipe utilizing all 100 Wavetables & FX!
//==============================================================================
inline void applyCuratedExpansionPreset (const FactoryPresetInfo& info,
                                         const std::function<void (const juce::String&, float)>& setP,
                                         RitualSeqData& ritualSeq)
{
    // Deterministic hash generator unique to each preset index
    uint32_t st = static_cast<uint32_t> (info.index) * 2654435761u ^ 0x9E3779B9u;
    auto nextU = [&]() -> uint32_t {
        st ^= st << 13;
        st ^= st >> 17;
        st ^= st << 5;
        return st;
    };
    auto r01 = [&]() -> float { return static_cast<float> (nextU() & 0xFFFFu) / 65535.0f; };
    auto rF  = [&] (float lo, float hi) -> float { return lo + r01() * (hi - lo); };
    auto rI  = [&] (int lo, int hi) -> int { return lo + static_cast<int> (nextU() % static_cast<uint32_t> (hi - lo + 1)); };
    auto pick = [&] (const std::initializer_list<int>& pool) -> int {
        const auto n = pool.size();
        return *(pool.begin() + (nextU() % n));
    };

    const juce::String cat (info.category);
    const int style = info.subStyle;

    // Curated Wavetable Pools across all 100 wavetables (0..99)
    static const std::initializer_list<int> kDroneWts   = { 0, 1, 2, 3, 4, 5, 18, 21, 36, 37, 39, 40, 42, 50, 61, 62, 64, 66, 67, 72, 76, 82, 85, 88 };
    static const std::initializer_list<int> kPadWts     = { 2, 9, 12, 13, 14, 15, 16, 17, 18, 19, 25, 36, 41, 46, 48, 49, 65, 68, 70, 73, 74, 78, 87, 89 };
    static const std::initializer_list<int> kHorrorWts  = { 6, 7, 8, 10, 11, 24, 25, 26, 27, 28, 29, 39, 43, 44, 45, 53, 57, 60, 63, 69, 74, 75, 80, 81 };
    static const std::initializer_list<int> kNoiseWts   = { 30, 31, 32, 33, 34, 35, 38, 54, 55, 56, 57, 58, 59, 63, 84, 86, 90, 91, 92, 93, 94, 95, 96, 97, 98, 99 };
    static const std::initializer_list<int> kArpWts     = { 10, 18, 20, 22, 24, 26, 27, 28, 29, 38, 42, 44, 46, 47, 50, 53, 60, 70, 76, 77, 80, 81, 83, 84, 91 };
    static const std::initializer_list<int> kLeadWts    = { 9, 13, 17, 19, 20, 21, 22, 23, 25, 29, 41, 42, 43, 44, 45, 51, 52, 68, 70, 71, 73, 75, 78, 79, 82 };
    static const std::initializer_list<int> kSubWts     = { 0, 1, 3, 4, 5, 20, 21, 34, 37, 39, 40, 48, 50, 51, 58, 61, 62, 66, 71, 72, 76, 85, 88, 90, 93 };

    if (cat == "Drone")
    {
        setP ("L0_engine", 0); setP ("L0_wt", static_cast<float> (pick (kDroneWts))); setP ("L0_semi", style % 2 == 0 ? 0.0f : -12.0f); setP ("L0_level", rF (82, 95)); setP ("L0_morph", rF (15, 75));
        setP ("L1_engine", 0); setP ("L1_wt", static_cast<float> (pick (kDroneWts))); setP ("L1_semi", static_cast<float> (pick ({ -12, 0, 6, 7 }))); setP ("L1_detune", rF (-22, 22)); setP ("L1_level", rF (68, 90)); setP ("L1_morph", rF (20, 85));
        setP ("L2_engine", 2); setP ("L2_noise", static_cast<float> (pick ({ 0, 2, 3, 4, 5, 6, 7, 9 }))); setP ("L2_level", rF (42, 74)); setP ("L2_morph", rF (20, 75));
        setP ("L3_engine", style % 3 == 0 ? 0.0f : 3.0f);
        if (style % 3 == 0) setP ("L3_wt", static_cast<float> (pick (kPadWts)));
        setP ("L3_semi", -12.0f); setP ("L3_level", rF (72, 94)); setP ("L3_morph", rF (15, 65));

        setP ("envAttack", rF (0.9f, 2.6f)); setP ("envDecay", rF (1.5f, 3.5f)); setP ("envSustain", rF (84, 98)); setP ("envRelease", rF (3.8f, 7.5f));
        setP ("filterMode", static_cast<float> (pick ({ 0, 0, 1, 2 }))); setP ("filterCutoff", rF (750, 3200)); setP ("filterReso", rF (0.9f, 2.2f));
        setP ("macroDarkness", rF (28, 56)); setP ("macroCorrupt", rF (12, 42)); setP ("macroDrift", rF (45, 82)); setP ("macroAbyss", rF (62, 88));
        setP ("reverbSize", rF (88, 98)); setP ("reverbMix", rF (52, 74)); setP ("subShimmer", rF (32, 68)); setP ("shimmerMode", static_cast<float> (pick ({ 0, 0, 1, 3 })));
        setP ("spaceRotDepth", rF (30, 72)); setP ("subBoost", rF (3.5f, 8.0f));
        if (style == 1 || style == 5) { setP ("resOn", 1); setP ("resHz", rF (65, 190)); setP ("resDecay", rF (72, 90)); setP ("resDiss", rF (40, 82)); setP ("resMix", rF (28, 52)); }
        if (style == 2 || style == 6) { setP ("tapeOn", 1); setP ("tapeWow", rF (28, 62)); setP ("tapeDegrade", rF (22, 48)); setP ("tapeDropout", rF (10, 32)); }
        if (style == 4) { setP ("dissOn", 1); setP ("dissHz", rF (-24, 24)); setP ("dissMix", rF (22, 44)); }
        if (style == 7) { setP ("driveOn", 1); setP ("driveMode", 0); setP ("driveDb", rF (8, 16)); setP ("driveMix", rF (35, 58)); }
        setP ("mod2_src", static_cast<float> (pick ({ 1, 2, 3 }))); setP ("mod2_dst", static_cast<float> (pick ({ 0, 2, 3, 4, 8, 9 }))); setP ("mod2_amt", rF (25, 62));
    }
    else if (cat == "Dark Pad")
    {
        setP ("L0_engine", 0); setP ("L0_wt", static_cast<float> (pick (kPadWts))); setP ("L0_semi", 0.0f); setP ("L0_level", rF (84, 96)); setP ("L0_morph", rF (15, 80));
        setP ("L1_engine", 0); setP ("L1_wt", static_cast<float> (pick (kPadWts))); setP ("L1_semi", static_cast<float> (pick ({ 0, 7, 12, -12 }))); setP ("L1_detune", rF (-18, 22)); setP ("L1_level", rF (70, 88)); setP ("L1_morph", rF (20, 85));
        setP ("L2_engine", style % 2 == 0 ? 2.0f : 0.0f);
        if (style % 2 == 0) { setP ("L2_noise", static_cast<float> (pick ({ 0, 3, 4, 6 }))); setP ("L2_level", rF (38, 66)); }
        else                { setP ("L2_wt", static_cast<float> (pick (kPadWts))); setP ("L2_semi", static_cast<float> (pick ({ 3, 7, 12 }))); setP ("L2_level", rF (55, 78)); }
        setP ("L3_engine", style % 3 == 0 ? 3.0f : 0.0f);
        if (style % 3 != 0) setP ("L3_wt", static_cast<float> (pick (kDroneWts)));
        setP ("L3_semi", -12.0f); setP ("L3_level", rF (62, 84));

        setP ("envAttack", rF (0.95f, 2.4f)); setP ("envDecay", rF (1.5f, 3.2f)); setP ("envSustain", rF (82, 96)); setP ("envRelease", rF (3.5f, 7.0f));
        setP ("filterMode", static_cast<float> (pick ({ 0, 2, 2, 1 }))); setP ("filterCutoff", rF (1100, 3800)); setP ("filterReso", rF (1.0f, 2.1f));
        setP ("macroDarkness", rF (22, 48)); setP ("macroCorrupt", rF (10, 32)); setP ("macroDrift", rF (50, 84)); setP ("macroAbyss", rF (64, 90));
        setP ("reverbSize", rF (90, 98)); setP ("reverbMix", rF (56, 78)); setP ("subShimmer", rF (35, 64)); setP ("shimmerMode", static_cast<float> (pick ({ 0, 1, 3, 4 })));
        setP ("spaceRotDepth", rF (38, 76)); setP ("delayMix", rF (22, 44)); setP ("uncannyDetune", rF (14, 38));
        if (style == 1 || style == 4 || style == 7) { setP ("tapeOn", 1); setP ("tapeWow", rF (32, 64)); setP ("tapeDegrade", rF (22, 45)); setP ("tapeDropout", rF (12, 30)); }
        if (style == 2 || style == 5) { setP ("resOn", 1); setP ("resHz", rF (110, 260)); setP ("resDecay", rF (68, 86)); setP ("resDiss", rF (20, 55)); setP ("resMix", rF (22, 42)); }
        setP ("mod2_src", static_cast<float> (pick ({ 1, 2, 3 }))); setP ("mod2_dst", static_cast<float> (pick ({ 0, 2, 8, 9 }))); setP ("mod2_amt", rF (28, 60));
    }
    else if (cat == "Horror FX")
    {
        setP ("L0_engine", 0); setP ("L0_wt", static_cast<float> (pick (kHorrorWts))); setP ("L0_semi", static_cast<float> (pick ({ 0, 6, 12 }))); setP ("L0_level", rF (84, 96)); setP ("L0_morph", rF (25, 90));
        setP ("L1_engine", 0); setP ("L1_wt", static_cast<float> (pick (kHorrorWts))); setP ("L1_semi", static_cast<float> (pick ({ 1, 6, 11, 12, -6 }))); setP ("L1_detune", rF (-35, 38)); setP ("L1_level", rF (72, 92));
        setP ("L2_engine", 2); setP ("L2_noise", static_cast<float> (pick ({ 0, 1, 3, 4, 5, 6, 8, 9 }))); setP ("L2_level", rF (58, 86)); setP ("L2_morph", rF (30, 85));
        setP ("L3_engine", style % 2 == 0 ? 0.0f : 2.0f);
        if (style % 2 == 0) { setP ("L3_wt", static_cast<float> (pick (kHorrorWts))); setP ("L3_semi", static_cast<float> (pick ({ -12, 0, 6 }))); }
        else                { setP ("L3_noise", static_cast<float> (pick ({ 4, 5, 6, 7 }))); }
        setP ("L3_level", rF (55, 82));

        const bool percFx = (style == 1 || style == 6);
        setP ("envAttack", percFx ? rF (0.01f, 0.08f) : rF (0.35f, 1.4f));
        setP ("envDecay", rF (0.7f, 2.4f));
        setP ("envSustain", percFx ? rF (10, 32) : rF (70, 92));
        setP ("envRelease", rF (2.8f, 6.5f));
        setP ("filterMode", static_cast<float> (pick ({ 0, 1, 2, 3 }))); setP ("filterCutoff", rF (950, 5600)); setP ("filterReso", rF (1.3f, 3.0f));
        setP ("filterFmAmt", (style % 2 == 1) ? rF (22, 62) : 0.0f); setP ("filterFmHz", rF (75, 340));
        setP ("resOn", (style == 0 || style == 2 || style == 5) ? 1.0f : 0.0f);
        setP ("resHz", rF (95, 340)); setP ("resDecay", rF (76, 92)); setP ("resDiss", rF (62, 98)); setP ("resMix", rF (40, 68));
        setP ("dissOn", (style == 0 || style == 3 || style == 5 || style == 7) ? 1.0f : 0.0f);
        setP ("dissHz", (r01() > 0.5f ? 1.0f : -1.0f) * rF (12, 95)); setP ("dissMix", rF (35, 65));
        setP ("tapeOn", (style == 1 || style == 4 || style == 6) ? 1.0f : 0.0f);
        setP ("tapeWow", rF (48, 86)); setP ("tapeDegrade", rF (34, 68)); setP ("tapeDropout", rF (22, 55));
        if (style == 3 || style == 7) { setP ("driveOn", 1); setP ("driveMode", static_cast<float> (rI (1, 3))); setP ("driveDb", rF (12, 24)); setP ("driveMix", rF (45, 72)); }
        setP ("shimmerMode", static_cast<float> (pick ({ 2, 2, 4, 1 }))); // Heavy Tritone +6 ST Horror Shimmer!
        setP ("subShimmer", rF (36, 70)); setP ("reverbSize", rF (88, 97)); setP ("reverbMix", rF (56, 76));
        setP ("delayTime", rF (280, 880)); setP ("delayFb", rF (45, 72)); setP ("delayMix", rF (30, 52));
        setP ("uncannyDetune", rF (28, 68)); setP ("macroCorrupt", rF (32, 72)); setP ("macroAbyss", rF (62, 88));
        setP ("mod2_src", 3); setP ("mod2_dst", static_cast<float> (pick ({ 1, 5, 6, 7 }))); setP ("mod2_amt", rF (35, 72));
    }
    else if (cat == "Noise / Industrial")
    {
        setP ("L0_engine", style % 2 == 0 ? 2.0f : 0.0f);
        if (style % 2 == 0) setP ("L0_noise", static_cast<float> (pick ({ 1, 2, 5, 7, 8, 9 })));
        else                setP ("L0_wt", static_cast<float> (pick (kNoiseWts)));
        setP ("L0_semi", -12.0f); setP ("L0_level", rF (86, 98)); setP ("L0_morph", rF (30, 95));

        setP ("L1_engine", 0); setP ("L1_wt", static_cast<float> (pick (kNoiseWts))); setP ("L1_semi", static_cast<float> (pick ({ -12, 0, 6 }))); setP ("L1_level", rF (78, 94)); setP ("L1_morph", rF (35, 95));
        setP ("L2_engine", 2); setP ("L2_noise", static_cast<float> (pick ({ 1, 2, 3, 5, 8, 9 }))); setP ("L2_level", rF (68, 92)); setP ("L2_morph", rF (25, 90));
        setP ("L3_engine", style % 3 == 0 ? 3.0f : 0.0f);
        if (style % 3 != 0) setP ("L3_wt", static_cast<float> (pick (kNoiseWts)));
        setP ("L3_semi", -12.0f); setP ("L3_morph", rF (55, 95)); setP ("L3_level", rF (75, 95));

        setP ("envAttack", rF (0.04f, 0.55f)); setP ("envRelease", rF (1.2f, 4.0f));
        setP ("filterMode", static_cast<float> (pick ({ 0, 1, 1, 3 }))); setP ("filterCutoff", rF (900, 6800)); setP ("filterReso", rF (1.4f, 3.2f));
        setP ("filterFmAmt", rF (25, 78)); setP ("filterFmHz", rF (80, 460));
        setP ("driveOn", 1); setP ("driveMode", static_cast<float> (rI (0, 3))); setP ("driveDb", rF (14, 30)); setP ("driveMix", rF (55, 88));
        if (style % 2 == 0) { setP ("resOn", 1); setP ("resHz", rF (60, 220)); setP ("resDecay", rF (72, 90)); setP ("resDiss", rF (68, 96)); setP ("resMix", rF (35, 62)); }
        if (style == 1 || style == 3 || style == 6) { setP ("tapeOn", 1); setP ("tapeWow", rF (42, 78)); setP ("tapeDegrade", rF (48, 88)); setP ("tapeDropout", rF (32, 72)); }
        if (style == 2 || style == 4 || style == 7) { setP ("dissOn", 1); setP ("dissHz", (r01() > 0.5f ? 1.0f : -1.0f) * rF (28, 165)); setP ("dissMix", rF (40, 72)); }
        setP ("macroCorrupt", rF (52, 90)); setP ("macroDarkness", rF (15, 42)); setP ("macroAbyss", rF (38, 68));
        setP ("reverbSize", rF (70, 92)); setP ("reverbMix", rF (32, 58)); setP ("delayMix", rF (25, 48));
        setP ("mod2_src", 3); setP ("mod2_dst", static_cast<float> (pick ({ 1, 2, 6, 7 }))); setP ("mod2_amt", rF (40, 82));
    }
    else if (cat == "Ritual Arp")
    {
        setP ("L0_engine", 0); setP ("L0_wt", static_cast<float> (pick (kArpWts))); setP ("L0_semi", 0.0f); setP ("L0_level", rF (86, 96)); setP ("L0_morph", rF (15, 78));
        setP ("L1_engine", 0); setP ("L1_wt", static_cast<float> (pick (kArpWts))); setP ("L1_semi", static_cast<float> (pick ({ -12, 0, 7, 12 }))); setP ("L1_detune", rF (-14, 14)); setP ("L1_level", rF (68, 86));
        setP ("L2_engine", style % 2 == 0 ? 0.0f : 2.0f);
        if (style % 2 == 0) { setP ("L2_wt", static_cast<float> (pick (kHorrorWts))); setP ("L2_semi", static_cast<float> (pick ({ 6, 7, 12 }))); }
        else                { setP ("L2_noise", static_cast<float> (pick ({ 0, 3, 6, 9 }))); }
        setP ("L2_level", rF (45, 70));
        setP ("L3_engine", 3); setP ("L3_semi", -12.0f); setP ("L3_level", rF (68, 88)); setP ("L3_morph", rF (20, 65));

        setP ("seqOn", 1);
        setP ("seqArpMode", static_cast<float> (style % 6));
        setP ("seqRate", static_cast<float> (pick ({ 1, 2, 2, 3 })));
        setP ("seqScale", static_cast<float> (pick ({ 1, 2, 3, 4, 5 })));
        setP ("seqSteps", static_cast<float> (pick ({ 8, 12, 16, 16 })));
        setP ("seqDetune", rF (4.0f, 22.0f));
        ritualSeq.loadDarkPattern (info.index % 3);

        setP ("envAttack", rF (0.008f, 0.035f)); setP ("envDecay", rF (0.32f, 1.15f)); setP ("envSustain", rF (12, 38)); setP ("envRelease", rF (0.9f, 2.8f));
        setP ("filterMode", static_cast<float> (pick ({ 0, 0, 1, 2 }))); setP ("filterCutoff", rF (1400, 5200)); setP ("filterReso", rF (1.0f, 2.2f));
        setP ("delayTime", rF (220, 680)); setP ("delayFb", rF (40, 66)); setP ("delayMix", rF (32, 54));
        setP ("reverbSize", rF (82, 95)); setP ("reverbMix", rF (44, 66)); setP ("shimmerMode", static_cast<float> (pick ({ 0, 1, 3, 4 }))); setP ("subShimmer", rF (25, 55));
        if (style == 1 || style == 5) { setP ("tapeOn", 1); setP ("tapeWow", rF (24, 48)); setP ("tapeDegrade", rF (20, 40)); }
        if (style == 2 || style == 6) { setP ("driveOn", 1); setP ("driveMode", 0); setP ("driveDb", rF (8, 16)); setP ("driveMix", rF (35, 55)); }
        setP ("macroDarkness", rF (20, 44)); setP ("macroAbyss", rF (48, 72));
    }
    else if (cat == "Eerie Lead")
    {
        setP ("L0_engine", 0); setP ("L0_wt", static_cast<float> (pick (kLeadWts))); setP ("L0_semi", 0.0f); setP ("L0_level", rF (88, 98)); setP ("L0_morph", rF (18, 80));
        setP ("L1_engine", 0); setP ("L1_wt", static_cast<float> (pick (kLeadWts))); setP ("L1_semi", static_cast<float> (pick ({ 0, 0, 12, -12 }))); setP ("L1_detune", rF (-24, 24)); setP ("L1_level", rF (62, 82));
        setP ("L2_engine", 2); setP ("L2_noise", static_cast<float> (pick ({ 0, 3, 4 }))); setP ("L2_level", rF (32, 56));
        setP ("L3_engine", 0); setP ("L3_wt", static_cast<float> (pick (kPadWts))); setP ("L3_semi", static_cast<float> (pick ({ 0, 7, 12 }))); setP ("L3_level", rF (42, 65));

        setP ("envAttack", rF (0.04f, 0.28f)); setP ("envDecay", rF (0.6f, 1.8f)); setP ("envSustain", rF (65, 92)); setP ("envRelease", rF (1.6f, 3.8f));
        setP ("filterMode", static_cast<float> (pick ({ 0, 0, 2, 1 }))); setP ("filterCutoff", rF (1600, 5600)); setP ("filterReso", rF (1.0f, 2.2f));
        setP ("tapeOn", (style % 2 == 0) ? 1.0f : 0.0f);
        setP ("tapeWow", rF (38, 74)); setP ("tapeDegrade", rF (24, 48)); setP ("tapeDropout", rF (12, 34));
        setP ("uncannyDetune", rF (24, 58));
        setP ("delayTime", rF (320, 680)); setP ("delayFb", rF (42, 65)); setP ("delayMix", rF (32, 52));
        setP ("reverbSize", rF (86, 96)); setP ("reverbMix", rF (48, 68)); setP ("shimmerMode", static_cast<float> (pick ({ 3, 4, 1 }))); setP ("subShimmer", rF (24, 54));
        setP ("macroDarkness", rF (18, 40)); setP ("macroDrift", rF (42, 74)); setP ("macroAbyss", rF (54, 78));
    }
    else // Sub Abyss
    {
        setP ("L0_engine", 0); setP ("L0_wt", static_cast<float> (pick (kSubWts))); setP ("L0_semi", -12.0f); setP ("L0_level", rF (90, 98)); setP ("L0_morph", rF (15, 72));
        setP ("L1_engine", 0); setP ("L1_wt", static_cast<float> (pick (kSubWts))); setP ("L1_semi", static_cast<float> (pick ({ -12, -12, 0 }))); setP ("L1_detune", rF (-16, 16)); setP ("L1_level", rF (84, 96));
        setP ("L2_engine", 2); setP ("L2_noise", static_cast<float> (pick ({ 0, 2, 7, 9 }))); setP ("L2_level", rF (55, 82));
        setP ("L3_engine", 3); setP ("L3_semi", -12.0f); setP ("L3_morph", rF (20, 78)); setP ("L3_level", rF (90, 100));

        setP ("envAttack", rF (0.55f, 2.0f)); setP ("envDecay", rF (1.4f, 3.2f)); setP ("envSustain", rF (88, 100)); setP ("envRelease", rF (3.2f, 6.8f));
        setP ("filterMode", 0); setP ("filterCutoff", rF (420, 1850)); setP ("filterReso", rF (0.9f, 2.0f));
        setP ("subBoost", rF (6.5f, 11.4f));
        setP ("shimmerMode", 0); // Always -12 ST Sub Shimmer for colossal depth!
        setP ("subShimmer", rF (55, 88)); setP ("reverbSize", rF (90, 98)); setP ("reverbMix", rF (52, 72));
        if (style == 1 || style == 4 || style == 7) { setP ("driveOn", 1); setP ("driveMode", static_cast<float> (pick ({ 0, 0, 2 }))); setP ("driveDb", rF (10, 22)); setP ("driveMix", rF (42, 68)); }
        if (style == 2 || style == 5) { setP ("dissOn", 1); setP ("dissHz", rF (-18, -5)); setP ("dissMix", rF (24, 42)); }
        setP ("macroDarkness", rF (36, 64)); setP ("macroCorrupt", rF (16, 48)); setP ("macroAbyss", rF (68, 92));
    }
}

} // namespace Noctilith
