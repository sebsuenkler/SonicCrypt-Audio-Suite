#pragma once

#include <JuceHeader.h>
#include <functional>
#include <random>
#include <set>
#include <string>
#include <vector>

namespace HellgateVox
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

// Files written by earlier versions can hold several generations of the same element: the last one is the newest.
inline juce::XmlElement* getLastChildByName (const juce::XmlElement& parent, juce::StringRef tag) noexcept
{
    auto* found = parent.getChildByName (tag);
    for (auto* e = found; e != nullptr; e = e->getNextElementWithTagName (tag)) found = e;
    return found;
}

// Only the parameters belong into the APVTS tree; anything else would be saved again as a stale duplicate.
inline juce::ValueTree getParameterState (const juce::XmlElement& xml)
{
    auto vt = juce::ValueTree::fromXml (xml);
    for (int i = vt.getNumChildren(); --i >= 0;)
        if (! vt.getChild (i).hasType ("PARAM")) vt.removeChild (i, nullptr);
    return vt;
}

inline const juce::StringArray& getPresetCategories()
{
    static const juce::StringArray cats {
        "All",
        "Whisper Crushers",
        "Demon Pitch Layers",
        "Cyber Vocoders",
        "Harsh Ringmod & Radio",
        "Industrial Slap & Hall",
        "Extreme Biohazard"
    };
    return cats;
}

inline const std::vector<FactoryPresetInfo>& getFactoryPresetTable()
{
    static const std::vector<FactoryPresetInfo> kTable = []()
    {
        std::vector<FactoryPresetInfo> v;
        v.reserve (160);
        int idx = 0;
        auto addGen = [&] (const char* cat, int count,
                           const std::vector<const char*>& adj,
                           const std::vector<const char*>& noun,
                           const std::vector<const char*>& flagships)
        {
            static std::vector<std::string> storage;
            if (storage.capacity() < 240) storage.reserve (240);
            for (int i = 0; i < count; ++i)
            {
                const char* ptr = nullptr;
                if (i < static_cast<int> (flagships.size())) ptr = flagships[static_cast<size_t> (i)];
                else
                {
                    const int k = i - static_cast<int> (flagships.size());
                    storage.push_back (std::string (adj[static_cast<size_t> (k % adj.size())]) + " " + std::string (noun[static_cast<size_t> ((k / adj.size() + k * 3) % noun.size())]));
                    ptr = storage.back().c_str();
                }
                v.push_back ({ idx++, ptr, cat, static_cast<uint8_t> (i % 6), (i % 12 == 0) });
            }
        };

        // 30 + 25 + 30 + 25 + 20 + 20 = 150 Curated Aggrotech Vocal Presets! (100% free of artist/band names)
        addGen ("Whisper Crushers", 30,
            { "Crimson", "Venom", "Razor", "Harsh", "Blood", "Toxic", "Crushed", "Cyber", "Serrated" },
            { "Whisper", "Hiss Crusher", "Scream Chain", "Aggro Vox", "Tube Bite", "Club Vocal" },
            { "Crimson Whisper Crusher", "Razor Harsh Scream", "Overdrive Aggro Chain", "Industrial Club Bite" });

        addGen ("Demon Pitch Layers", 25,
            { "Demon", "Sub-Octave", "Abyssal", "Monster", "Hell", "Crypt", "Dark", "Twin" },
            { "Pitch Layer", "Sub Demon", "Octave Growl", "Stereo Doubler", "Underworld Vox", "Shadow Voice" },
            { "Abyssal Sub-Monster", "Demon Octave Doubler", "Nocturnal Twin Ghost", "Hellgate Sub-12 Demon" });

        addGen ("Cyber Vocoders", 30,
            { "16-Band", "Cyber", "Android", "Virus", "Tactical", "Chrome", "Hypersaw", "Synthetic" },
            { "Vocoder", "Droid Vox", "Pulse Carrier", "Noise Vocoder", "Machine Choir", "Cyber Throat" },
            { "Dark 16-Band Vocoder", "Hypersaw Cyber Droid", "Noise-Saw Harsh Vocoder", "Tactical Pulse Vocoder" });

        addGen ("Harsh Ringmod & Radio", 25,
            { "Ringmod", "Radio", "Corroded", "Broken", "Intercom", "Metallic", "Static", "Bitcrush" },
            { "Transmission", "Ringmod Vox", "Megaphone", "Droid Scream", "Bit-Vox", "Cyber Radio" },
            { "Corroded Radio Scream", "Industrial Metallic Ringmod", "Bitcrushed Intercom", "Broken Cyber Android" });

        addGen ("Industrial Slap & Hall", 20,
            { "Cavern", "Club", "Slapback", "Cathedral", "Dark", "Ghost", "Nocturnal" },
            { "Slap Vox", "Dark Hall", "Metallic Echo", "Gothic Reverb", "Warehouse Vox" },
            { "Metallic Club Slapback", "Nocturnal Gothic Hall", "Dark Warehouse Vox" });

        addGen ("Extreme Biohazard", 20,
            { "Biohazard", "Nuclear", "Mutant", "Wavefold", "Rectifier", "Lethal", "Chaos" },
            { "Destroyer", "Overload", "Fold Vox", "Shredder", "Annihilator" },
            { "Extreme Wavefold Demon", "Biohazard Full Destroy", "Rectifier Acid Scream" });

        return v;
    }();
    return kTable;
}

