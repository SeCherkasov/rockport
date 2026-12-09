#pragma once

#include "game/containers/linked_list.h"

namespace nfs::car {

class PhysicsBodyRings {
public:
    static containers::RingLinks& Rigid() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return rigid_;
#else
        return *reinterpret_cast<containers::RingLinks*>(0x009382ECu);
#endif
    }
    static containers::RingLinks& Simple() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return simple_;
#else
        return *reinterpret_cast<containers::RingLinks*>(0x00938248u);
#endif
    }

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static containers::RingLinks rigid_;
    static containers::RingLinks simple_;
#endif
};

// View of game-owned storage. The two registries have distinct capacities;
// callers retain their existing counter and lifetime policies.
class PhysicsBodyRegistry {
public:
    static PhysicsBodyRegistry Rigid();
    static PhysicsBodyRegistry Simple();
    int FirstFreeIndex() const;
    void* InterfaceAt(unsigned index) const;
    void Store(unsigned index, void* body) const;

private:
    PhysicsBodyRegistry(void* volatile* slots, unsigned capacity)
        : slots_(slots), capacity_(capacity) {}
    void* volatile* slots_;
    unsigned capacity_;
};

}  // namespace nfs::car
