#pragma once

#include <JuceHeader.h>
#include "FactoryPresets.h"
#include <random>
#include <vector>

namespace Noctilith
{

inline const juce::StringArray& getPresetCategories()
{
    static const juce::StringArray cats {
        "All",
        "Drone",
        "Dark Pad",
        "Horror FX",
        "Noise / Industrial",
        "Ritual Arp",
        "Eerie Lead",
        "Sub Abyss"
    };
    return cats;
}

inline const juce::StringArray& getAvailableTags()
{
    static const juce::StringArray tags {
        "Lovecraft",
        "Metallic",
        "Whisper",
        "Subterranean",
        "Harsh",
        "Tape",
        "Evolving",
        "SampleLayer",
        "Ritual"
    };
    return tags;
}

struct PresetEntry
{
    juce::String name;
    juce::String category;
    juce::StringArray tags;
    bool isFavorite = false;
    bool isFactory  = false;
    int  factoryIdx = -1;
    juce::File file;
};

class PresetGrimoire
{
public:
    static juce::File getPresetsDir()
    {
        auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                       .getChildFile ("SonicCrypt")
                       .getChildFile ("Noctilith")
                       .getChildFile ("Presets");
        if (! dir.exists())
            dir.createDirectory();
        return dir;
    }

    static juce::String generateEldritchName()
    {
        static const char* const kAdj[] = {
            "Sunken", "Hollow", "Bleak", "Eldritch", "Rusted", "Whispering",
            "Abyssal", "Obsidian", "Pale", "Ashen", "Cursed", "Drowned",
            "Forsaken", "Void", "Crimson", "Shattered", "Cold", "Subterranean",
            "Ancient", "Blighted", "Mourning", "Spectral", "Iron", "Silent"
        };
        static const char* const kNoun[] = {
            "Monolith", "Altar", "Chasm", "Cathedral", "Crypt", "Relic",
            "Signal", "Omen", "Choir", "Trench", "Bell", "Vault",
            "Spire", "Shroud", "Echo", "Liturgy", "Maw", "Warden",
            "Beacon", "Sanctum", "Mire", "Husk", "Resonance", "Vessel"
        };

        std::mt19937 rng (std::random_device{}());
        const auto a = kAdj[std::uniform_int_distribution<int> (0, static_cast<int> (std::size (kAdj)) - 1) (rng)];
        const auto n = kNoun[std::uniform_int_distribution<int> (0, static_cast<int> (std::size (kNoun)) - 1) (rng)];
        const int num = std::uniform_int_distribution<int> (100, 999) (rng);
        return juce::String (a) + " " + juce::String (n) + " #" + juce::String (num);
    }

