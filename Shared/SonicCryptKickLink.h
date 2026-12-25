#pragma once
#include <juce_core/juce_core.h>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <memory>

namespace SonicCrypt
{

/**
 * Lock-free cross-platform 8-channel real-time frequency telemetry bus
 * shared between KickForge (transmitter) and KickForgeDucker (receiver).
 *
 * Uses juce::MemoryMappedFile + C++20 atomic Seq-Lock so it works across
 * separate plugin binaries (VST3/AU/Standalone) on Windows, macOS & Linux
 * with zero heap allocations and zero locks on the audio thread.
 */
struct KickTelemetry
{
    float coreFreqHz   = 55.0f;    // Live instantaneous pitch-sweep frequency (Hz)
    float subFreqHz    = 50.0f;    // Fundamental / root frequency (Hz)
    float punchFreqHz  = 160.0f;   // Punch layer center frequency (Hz)
    float clickFreqHz  = 3200.0f;  // Click/transient center frequency (Hz)
    float coreEnv      = 0.0f;     // 0..1 live sub/body amplitude envelope
    float punchEnv     = 0.0f;     // 0..1 live punch layer envelope
    float clickEnv     = 0.0f;     // 0..1 live click layer envelope
    float totalEnv     = 0.0f;     // 0..1 combined kick loudness envelope
    float kickPeak     = 0.0f;     // 0..1 instantaneous peak level
    float sampleRate   = 48000.0f; // Transmitter sample rate
    uint32_t active    = 0;        // 1 while kick voice is sounding
    uint32_t heartbeat = 0;        // Incremented every audio block by transmitter
    int64_t  wallMs    = 0;        // Milliseconds since epoch for stale detection
};

class KickLinkBus
{
public:
    static constexpr int      kNumChannels = 8;
    static constexpr uint32_t kMagic       = 0x53434B4Cu; // 'SCKL'
    static constexpr uint32_t kVersion     = 1u;

    struct alignas(64) ChannelSlot
    {
        std::atomic<uint32_t> seq { 0 };
        uint32_t reserved0 = 0;
        KickTelemetry data;
    };

    struct SharedMemoryBlock
    {
        std::atomic<uint32_t> magic   { 0 };
        std::atomic<uint32_t> version { 0 };
        uint32_t reserved[14] {};
        ChannelSlot channels[kNumChannels];
    };

    static_assert (std::atomic<uint32_t>::is_always_lock_free,
                   "KickLinkBus requires lock-free 32-bit atomics");

    KickLinkBus()
    {
        attach();
    }

    ~KickLinkBus() = default;

    bool isAttached() const noexcept { return block != nullptr; }

    void attach()
    {
        if (block != nullptr)
            return;

        try
        {
            auto file = getSharedFile();
            const auto requiredSize = static_cast<juce::int64> (sizeof (SharedMemoryBlock));

            if (! file.existsAsFile() || file.getSize() < requiredSize)
            {
                // Safely create/grow file without clobbering existing live contents if another instance raced
                juce::FileOutputStream out (file);
                if (out.openedOk())
                {
                    if (out.getPosition() < requiredSize)
                    {
                        const auto missing = static_cast<size_t> (requiredSize - out.getPosition());
                        juce::HeapBlock<uint8_t> zeros (missing, true);
                        out.write (zeros.getData(), missing);
                        out.flush();
                    }
                }
            }

            if (file.existsAsFile() && file.getSize() >= requiredSize)
            {
                mapping = std::make_unique<juce::MemoryMappedFile> (
                    file, juce::MemoryMappedFile::readWrite, false);

                if (mapping != nullptr && mapping->getData() != nullptr
                    && mapping->getSize() >= static_cast<size_t> (requiredSize))
                {
                    auto* candidate = reinterpret_cast<SharedMemoryBlock*> (mapping->getData());
                    uint32_t expected = 0;
                    if (candidate->magic.compare_exchange_strong (expected, kMagic, std::memory_order_acq_rel))
                    {
                        candidate->version.store (kVersion, std::memory_order_release);
                        for (int i = 0; i < kNumChannels; ++i)
                        {
                            candidate->channels[i].seq.store (0, std::memory_order_release);
                            candidate->channels[i].data = KickTelemetry {};
                        }
                    }
                    else if (expected == kMagic && candidate->version.load (std::memory_order_acquire) == kVersion)
                    {
                        // Existing valid shared memory block
                    }
                    else
                    {
                        // Version mismatch or uninitialized garbage — reinitialize cleanly
                        candidate->version.store (kVersion, std::memory_order_release);
                        for (int i = 0; i < kNumChannels; ++i)
                        {
                            candidate->channels[i].seq.store (0, std::memory_order_release);
                            candidate->channels[i].data = KickTelemetry {};
                        }
                        candidate->magic.store (kMagic, std::memory_order_release);
                    }

                    block = candidate;
                }
            }
        }
        catch (...)
        {
            mapping.reset();
            block = nullptr;
        }
    }

