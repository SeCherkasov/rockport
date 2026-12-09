#pragma once

#include "core/original.h"

namespace nfs::car {

template <unsigned Offset, auto Delete>
void* NFS_THISCALL DeleteFromInterface(void* face, unsigned flags) {
    return Delete(static_cast<char*>(face) - Offset, flags);
}

// The scalar deleter reads its original stack slot after destruction. Change
// only the interface pointer in ECX and leave the return address and flags in
// place so Owner::DeleteEntry can use the caller's frame and pop one argument.
template <class Owner, unsigned Offset>
__attribute__((naked, noipa)) void* NFS_THISCALL DeleteFromBorrowedInterface(void*, unsigned) {
    asm volatile("subl %[offset], %%ecx\n\tjmp %P[target]"
        : : [offset] "i"(Offset), [target] "i"(&Owner::DeleteEntry) : "memory");
}

}  // namespace nfs::car