    std::vector<PresetEntry> scanAllPresets() const
    {
        std::vector<PresetEntry> list;

        // 1. Scan User Presets FIRST (.noct XML files) so newly saved / quick-saved presets appear at the top!
        auto files = getPresetsDir().findChildFiles (juce::File::findFiles, true, "*.noct");
        files.sort();
        for (const auto& f : files)
        {
            PresetEntry e;
            e.file      = f;
            e.isFactory = false;
            e.name      = f.getFileNameWithoutExtension();
            e.category  = "Drone";

            if (auto xml = juce::XmlDocument::parse (f))
            {
                if (auto* meta = getLastChildByName (*xml, "GrimoireMeta"))
                {
                    const auto n = meta->getStringAttribute ("name");
                    if (n.isNotEmpty()) e.name = n;
                    const auto c = meta->getStringAttribute ("category");
                    if (c.isNotEmpty()) e.category = c;
                    e.tags.addTokens (meta->getStringAttribute ("tags"), ",", "");
                    e.tags.removeEmptyStrings (true);
                    e.isFavorite = meta->getIntAttribute ("favorite", 0) != 0;
                }
            }
            list.push_back (std::move (e));
        }

        // 2. 40 Flagship Factory Presets across all 7 Categories
        list.push_back ({ "Sunken Cathedral of R'lyeh", "Drone",              { "Lovecraft", "Subterranean", "Evolving" }, true,  true, 0,  {} });
        list.push_back ({ "Waterphone Hallway",         "Horror FX",          { "Metallic", "Lovecraft", "Evolving" },     false, true, 1,  {} });
        list.push_back ({ "Whispering Crypt Winds",     "Dark Pad",           { "Whisper", "Tape", "Evolving" },           true,  true, 2,  {} });
        list.push_back ({ "Geiger Reactor Meltdown",    "Noise / Industrial", { "Harsh", "Metallic", "Subterranean" },     false, true, 3,  {} });
        list.push_back ({ "Phrygian Blood Ritual",      "Ritual Arp",         { "Ritual", "Lovecraft", "Metallic" },       true,  true, 4,  {} });
        list.push_back ({ "Abyssal Choir Monolith",     "Sub Abyss",          { "Subterranean", "Whisper", "Lovecraft" },  true,  true, 5,  {} });

        list.push_back ({ "Obsidian Monolith Drone",    "Drone",              { "Subterranean", "Evolving" },              false, true, 6,  {} });
        list.push_back ({ "Subterranean Foghorn",       "Drone",              { "Subterranean", "Lovecraft", "Harsh" },    false, true, 7,  {} });
        list.push_back ({ "Deep Trench Breathing",      "Drone",              { "Subterranean", "Whisper", "Evolving" },   false, true, 8,  {} });

        list.push_back ({ "Cello Cluster Elegy",        "Dark Pad",           { "Evolving", "Tape", "Lovecraft" },         true,  true, 9,  {} });
        list.push_back ({ "Broken Harmonium Vault",     "Dark Pad",           { "Tape", "Evolving" },                      false, true, 10, {} });
        list.push_back ({ "Spectral Choir of Leng",     "Dark Pad",           { "Whisper", "Lovecraft", "Evolving" },      false, true, 11, {} });

        list.push_back ({ "Bowed Iron Asylum",          "Horror FX",          { "Metallic", "Harsh", "Lovecraft" },        false, true, 12, {} });
        list.push_back ({ "Cursed Musicbox Attic",      "Horror FX",          { "Metallic", "Tape", "Lovecraft" },         true,  true, 13, {} });

        list.push_back ({ "Numbers Station 1974",       "Noise / Industrial", { "Tape", "Harsh", "Whisper" },              false, true, 14, {} });
        list.push_back ({ "Plasma Chamber Static",      "Noise / Industrial", { "Harsh", "Metallic" },                     false, true, 15, {} });

        list.push_back ({ "Locrian Bone Ostinato",      "Ritual Arp",         { "Ritual", "Tape", "Lovecraft" },           false, true, 16, {} });
        list.push_back ({ "Tritone Bell Procession",    "Ritual Arp",         { "Ritual", "Metallic", "Subterranean" },    false, true, 17, {} });

        list.push_back ({ "Ghost Soprano Theremin",     "Eerie Lead",         { "Whisper", "Tape", "Lovecraft" },          false, true, 18, {} });
        list.push_back ({ "Frozen Bone Flute",          "Eerie Lead",         { "Whisper", "Evolving" },                   false, true, 19, {} });

        // Expansion Pack (20..39) utilizing Wavetables 36..59 & Advanced Mod/Shimmer/Arp
        list.push_back ({ "Sunken Hull Pressure",       "Drone",              { "Subterranean", "Metallic", "Lovecraft" }, false, true, 20, {} });
        list.push_back ({ "Hurdy Gurdy Plague Drone",   "Drone",              { "Lovecraft", "Tape", "Evolving" },         false, true, 21, {} });
        list.push_back ({ "Black Hole Event Horizon",   "Drone",              { "Subterranean", "Lovecraft", "Evolving" }, true,  true, 22, {} });

        list.push_back ({ "Requiem of the Deep",        "Dark Pad",           { "Whisper", "Subterranean", "Lovecraft" },  true,  true, 23, {} });
        list.push_back ({ "Singing Bowl Sanctuary",     "Dark Pad",           { "Metallic", "Evolving" },                  false, true, 24, {} });
        list.push_back ({ "Abyssal Whale Lament",       "Dark Pad",           { "Subterranean", "Evolving", "Lovecraft" }, false, true, 25, {} });
        list.push_back ({ "Whispering Nuns Cloister",   "Dark Pad",           { "Whisper", "Tape", "Lovecraft" },          false, true, 26, {} });

        list.push_back ({ "Banshee Corridor",           "Horror FX",          { "Whisper", "Harsh", "Lovecraft" },         false, true, 27, {} });
        list.push_back ({ "Broken Air-Raid Siren",      "Horror FX",          { "Harsh", "Metallic", "Tape" },             false, true, 28, {} });
        list.push_back ({ "Haunted Detuned Piano",      "Horror FX",          { "Tape", "Lovecraft" },                     true,  true, 29, {} });

        list.push_back ({ "Acid Scrapyard Machine",     "Noise / Industrial", { "Harsh", "Metallic" },                     false, true, 30, {} });
        list.push_back ({ "Bit-Rot Signal Decay",       "Noise / Industrial", { "Harsh", "Tape" },                         false, true, 31, {} });
        list.push_back ({ "Nerve Impulse Chamber",      "Noise / Industrial", { "Harsh", "Lovecraft" },                    false, true, 32, {} });
        list.push_back ({ "Static Monolith Wall",       "Noise / Industrial", { "Harsh", "Subterranean" },                 false, true, 33, {} });

        list.push_back ({ "Rusted Harp Summoning",      "Ritual Arp",         { "Ritual", "Metallic", "Lovecraft" },       false, true, 34, {} });
        list.push_back ({ "Cathedral Sub-Pipe March",   "Ritual Arp",         { "Ritual", "Subterranean" },                false, true, 35, {} });
        list.push_back ({ "Funeral Bell Sequence",      "Ritual Arp",         { "Ritual", "Metallic", "Lovecraft" },       true,  true, 36, {} });

        list.push_back ({ "Musical Saw Phantom",        "Eerie Lead",         { "Tape", "Evolving", "Lovecraft" },         false, true, 37, {} });
        list.push_back ({ "Crypt Accordion Lullaby",    "Eerie Lead",         { "Tape", "Lovecraft" },                     false, true, 38, {} });

        list.push_back ({ "War Horn of Leng Sub",       "Sub Abyss",          { "Subterranean", "Harsh", "Lovecraft" },    true,  true, 39, {} });

        // Expansion Pack (40..499) -> 500 Curated Factory Presets Total!
        for (const auto& info : getExpansionPresetTable())
            list.push_back ({ info.name, info.category, getExpansionPresetTags (info), info.isFavorite, true, info.index, {} });

        return list;
    }

