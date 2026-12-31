#pragma once

#include <JuceHeader.h>
#include "DarkWavetables.h"
#include <array>
#include <memory>
#include <random>

namespace Noctilith
{

static constexpr int kNumLayers = 4;

struct SampleAsset
{
    juce::AudioBuffer<float> buffer;
    double sampleRate = 44100.0;
    juce::String filePath;
    juce::String displayName;
    std::array<float, 128> previewPeaks {};

    int getNumSamples() const noexcept { return buffer.getNumSamples(); }

    void readInterpolated (double pos, float& outL, float& outR) const noexcept
    {
        const int len = buffer.getNumSamples();
        if (len <= 1)
        {
            outL = outR = 0.0f;
            return;
        }

        double wrapped = std::fmod (pos, static_cast<double> (len));
        if (wrapped < 0.0)
            wrapped += static_cast<double> (len);
        if (! (wrapped < static_cast<double> (len)))
            wrapped = 0.0; // a tiny negative position rounds up to the full length, one past the end

        const int i0 = static_cast<int> (wrapped);
        const int i1 = (i0 + 1) % len;
        const float frac = static_cast<float> (wrapped - static_cast<double> (i0));

        const float* ch0 = buffer.getReadPointer (0);
        const float* ch1 = (buffer.getNumChannels() > 1) ? buffer.getReadPointer (1) : ch0;

        outL = ch0[i0] + frac * (ch0[i1] - ch0[i0]);
        outR = ch1[i0] + frac * (ch1[i1] - ch1[i0]);
    }
};

class SamplePoolManager
{
public:
    SamplePoolManager()
    {
        formatManager.registerBasicFormats();
        loadSavedFolderSetting();
    }

    static juce::File getAppDataDir()
    {
        auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                       .getChildFile ("SonicCrypt")
                       .getChildFile ("Noctilith");
        if (! dir.exists())
            dir.createDirectory();
        return dir;
    }

    void setSampleFolder (const juce::File& folder, bool onlyIfChanged = false)
    {
        if (! folder.isDirectory())
            return;
        if (onlyIfChanged && folder == poolFolder)
            return; // already scanned

        poolFolder = folder;
        rescanFolder();
        saveFolderSetting();
    }

    void clearSampleFolder()
    {
        poolFolder = juce::File();
        poolFiles.clear();
        layerPoolIndex.fill (0);
        saveFolderSetting();
    }

    juce::File getSampleFolder() const { return poolFolder; }

    void rescanFolder()
    {
        poolFiles.clear();
        if (poolFolder.isDirectory())
        {
            poolFiles = poolFolder.findChildFiles (juce::File::findFiles, true, "*.wav;*.aif;*.aiff;*.flac;*.ogg");
            poolFiles.sort();
        }
    }

    int getPoolFileCount() const noexcept { return poolFiles.size(); }
    const juce::Array<juce::File>& getPoolFiles() const noexcept { return poolFiles; }

    bool loadFileToLayer (int layerIdx, const juce::File& file)
    {
        if (layerIdx < 0 || layerIdx >= kNumLayers || ! file.existsAsFile())
            return false;

        std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
        if (reader == nullptr || reader->lengthInSamples <= 0)
            return false;

        return loadReaderToLayer (layerIdx, *reader, file.getFullPathName(), file.getFileNameWithoutExtension());
    }

    bool loadMemoryToLayer (int layerIdx, const juce::MemoryBlock& data,
                            const juce::String& origPath, const juce::String& dispName)
    {
        if (layerIdx < 0 || layerIdx >= kNumLayers || data.getSize() == 0)
            return false;

        auto memIn = std::make_unique<juce::MemoryInputStream> (data, false);
        std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (std::move (memIn)));
        if (reader == nullptr || reader->lengthInSamples <= 0)
            return false;

        return loadReaderToLayer (layerIdx, *reader, origPath, dispName.isNotEmpty() ? dispName : "Embedded Sample");
    }

    bool loadRandomSampleToLayer (int layerIdx)
    {
        if (poolFiles.isEmpty())
            return false;

        std::mt19937 rng (std::random_device{}());
        const int idx = std::uniform_int_distribution<int> (0, poolFiles.size() - 1) (rng);
        layerPoolIndex[static_cast<size_t> (juce::jlimit (0, kNumLayers - 1, layerIdx))] = idx;
        return loadFileToLayer (layerIdx, poolFiles[idx]);
    }

