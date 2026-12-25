#pragma once

#include <JuceHeader.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <vector>

namespace Noctilith
{

// Older versions could store several copies of a state child: the last one is the most recent
inline juce::XmlElement* getLastChildByName (const juce::XmlElement& parent, juce::StringRef name)
{
    auto* child = parent.getChildByName (name);
    for (auto* next = child; next != nullptr; next = next->getNextElementWithTagName (name))
        child = next;
    return child;
}

// Keeps replaced assets alive until the audio thread has let go of them, so it never frees memory
template <typename Asset>
class RetiredAssets
{
public:
    void retire (std::shared_ptr<const Asset> asset)
    {
        const juce::ScopedLock sl (lock);
        if (asset != nullptr)
            assets.push_back (std::move (asset));
        removeUnused();
    }

    void releaseUnused()
    {
        const juce::ScopedLock sl (lock);
        removeUnused();
    }

private:
    void removeUnused()
    {
        assets.erase (std::remove_if (assets.begin(), assets.end(),
                                      [] (const auto& a) { return a.use_count() == 1; }),
                      assets.end());
    }

    juce::CriticalSection lock;
    std::vector<std::shared_ptr<const Asset>> assets;
};

static constexpr int kNumWavetables = 100;
static constexpr int kNumFrames     = 8;
static constexpr int kTableSize     = 512;
static constexpr int kNumNoiseModes = 10;

inline const juce::StringArray& getWavetableNames()
{
    static const juce::StringArray names {
        // 0..5: Obsidian & Subterranean Drones
        "Obsidian Drone",
        "Sub Abyss",
        "Cavern Fifths",
        "Tritone Monolith",
        "Deep Foghorn",
        "Subterranean Pipe",
        // 6..11: Bowed Metal & Horror Strings
        "Bowed Iron",
        "Waterphone",
        "Bowed Cymbal",
        "Cello Cluster",
        "Rusty Wire",
        "Shattered Bow",
        // 12..17: Ghost Choirs & Formants
        "Abyssal Choir",
        "Ghost Soprano",
        "Dark Tritone Choir",
        "Hollow Throat",
        "Catacomb Chant",
        "Spectral Breath",
        // 18..23: Gothic Organs, Reeds & Brass
        "Sunken Organ",
        "Broken Harmonium",
        "Void Brass",
        "Tibetan Horn",
        "Bone Flute",
        "Eerie Theremin",
        // 24..29: Bells, Glass & Crystalline
        "Necro Bell",
        "Glass Harmonica",
        "FM Bell Swarm",
        "Frozen Chime",
        "Iron Gong",
        "Cursed Musicbox",
        // 30..35: Eldritch, Industrial & Chaos
        "Eldritch Fold",
        "Ritual Swarm",
        "Static Ghost",
        "Industrial Comb",
        "Void Pulse FM",
        "Plasma Hum",
        // 36..41: Deep Cosmic & Abyssal Void
        "Cosmic Void",
        "Black Hole Sub",
        "Dead Star Pulse",
        "Sunken Hull",
        "Tectonic Rumble",
        "Abyssal Whale",
        // 42..47: Haunted Acoustic & Strings
        "Hurdy Gurdy",
        "Bowed Saw",
        "Detuned Piano",
        "Banshee Wail",
        "Singing Bowl",
        "Rusted Harp",
        // 48..53: Occult Choir, Organ & Ritual Brass
        "Requiem Bass Choir",
        "Whispering Nuns",
        "Cathedral Sub-Pipe",
        "War Horn of Leng",
        "Crypt Accordion",
        "Funeral Bell",
        // 54..59: Disturbing Horror, Glitch & Industrial
        "Acid Scrapyard",
        "Bit-Rot Ghost",
        "Nerve Signal",
        "Broken Siren",
        "Sub-Fold Nightmare",
        "Static Monolith",
        // 60..67: R'lyeh & Oceanic Abyss
        "R'lyeh Sunken Bell",
        "Mariana Pressure",
        "Kraken Sub-Breath",
        "Brine Corrosion",
        "Bathysphere Hull",
        "Drowned Choir",
        "Leviathan Groan",
        "Tidal Undercroft",
        // 68..75: Catacomb Strings, Winds & Bowed Horror
        "Viola da Gamba",
        "Rosin Scrape",
        "Nyckelharpa Drone",
        "Contrabassoon",
        "Didgeridoo Vault",
        "Bass Clarinet Fog",
        "Torn Cello Harmonics",
        "Glass Violin",
        // 76..83: Arcane Liturgies & Occult Organs
        "Pipe Organ Cluster",
        "Necropolis Reed",
        "Mellotron Ghost Choir",
        "Throat Overtone",
        "Plague Bell Swarm",
        "Crypt Chime",
        "Obsidian Harmonium",
        "Bone Marimba",
        // 84..91: Cosmic Void, Pulsar & Spectral
        "Pulsar Beacon",
        "Neutron Star Hum",
        "Wormhole Shear",
        "Solar Wind Ion",
        "Dark Matter Sine",
        "Nebula Formant",
        "Event Horizon Fold",
        "Void Telemetry",
        // 92..99: Industrial, Biomechanical & Corrupted
        "Rust Grinder",
        "Hydraulic Piston",
        "Bio-Tube Pulse",
        "Cathode Ray Hum",
        "Tape Mangler",
        "Broken Transistor",
        "Nuclear Klaxon",
        "Chaos Monolith"
    };
    return names;
}

inline const juce::StringArray& getNoiseModeNames()
{
    static const juce::StringArray names {
        "Abyssal Wind",
        "Geiger & Static",
        "Mains Hum & Arc",
        "Broken Vinyl/Tape",
        "Ghost Whispers",
        "Scraped Metal",
        "Cave Water Drips",
        "Distant Sub-Thunder",
        "Numbers Station",
        "Heartbeat Throb"
    };
    return names;
}

//==============================================================================
// 100 Procedural Dark Ambient & Cosmic Horror Wavetables + Custom WAV Import
//==============================================================================
struct CustomWavetableAsset
{
    std::array<std::array<float, kTableSize>, kNumFrames> frames {};
    juce::String displayName;
    juce::File   sourceFile;
};

class DarkWavetableBank
{
public:
    DarkWavetableBank()
    {
        formatManager.registerBasicFormats();
        buildAllTables();
    }

    float sample (int tableIdx, float morph01, double phase01) const noexcept
    {
        const int tIdx = juce::jlimit (0, kNumWavetables - 1, tableIdx);
        return sampleTable (tables[static_cast<size_t> (tIdx)], morph01, phase01);
    }

    static float sampleCustom (const CustomWavetableAsset& asset, float morph01, double phase01) noexcept
    {
        return sampleTable (asset.frames, morph01, phase01);
    }

    bool loadCustomWavetableForLayer (int layerIdx, const juce::File& file)
    {
        if (layerIdx < 0 || layerIdx >= 4 || ! file.existsAsFile())
            return false;

        std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
        if (reader == nullptr || reader->lengthInSamples < 32)
            return false;

        const int maxSamples = static_cast<int> (std::min<juce::int64> (reader->lengthInSamples, 44100 * 12));
        juce::AudioBuffer<float> buf (static_cast<int> (std::max<unsigned int> (1u, reader->numChannels)), maxSamples);
        reader->read (&buf, 0, maxSamples, 0, true, true);

        // Downmix to mono vector
        std::vector<float> mono (static_cast<size_t> (maxSamples), 0.0f);
        const int ch = buf.getNumChannels();
        const float invCh = 1.0f / static_cast<float> (ch);
        for (int c = 0; c < ch; ++c)
        {
            const float* src = buf.getReadPointer (c);
            for (int i = 0; i < maxSamples; ++i)
                mono[static_cast<size_t> (i)] += src[i] * invCh;
        }

        auto asset = std::make_shared<CustomWavetableAsset>();
        asset->sourceFile  = file;
        asset->displayName = file.getFileNameWithoutExtension();

        // Extract 8 evenly spaced morph frames across the audio file (handles both single-cycle/Serum tables & long ambient WAVs)
        const bool isWavetableFile = (maxSamples <= 2048 * 16) && (maxSamples >= kTableSize);
        const int sliceLen = isWavetableFile
            ? juce::jlimit (64, 2048, maxSamples / kNumFrames)
            : juce::jlimit (kTableSize, 2048, maxSamples / (kNumFrames + 1));

        // Real wavetable files: one single cycle, or a row of 2048-sample cycles. Take whole cycles only!
        constexpr int kCycleLen = 2048;
        const bool isSingleCycle = reader->lengthInSamples <= kCycleLen;
        const bool isCycleTable  = isSingleCycle || (reader->lengthInSamples % kCycleLen == 0
                                                     && reader->lengthInSamples <= kCycleLen * 256);
        const int cycleLen  = isSingleCycle ? maxSamples : kCycleLen;
        const int numCycles = juce::jmax (1, maxSamples / cycleLen);

        for (int f = 0; f < kNumFrames; ++f)
        {
            const double frac = (kNumFrames > 1) ? static_cast<double> (f) / static_cast<double> (kNumFrames - 1) : 0.0;

            if (isCycleTable)
            {
                auto& cycleFrame = asset->frames[static_cast<size_t> (f)];
                const int cycleStart = juce::roundToInt (frac * static_cast<double> (numCycles - 1)) * cycleLen;
                for (int i = 0; i < kTableSize; ++i)
                {
                    const double cyclePos = static_cast<double> (i) * static_cast<double> (cycleLen) / static_cast<double> (kTableSize);
                    const int c0 = static_cast<int> (cyclePos);
                    const int c1 = (c0 + 1) % cycleLen;
                    const float cf = static_cast<float> (cyclePos - static_cast<double> (c0));
                    const float a = mono[static_cast<size_t> (cycleStart + c0)];
                    cycleFrame[static_cast<size_t> (i)] = a + cf * (mono[static_cast<size_t> (cycleStart + c1)] - a);
                }
                normalizeFrame (cycleFrame);
                continue;
            }

            const int maxStart = juce::jmax (0, maxSamples - sliceLen - 1);
            const int startIdx = static_cast<int> (frac * static_cast<double> (maxStart));

            auto& fr = asset->frames[static_cast<size_t> (f)];
            for (int i = 0; i < kTableSize; ++i)
            {
                const double pos = static_cast<double> (startIdx)
                                 + (static_cast<double> (i) / static_cast<double> (kTableSize)) * static_cast<double> (sliceLen);
                const int idx0 = juce::jlimit (0, maxSamples - 1, static_cast<int> (pos));
                const int idx1 = juce::jlimit (0, maxSamples - 1, idx0 + 1);
                const float sf = static_cast<float> (pos - std::floor (pos));
                float v = mono[static_cast<size_t> (idx0)] + sf * (mono[static_cast<size_t> (idx1)] - mono[static_cast<size_t> (idx0)]);

                // Smooth cyclic edge windowing for non-single-cycle audio so every frame loops cleanly!
                if (! isWavetableFile)
                {
                    const double edge = static_cast<double> (i) / static_cast<double> (kTableSize);
                    const float win = static_cast<float> (0.5 * (1.0 - std::cos (juce::MathConstants<double>::twoPi * edge)));
                    v *= (0.15f + 0.85f * win);
                }
                fr[static_cast<size_t> (i)] = v;
            }
            normalizeFrame (fr);
        }

        setCustomTable (layerIdx, std::move (asset));
        return true;
    }

