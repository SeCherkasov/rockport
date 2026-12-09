#pragma once

namespace nfs::memory {
// Relocates one loaded car allocation through the shared evacuation arena.
class CarAllocationRelocation {
public:
    static void* Relocate(void* block);
};
}  // namespace nfs::memory
