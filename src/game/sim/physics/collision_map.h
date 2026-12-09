#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::sim {

// Native collision storage has three pairs of words; body orders 0..63
// belong to the rigid registry and 64..159 to the simple registry.
struct __attribute__((may_alias)) CollisionMap {
    volatile unsigned words[6];

    bool HasContacts() const;
    int Contains(unsigned order) const;
    static void* BodyAt(unsigned order);

    static unsigned NFS_THISCALL HasContactsEntry(const void*);
    static int NFS_THISCALL ContainsEntry(const void*, unsigned order);
    static void* NFS_THISCALL BodyAtEntry(const void*, unsigned order);
};
static_assert(sizeof(CollisionMap) == 0x18);
static_assert(offsetof(CollisionMap, words) == 0);

}  // namespace nfs::sim
