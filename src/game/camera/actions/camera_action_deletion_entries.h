#pragma once

#include "core/original.h"

namespace nfs::camera {

template <unsigned Offset, auto Delete>
void* NFS_THISCALL DeleteCameraActionFromInterface(void* face, unsigned flags) {
    return Delete(static_cast<char*>(face) - Offset, flags);
}

// These scalar deleters read the incoming flags after destroying the action.
// Keep the original flags cell and return address in place.
template <unsigned Offset, auto Delete>
__attribute__((naked, noipa)) void* NFS_THISCALL DeleteCameraActionWithBorrowedFlags(void*, unsigned) {
    asm volatile("subl %[offset], %%ecx\n\tjmp %P[target]"
        : : [offset] "i"(Offset), [target] "i"(Delete) : "memory");
}

}  // namespace nfs::camera
