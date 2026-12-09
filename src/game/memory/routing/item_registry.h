#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::containers { struct RingLinks; }

namespace nfs::memory {

namespace detail {
extern containers::RingLinks memoryItemRegistrySentinel __asm__("memoryItemRegistrySentinel");
}

// Non-owning prefixes of the registered 0x894264 owners and routed items.
// These sizes describe the fields used here, not either allocation's extent.
struct MemoryItemOwner {
    unsigned vtable;
    unsigned nextLink;
    unsigned previousLink;
    unsigned key;
};
struct RoutedMemoryItem {
    unsigned unk_00;
    unsigned ownerKey;
};
static_assert(offsetof(MemoryItemOwner, nextLink) == 4);
static_assert(offsetof(MemoryItemOwner, previousLink) == 8);
static_assert(offsetof(MemoryItemOwner, key) == 0x0c);
static_assert(offsetof(RoutedMemoryItem, ownerKey) == 4);

// The intrusive registry borrows its owners; registration and destruction
// remain with the existing owner lifecycle.
class MemoryItemRegistry final {
public:
    static MemoryItemOwner* Find(unsigned key) __attribute__((naked, noinline));
    static unsigned NFS_THISCALL Contains(MemoryItemOwner* owner, unsigned key)
        __attribute__((naked, noinline));
    static unsigned NFS_THISCALL Dispatch(MemoryItemOwner* owner, RoutedMemoryItem* item)
        __attribute__((naked, noinline));

    static MemoryItemOwner* FindFromLink(unsigned link, unsigned key)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned MatchReply(unsigned ownerKey, unsigned key)
        __attribute__((noipa, force_align_arg_pointer));
    static MemoryItemOwner* ResolveRecipient(MemoryItemOwner* owner,
        unsigned ownerKey, unsigned itemKey)
        __attribute__((noipa, force_align_arg_pointer));
};
}  // namespace nfs::memory
