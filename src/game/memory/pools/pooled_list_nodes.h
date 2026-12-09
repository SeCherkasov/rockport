#pragma once

namespace nfs::memory {

// Shared twelve-byte storage for the game's intrusive value-list nodes.
class PooledListNodes final {
public:
    static void Initialize(unsigned count);
    static void RequestClose();
    static void* Allocate();
    static void Release(void* node);
};

} // namespace nfs::memory