    bool stepSampleInLayer (int layerIdx, int delta)
    {
        if (poolFiles.isEmpty() || layerIdx < 0 || layerIdx >= kNumLayers)
            return false;

        const size_t ul = static_cast<size_t> (layerIdx);
        const int n = poolFiles.size();
        int idx = (layerPoolIndex[ul] + delta) % n;
        if (idx < 0) idx += n;
        layerPoolIndex[ul] = idx;
        return loadFileToLayer (layerIdx, poolFiles[idx]);
    }

    bool randomizeAllSampleLayers (const std::array<bool, kNumLayers>& locked = { false, false, false, false })
    {
        if (poolFiles.isEmpty())
            return false;

        std::mt19937 rng (std::random_device{}());
        bool anyLoaded = false;
        for (int l = 0; l < kNumLayers; ++l)
        {
            if (locked[static_cast<size_t> (l)])
                continue;
            const int idx = std::uniform_int_distribution<int> (0, poolFiles.size() - 1) (rng);
            layerPoolIndex[static_cast<size_t> (l)] = idx;
            if (loadFileToLayer (l, poolFiles[idx]))
                anyLoaded = true;
        }
        return anyLoaded;
    }

    void clearLayerSample (int layerIdx)
    {
        if (layerIdx < 0 || layerIdx >= kNumLayers)
            return;
        setLayerSample (layerIdx, nullptr);
    }

    void releaseRetiredAssets() { retiredSamples.releaseUnused(); }

    std::shared_ptr<const SampleAsset> getLayerSample (int layerIdx) const
    {
        if (layerIdx < 0 || layerIdx >= kNumLayers)
            return {};
        const juce::SpinLock::ScopedLockType sl (lock);
        return layerSamples[static_cast<size_t> (layerIdx)];
    }

    void writePathsToXml (juce::XmlElement& parent) const
    {
        auto* xml = parent.createNewChildElement ("SampleLayers");
        if (poolFolder.isDirectory())
            xml->setAttribute ("poolFolder", poolFolder.getFullPathName());

        for (int l = 0; l < kNumLayers; ++l)
        {
            if (auto s = getLayerSample (l))
            {
                xml->setAttribute ("layer" + juce::String (l), s->filePath);

                // Embed lossless FLAC audio directly so presets & DAW projects are 100% portable across machines!
                juce::MemoryBlock flacData;
                {
                    juce::FlacAudioFormat flac;
                    std::unique_ptr<juce::OutputStream> memOut = std::make_unique<juce::MemoryOutputStream> (flacData, false);
                    const auto opts = juce::AudioFormatWriterOptions()
                                          .withSampleRate (s->sampleRate)
                                          .withNumChannels (s->buffer.getNumChannels())
                                          .withBitsPerSample (16)
                                          .withQualityOptionIndex (5);
                    if (auto writer = flac.createWriterFor (memOut, opts))
                        writer->writeFromAudioSampleBuffer (s->buffer, 0, s->buffer.getNumSamples());
                }

                if (flacData.getSize() > 0)
                {
                    auto* emb = xml->createNewChildElement ("EmbeddedSample");
                    emb->setAttribute ("layer", l);
                    emb->setAttribute ("name", s->displayName);
                    emb->setAttribute ("path", s->filePath);
                    emb->setAttribute ("data", flacData.toBase64Encoding());
                }
            }
        }
    }