    void clearCustomWavetableForLayer (int layerIdx)
    {
        if (layerIdx < 0 || layerIdx >= 4) return;
        setCustomTable (layerIdx, nullptr);
    }

    void releaseRetiredAssets() { retiredTables.releaseUnused(); }

    std::shared_ptr<const CustomWavetableAsset> getCustomWavetableForLayer (int layerIdx) const
    {
        if (layerIdx < 0 || layerIdx >= 4) return nullptr;
        const juce::SpinLock::ScopedLockType sl (customLock);
        return customTables[static_cast<size_t> (layerIdx)];
    }

    bool hasCustomWavetable (int layerIdx) const
    {
        return getCustomWavetableForLayer (layerIdx) != nullptr;
    }

    void writeCustomPathsToXml (juce::XmlElement& parent) const
    {
        auto* wtXml = parent.createNewChildElement ("CustomWavetables");
        for (int l = 0; l < 4; ++l)
        {
            if (auto a = getCustomWavetableForLayer (l))
            {
                wtXml->setAttribute ("L" + juce::String (l), a->sourceFile.getFullPathName());
                auto* emb = wtXml->createNewChildElement ("EmbeddedWT");
                emb->setAttribute ("layer", l);
                emb->setAttribute ("name", a->displayName);
                emb->setAttribute ("path", a->sourceFile.getFullPathName());
                juce::MemoryBlock raw (&a->frames, sizeof (a->frames));
                emb->setAttribute ("data", raw.toBase64Encoding());
            }
        }
    }

    void readCustomPathsFromXml (const juce::XmlElement& parent)
    {
        for (int l = 0; l < 4; ++l)
            clearCustomWavetableForLayer (l);

        if (const auto* wtXml = getLastChildByName (parent, "CustomWavetables"))
        {
            std::array<bool, 4> loadedFromDisk {};
            for (int l = 0; l < 4; ++l)
            {
                const auto p = wtXml->getStringAttribute ("L" + juce::String (l));
                if (p.isNotEmpty())
                    loadedFromDisk[static_cast<size_t> (l)] = loadCustomWavetableForLayer (l, juce::File (p));
            }

            for (const auto* emb : wtXml->getChildWithTagNameIterator ("EmbeddedWT"))
            {
                const int l = emb->getIntAttribute ("layer", -1);
                if (l >= 0 && l < 4 && ! loadedFromDisk[static_cast<size_t> (l)])
                {
                    juce::MemoryBlock raw;
                    if (raw.fromBase64Encoding (emb->getStringAttribute ("data"))
                        && raw.getSize() == sizeof (Table))
                    {
                        auto asset = std::make_shared<CustomWavetableAsset>();
                        std::memcpy (&asset->frames, raw.getData(), sizeof (Table));
                        asset->displayName = emb->getStringAttribute ("name", "Custom WT");
                        asset->sourceFile  = juce::File (emb->getStringAttribute ("path"));
                        setCustomTable (l, std::move (asset));
                    }
                }
            }
        }
    }

private:
    using Frame = std::array<float, kTableSize>;
    using Table = std::array<Frame, kNumFrames>;
    std::array<Table, kNumWavetables> tables {};
    juce::AudioFormatManager formatManager;
    mutable juce::SpinLock customLock;
    std::array<std::shared_ptr<const CustomWavetableAsset>, 4> customTables {};
    RetiredAssets<CustomWavetableAsset> retiredTables;

    void setCustomTable (int layerIdx, std::shared_ptr<const CustomWavetableAsset> asset)
    {
        {
            const juce::SpinLock::ScopedLockType sl (customLock);
            customTables[static_cast<size_t> (layerIdx)].swap (asset);
        }
        retiredTables.retire (std::move (asset));
    }

    static float sampleTable (const Table& tbl, float morph01, double phase01) noexcept
    {
        const float m  = juce::jlimit (0.0f, 1.0f, morph01) * static_cast<float> (kNumFrames - 1);
        const int f0   = juce::jlimit (0, kNumFrames - 1, static_cast<int> (m));
        const int f1   = juce::jmin (kNumFrames - 1, f0 + 1);
        const float ff = m - static_cast<float> (f0);

        const double wrapped = phase01 - std::floor (phase01);
        const double pos     = wrapped * static_cast<double> (kTableSize);
        const int idx0       = static_cast<int> (pos) & (kTableSize - 1);
        const int idx1       = (idx0 + 1) & (kTableSize - 1);
        const float sf       = static_cast<float> (pos - std::floor (pos));

        const auto& fr0 = tbl[static_cast<size_t> (f0)];
        const auto& fr1 = tbl[static_cast<size_t> (f1)];

        const float v0 = fr0[static_cast<size_t> (idx0)] + sf * (fr0[static_cast<size_t> (idx1)] - fr0[static_cast<size_t> (idx0)]);
        const float v1 = fr1[static_cast<size_t> (idx0)] + sf * (fr1[static_cast<size_t> (idx1)] - fr1[static_cast<size_t> (idx0)]);
        return v0 + ff * (v1 - v0);
    }

    static void normalizeFrame (Frame& fr) noexcept
    {
        float peak = 0.0f;
        float mean = 0.0f;
        for (float v : fr) mean += v;
        mean /= static_cast<float> (kTableSize);
        for (float& v : fr)
        {
            v -= mean;
            peak = juce::jmax (peak, std::abs (v));
        }
        if (peak > 1.0e-5f)
        {
            const float inv = 0.92f / peak;
            for (float& v : fr) v *= inv;
        }
    }

