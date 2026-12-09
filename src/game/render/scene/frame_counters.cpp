#include "game/render/scene/frame_counters.h"

#include <bit>

#include "core/fill.h"
#include "core/hook.h"

namespace nfs::render {

constinit FrameCounters FrameCounters::current_{};

// 0x006C6E90: save the indexed count, clear 23 DWORDs, then store the saved
// count in the cleared record. The native entry returns with EAX still zero.
unsigned FrameCounters::ResetForFrame() {
    auto& counters = Current();
    const auto indexedBatches = counters.indexedBatches;
    ::nfs::ZeroWordsBlock(&counters, sizeof(FrameCounters) / sizeof(std::uint32_t));
    counters.previousIndexedBatches = indexedBatches;
    return 0;
}

// 0x006C6EE0: the counters wrap as DWORDs but IDIV interprets them as signed.
int FrameCounters::AverageTrianglesPerBatch() {
    const auto& counters = Current();
    const auto batches = std::bit_cast<std::int32_t>(counters.indexedBatches);
    return batches > 0 ? std::bit_cast<std::int32_t>(counters.indexedTriangles) / batches : 0;
}

// 0x006C6F00: only a positive sample count is a valid divisor.
int FrameCounters::AverageBatchesPerSample() {
    const auto& counters = Current();
    const auto samples = std::bit_cast<std::int32_t>(counters.sampleCount);
    return samples > 0 ? std::bit_cast<std::int32_t>(counters.indexedBatches) / samples : 0;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c6e90, nfs::render::FrameCounters::ResetForFrame);
NFS_DIAGNOSTIC_CODE(0x006c6e90, nfs::render::FrameCounters::ResetForFrame);
NFS_BIND_CODE(0x006c6ee0, nfs::render::FrameCounters::AverageTrianglesPerBatch);
NFS_DIAGNOSTIC_CODE(0x006c6ee0, nfs::render::FrameCounters::AverageTrianglesPerBatch);
NFS_BIND_CODE(0x006c6f00, nfs::render::FrameCounters::AverageBatchesPerSample);
NFS_DIAGNOSTIC_CODE(0x006c6f00, nfs::render::FrameCounters::AverageBatchesPerSample);
