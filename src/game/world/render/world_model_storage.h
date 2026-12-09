#pragma once

#include "game/containers/linked_list.h"

namespace nfs::memory { struct SlotPool; }

namespace nfs::copy {

extern memory::SlotPool* worldModelPool __asm__("worldModelPool");
extern containers::RingLinks worldModelRing __asm__("worldModelRing");

}  // namespace nfs::copy

namespace nfs::world {

inline memory::SlotPool*& WorldModelPool() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<memory::SlotPool**>(0x009B0A2Cu);
#else
    return copy::worldModelPool;
#endif
}

inline containers::RingLinks& WorldModelRing() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<containers::RingLinks*>(0x009B0F90u);
#else
    return copy::worldModelRing;
#endif
}

static_assert(sizeof(memory::SlotPool*) == 4);
static_assert(sizeof(containers::RingLinks) == 8);
static_assert(offsetof(containers::RingLinks, next) == 0);
static_assert(offsetof(containers::RingLinks, previous) == 4);

}  // namespace nfs::world
