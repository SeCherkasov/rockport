#pragma once

#include "game/sim/registered_interface.h"

namespace nfs::sim {
// The activity interface participates in both the owner's registry and the ID index.
struct __attribute__((may_alias)) ActivityInterface {
    RegisteredInterface link;
    unsigned volatile identifier;

    static ActivityInterface* Initialize(void* storage, void* registry);
    void Destroy();
    bool Retire();
    static void NFS_THISCALL ReleaseStorage(void* storage);
};
static_assert(sizeof(ActivityInterface) == 12);
static_assert(offsetof(ActivityInterface, identifier) == 8);
}  // namespace nfs::sim
