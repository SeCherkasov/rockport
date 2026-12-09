#pragma once

#include "platform/native_frame_unwind.h"

namespace nfs::world::detail {

// The native frame dispatcher reads the complete FuncInfo, even when there
// are only cleanup actions. Keep the map pointer and the four zero words
// explicit, without requiring the map to precede the descriptor in memory.
struct NavigationCleanupMetadata {
    platform::NativeCleanupPlan unwind;
    unsigned tryBlockCount = 0;
    const void* tryBlocks = nullptr;
    unsigned ipMapCount = 0;
    const void* ipMap = nullptr;
};
static_assert(offsetof(NavigationCleanupMetadata, unwind) == 0x00);
static_assert(offsetof(NavigationCleanupMetadata, tryBlockCount) == 0x0c);
static_assert(offsetof(NavigationCleanupMetadata, tryBlocks) == 0x10);
static_assert(offsetof(NavigationCleanupMetadata, ipMapCount) == 0x14);
static_assert(offsetof(NavigationCleanupMetadata, ipMap) == 0x18);
static_assert(sizeof(NavigationCleanupMetadata) == 0x1c);

}  // namespace nfs::world::detail
