#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::game {

// The heap readings recorded when entering or leaving a loading stage.
struct FlowMemorySnapshot {
    volatile unsigned freeBytes;
    volatile unsigned largestBlock;
    volatile unsigned allocationNumber;

    static FlowMemorySnapshot& Current();
};
static_assert(sizeof(FlowMemorySnapshot) == 0x0c);
static_assert(offsetof(FlowMemorySnapshot, freeBytes) == 0);
static_assert(offsetof(FlowMemorySnapshot, largestBlock) == 4);
static_assert(offsetof(FlowMemorySnapshot, allocationNumber) == 8);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern FlowMemorySnapshot flowMemorySnapshot __asm__("flowMemorySnapshot");
#endif

[[gnu::always_inline]] inline FlowMemorySnapshot& FlowMemorySnapshot::Current() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return flowMemorySnapshot;
#else
    return *reinterpret_cast<FlowMemorySnapshot*>(NFS_DATA(0x00925890u));
#endif
}

}  // namespace nfs::game
