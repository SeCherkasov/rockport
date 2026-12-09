#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::ai {

// Borrowed interface installed at object+0x38 by 0x432820 and 0x43DAB0.
// Offsets are relative to that interface; the complete object's extent is unknown.
struct OwnerBindings {
    void RemoveOwner(void* wanted);
    static void NFS_THISCALL RemoveOwnerNative(OwnerBindings* self, void* wanted)
        __attribute__((force_align_arg_pointer));

    unsigned char unk_00[0x1c];
    void** ownersBegin;
    void** ownersEnd;
    unsigned char unk_24[0x14];
    void* heldOwner;
};

static_assert(offsetof(OwnerBindings, ownersBegin) == 0x1c);
static_assert(offsetof(OwnerBindings, ownersEnd) == 0x20);
static_assert(offsetof(OwnerBindings, heldOwner) == 0x38);

}  // namespace nfs::ai