inline void applyFactoryPreset (const FactoryPresetInfo& info, const std::function<void (const juce::String&, float)>& setP)
{
    std::mt19937 rng (static_cast<uint32_t> (info.index * 2654435761u ^ 0x564F5831u));
    auto rF = [&] (float a, float b) { return std::uniform_real_distribution<float> (a, b) (rng); };
    const juce::String cat (info.category);
    const int s = info.subStyle;

    setP ("inputDb", 8.0f); setP ("gateThresh", -55.0f); setP ("hpfHz", 115.0f); setP ("biteDb", 7.0f); setP ("smashComp", 72.0f);
    setP ("vocoderMix", 0.0f); setP ("vocCarrier", 0.0f); setP ("vocPitch", 45.0f); setP ("ringModHz", 140.0f); setP ("ringModMix", 0.0f);
    setP ("pitchSemi", -12.0f); setP ("pitchMix", 25.0f); setP ("doublerMix", 42.0f);
    setP ("tubeDrive", 15.0f); setP ("harshMode", 0.0f); setP ("harshAmt", 58.0f); setP ("bitcrushAmt", 12.0f); setP ("postToneHz", 7800.0f);
    setP ("slapMs", 92.0f); setP ("slapFb", 30.0f); setP ("slapMix", 20.0f); setP ("revSize", 58.0f); setP ("revMix", 18.0f);
    setP ("dryWet", 100.0f); setP ("outDb", 0.0f);

    if (cat == "Whisper Crushers")
    {
        setP ("inputDb", rF (8, 16)); setP ("biteDb", rF (6, 13)); setP ("smashComp", rF (75, 98));
        setP ("tubeDrive", rF (14, 22)); setP ("harshMode", static_cast<float> (s % 2)); setP ("harshAmt", rF (55, 88));
        setP ("bitcrushAmt", rF (8, 28)); setP ("pitchMix", rF (15, 38)); setP ("doublerMix", rF (35, 65));
    }
    else if (cat == "Demon Pitch Layers")
    {
        setP ("pitchSemi", (s % 3 == 0) ? -12.0f : (s % 3 == 1 ? -7.0f : -5.0f));
        setP ("pitchMix", rF (52, 85)); setP ("doublerMix", rF (55, 88));
        setP ("tubeDrive", rF (12, 20)); setP ("harshAmt", rF (40, 72)); setP ("revMix", rF (20, 38));
    }
    else if (cat == "Cyber Vocoders")
    {
        setP ("vocoderMix", rF (68, 100)); setP ("vocCarrier", static_cast<float> (s % 3));
        setP ("vocPitch", static_cast<float> (36 + (s * 3) % 19));
        setP ("pitchMix", rF (0, 30)); setP ("doublerMix", rF (40, 75));
        setP ("tubeDrive", rF (8, 16)); setP ("harshAmt", rF (25, 58)); setP ("bitcrushAmt", rF (10, 35));
    }
    else if (cat == "Harsh Ringmod & Radio")
    {
        setP ("hpfHz", rF (220, 360)); setP ("postToneHz", rF (2600, 4800));
        setP ("ringModHz", rF (65, 680)); setP ("ringModMix", rF (45, 88));
        setP ("bitcrushAmt", rF (25, 62)); setP ("harshMode", static_cast<float> (s % 3)); setP ("harshAmt", rF (65, 95));
    }
    else if (cat == "Industrial Slap & Hall")
    {
        setP ("slapMs", rF (65, 220)); setP ("slapFb", rF (35, 62)); setP ("slapMix", rF (30, 52));
        setP ("revSize", rF (68, 92)); setP ("revMix", rF (32, 56)); setP ("doublerMix", rF (45, 78));
    }
    else // Extreme Biohazard
    {
        setP ("inputDb", rF (12, 20)); setP ("smashComp", rF (85, 100));
        setP ("vocoderMix", rF (25, 65)); setP ("ringModMix", rF (25, 65)); setP ("ringModHz", rF (90, 450));
        setP ("pitchMix", rF (40, 72)); setP ("tubeDrive", rF (18, 24));
        setP ("harshMode", static_cast<float> (1 + (s % 2))); setP ("harshAmt", rF (75, 100)); setP ("bitcrushAmt", rF (35, 75));
    }
}

