#pragma once

#include "game/containers/ordered_tree.h"

namespace nfs::containers {

using OrderedTreeRangeErase = void** NFS_THISCALL(
    void* tree, void** result, void* first, void* last);

// Erase owns the value/node policy. Disposal also releases its remaining
// sentinel; ClearWith instead resets and retains that sentinel.
void DestroyOrderedTreeStorage(OrderedTreeStorage* tree,
                               OrderedTreeRangeErase* erase,
                               unsigned sentinelBytes);

}  // namespace nfs::containers
