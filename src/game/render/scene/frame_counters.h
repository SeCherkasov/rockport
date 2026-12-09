#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::render {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern std::uint32_t secondDisplayCounterSnapshot __asm__("secondDisplayCounterSnapshot");
#endif

[[gnu::always_inline]] inline std::uint32_t& SecondDisplayCounterSnapshot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return secondDisplayCounterSnapshot;
#else
    return *reinterpret_cast<std::uint32_t*>(0x00915110u);
#endif
}

// One per-frame record. The reset includes the xenon argument snapshot and
// saves the old indexed-batch count into the freshly cleared record.
struct FrameCounters {
    static FrameCounters& Current() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return current_;
#else
        return *reinterpret_cast<FrameCounters*>(0x00987af8u);
#endif
    }

    static unsigned ResetForFrame();
    static int AverageTrianglesPerBatch();
    static int AverageBatchesPerSample();

    std::uint32_t sampleCount;
    std::uint32_t reserved_04;
    std::uint32_t indexedBatches;
    std::uint32_t immediateBatches;
    std::uint32_t vertexBufferChanges;
    std::uint32_t indexBufferChanges;
    std::uint32_t indexedTriangles;
    std::uint32_t transformRequests;
    std::uint32_t transformChanges;
    std::uint32_t viewChanges;
    std::uint32_t defaultTransformRequests;
    std::uint32_t effectPassStarts;
    std::uint32_t extraCount;
    std::uint32_t previousIndexedBatches;
    std::uint32_t bindingCacheMisses;
    std::uint32_t xenonArguments[8];

private:
    static FrameCounters current_;
};

static_assert(offsetof(FrameCounters, indexedBatches) == 0x08);
static_assert(offsetof(FrameCounters, previousIndexedBatches) == 0x34);
static_assert(offsetof(FrameCounters, xenonArguments) == 0x3c);
static_assert(sizeof(FrameCounters) == 0x5c);

}  // namespace nfs::render