    static bool updateUserPresetMeta (const juce::File& file,
                                      const juce::String& newCategory,
                                      const juce::StringArray& newTags)
    {
        if (! file.existsAsFile())
            return false;
        if (auto xml = juce::XmlDocument::parse (file))
        {
            auto* meta = getLastChildByName (*xml, "GrimoireMeta");
            if (meta == nullptr)
                meta = xml->createNewChildElement ("GrimoireMeta");
            if (newCategory.isNotEmpty())
                meta->setAttribute ("category", newCategory);
            meta->setAttribute ("tags", newTags.joinIntoString (","));
            return xml->writeTo (file);
        }
        return false;
    }

    static bool toggleFavoriteOnUserFile (const juce::File& file)
    {
        if (! file.existsAsFile())
            return false;
        if (auto xml = juce::XmlDocument::parse (file))
        {
            auto* meta = getLastChildByName (*xml, "GrimoireMeta");
            if (meta == nullptr)
                meta = xml->createNewChildElement ("GrimoireMeta");
            const bool cur = meta->getIntAttribute ("favorite", 0) != 0;
            meta->setAttribute ("favorite", cur ? 0 : 1);
            return xml->writeTo (file);
        }
        return false;
    }

    static bool deleteUserPresetFile (const juce::File& file)
    {
        if (! file.existsAsFile())
            return false;
        return file.deleteFile();
    }
};

} // namespace Noctilith
