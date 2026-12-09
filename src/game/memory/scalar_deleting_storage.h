#pragma once

#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/scalar_deleting_entry.h"

namespace nfs::memory {

// The entry address keeps the identity of each vtable callback separate.
template <unsigned EntryAddress, auto Destroy>
__attribute__((naked, noipa))
void* NFS_THISCALL DeleteOwnedStorage(void*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(Destroy, &runtime::Release);
}

}  // namespace nfs::memory
