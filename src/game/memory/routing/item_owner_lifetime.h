#pragma once

#include "game/memory/routing/item_registry.h"
#include "core/preserve.h"

namespace nfs::memory {

// Retirement of the existing registered owner; construction and item routing
// keep their existing contracts. The deleting entry reads its original flags
// cell only after retirement, then optionally releases the owner's storage.
class MemoryItemOwnerLifetime final {
public:
    static void* NFS_THISCALL Destroy(MemoryItemOwner*)
        __attribute__((naked, noinline));
    static MemoryItemOwner* NFS_THISCALL Delete(MemoryItemOwner*, unsigned flags)
        __attribute__((naked, noinline));
    // EDX:EAX carries the native scan's partial-DL state and final next link.
    static unsigned long long Retire(MemoryItemOwner*, unsigned incomingEdx)
        __attribute__((noipa, force_align_arg_pointer));
    static void* NFS_THISCALL UnlinkBase(MemoryItemOwner*)
        __attribute__((naked, noipa));
    static MemoryItemOwner* NFS_THISCALL DeleteBase(MemoryItemOwner*, unsigned flags)
        __attribute__((naked, noipa));
    NFS_TAKES_EBP_CDECL static void UnwindBase() __attribute__((naked, noinline));
};
}  // namespace nfs::memory
