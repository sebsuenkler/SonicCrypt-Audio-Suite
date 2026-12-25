#pragma once

#include "OverpressureDSP.h"
#include <JuceHeader.h>
#include <functional>
#include <set>
#include <vector>

namespace Overpressure
{

struct PresetEntry
{
    juce::String name;
    juce::String category;
    bool isFavorite = false;
    bool isFactory  = true;
    int  factoryIdx = -1;
    juce::File file;
};

struct FactoryPresetSpec
{
    const char* name;
    const char* category;
    bool fav;
    float x1, x2, x3;
    int   algo[4];
    float drive[4];
    float crush[4];
    float tone[4];
    float mix[4];
    float gainDb[4];
    float width[4];
    bool  excOn, eqOn, trOn, compOn, clipOn, limOn;
    float trAttack, trSustain, compThresh, clipDrive;
};

inline const juce::StringArray& getPresetCategories()
{
    static const juce::StringArray cats {
        "All",
        "Hard Techno Kicks",
        "Industrial Drums",
        "Schranz & Extreme",
        "Parallel Bass & Acid",
        "Mastering & Glue",
        "User"
    };
    return cats;
}

inline const std::vector<FactoryPresetSpec>& getFactoryPresets()
{
    static const std::vector<FactoryPresetSpec> kPresets {
        // --- Hard Techno Kicks ---
        { "Init Clean 4-Band", "Hard Techno Kicks", true, 120.f, 650.f, 3500.f,
          { kAnalogTape, kSoftSaturate, kTubeTriode, kHarmonicExciter },
          { 0.25f, 0.30f, 0.30f, 0.25f }, { 0.15f, 0.20f, 0.20f, 0.20f }, { 0.0f, 0.0f, 0.0f, 0.15f },
          { 0.50f, 0.65f, 0.65f, 0.60f }, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 1.0f, 1.15f },
          false, false, false, false, true, true, 0.0f, 0.0f, -14.f, 0.0f },

        { "Warehouse Pressure Kick", "Hard Techno Kicks", true, 110.f, 580.f, 3200.f,
          { kTubeTriode, kIndustrialBurn, kSchranzGrind, kHarmonicExciter },
          { 0.35f, 0.72f, 0.65f, 0.55f }, { 0.20f, 0.55f, 0.45f, 0.40f }, { -0.15f, 0.10f, 0.20f, 0.35f },
          { 0.45f, 0.80f, 0.70f, 0.85f }, { 1.5f, 0.5f, 0.0f, 1.5f }, { 0.0f, 0.8f, 1.1f, 1.25f },
          true, true, true, true, true, true, 0.38f, 0.10f, -16.f, 3.0f },

        { "Clean Sub + Screaming Highs", "Hard Techno Kicks", true, 105.f, 500.f, 2600.f,
          { kWarmConsole, kDiodeClip, kWavefolder, kScreamingOD },
          { 0.15f, 0.55f, 0.75f, 0.85f }, { 0.10f, 0.35f, 0.60f, 0.70f }, { -0.25f, 0.0f, 0.25f, 0.45f },
          { 0.30f, 0.60f, 0.75f, 0.90f }, { 2.0f, 0.0f, 0.5f, 2.0f }, { 0.0f, 0.9f, 1.15f, 1.35f },
          true, true, true, false, true, true, 0.30f, -0.10f, -14.f, 2.5f },

        { "Subwoofer Tape Punch", "Hard Techno Kicks", false, 130.f, 700.f, 3800.f,
          { kAnalogTape, kAsymmetricValve, kSoftSaturate, kTubeTriode },
          { 0.65f, 0.50f, 0.40f, 0.30f }, { 0.45f, 0.35f, 0.20f, 0.15f }, { -0.10f, 0.0f, 0.10f, 0.20f },
          { 0.75f, 0.65f, 0.55f, 0.50f }, { 2.0f, 0.5f, -0.5f, 0.5f }, { 0.0f, 1.0f, 1.0f, 1.10f },
          false, true, true, true, true, true, 0.42f, 0.15f, -15.f, 2.0f },

        { "Berghain Concrete Rumble", "Hard Techno Kicks", false, 95.f, 450.f, 2800.f,
          { kAsymmetricValve, kHardClip, kBrokenAmp, kBitcrusher },
          { 0.55f, 0.70f, 0.55f, 0.45f }, { 0.35f, 0.55f, 0.40f, 0.35f }, { -0.20f, -0.10f, 0.15f, 0.25f },
          { 0.60f, 0.75f, 0.60f, 0.55f }, { 2.5f, 1.0f, 0.0f, 0.5f }, { 0.0f, 0.7f, 1.0f, 1.20f },
          false, true, true, true, true, true, 0.25f, 0.35f, -18.f, 4.0f },

        { "Razor Transient Snap", "Hard Techno Kicks", false, 115.f, 620.f, 3400.f,
          { kSoftSaturate, kDiodeClip, kTransistorFuzz, kHarmonicExciter },
          { 0.30f, 0.60f, 0.55f, 0.75f }, { 0.15f, 0.40f, 0.40f, 0.55f }, { 0.0f, 0.10f, 0.25f, 0.40f },
          { 0.40f, 0.70f, 0.55f, 0.85f }, { 1.0f, 0.0f, 0.5f, 2.0f }, { 0.0f, 1.0f, 1.1f, 1.30f },
          true, false, true, true, true, true, 0.60f, -0.20f, -15.f, 3.0f },

        // --- Industrial Drums ---
        { "Industrial Bus Crusher", "Industrial Drums", true, 125.f, 680.f, 3600.f,
          { kTubeTriode, kIndustrialBurn, kSineFold, kRateCrush },
          { 0.45f, 0.78f, 0.70f, 0.60f }, { 0.30f, 0.60f, 0.55f, 0.50f }, { -0.10f, 0.05f, 0.20f, 0.20f },
          { 0.55f, 0.80f, 0.70f, 0.65f }, { 1.0f, 0.5f, 0.5f, 0.5f }, { 0.0f, 0.9f, 1.15f, 1.30f },
          true, true, true, true, true, true, 0.35f, 0.20f, -18.f, 4.5f },

        { "Factory Metal Grinder", "Industrial Drums", false, 140.f, 750.f, 3900.f,
          { kDiodeClip, kWavefolder, kPhaseDistort, kBitcrusher },
          { 0.50f, 0.80f, 0.75f, 0.70f }, { 0.35f, 0.65f, 0.65f, 0.55f }, { 0.0f, 0.15f, 0.30f, 0.30f },
          { 0.55f, 0.85f, 0.75f, 0.70f }, { 0.5f, 1.0f, 1.0f, 0.0f }, { 0.0f, 1.0f, 1.2f, 1.35f },
          true, true, false, true, true, true, 0.20f, 0.25f, -16.f, 5.0f },

        { "Parallel Drum Glue Grit", "Industrial Drums", true, 115.f, 600.f, 3200.f,
          { kAnalogTape, kWarmConsole, kScreamingOD, kHarmonicExciter },
          { 0.40f, 0.50f, 0.60f, 0.55f }, { 0.25f, 0.35f, 0.40f, 0.35f }, { 0.0f, 0.0f, 0.15f, 0.25f },
          { 0.45f, 0.50f, 0.45f, 0.60f }, { 0.5f, 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 1.05f, 1.20f },
          true, false, true, true, true, true, 0.30f, 0.15f, -16.f, 2.0f },

        { "Broken Drum Machine", "Industrial Drums", false, 150.f, 800.f, 4200.f,
          { kHardClip, kBrokenAmp, kBitcrusher, kRateCrush },
          { 0.60f, 0.75f, 0.70f, 0.65f }, { 0.45f, 0.65f, 0.60f, 0.55f }, { -0.10f, 0.0f, 0.10f, -0.10f },
          { 0.70f, 0.80f, 0.75f, 0.70f }, { 1.0f, 0.0f, 0.5f, -0.5f }, { 0.0f, 0.9f, 1.0f, 1.15f },
          false, true, true, true, true, true, 0.45f, -0.25f, -17.f, 4.0f },

        { "Aggrotech Snare Slicer", "Industrial Drums", false, 160.f, 820.f, 3600.f,
          { kSoftSaturate, kIndustrialBurn, kSchranzGrind, kRectifyOctave },
          { 0.20f, 0.70f, 0.82f, 0.65f }, { 0.10f, 0.55f, 0.65f, 0.50f }, { -0.30f, 0.20f, 0.35f, 0.35f },
          { 0.35f, 0.80f, 0.85f, 0.70f }, { -2.0f, 1.5f, 2.0f, 1.5f }, { 0.2f, 1.0f, 1.2f, 1.35f },
          true, true, true, true, true, true, 0.55f, 0.0f, -15.f, 3.5f },

        // --- Schranz & Extreme ---
        { "OVERPRESSURE MAX", "Schranz & Extreme", true, 110.f, 550.f, 2900.f,
          { kHardClip, kSchranzGrind, kChaosShaper, kIndustrialBurn },
          { 0.75f, 0.92f, 0.88f, 0.85f }, { 0.55f, 0.80f, 0.75f, 0.70f }, { -0.15f, 0.10f, 0.25f, 0.30f },
          { 0.75f, 0.95f, 0.90f, 0.85f }, { 2.0f, 1.5f, 1.0f, 1.0f }, { 0.0f, 0.85f, 1.15f, 1.30f },
          true, true, true, true, true, true, 0.40f, 0.25f, -20.f, 6.5f },

        { "Schranz Chainsaw Loop", "Schranz & Extreme", true, 120.f, 620.f, 3100.f,
          { kDiodeClip, kSchranzGrind, kWavefolder, kScreamingOD },
          { 0.65f, 0.90f, 0.85f, 0.80f }, { 0.50f, 0.75f, 0.70f, 0.65f }, { -0.10f, 0.20f, 0.30f, 0.25f },
          { 0.70f, 0.90f, 0.85f, 0.80f }, { 1.5f, 1.5f, 1.0f, 0.5f }, { 0.0f, 0.9f, 1.1f, 1.25f },
          true, true, true, true, true, true, 0.35f, 0.30f, -19.f, 6.0f },

        { "Cybernetic Wavefold Hell", "Schranz & Extreme", false, 135.f, 700.f, 3500.f,
          { kTubeTriode, kWavefolder, kSineFold, kPhaseDistort },
          { 0.50f, 0.85f, 0.90f, 0.80f }, { 0.30f, 0.75f, 0.80f, 0.75f }, { -0.20f, 0.10f, 0.20f, 0.30f },
          { 0.60f, 0.85f, 0.85f, 0.75f }, { 1.5f, 0.5f, 1.0f, 0.5f }, { 0.0f, 1.0f, 1.25f, 1.40f },
          true, false, false, true, true, true, 0.20f, 0.10f, -17.f, 5.0f },

        { "Chaos Rectifier Meltdown", "Schranz & Extreme", false, 100.f, 520.f, 2700.f,
          { kAsymmetricValve, kRectifyOctave, kChaosShaper, kRateCrush },
          { 0.65f, 0.82f, 0.90f, 0.75f }, { 0.45f, 0.70f, 0.85f, 0.65f }, { -0.15f, 0.0f, 0.15f, 0.10f },
          { 0.65f, 0.80f, 0.85f, 0.70f }, { 2.0f, 0.5f, 0.5f, 0.0f }, { 0.0f, 0.9f, 1.2f, 1.35f },
          false, true, true, true, true, true, 0.25f, 0.20f, -18.f, 6.0f },

        // --- Parallel Bass & Acid ---
        { "Acid 303 Parallel Scream", "Parallel Bass & Acid", true, 140.f, 720.f, 3400.f,
          { kAnalogTape, kDiodeClip, kScreamingOD, kHarmonicExciter },
          { 0.40f, 0.72f, 0.85f, 0.65f }, { 0.25f, 0.55f, 0.70f, 0.45f }, { -0.15f, 0.15f, 0.35f, 0.30f },
          { 0.55f, 0.75f, 0.85f, 0.70f }, { 1.5f, 1.0f, 1.5f, 1.0f }, { 0.0f, 0.8f, 1.15f, 1.25f },
          true, false, false, true, true, true, 0.15f, 0.0f, -15.f, 3.0f },

        { "Reese Bass 4-Way Split", "Parallel Bass & Acid", true, 110.f, 540.f, 2800.f,
          { kSoftSaturate, kTubeTriode, kWavefolder, kPhaseDistort },
          { 0.35f, 0.65f, 0.78f, 0.70f }, { 0.20f, 0.45f, 0.65f, 0.55f }, { -0.25f, 0.05f, 0.25f, 0.35f },
          { 0.50f, 0.75f, 0.80f, 0.75f }, { 2.0f, 0.5f, 1.0f, 1.0f }, { 0.0f, 0.6f, 1.35f, 1.60f },
          true, true, false, true, true, true, 0.0f, 0.20f, -16.f, 2.5f },

        { "Dark Electro Bass Grit", "Parallel Bass & Acid", false, 125.f, 650.f, 3200.f,
          { kWarmConsole, kAsymmetricValve, kIndustrialBurn, kTransistorFuzz },
          { 0.45f, 0.70f, 0.75f, 0.55f }, { 0.25f, 0.50f, 0.60f, 0.40f }, { -0.15f, 0.10f, 0.25f, 0.15f },
          { 0.60f, 0.75f, 0.70f, 0.55f }, { 1.5f, 1.0f, 0.5f, 0.0f }, { 0.0f, 0.7f, 1.15f, 1.30f },
          false, true, true, true, true, true, 0.25f, 0.10f, -15.f, 3.0f },

        { "Mono Sub + Wide Fuzz Tops", "Parallel Bass & Acid", false, 130.f, 600.f, 2500.f,
          { kTubeTriode, kSoftSaturate, kTransistorFuzz, kSineFold },
          { 0.30f, 0.45f, 0.72f, 0.68f }, { 0.15f, 0.30f, 0.55f, 0.50f }, { -0.20f, 0.0f, 0.20f, 0.35f },
          { 0.45f, 0.55f, 0.75f, 0.75f }, { 2.0f, 0.0f, 0.5f, 1.5f }, { 0.0f, 0.4f, 1.40f, 1.70f },
          true, false, false, false, true, true, 0.0f, 0.0f, -14.f, 2.0f },

        // --- Mastering & Glue ---
        { "Analog Console Warmth", "Mastering & Glue", true, 120.f, 680.f, 4000.f,
          { kWarmConsole, kAnalogTape, kTubeTriode, kHarmonicExciter },
          { 0.22f, 0.24f, 0.22f, 0.26f }, { 0.15f, 0.15f, 0.12f, 0.18f }, { 0.0f, 0.0f, 0.05f, 0.15f },
          { 0.45f, 0.45f, 0.40f, 0.45f }, { 0.5f, 0.0f, 0.0f, 0.5f }, { 0.0f, 1.0f, 1.0f, 1.10f },
          false, false, false, true, true, true, 0.0f, 0.0f, -12.f, 1.0f },

        { "Club Master Bus Glue", "Mastering & Glue", true, 100.f, 600.f, 3800.f,
          { kAnalogTape, kWarmConsole, kSoftSaturate, kHarmonicExciter },
          { 0.28f, 0.30f, 0.28f, 0.32f }, { 0.18f, 0.20f, 0.18f, 0.22f }, { -0.05f, 0.0f, 0.05f, 0.15f },
          { 0.40f, 0.45f, 0.40f, 0.50f }, { 0.8f, 0.0f, 0.0f, 0.8f }, { 0.0f, 0.95f, 1.05f, 1.15f },
          true, true, true, true, true, true, 0.15f, 0.05f, -14.f, 1.5f },

        { "Air & Presence Polish", "Mastering & Glue", false, 130.f, 750.f, 4500.f,
          { kSoftSaturate, kWarmConsole, kTubeTriode, kHarmonicExciter },
          { 0.12f, 0.15f, 0.25f, 0.62f }, { 0.10f, 0.10f, 0.18f, 0.45f }, { 0.0f, 0.0f, 0.10f, 0.35f },
          { 0.25f, 0.30f, 0.40f, 0.70f }, { 0.0f, 0.0f, 0.0f, 1.2f }, { 0.0f, 1.0f, 1.05f, 1.20f },
          true, false, false, false, true, true, 0.0f, 0.0f, -12.f, 0.5f },

        { "Sub Tightener + Parallel Grit", "Mastering & Glue", false, 115.f, 580.f, 3200.f,
          { kTubeTriode, kDiodeClip, kAsymmetricValve, kAnalogTape },
          { 0.35f, 0.55f, 0.50f, 0.38f }, { 0.20f, 0.35f, 0.35f, 0.25f }, { -0.15f, 0.05f, 0.10f, 0.15f },
          { 0.50f, 0.45f, 0.40f, 0.45f }, { 1.0f, 0.0f, 0.0f, 0.5f }, { 0.0f, 0.9f, 1.05f, 1.10f },
          false, true, true, true, true, true, 0.20f, -0.05f, -15.f, 2.0f },
    };
    return kPresets;
}