    void buildAllTables()
    {
        constexpr double twoPi = juce::MathConstants<double>::twoPi;

        for (int t = 0; t < kNumWavetables; ++t)
        {
            for (int f = 0; f < kNumFrames; ++f)
            {
                const double morph = static_cast<double> (f) / static_cast<double> (kNumFrames - 1);
                auto& fr = tables[static_cast<size_t> (t)][static_cast<size_t> (f)];
                fr.fill (0.0f);

                for (int i = 0; i < kTableSize; ++i)
                {
                    const double ph = static_cast<double> (i) / static_cast<double> (kTableSize);
                    double v = 0.0;

                    switch (t)
                    {
                        case 0: // Obsidian Drone
                            v = std::sin (twoPi * ph) * 0.9
                              + std::sin (twoPi * ph * 1.5 + morph * 1.2) * (0.25 + 0.35 * morph)
                              + std::sin (twoPi * ph * 3.0) * (0.15 + 0.40 * morph)
                              + std::sin (twoPi * ph * 5.0 + 0.6) * (0.08 + 0.25 * morph)
                              + std::sin (twoPi * ph * 7.0) * (0.22 * morph * morph);
                            v = std::tanh (v * (1.0 + morph * 1.4));
                            break;

                        case 1: // Sub Abyss
                            v = std::sin (twoPi * ph)
                              + 0.42 * std::sin (twoPi * ph * 2.0 + 0.4) * (0.3 + 0.7 * morph)
                              + 0.18 * std::sin (twoPi * ph * 3.0) * morph;
                            v = std::tanh (v * (1.0 + 0.8 * morph));
                            break;

                        case 2: // Cavern Fifths
                            v = std::sin (twoPi * ph) * 0.9
                              + std::sin (twoPi * ph * 3.0) * (0.55 - 0.15 * morph)
                              + std::sin (twoPi * ph * 6.0 + morph * 2.0) * (0.15 + 0.35 * morph)
                              + std::sin (twoPi * ph * 9.0) * (0.25 * morph);
                            break;

                        case 3: // Tritone Monolith (sinister harmonic clash)
                            v = std::sin (twoPi * ph) * 0.85
                              + std::sin (twoPi * ph * 2.0) * 0.35
                              + std::sin (twoPi * ph * 7.0 + morph * 1.5) * (0.25 + 0.35 * morph)
                              + std::sin (twoPi * ph * 10.0) * (0.20 + 0.30 * morph)
                              + std::sin (twoPi * ph * 11.0 + 0.7) * (0.28 * morph);
                            v = std::tanh (v * 1.25);
                            break;

                        case 4: // Deep Foghorn
                            for (int h = 1; h <= 16; ++h)
                            {
                                const double w = std::exp (-static_cast<double> (h) * (0.28 - 0.14 * morph));
                                v += w * std::sin (twoPi * ph * h + (h % 3) * 0.4);
                            }
                            v = std::tanh (v * (1.5 + morph * 1.6));
                            break;

                        case 5: // Subterranean Pipe (hollow square/odd resonance)
                            for (int h = 1; h <= 15; h += 2)
                                v += (1.0 / std::pow (static_cast<double> (h), 1.15 - 0.35 * morph))
                                   * std::sin (twoPi * ph * h + morph * h * 0.15);
                            break;

                        case 6: // Bowed Iron
                            for (int h = 1; h <= 14; ++h)
                            {
                                const double det = 1.0 + 0.03 * morph * std::sin (h * 1.7);
                                const double amp = (h % 2 == 1 ? 0.85 : 0.45) / std::pow (static_cast<double> (h), 0.72 - 0.22 * morph);
                                v += amp * std::sin (twoPi * ph * std::round (h * det) + h * morph * 0.8);
                            }
                            v = std::tanh (v * 1.15);
                            break;

                        case 7: // Waterphone
                        {
                            const double mod = std::sin (twoPi * ph * (3.0 + std::floor (morph * 4.0))) * (1.2 + morph * 3.5);
                            v = std::sin (twoPi * ph + mod * 0.55)
                              + 0.45 * std::sin (twoPi * ph * 5.0 + mod * 0.35)
                              + 0.30 * std::sin (twoPi * ph * 11.0);
                            break;
                        }

                        case 8: // Bowed Cymbal (shimmering upper prime harmonics)
                        {
                            static constexpr int primes[10] = { 1, 3, 5, 7, 11, 13, 17, 19, 23, 29 };
                            for (int k = 0; k < 10; ++k)
                            {
                                const double a = (k == 0 ? 0.55 : (0.15 + 0.55 * morph)) / std::sqrt (static_cast<double> (k + 1));
                                v += a * std::sin (twoPi * ph * primes[k] + k * morph * 2.1);
                            }
                            break;
                        }

                        case 9: // Cello Cluster (warm rosin string body + dark harmonics)
                            for (int h = 1; h <= 18; ++h)
                            {
                                const double formant = 1.0 + 1.4 * std::exp (-0.25 * (h - (3.0 + morph * 5.0)) * (h - (3.0 + morph * 5.0)));
                                v += (formant / static_cast<double> (h)) * std::sin (twoPi * ph * h + 0.25 * h);
                            }
                            break;

                        case 10: // Rusty Wire (thin metallic tension)
                            for (int h = 1; h <= 20; ++h)
                                if (h == 1 || h % 3 == 1 || h > 10)
                                    v += ((h > 8 ? morph : 0.7) / std::pow (static_cast<double> (h), 0.65)) * std::sin (twoPi * ph * h + h * 1.1);
                            break;

                        case 11: // Shattered Bow (FM bowed scratch)
                        {
                            const double fm = std::sin (twoPi * ph * 7.0) * (0.8 + morph * 2.8);
                            v = std::sin (twoPi * ph + fm) * 0.7 + std::sin (twoPi * ph * 2.0 - fm * 0.5) * 0.45;
                            break;
                        }

                        case 12: // Abyssal Choir (OO -> AA -> EE)
                        {
                            const double f1 = 2.0 + morph * 4.0;
                            const double f2 = 6.0 + morph * 8.0;
                            const double f3 = 11.0 + (1.0 - morph) * 5.0;
                            for (int h = 1; h <= 20; ++h)
                            {
                                const double dh = static_cast<double> (h);
                                const double g1 = std::exp (-0.45 * (dh - f1) * (dh - f1));
                                const double g2 = std::exp (-0.30 * (dh - f2) * (dh - f2)) * 0.75;
                                const double g3 = std::exp (-0.25 * (dh - f3) * (dh - f3)) * 0.45;
                                v += (0.18 / dh + g1 + g2 + g3) * std::sin (twoPi * ph * dh);
                            }
                            break;
                        }

                        case 13: // Ghost Soprano (high airy vocal resonance)
                        {
                            const double f1 = 4.0 + morph * 3.0;
                            const double f2 = 12.0 + morph * 6.0;
                            for (int h = 1; h <= 22; ++h)
                            {
                                const double dh = static_cast<double> (h);
                                const double amp = 0.25 * (h == 1 ? 1.0 : 0.0)
                                                 + std::exp (-0.35 * (dh - f1) * (dh - f1))
                                                 + 0.65 * std::exp (-0.25 * (dh - f2) * (dh - f2));
                                v += amp * std::sin (twoPi * ph * dh + morph * 0.6 * dh);
                            }
                            break;
                        }

                        case 14: // Dark Tritone Choir
                        {
                            const double f1 = 3.0 + morph * 2.5;
                            for (int h = 1; h <= 18; ++h)
                            {
                                const double dh = static_cast<double> (h);
                                const double amp = std::exp (-0.4 * (dh - f1) * (dh - f1)) + 0.3 / dh;
                                v += amp * std::sin (twoPi * ph * dh);
                            }
                            v += 0.42 * std::sin (twoPi * ph * 5.0 + morph * 2.0) + 0.35 * std::sin (twoPi * ph * 7.0);
                            break;
                        }

                        case 15: // Hollow Throat (Tibetan throat-singing overtone sweep)
                        {
                            const double overtone = 4.0 + morph * 11.0;
                            v = std::sin (twoPi * ph) * 0.75 + 0.35 * std::sin (twoPi * ph * 2.0);
                            for (int h = 3; h <= 18; ++h)
                            {
                                const double dh = static_cast<double> (h);
                                v += 0.9 * std::exp (-0.75 * (dh - overtone) * (dh - overtone)) * std::sin (twoPi * ph * dh);
                            }
                            break;
                        }

                        case 16: // Catacomb Chant (dark low male formant)
                            for (int h = 1; h <= 14; ++h)
                            {
                                const double dh = static_cast<double> (h);
                                const double g = std::exp (-0.5 * (dh - (1.8 + morph * 2.2)) * (dh - (1.8 + morph * 2.2)))
                                               + 0.5 * std::exp (-0.35 * (dh - (5.5 + morph * 3.0)) * (dh - (5.5 + morph * 3.0)));
                                v += (g + 0.12 / dh) * std::sin (twoPi * ph * dh);
                            }
                            break;

                        case 17: // Spectral Breath (soft fundamental + shimmering whispered upper band)
                        {
                            uint32_t s = static_cast<uint32_t> (i * 1103515245u + f * 12345u);
                            const double airy = (static_cast<double> ((s >> 8) & 0xFFFFu) / 32768.0 - 1.0) * (0.10 + 0.25 * morph);
                            v = std::sin (twoPi * ph) * 0.8 + std::sin (twoPi * ph * 2.0) * 0.25
                              + std::sin (twoPi * ph * 8.0) * 0.22 * morph + airy;
                            break;
                        }

                        case 18: // Sunken Organ
                        {
                            static constexpr int bars[8] = { 1, 2, 3, 4, 6, 8, 12, 16 };
                            for (int b = 0; b < 8; ++b)
                            {
                                const double weight = (b < 4) ? (1.0 - 0.4 * morph) : (0.15 + 0.85 * morph);
                                v += (weight / (1.0 + b * 0.45)) * std::sin (twoPi * ph * bars[b] + b * 0.2);
                            }
                            break;
                        }

                        case 19: // Broken Harmonium (reedy buzzy nasal organ)
                            for (int h = 1; h <= 16; ++h)
                            {
                                const double a = (h % 2 == 1 ? 0.9 : (0.3 + 0.5 * morph)) / std::pow (static_cast<double> (h), 0.82);
                                v += a * std::sin (twoPi * ph * h + (h % 4) * morph * 0.7);
                            }
                            v = std::tanh (v * 1.3);
                            break;

                        case 20: // Void Brass
                            for (int h = 1; h <= 22; ++h)
                            {
                                const double roll = std::exp (-static_cast<double> (h) * (0.22 - 0.14 * morph));
                                v += (roll / std::sqrt (static_cast<double> (h))) * std::sin (twoPi * ph * h);
                            }
                            v = std::tanh (v * (1.2 + morph * 1.8));
                            break;

                        case 21: // Tibetan Horn (blaring subterranean Dungchen brass)
                            for (int h = 1; h <= 20; ++h)
                                v += (1.0 / std::pow (static_cast<double> (h), 0.70 - 0.25 * morph))
                                   * std::sin (twoPi * ph * h + std::sin (h * 0.9) * morph);
                            v = std::tanh (v * (1.8 + morph * 2.0));
                            break;

                        case 22: // Bone Flute (breathy hollow woodwind)
                            v = std::sin (twoPi * ph) * 0.95
                              + std::sin (twoPi * ph * 2.0) * (0.12 + 0.35 * morph)
                              + std::sin (twoPi * ph * 3.0) * (0.32 - 0.10 * morph)
                              + std::sin (twoPi * ph * 5.0) * (0.18 * morph);
                            break;

                        case 23: // Eerie Theremin (pure spooky sine -> slight harmonic edge)
                            v = std::sin (twoPi * ph)
                              + 0.16 * morph * std::sin (twoPi * ph * 2.0 + 0.5)
                              + 0.12 * morph * std::sin (twoPi * ph * 3.0);
                            break;

                        case 24: // Necro Bell
                        {
                            static constexpr int partials[7] = { 1, 2, 3, 5, 7, 11, 15 };
                            for (int p = 0; p < 7; ++p)
                            {
                                const double amp = (p == 0 ? 0.9 : (0.55 / (1.0 + p * 0.5))) * (0.4 + 0.6 * (p > 2 ? morph : 1.0));
                                v += amp * std::sin (twoPi * ph * partials[p] + p * p * 0.7);
                            }
                            break;
                        }

                        case 25: // Glass Harmonica
                            v = std::sin (twoPi * ph) * 0.95
                              + std::sin (twoPi * ph * 2.0) * (0.20 + 0.25 * morph)
                              + std::sin (twoPi * ph * 4.0) * (0.10 + 0.35 * morph)
                              + std::sin (twoPi * ph * 9.0) * (0.35 * morph)
                              + std::sin (twoPi * ph * 13.0) * (0.20 * morph * morph);
                            break;

                        case 26: // FM Bell Swarm
                        {
                            const double m1 = std::sin (twoPi * ph * 4.0) * (1.0 + morph * 3.2);
                            const double m2 = std::sin (twoPi * ph * 7.0) * (0.4 + morph * 1.8);
                            v = std::sin (twoPi * ph + m1) * 0.65 + std::sin (twoPi * ph * 2.0 + m2) * 0.45;
                            break;
                        }

                        case 27: // Frozen Chime (icy crystalline highs)
                            v = std::sin (twoPi * ph) * 0.75
                              + std::sin (twoPi * ph * 4.0) * 0.35
                              + std::sin (twoPi * ph * 8.0) * (0.20 + 0.35 * morph)
                              + std::sin (twoPi * ph * 14.0) * (0.30 * morph)
                              + std::sin (twoPi * ph * 19.0) * (0.22 * morph);
                            break;

                        case 28: // Iron Gong (deep clangorous strike)
                            for (int h = 1; h <= 16; ++h)
                                v += ((h % 2 == 0 ? 0.4 : 0.8) / std::sqrt (static_cast<double> (h)))
                                   * std::sin (twoPi * ph * h + (h * h) * (0.3 + morph * 0.8));
                            v = std::tanh (v * 1.2);
                            break;

                        case 29: // Cursed Musicbox (tinkling eerie horror lullaby chime)
                            v = std::sin (twoPi * ph) * 0.9
                              + std::sin (twoPi * ph * 3.0) * (0.35 + 0.25 * morph)
                              + std::sin (twoPi * ph * 6.0) * (0.25 * morph)
                              + std::sin (twoPi * ph * 10.0) * (0.20 * morph);
                            break;

                        case 30: // Eldritch Fold
                        {
                            const double drive = 1.0 + morph * 5.2;
                            v = std::sin (std::sin (twoPi * ph) * drive + 0.35 * morph * std::sin (twoPi * ph * 2.0));
                            break;
                        }

                        case 31: // Ritual Swarm
                            for (int k = 1; k <= 12; ++k)
                            {
                                const double spread = (k % 2 == 0 ? 1.0 : -1.0) * morph * 2.4;
                                v += (0.8 / static_cast<double> (k)) * std::sin (twoPi * ph * k + spread * k * 0.35);
                            }
                            break;

                        case 32: // Static Ghost
                        {
                            uint32_t hSeed = static_cast<uint32_t> (i * 2654435761u + f * 97u);
                            const double grit = (static_cast<double> (hSeed & 0xFFFFu) / 32768.0 - 1.0) * (0.12 + 0.32 * morph);
                            v = std::sin (twoPi * ph) * 0.7 + std::sin (twoPi * ph * 3.0) * 0.35
                              + std::sin (twoPi * ph * 6.0) * (0.25 * morph) + grit;
                            break;
                        }

                        case 33: // Industrial Comb (harsh notched metallic saw)
                            for (int h = 1; h <= 20; ++h)
                            {
                                const double notch = std::abs (std::sin (static_cast<double> (h) * (0.4 + morph * 1.4)));
                                v += (notch / static_cast<double> (h)) * std::sin (twoPi * ph * h);
                            }
                            v = std::tanh (v * 1.5);
                            break;

                        case 34: // Void Pulse FM (narrow PWM + dark FM bite)
                        {
                            const double pw = 0.5 - morph * 0.42;
                            const double pulse = (ph < pw) ? 0.85 : -0.85;
                            v = pulse * 0.6 + std::sin (twoPi * ph + std::sin (twoPi * ph * 3.0) * morph * 2.5) * 0.5;
                            break;
                        }

                        case 35: // Plasma Hum
                            for (int h = 1; h <= 18; ++h)
                                v += (std::sin (h * 1.3 + morph * 3.0) / std::pow (static_cast<double> (h), 0.75))
                                   * std::sin (twoPi * ph * h);
                            v = std::tanh (v * (1.2 + morph * 1.5));
                            break;

                        case 36: // Cosmic Void (ultra-deep hollow space harmonics)
                            v = std::sin (twoPi * ph) * 0.95
                              + std::sin (twoPi * ph * 2.0 + morph * 1.8) * 0.28
                              + std::sin (twoPi * ph * 5.0 - morph * 1.2) * (0.12 + 0.30 * morph)
                              + std::sin (twoPi * ph * 9.0) * (0.18 * morph);
                            break;

                        case 37: // Black Hole Sub (inward-collapsing dark growl)
                        {
                            const double warp = ph + 0.18 * morph * std::sin (twoPi * ph * 2.0);
                            v = std::tanh (std::sin (twoPi * warp) * (1.3 + morph * 2.4) + 0.35 * std::sin (twoPi * ph * 3.0));
                            break;
                        }

                        case 38: // Dead Star Pulse (narrow pulsar comb)
                            for (int h = 1; h <= 24; ++h)
                                v += std::cos (twoPi * ph * h) * std::exp (-static_cast<double> (h) * (0.28 - 0.18 * morph));
                            break;

                        case 39: // Sunken Hull (groaning steel submarine pressure)
                            for (int h = 1; h <= 14; ++h)
                            {
                                const double w = (h == 1 || h == 4 || h == 7 || h == 11) ? (0.85 + 0.3 * morph) : 0.12;
                                v += (w / std::sqrt (static_cast<double> (h))) * std::sin (twoPi * ph * h + h * morph * 1.5);
                            }
                            v = std::tanh (v * 1.35);
                            break;

                        case 40: // Tectonic Rumble (dense subterranean low cluster)
                            v = std::sin (twoPi * ph) * 0.9 + std::sin (twoPi * ph * 2.0 + 0.7) * 0.6
                              + std::sin (twoPi * ph * 3.0 + morph * 2.5) * 0.45
                              + std::sin (twoPi * ph * 4.0) * (0.25 + 0.35 * morph);
                            v = std::tanh (v * (1.5 + morph * 1.8));
                            break;

                        case 41: // Abyssal Whale (mournful vocal-like deep call)
                        {
                            const double c = 2.0 + morph * 6.0;
                            for (int h = 1; h <= 16; ++h)
                                v += (0.35 / h + std::exp (-0.6 * (h - c) * (h - c))) * std::sin (twoPi * ph * h);
                            break;
                        }

                        case 42: // Hurdy Gurdy (medieval droning wheel-fiddle buzz)
                            for (int h = 1; h <= 20; ++h)
                            {
                                const double buzz = (h % 2 == 1 ? 1.0 : 0.65) * (1.0 + 0.6 * morph * (h > 6 ? 1.0 : 0.0));
                                v += (buzz / static_cast<double> (h)) * std::sin (twoPi * ph * h + (h % 3) * 0.5);
                            }
                            v = std::tanh (v * 1.25);
                            break;

                        case 43: // Bowed Saw (spooky musical saw shimmer)
                            v = std::sin (twoPi * ph) * 0.92
                              + std::sin (twoPi * ph * 2.0 + morph * 0.8) * (0.18 + 0.25 * morph)
                              + std::sin (twoPi * ph * 3.0) * (0.08 + 0.28 * morph)
                              + std::sin (twoPi * ph * 6.0) * (0.14 * morph);
                            break;

                        case 44: // Detuned Piano (haunted upright string overtones)
                            for (int h = 1; h <= 14; ++h)
                                v += (std::exp (-0.16 * h) / std::sqrt (static_cast<double> (h)))
                                   * std::sin (twoPi * ph * h + (h * h) * 0.04 * (1.0 + morph * 3.0));
                            break;

                        case 45: // Banshee Wail (piercing high eerie vocal formant)
                        {
                            const double fA = 5.0 + morph * 5.0;
                            const double fB = 13.0 + morph * 7.0;
                            for (int h = 1; h <= 24; ++h)
                            {
                                const double dh = static_cast<double> (h);
                                const double a = std::exp (-0.32 * (dh - fA) * (dh - fA))
                                               + 0.85 * std::exp (-0.22 * (dh - fB) * (dh - fB));
                                v += (a + 0.15 / dh) * std::sin (twoPi * ph * dh);
                            }
                            break;
                        }

                        case 46: // Singing Bowl (Tibetan metallic bowl overtones)
                            v = std::sin (twoPi * ph) * 0.9
                              + std::sin (twoPi * ph * 3.0 + morph * 1.4) * (0.35 + 0.25 * morph)
                              + std::sin (twoPi * ph * 5.0) * (0.15 + 0.30 * morph)
                              + std::sin (twoPi * ph * 8.0 + 0.9) * (0.22 * morph);
                            break;

                        case 47: // Rusted Harp (dark metallic plucked string)
                            for (int h = 1; h <= 18; ++h)
                                v += ((1.0 - 0.5 * (h % 2)) / std::pow (static_cast<double> (h), 0.78 - 0.2 * morph))
                                   * std::sin (twoPi * ph * h + h * 0.6);
                            break;

                        case 48: // Requiem Bass Choir (deep basso profundo formant)
                            for (int h = 1; h <= 14; ++h)
                            {
                                const double dh = static_cast<double> (h);
                                const double g = 1.2 * std::exp (-0.65 * (dh - (1.5 + morph * 1.5)) * (dh - (1.5 + morph * 1.5)))
                                               + 0.7 * std::exp (-0.40 * (dh - (4.0 + morph * 3.0)) * (dh - (4.0 + morph * 3.0)));
                                v += (g + 0.2 / dh) * std::sin (twoPi * ph * dh);
                            }
                            break;

                        case 49: // Whispering Nuns (nasal minor-2nd eerie choir)
                        {
                            const double c1 = 3.5 + morph * 3.5;
                            const double c2 = 9.0 + morph * 5.0;
                            for (int h = 1; h <= 20; ++h)
                            {
                                const double dh = static_cast<double> (h);
                                const double g = std::exp (-0.45 * (dh - c1) * (dh - c1)) + 0.6 * std::exp (-0.3 * (dh - c2) * (dh - c2));
                                v += g * std::sin (twoPi * ph * dh + (h % 2) * morph);
                            }
                            break;
                        }

                        case 50: // Cathedral Sub-Pipe (32-ft wooden organ pedal)
                            v = std::sin (twoPi * ph) * 1.0
                              + std::sin (twoPi * ph * 2.0) * (0.45 + 0.25 * morph)
                              + std::sin (twoPi * ph * 3.0) * (0.28 + 0.22 * morph)
                              + std::sin (twoPi * ph * 4.0) * (0.15 + 0.30 * morph)
                              + std::sin (twoPi * ph * 6.0) * (0.18 * morph);
                            break;

                        case 51: // War Horn of Leng (massive brass horror blast)
                            for (int h = 1; h <= 24; ++h)
                                v += (std::exp (-0.11 * (1.2 - 0.6 * morph) * h) / std::sqrt (static_cast<double> (h)))
                                   * std::sin (twoPi * ph * h + (h % 2) * 0.3);
                            v = std::tanh (v * (1.8 + morph * 2.4));
                            break;

                        case 52: // Crypt Accordion (wheezing minor reed cluster)
                            for (int h = 1; h <= 16; ++h)
                                v += ((h % 3 == 0 ? 0.85 : 0.45) / std::pow (static_cast<double> (h), 0.72))
                                   * std::sin (twoPi * ph * h + morph * h * 0.45);
                            break;

                        case 53: // Funeral Bell (heavy dark church knell)
                        {
                            static constexpr int kBell[8] = { 1, 2, 3, 5, 6, 8, 12, 17 };
                            for (int k = 0; k < 8; ++k)
                                v += ((k < 2 ? 0.9 : 0.45 * (0.3 + 0.7 * morph)) / (1.0 + k * 0.35))
                                   * std::sin (twoPi * ph * kBell[k] + k * 1.3);
                            break;
                        }

                        case 54: // Acid Scrapyard (metallic FM industrial clang)
                        {
                            const double fm = std::sin (twoPi * ph * (5.0 + std::floor (morph * 6.0))) * (1.5 + morph * 4.0);
                            v = std::tanh (std::sin (twoPi * ph + fm) * 1.4);
                            break;
                        }

                        case 55: // Bit-Rot Ghost (stair-stepped digital phantom!)
                        {
                            const double raw = std::sin (twoPi * ph) + 0.4 * std::sin (twoPi * ph * 3.0 + morph * 2.0);
                            const double steps = 16.0 - morph * 12.0; // 16 -> 4 steps!
                            v = std::round (raw * steps) / steps;
                            break;
                        }

                        case 56: // Nerve Signal (spiky asymmetric bio-electric pulse)
                        {
                            const double spike = std::pow (0.5 + 0.5 * std::sin (twoPi * ph), 2.0 + morph * 10.0) * 2.0 - 1.0;
                            v = spike * 0.75 + 0.35 * std::sin (twoPi * ph * 5.0 + morph * 3.0);
                            break;
                        }

                        case 57: // Broken Siren (wailing dissonant air-raid overtone)
                            v = std::sin (twoPi * ph) * 0.75
                              + std::sin (twoPi * ph * 2.0 + morph * 2.5) * 0.45
                              + std::sin (twoPi * ph * 5.0) * (0.30 + 0.35 * morph)
                              + std::sin (twoPi * ph * 7.0 + 1.1) * (0.35 * morph);
                            v = std::tanh (v * (1.2 + morph * 1.8));
                            break;

                        case 58: // Sub-Fold Nightmare (extreme multi-stage wavefolder)
                        {
                            const double x = std::sin (twoPi * ph) * (1.4 + morph * 6.5);
                            v = std::sin (std::sin (x) * (1.6 + morph * 2.2));
                            break;
                        }

                        case 59: // Static Monolith (dense icy spectral wall)
                        {
                            uint32_t s = static_cast<uint32_t> (i * 2246822519u + f * 3266489917u);
                            const double nz = (static_cast<double> ((s >> 8) & 0xFFFFu) / 32768.0 - 1.0) * (0.25 + 0.45 * morph);
                            v = std::sin (twoPi * ph) * 0.55 + std::sin (twoPi * ph * 4.0) * 0.3 + nz;
                            break;
                        }

                        // 60..67: R'lyeh & Oceanic Abyss
                        case 60: // R'lyeh Sunken Bell (deep underwater bronze partials)
                            v = std::sin (twoPi * ph) * 0.85
                              + std::sin (twoPi * ph * 2.0 + morph * 0.8) * 0.40
                              + std::sin (twoPi * ph * 3.0 + 0.5) * (0.25 + 0.30 * morph)
                              + std::sin (twoPi * ph * 7.0 + morph * 2.0) * (0.18 + 0.32 * morph)
                              + std::sin (twoPi * ph * 13.0) * (0.22 * morph);
                            v = std::tanh (v * 1.1);
                            break;

                        case 61: // Mariana Pressure (crushing ultra-low harmonic pressure)
                            v = std::sin (twoPi * ph) * 1.15
                              + std::sin (twoPi * ph * 2.0 + morph * 1.1) * (0.50 * morph)
                              + std::sin (twoPi * ph * 3.0 + 1.3) * (0.28 * morph * morph);
                            v = std::tanh (v * (1.3 + morph * 2.1));
                            break;

                        case 62: // Kraken Sub-Breath (hollow throat sub-formant)
                        {
                            const double fm = std::sin (twoPi * ph * 2.0) * (0.4 + morph * 1.8);
                            v = std::sin (twoPi * ph + fm) * 0.85
                              + std::sin (twoPi * ph * 4.0 + morph * 1.7) * (0.35 * morph)
                              + std::sin (twoPi * ph * 6.0) * (0.22 * morph);
                            break;
                        }

                        case 63: // Brine Corrosion (metallic pitted oxide ring)
                            for (int h = 1; h <= 16; ++h)
                                if (h == 1 || h == 3 || h == 6 || h == 10 || h == 13 || h == 15)
                                    v += (0.85 / std::pow (static_cast<double> (h), 0.65 - 0.25 * morph))
                                       * std::sin (twoPi * ph * h + morph * h * 0.55);
                            v = std::tanh (v * 1.25);
                            break;

                        case 64: // Bathysphere Hull (groaning spherical steel chamber)
                            v = std::sin (twoPi * ph) * 0.78
                              + std::sin (twoPi * ph * 5.0 + morph * 2.4) * (0.30 + 0.28 * morph)
                              + std::sin (twoPi * ph * 8.0) * (0.18 + 0.28 * morph)
                              + std::sin (twoPi * ph * 11.0 + morph * 3.1) * (0.26 * morph);
                            v = std::tanh (v * (1.0 + 0.8 * morph));
                            break;

                        case 65: // Drowned Choir (muffled underwater choral vowels)
                        {
                            const double f1 = 2.0 + morph * 2.0;
                            const double f2 = 6.0 + morph * 4.0;
                            for (int h = 1; h <= 16; ++h)
                            {
                                const double g1 = std::exp (-0.42 * std::pow (h - f1, 2.0));
                                const double g2 = std::exp (-0.30 * std::pow (h - f2, 2.0)) * 0.55;
                                v += (g1 + g2) * std::sin (twoPi * ph * h + h * 0.22);
                            }
                            break;
                        }

                        case 66: // Leviathan Groan (colossal low brass/whale hybrid)
                            for (int h = 1; h <= 12; ++h)
                                v += std::exp (-static_cast<double> (h) * (0.34 - 0.16 * morph))
                                   * std::sin (twoPi * ph * h + std::sin (h * 1.3 + morph * 2.0));
                            v = std::tanh (v * (1.8 + morph * 1.6));
                            break;

                        case 67: // Tidal Undercroft (swelling cavernous odd harmonics)
                            for (int h = 1; h <= 17; h += 2)
                                v += (std::sin (h * 0.8 + morph * 2.5) * 0.5 + 0.5) / static_cast<double> (h)
                                   * std::sin (twoPi * ph * h);
                            v = std::tanh (v * 1.5);
                            break;

                        // 68..75: Catacomb Strings, Winds & Bowed Horror
                        case 68: // Viola da Gamba (antique nasal bowed string)
                            for (int h = 1; h <= 18; ++h)
                            {
                                const double nasal = 1.0 + 0.65 * std::exp (-0.35 * std::pow (h - (4.0 + morph * 4.0), 2.0));
                                v += (nasal / static_cast<double> (h)) * std::sin (twoPi * ph * h + (h % 2) * 0.35);
                            }
                            v = std::tanh (v * 1.2);
                            break;

                        case 69: // Rosin Scrape (gritty bow pressure overtones)
                        {
                            const double saw = 2.0 * ph - 1.0;
                            const double grit = std::sin (twoPi * ph * (9.0 + std::floor (morph * 7.0))) * (0.20 + 0.45 * morph);
                            v = std::tanh ((saw * 0.75 + grit) * (1.2 + morph * 1.4));
                            break;
                        }

                        case 70: // Nyckelharpa Drone (sympathetic Swedish folk-horror strings)
                            for (int h = 1; h <= 16; ++h)
                            {
                                const double symp = (h % 3 == 0 || h % 5 == 0) ? (1.2 + morph * 0.9) : 0.6;
                                v += (symp / std::pow (static_cast<double> (h), 0.85))
                                   * std::sin (twoPi * ph * h + morph * h * 0.25);
                            }
                            break;

                        case 71: // Contrabassoon (dark woody double-reed)
                            for (int h = 1; h <= 14; ++h)
                            {
                                const double reed = (h == 1 ? 0.55 : (h == 2 ? 0.95 : (h == 3 ? 0.85 : 0.7 / (h - 1.5))));
                                v += reed * std::exp (-static_cast<double> (h) * (0.24 - 0.14 * morph))
                                   * std::sin (twoPi * ph * h + 0.2 * h);
                            }
                            v = std::tanh (v * 1.3);
                            break;

                        case 72: // Didgeridoo Vault (resonant vocal-tract drone)
                        {
                            const double fPeak = 3.0 + morph * 9.0;
                            for (int h = 1; h <= 18; ++h)
                            {
                                const double boost = (h == 1 ? 1.0 : 0.22) + 0.95 * std::exp (-0.28 * std::pow (h - fPeak, 2.0));
                                v += boost / std::sqrt (static_cast<double> (h)) * std::sin (twoPi * ph * h);
                            }
                            v = std::tanh (v * 1.25);
                            break;
                        }

                        case 73: // Bass Clarinet Fog (hollow odd-harmonic dark woodwind)
                            for (int h = 1; h <= 15; ++h)
                            {
                                const double oddW = (h % 2 == 1) ? 1.0 : (0.12 + 0.22 * morph);
                                v += (oddW / std::pow (static_cast<double> (h), 1.15 - 0.30 * morph))
                                   * std::sin (twoPi * ph * h);
                            }
                            break;

                        case 74: // Torn Cello Harmonics (flautando sul ponticello glassiness)
                            v = std::sin (twoPi * ph) * (0.75 - 0.35 * morph)
                              + std::sin (twoPi * ph * 3.0) * 0.45
                              + std::sin (twoPi * ph * 5.0 + morph * 1.6) * (0.30 + 0.35 * morph)
                              + std::sin (twoPi * ph * 9.0) * (0.20 + 0.40 * morph)
                              + std::sin (twoPi * ph * 14.0 + morph * 2.2) * (0.32 * morph);
                            break;

                        case 75: // Glass Violin (crystalline eerie high-bowed timbre)
                        {
                            const double fm = std::sin (twoPi * ph * 4.0) * (0.35 + morph * 1.6);
                            v = std::sin (twoPi * ph + fm * 0.45) * 0.80
                              + std::sin (twoPi * ph * 6.0 + fm * 0.25) * (0.28 + 0.30 * morph);
                            break;
                        }

                        // 76..83: Arcane Liturgies & Occult Organs
                        case 76: // Pipe Organ Cluster (massive dissonant cathedral drawbars)
                            v = std::sin (twoPi * ph) * 0.85
                              + std::sin (twoPi * ph * 2.0) * 0.65
                              + std::sin (twoPi * ph * 3.0) * (0.45 + 0.25 * morph)
                              + std::sin (twoPi * ph * 4.0) * (0.35 + 0.30 * morph)
                              + std::sin (twoPi * ph * 6.0) * (0.25 + 0.35 * morph)
                              + std::sin (twoPi * ph * 8.0) * (0.20 + 0.35 * morph)
                              + std::sin (twoPi * ph * 12.0) * (0.30 * morph);
                            break;

                        case 77: // Necropolis Reed (buzzy gothic regal organ)
                            for (int h = 1; h <= 20; ++h)
                                v += (std::cos (h * 0.7 + morph * 1.8) * 0.45 + 0.55) / std::pow (static_cast<double> (h), 0.78 - 0.22 * morph)
                                   * std::sin (twoPi * ph * h);
                            v = std::tanh (v * 1.35);
                            break;

                        case 78: // Mellotron Ghost Choir (tape-saturated lo-fi vocal cluster)
                        {
                            const double fA = 2.5 + morph * 3.5;
                            const double fB = 7.5 - morph * 2.0;
                            for (int h = 1; h <= 14; ++h)
                            {
                                const double w = std::exp (-0.38 * std::pow (h - fA, 2.0))
                                               + 0.65 * std::exp (-0.35 * std::pow (h - fB, 2.0));
                                v += w * std::sin (twoPi * ph * h + (h % 4) * 0.5);
                            }
                            v = std::tanh (v * (1.1 + morph * 0.9));
                            break;
                        }

                        case 79: // Throat Overtone (Tuvan Khoomei fundamental + whistling harmonic)
                        {
                            const double whistleH = 6.0 + std::floor (morph * 9.0);
                            v = std::sin (twoPi * ph) * 0.75
                              + std::sin (twoPi * ph * 2.0) * 0.40
                              + std::sin (twoPi * ph * 3.0) * 0.25
                              + std::sin (twoPi * ph * whistleH) * (0.45 + 0.40 * morph);
                            v = std::tanh (v * 1.2);
                            break;
                        }

                        case 80: // Plague Bell Swarm (clustering dark bronze tolls)
                            for (int k = 0; k < 6; ++k)
                            {
                                static constexpr double kRatios[6] = { 1.0, 2.0, 5.0, 7.0, 11.0, 15.0 };
                                v += (0.8 / (1.0 + k * 0.45)) * std::sin (twoPi * ph * kRatios[k] + morph * k * 1.4);
                            }
                            break;

                        case 81: // Crypt Chime (icy metallic FM tube)
                        {
                            const double mod = std::sin (twoPi * ph * 7.0) * (0.6 + morph * 2.8);
                            v = std::sin (twoPi * ph * 2.0 + mod) * 0.65 + std::sin (twoPi * ph) * 0.60;
                            break;
                        }

                        case 82: // Obsidian Harmonium (dark pump-organ bellows)
                            for (int h = 1; h <= 14; ++h)
                            {
                                const double bell = std::exp (-static_cast<double> (h) * (0.20 - 0.10 * morph));
                                v += bell * std::sin (twoPi * ph * h + std::sin (h * 2.1) * morph);
                            }
                            v = std::tanh (v * 1.3);
                            break;

                        case 83: // Bone Marimba (hollow wooden skull-bar percussion)
                            v = std::sin (twoPi * ph) * 0.92
                              + std::sin (twoPi * ph * 4.0 + morph * 0.9) * (0.22 + 0.42 * morph)
                              + std::sin (twoPi * ph * 10.0) * (0.18 * morph);
                            break;

                        // 84..91: Cosmic Void, Pulsar & Spectral
                        case 84: // Pulsar Beacon (narrow rotating lighthouse pulse)
                        {
                            const double pw = 0.06 + (1.0 - morph) * 0.28;
                            const double pulse = (ph < pw) ? 1.0 : -0.35;
                            v = pulse * 0.65 + std::sin (twoPi * ph * 3.0) * 0.35;
                            break;
                        }

                        case 85: // Neutron Star Hum (dense crystalline high-gravity drone)
                            v = std::sin (twoPi * ph) * 0.80
                              + std::sin (twoPi * ph * 5.0 + morph * 3.1) * (0.30 + 0.30 * morph)
                              + std::sin (twoPi * ph * 8.0 - morph * 2.2) * (0.25 + 0.30 * morph)
                              + std::sin (twoPi * ph * 16.0) * (0.25 * morph);
                            break;

                        case 86: // Wormhole Shear (phase-warped relativistic fold)
                        {
                            const double warp = ph + 0.22 * morph * std::sin (twoPi * ph * 2.0);
                            v = std::sin (twoPi * warp * (1.0 + morph * 2.0)) * 0.75 + std::sin (twoPi * ph) * 0.45;
                            break;
                        }

                        case 87: // Solar Wind Ion (shimmering high-spectral ionized wash)
                            for (int h = 1; h <= 20; ++h)
                                if (h == 1 || h >= 7)
                                    v += ((h == 1) ? 0.65 : (0.32 * morph / std::sqrt (static_cast<double> (h))))
                                       * std::sin (twoPi * ph * h + h * h * 0.3 + morph * 2.0);
                            break;

                        case 88: // Dark Matter Sine (pure sub with subtle ghost asymmetry)
                            v = std::sin (twoPi * ph) * 0.95
                              + 0.25 * morph * std::sin (twoPi * ph * 2.0 + 1.57)
                              + 0.14 * morph * std::sin (twoPi * ph * 3.0 + morph * 3.0);
                            v = std::tanh (v * (1.0 + 0.6 * morph));
                            break;

                        case 89: // Nebula Formant (wide ethereal cosmic vowel sweep)
                        {
                            const double center = 3.0 + morph * 8.0;
                            for (int h = 1; h <= 18; ++h)
                                v += std::exp (-0.18 * std::pow (h - center, 2.0)) * std::sin (twoPi * ph * h + morph * 1.1);
                            break;
                        }

                        case 90: // Event Horizon Fold (asymmetrical gravity wavefolder)
                        {
                            const double x = (std::sin (twoPi * ph) + 0.4 * std::cos (twoPi * ph * 2.0)) * (1.2 + morph * 5.0);
                            v = std::sin (x) * 0.75 + std::tanh (x * 0.35) * 0.35;
                            break;
                        }

                        case 91: // Void Telemetry (alien quantized stepped carrier)
                        {
                            const double carrier = std::sin (twoPi * ph) * 0.65 + std::sin (twoPi * ph * 6.0 + morph * 4.0) * 0.45;
                            const double q = 3.0 + (1.0 - morph) * 10.0;
                            v = std::round (carrier * q) / q;
                            break;
                        }

                        // 92..99: Industrial, Biomechanical & Corrupted
                        case 92: // Rust Grinder (harsh metallic saw-FM teeth)
                        {
                            const double mod = std::sin (twoPi * ph * 5.0) * (1.0 + morph * 4.2);
                            v = std::tanh ((2.0 * ph - 1.0) * 0.8 + std::sin (twoPi * ph * 2.0 + mod) * 0.75);
                            break;
                        }

                        case 93: // Hydraulic Piston (heavy low mechanical thump + hiss harmonics)
                            v = std::tanh (std::sin (twoPi * ph) * (2.5 + morph * 4.0)) * 0.8
                              + std::sin (twoPi * ph * 9.0 + morph * 2.0) * (0.25 * morph)
                              + std::sin (twoPi * ph * 14.0) * (0.20 * morph);
                            break;

                        case 94: // Bio-Tube Pulse (organic wet pulsing formant)
                        {
                            const double env = std::pow (0.5 - 0.5 * std::cos (twoPi * ph), 1.0 + morph * 4.0);
                            v = env * std::sin (twoPi * ph * (2.0 + std::floor (morph * 6.0))) * 1.4 - 0.2;
                            break;
                        }

                        case 95: // Cathode Ray Hum (buzzing CRT flyback transformer)
                            for (int h = 1; h <= 16; ++h)
                                v += ((h % 2 == 0) ? 0.85 : 0.45) / std::pow (static_cast<double> (h), 0.70 - 0.20 * morph)
                                   * std::sin (twoPi * ph * h);
                            v = std::tanh (v * 1.4);
                            break;

                        case 96: // Tape Mangler (chewed magnetic tape saturation & azimuth drop)
                        {
                            const double chew = std::sin (twoPi * ph) + 0.55 * std::sin (twoPi * ph * 3.0 + morph * 2.2);
                            const double drop = 1.0 - 0.45 * morph * std::pow (std::sin (twoPi * ph * 2.0), 4.0);
                            v = std::tanh (chew * (1.6 + morph * 2.5)) * drop;
                            break;
                        }

                        case 97: // Broken Transistor (asymmetrical hard-clipped fuzz)
                        {
                            const double raw = std::sin (twoPi * ph) * (1.8 + morph * 5.0)
                                             + std::sin (twoPi * ph * 3.0) * (0.6 + morph * 1.2);
                            v = (raw > 0.0) ? std::tanh (raw) : std::max (-0.65, raw * 0.45);
                            break;
                        }

                        case 98: // Nuclear Klaxon (blaring dystopian warning horn)
                            for (int h = 1; h <= 14; ++h)
                                if (h == 1 || h == 2 || h == 4 || h == 5 || h == 7 || h == 9 || h == 11)
                                    v += (0.95 / std::pow (static_cast<double> (h), 0.55 - 0.15 * morph))
                                       * std::sin (twoPi * ph * h + morph * 1.4);
                            v = std::tanh (v * (1.5 + morph * 1.5));
                            break;

                        case 99: // Chaos Monolith (deterministic fractal noise-FM wall)
                        {
                            uint32_t s = static_cast<uint32_t> (i * 2654435761u ^ (f * 374761393u + 1013904223u));
                            const double grit = (static_cast<double> ((s >> 9) & 0x7FFFu) / 16384.0 - 1.0) * (0.28 + 0.50 * morph);
                            const double fold = std::sin (std::sin (twoPi * ph) * (2.0 + morph * 5.0));
                            v = std::tanh (fold * 0.85 + grit);
                            break;
                        }

                        default:
                            v = std::sin (twoPi * ph);
                            break;
                    }

                    fr[static_cast<size_t> (i)] = static_cast<float> (v);
                }

                normalizeFrame (fr);
            }
        }
    }
};

//==============================================================================
// 10 Procedural Horror Noise & Foley Texture Generators (Stereo)
//==============================================================================
class HorrorNoiseGenerator
{
public:
    void prepare (double newSampleRate, uint32_t seedOffset = 0) noexcept
    {
        sampleRate = (newSampleRate > 1000.0) ? newSampleRate : 44100.0;
        rng = 0x9E3779B9u ^ (seedOffset * 2654435761u);
        reset();
    }

