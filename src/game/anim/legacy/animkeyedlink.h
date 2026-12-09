#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/stl/lists/listlink.h"

namespace nfs::anim {

// 0x0044E000 stores 0x00893ADC; its first slot, 0x0044F2C0, returns
// the receiver in EAX and removes one unsigned flags word with RET 4.
// 0x0044BF30 forwards that slot with the node as receiver and flags = 1.
using AnimDeletingDestructorFn = void* NFS_THISCALL(void*, unsigned);
struct AnimKeyedLinkVtablePrefix {
    AnimDeletingDestructorFn* destroy;
};
static_assert(sizeof(AnimKeyedLinkVtablePrefix) == 4);

// 0x0044A670/0x0044EB20 read the +4 link and +C key. 0x0044BF30
// reads +4/+8, unlinks in that order and then reads the deleting vtable.
// Each link points at the node's +4 member, including the sentinel.
struct AnimKeyedLinkPrefix {
    const AnimKeyedLinkVtablePrefix* vtable;
    ::nfs::stl::ListLinkPrefix links;
    unsigned key;
};
// 0x0044EEA0 writes payload +8, zero +C and the links at +0/+4.
// Its pool request in 0x0044D510 is 0x10; this is a prefix, not a bound.
struct AnimInstanceEntryPrefix {
    ::nfs::stl::ListLinkPrefix links;
    void* value;
    unsigned field_c;
};
static_assert(offsetof(AnimKeyedLinkPrefix, links) == 4);
static_assert(offsetof(AnimKeyedLinkPrefix, key) == 0xc);
static_assert(offsetof(AnimInstanceEntryPrefix, value) == 8);
static_assert(offsetof(AnimInstanceEntryPrefix, field_c) == 0xc);

// Match the original null test followed by SUB 4, including wraparound.
inline AnimKeyedLinkPrefix* AnimNodeFromLink(void* link) {
    const auto word = reinterpret_cast<::nfs::Address>(link);
    return reinterpret_cast<AnimKeyedLinkPrefix*>(word != 0u ? word - 4u : 0u);
}

}  // namespace nfs::anim