class PresetManager
{
public:
    PresetManager() { loadFavorites(); }

    juce::File getUserDir() const
    {
        auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                       .getChildFile ("SonicCrypt").getChildFile ("Overpressure").getChildFile ("Presets");
        dir.createDirectory();
        return dir;
    }

    std::vector<PresetEntry> scanAllPresets() const
    {
        std::vector<PresetEntry> out;
        const auto& fac = getFactoryPresets();
        out.reserve (fac.size() + 32);
        for (int i = 0; i < static_cast<int> (fac.size()); ++i)
        {
            PresetEntry e;
            e.name       = fac[static_cast<size_t> (i)].name;
            e.category   = fac[static_cast<size_t> (i)].category;
            e.isFactory  = true;
            e.factoryIdx = i;
            // For built-in favorites an entry in the list means that the star was taken away
            e.isFavorite = (favorites.count (e.name.toStdString()) > 0) != fac[static_cast<size_t> (i)].fav;
            out.push_back (std::move (e));
        }
        for (const auto& f : getUserDir().findChildFiles (juce::File::findFiles, false, "*.scovp"))
        {
            PresetEntry e;
            e.name       = f.getFileNameWithoutExtension();
            e.category   = "User";
            e.isFactory  = false;
            e.file       = f;
            e.isFavorite = favorites.count (e.name.toStdString()) > 0;
            out.push_back (std::move (e));
        }
        return out;
    }

    void toggleFavorite (const juce::String& name)
    {
        const auto s = name.toStdString();
        if (favorites.count (s) > 0) favorites.erase (s);
        else                         favorites.insert (s);
        saveFavorites();
    }

private:
    juce::File getFavFile() const { return getUserDir().getChildFile ("favorites.txt"); }
    void loadFavorites()
    {
        favorites.clear();
        auto f = getFavFile();
        if (! f.existsAsFile()) return;
        juce::StringArray lines;
        f.readLines (lines);
        for (const auto& l : lines)
            if (l.trim().isNotEmpty()) favorites.insert (l.trim().toStdString());
    }
    void saveFavorites() const
    {
        juce::String out;
        for (const auto& s : favorites) out << s << "\n";
        getFavFile().replaceWithText (out);
    }

    std::set<std::string> favorites;
};

} // namespace Overpressure