    void reset() noexcept
    {
        b0L = b1L = b2L = b0R = b1R = b2R = 0.0f;
        bp1L = bp2L = bp1R = bp2R = 0.0f;
        humPhase = 0.0;
        windLfo = 0.0;
        dripPhase = 0.0;
        dripFreq = 900.0;
        dripEnv = 0.0f;
        dripPan = 0.5f;
        thunderEnv = 0.0f;
        heartPhase = 0.0;
        radioPhase = 0.0;
        metalIdx = 0;
        metalBuf.fill (0.0f);
    }

    void process (int mode, float morph01, float& outL, float& outR) noexcept
    {
        const float wL = nextWhite();
        const float wR = nextWhite();

        b0L = 0.99765f * b0L + wL * 0.0990460f;
        b1L = 0.96300f * b1L + wL * 0.2965164f;
        b2L = 0.57000f * b2L + wL * 1.0526913f;
        const float pinkL = (b0L + b1L + b2L + wL * 0.1848f) * 0.18f;

        b0R = 0.99765f * b0R + wR * 0.0990460f;
        b1R = 0.96300f * b1R + wR * 0.2965164f;
        b2R = 0.57000f * b2R + wR * 1.0526913f;
        const float pinkR = (b0R + b1R + b2R + wR * 0.1848f) * 0.18f;

        windLfo = std::fmod (windLfo + (0.08 + morph01 * 0.25) / sampleRate, 1.0);
        const float sway = static_cast<float> (0.5 + 0.5 * std::sin (windLfo * juce::MathConstants<double>::twoPi));

        switch (juce::jlimit (0, kNumNoiseModes - 1, mode))
        {
            case 0: // Abyssal Wind
            {
                const float f = 0.015f + (0.02f + 0.14f * morph01) * (0.4f + 0.6f * sway);
                const float q = 0.16f;
                bp1L += f * (pinkL - bp2L - q * bp1L);
                bp2L += f * bp1L;
                bp1R += f * 1.07f * (pinkR - bp2R - q * bp1R);
                bp2R += f * 1.07f * bp1R;
                outL = std::tanh (bp1L * 2.8f + pinkL * 0.35f);
                outR = std::tanh (bp1R * 2.8f + pinkR * 0.35f);
                break;
            }

            case 1: // Geiger & Static
            {
                const float prob = 0.0004f + morph01 * 0.0045f;
                float clickL = 0.0f, clickR = 0.0f;
                if (nextUniform01() < prob)
                {
                    const float amp = 0.5f + 0.5f * nextUniform01();
                    const float pan = nextUniform01();
                    clickL = amp * (1.0f - pan * 0.7f);
                    clickR = amp * (0.3f + pan * 0.7f);
                }
                bp1L = bp1L * 0.88f + clickL;
                bp1R = bp1R * 0.88f + clickR;
                outL = std::tanh (pinkL * 0.42f + bp1L * 1.3f);
                outR = std::tanh (pinkR * 0.42f + bp1R * 1.3f);
                break;
            }

            case 2: // Mains Hum & Electrical Arc
            {
                const double humHz = 50.0 + morph01 * 10.0;
                humPhase = std::fmod (humPhase + humHz / sampleRate, 1.0);
                const float hum = static_cast<float> (std::sin (humPhase * juce::MathConstants<double>::twoPi) * 0.45
                                                    + std::sin (humPhase * juce::MathConstants<double>::twoPi * 3.0) * 0.25
                                                    + std::sin (humPhase * juce::MathConstants<double>::twoPi * 5.0) * 0.12);
                const float arc = (nextUniform01() < (0.002f + morph01 * 0.015f)) ? (wL * 0.85f) : 0.0f;
                bp1L = bp1L * 0.82f + arc;
                outL = std::tanh (hum + bp1L + pinkL * 0.25f);
                outR = std::tanh (hum * 0.96f - bp1L * 0.8f + pinkR * 0.25f);
                break;
            }

            case 3: // Broken Vinyl / Tape
            {
                const float dustL = (nextUniform01() < (0.0008f + morph01 * 0.003f)) ? (wL * 0.75f) : 0.0f;
                const float dustR = (nextUniform01() < (0.0008f + morph01 * 0.003f)) ? (wR * 0.75f) : 0.0f;
                outL = std::tanh (pinkL * 0.55f + dustL);
                outR = std::tanh (pinkR * 0.55f + dustR);
                break;
            }

            case 4: // Ghost Whispers
            {
                const float fA = 0.06f + 0.18f * sway;
                const float fB = 0.11f + 0.22f * (1.0f - sway);
                const float q  = 0.11f;
                bp1L += fA * (wL * 0.28f - bp2L - q * bp1L);
                bp2L += fA * bp1L;
                bp1R += fB * (wR * 0.28f - bp2R - q * bp1R);
                bp2R += fB * bp1R;
                outL = std::tanh (bp1L * 2.2f + pinkL * 0.18f);
                outR = std::tanh (bp1R * 2.2f + pinkR * 0.18f);
                break;
            }

            case 5: // Scraped Metal
            {
                const int delayLen = juce::jlimit (18, static_cast<int> (metalBuf.size()) - 2,
                                                   static_cast<int> (32.0f + (1.0f - morph01) * 190.0f + sway * 18.0f));
                const int readIdx = (metalIdx - delayLen + static_cast<int> (metalBuf.size())) % static_cast<int> (metalBuf.size());
                const float delayed = metalBuf[static_cast<size_t> (readIdx)];
                const float nextVal = std::tanh (pinkL * 0.35f + delayed * 0.91f);
                metalBuf[static_cast<size_t> (metalIdx)] = nextVal;
                metalIdx = (metalIdx + 1) % static_cast<int> (metalBuf.size());
                outL = nextVal * 0.85f;
                outR = (delayed * 0.80f + pinkR * 0.20f);
                break;
            }

            case 6: // Cave Water Drips (chirping hollow cave droplets in stereo!)
            {
                if (dripEnv < 0.005f && nextUniform01() < (0.00004f + morph01 * 0.00022f))
                {
                    dripEnv  = 0.65f + 0.35f * nextUniform01();
                    dripFreq = 550.0 + nextUniform01() * 1100.0;
                    dripPan  = nextUniform01();
                    dripPhase = 0.0;
                }
                dripFreq *= (1.0 + 4.5 / sampleRate); // Rising water droplet chirp!
                dripPhase = std::fmod (dripPhase + dripFreq / sampleRate, 1.0);
                const float drop = static_cast<float> (std::sin (dripPhase * juce::MathConstants<double>::twoPi)) * dripEnv;
                dripEnv *= std::exp (-38.0f / static_cast<float> (sampleRate));

                outL = pinkL * 0.18f + drop * (1.0f - dripPan * 0.8f);
                outR = pinkR * 0.18f + drop * (0.2f + dripPan * 0.8f);
                break;
            }

            case 7: // Distant Sub-Thunder Rumble
            {
                if (nextUniform01() < (0.000015f + morph01 * 0.00005f))
                    thunderEnv = 0.8f + 0.4f * nextUniform01();
                thunderEnv *= std::exp (-0.55f / static_cast<float> (sampleRate));

                // Deep 2-pole sub lowpass on noise
                const float f = 0.012f + 0.018f * thunderEnv;
                bp1L = bp1L + f * (pinkL * (1.2f + thunderEnv * 3.5f) - bp1L);
                bp2L = bp2L + f * (bp1L - bp2L);
                bp1R = bp1R + f * (pinkR * (1.2f + thunderEnv * 3.5f) - bp1R);
                bp2R = bp2R + f * (bp1R - bp2R);
                outL = std::tanh (bp2L * 2.4f);
                outR = std::tanh (bp2R * 2.4f);
                break;
            }

            case 8: // Numbers Station / Shortwave Radio Drift
            {
                const double tuneHz = 320.0 + morph01 * 1400.0 + std::sin (windLfo * 18.0) * 180.0;
                radioPhase = std::fmod (radioPhase + tuneHz / sampleRate, 1.0);
                const float carrier = static_cast<float> (std::sin (radioPhase * juce::MathConstants<double>::twoPi));
                const float pulse   = (std::sin (windLfo * 42.0) > 0.25) ? 0.45f : 0.12f;
                const float f = 0.08f + 0.15f * morph01;
                bp1L += f * (wL * 0.3f - bp2L - 0.18f * bp1L);
                bp2L += f * bp1L;
                outL = std::tanh (bp1L * 1.4f + carrier * pulse * (0.5f + 0.5f * sway));
                outR = std::tanh (bp1L * 1.2f - carrier * pulse * 0.45f + pinkR * 0.28f);
                break;
            }

            case 9: // Organic Heartbeat Throb (lub-dub subterranean pulse)
            {
                const double bpmHz = 0.65 + morph01 * 0.95; // 39..96 BPM slow eerie pulse
                heartPhase = std::fmod (heartPhase + bpmHz / sampleRate, 1.0);
                double throb = 0.0;
                if (heartPhase < 0.12)
                    throb = std::sin (heartPhase / 0.12 * juce::MathConstants<double>::pi) * std::sin (heartPhase * 280.0);
                else if (heartPhase > 0.18 && heartPhase < 0.28)
                    throb = 0.72 * std::sin ((heartPhase - 0.18) / 0.10 * juce::MathConstants<double>::pi) * std::sin ((heartPhase - 0.18) * 240.0);
                outL = std::tanh (static_cast<float> (throb) * 1.35f + pinkL * 0.22f);
                outR = std::tanh (static_cast<float> (throb) * 1.35f + pinkR * 0.22f);
                break;
            }

            default:
                outL = pinkL;
                outR = pinkR;
                break;
        }
    }

private:
    float nextUniform01() noexcept
    {
        rng = rng * 1664525u + 1013904223u;
        return static_cast<float> ((rng >> 8) & 0xFFFFu) / 65535.0f;
    }

    float nextWhite() noexcept { return nextUniform01() * 2.0f - 1.0f; }

    double sampleRate = 44100.0;
    uint32_t rng = 1234567u;
    float b0L = 0.0f, b1L = 0.0f, b2L = 0.0f;
    float b0R = 0.0f, b1R = 0.0f, b2R = 0.0f;
    float bp1L = 0.0f, bp2L = 0.0f, bp1R = 0.0f, bp2R = 0.0f;
    double humPhase = 0.0, windLfo = 0.0;
    double dripPhase = 0.0, dripFreq = 900.0;
    float dripEnv = 0.0f, dripPan = 0.5f;
    float thunderEnv = 0.0f;
    double heartPhase = 0.0, radioPhase = 0.0;
    std::array<float, 256> metalBuf {};
    int metalIdx = 0;
};

} // namespace Noctilith