    /** Real-time safe write from KickForge audio thread (channelIdx: 0..7) */
    void publish (int channelIdx, const KickTelemetry& t) noexcept
    {
        if (block == nullptr || channelIdx < 0 || channelIdx >= kNumChannels)
            return;

        auto& slot = block->channels[channelIdx];
        const uint32_t prev = slot.seq.load (std::memory_order_relaxed);
        const uint32_t writingSeq = (prev & 1u) ? (prev + 2u) : (prev + 1u); // odd = write in progress
        slot.seq.store (writingSeq, std::memory_order_release);
        std::atomic_thread_fence (std::memory_order_acq_rel);

        KickTelemetry stamped = t;
        stamped.heartbeat = ++localHeartbeat;
        stamped.wallMs    = nowMs();
        slot.data = stamped;

        std::atomic_thread_fence (std::memory_order_release);
        slot.seq.store (writingSeq + 1u, std::memory_order_release); // even = stable
    }

    /** Real-time safe lock-free read from KickForgeDucker audio thread (channelIdx: 0..7) */
    bool read (int channelIdx, KickTelemetry& out, bool& isLiveTransmitter) const noexcept
    {
        isLiveTransmitter = false;
        if (block == nullptr || channelIdx < 0 || channelIdx >= kNumChannels)
            return false;

        const auto& slot = block->channels[channelIdx];
        for (int attempt = 0; attempt < 4; ++attempt)
        {
            const uint32_t s1 = slot.seq.load (std::memory_order_acquire);
            if (s1 & 1u)
                continue; // writer mid-update

            std::atomic_thread_fence (std::memory_order_acquire);
            const KickTelemetry copy = slot.data;
            std::atomic_thread_fence (std::memory_order_acquire);

            const uint32_t s2 = slot.seq.load (std::memory_order_acquire);
            if (s1 == s2)
            {
                const int64_t ageMs = nowMs() - copy.wallMs;
                isLiveTransmitter = (copy.wallMs > 0 && ageMs >= -200 && ageMs < 600);
                if (isLiveTransmitter)
                {
                    out = copy;
                    return true;
                }
                return false;
            }
        }
        return false;
    }

    /** Clear a channel slot (e.g., on releaseResources or channel change) */
    void clearChannel (int channelIdx) noexcept
    {
        if (block == nullptr || channelIdx < 0 || channelIdx >= kNumChannels)
            return;

        auto& slot = block->channels[channelIdx];
        const uint32_t prev = slot.seq.load (std::memory_order_relaxed);
        const uint32_t writingSeq = (prev & 1u) ? (prev + 2u) : (prev + 1u);
        slot.seq.store (writingSeq, std::memory_order_release);
        slot.data = KickTelemetry {};
        slot.seq.store (writingSeq + 1u, std::memory_order_release);
    }

    static juce::File getSharedFile()
    {
       #if JUCE_MAC
        // On macOS JUCE's temp directory contains the name of the plugin binary,
        // so KickForge and KickForge Ducker would each open their own file
        auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                       .getChildFile ("Caches").getChildFile ("SonicCrypt");
        dir.createDirectory();
        return dir.getChildFile ("SonicCrypt_KickLink_v1.shm");
       #else
        return juce::File::getSpecialLocation (juce::File::tempDirectory)
            .getChildFile ("SonicCrypt_KickLink_v1.shm");
       #endif
    }

    static int64_t nowMs() noexcept
    {
        return std::chrono::duration_cast<std::chrono::milliseconds> (
                   std::chrono::system_clock::now().time_since_epoch())
            .count();
    }

private:
    std::unique_ptr<juce::MemoryMappedFile> mapping;
    SharedMemoryBlock* block = nullptr;
    uint32_t localHeartbeat  = 0;
};

} // namespace SonicCrypt