    void readPathsFromXml (const juce::XmlElement& parent)
    {
        for (int l = 0; l < kNumLayers; ++l)
            clearLayerSample (l);

        if (const auto* xml = getLastChildByName (parent, "SampleLayers"))
        {
            const auto savedFolder = xml->getStringAttribute ("poolFolder");
            if (savedFolder.isNotEmpty())
            {
                juce::File f (savedFolder);
                if (f.isDirectory())
                    setSampleFolder (f, true); // undo, A/B and presets must not scan the folder again
            }

            std::array<bool, kNumLayers> loadedFromDisk {};
            for (int l = 0; l < kNumLayers; ++l)
            {
                const auto path = xml->getStringAttribute ("layer" + juce::String (l));
                if (path.isNotEmpty())
                {
                    juce::File f (path);
                    if (f.existsAsFile())
                        loadedFromDisk[static_cast<size_t> (l)] = loadFileToLayer (l, f);
                }
            }

            // Fallback to embedded FLAC data when opened on another machine where the local path doesn't exist
            for (const auto* emb : xml->getChildWithTagNameIterator ("EmbeddedSample"))
            {
                const int l = emb->getIntAttribute ("layer", -1);
                if (l >= 0 && l < kNumLayers && ! loadedFromDisk[static_cast<size_t> (l)])
                {
                    juce::MemoryBlock decoded;
                    if (decoded.fromBase64Encoding (emb->getStringAttribute ("data")) && decoded.getSize() > 0)
                    {
                        loadMemoryToLayer (l, decoded,
                                           emb->getStringAttribute ("path"),
                                           emb->getStringAttribute ("name"));
                    }
                }
            }
        }
    }

private:
    bool loadReaderToLayer (int layerIdx, juce::AudioFormatReader& reader,
                            const juce::String& filePath, const juce::String& displayName)
    {
        // Limit single sample length to 45 seconds to keep memory & loading snappy
        const int maxSamples = static_cast<int> (std::min<juce::int64> (reader.lengthInSamples,
                                                 static_cast<juce::int64> (reader.sampleRate * 45.0)));
        if (maxSamples <= 16)
            return false;

        auto asset = std::make_shared<SampleAsset>();
        asset->sampleRate  = (reader.sampleRate > 1000.0) ? reader.sampleRate : 44100.0;
        asset->filePath    = filePath;
        asset->displayName = displayName;

        const int numCh = juce::jlimit (1, 2, static_cast<int> (reader.numChannels));
        asset->buffer.setSize (2, maxSamples);
        asset->buffer.clear();

        if (numCh == 1)
        {
            reader.read (&asset->buffer, 0, maxSamples, 0, true, false);
            asset->buffer.copyFrom (1, 0, asset->buffer, 0, 0, maxSamples);
        }
        else
        {
            reader.read (&asset->buffer, 0, maxSamples, 0, true, true);
        }

        // Auto-normalize sample peak to 0.88 so quiet field recordings & loud synths balance cleanly
        float peak = 0.0f;
        for (int ch = 0; ch < 2; ++ch)
            peak = juce::jmax (peak, asset->buffer.getMagnitude (ch, 0, maxSamples));

        if (peak > 1.0e-5f)
            asset->buffer.applyGain (0.88f / peak);

        // Compute 128-bin preview waveform for crisp GUI display
        const int binSize = juce::jmax (1, maxSamples / 128);
        for (int b = 0; b < 128; ++b)
        {
            const int start = b * binSize;
            const int count = juce::jmin (binSize, maxSamples - start);
            float mag = 0.0f;
            if (count > 0)
                mag = juce::jmax (asset->buffer.getMagnitude (0, start, count),
                                  asset->buffer.getMagnitude (1, start, count));
            asset->previewPeaks[static_cast<size_t> (b)] = juce::jlimit (0.0f, 1.0f, mag);
        }

        setLayerSample (layerIdx, std::move (asset));
        return true;
    }

    void setLayerSample (int layerIdx, std::shared_ptr<const SampleAsset> asset)
    {
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            layerSamples[static_cast<size_t> (layerIdx)].swap (asset);
        }
        retiredSamples.retire (std::move (asset));
    }

    void saveFolderSetting() const
    {
        juce::XmlElement root ("NoctilithSettings");
        root.setAttribute ("samplePoolFolder", poolFolder.getFullPathName());
        root.writeTo (getAppDataDir().getChildFile ("settings.xml"));
    }

    void loadSavedFolderSetting()
    {
        auto file = getAppDataDir().getChildFile ("settings.xml");
        if (auto xml = juce::XmlDocument::parse (file))
        {
            const auto path = xml->getStringAttribute ("samplePoolFolder");
            if (path.isNotEmpty())
            {
                juce::File f (path);
                if (f.isDirectory())
                {
                    poolFolder = f;
                    rescanFolder();
                }
            }
        }
    }

    juce::AudioFormatManager formatManager;
    juce::File poolFolder;
    juce::Array<juce::File> poolFiles;

    mutable juce::SpinLock lock;
    std::array<std::shared_ptr<const SampleAsset>, kNumLayers> layerSamples;
    RetiredAssets<SampleAsset> retiredSamples;
    std::array<int, kNumLayers> layerPoolIndex { 0, 0, 0, 0 };
};

} // namespace Noctilith