class PresetManager
{
public:
    static juce::File getPresetsDir()
    {
        auto d = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                     .getChildFile ("SonicCrypt").getChildFile ("HellgateVox").getChildFile ("Presets");
        if (! d.exists()) d.createDirectory();
        return d;
    }
    static juce::File getFactoryFavsFile() { return getPresetsDir().getChildFile ("factory_favorites.txt"); }
    static std::set<int> loadFactoryFavorites()
    {
        std::set<int> favs; auto f = getFactoryFavsFile();
        if (f.existsAsFile()) { juce::StringArray ls; f.readLines (ls); for (const auto& l : ls) if (l.trim().isNotEmpty()) favs.insert (l.trim().getIntValue()); }
        else for (const auto& info : getFactoryPresetTable()) if (info.isFavoriteDefault) favs.insert (info.index);
        return favs;
    }
    static bool toggleFactoryFavorite (int idx)
    {
        auto favs = loadFactoryFavorites(); const bool on = favs.count (idx) == 0;
        if (on) favs.insert (idx); else favs.erase (idx);
        juce::String s; for (int i : favs) s << i << "\n"; getFactoryFavsFile().replaceWithText (s);
        return on;
    }
    static bool toggleUserPresetFavorite (const juce::File& file)
    {
        if (! file.existsAsFile()) return false;
        if (auto xml = juce::XmlDocument::parse (file))
        {
            auto* m = getLastChildByName (*xml, "HgVoxMeta"); if (m == nullptr) m = xml->createNewChildElement ("HgVoxMeta");
            m->setAttribute ("favorite", m->getIntAttribute ("favorite", 0) != 0 ? 0 : 1);
            return xml->writeTo (file);
        }
        return false;
    }
    std::vector<PresetEntry> scanAllPresets() const
    {
        std::vector<PresetEntry> list;
        const auto fFavs = loadFactoryFavorites();
        for (const auto& f : getFactoryPresetTable())
            list.push_back ({ f.name, f.category, { "Aggrotech", "Vocals" }, fFavs.count (f.index) > 0, true, f.index, {} });
        juce::Array<juce::File> files; getPresetsDir().findChildFiles (files, juce::File::findFiles, false, "*.hgvox"); files.sort();
        for (const auto& file : files)
        {
            PresetEntry e; e.isFactory = false; e.file = file; e.name = file.getFileNameWithoutExtension(); e.category = "Whisper Crushers";
            if (auto xml = juce::XmlDocument::parse (file))
                if (const auto* m = getLastChildByName (*xml, "HgVoxMeta"))
                {
                    if (m->getStringAttribute ("name").isNotEmpty()) e.name = m->getStringAttribute ("name");
                    if (m->getStringAttribute ("category").isNotEmpty()) e.category = m->getStringAttribute ("category");
                    e.isFavorite = m->getIntAttribute ("favorite", 0) != 0;
                }
            list.push_back (std::move (e));
        }
        return list;
    }
};

} // namespace HellgateVox
