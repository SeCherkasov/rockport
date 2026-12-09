#pragma once

#include "core/original.h"

namespace nfs::input {

// Borrows the element span; the caller retains the count header and storage.
struct InputArrayView {
    using VoidDestructor = void NFS_THISCALL(void*);
    using IntDestructor = int NFS_THISCALL(void*);

    unsigned char* elements;
    unsigned stride;
    int count;

    void DestroyElements(VoidDestructor* destroy) const;
    void DestroyElements(IntDestructor* destroy) const;

    // 7F1BF7: stdcall4, reverse element cleanup, no storage release.
    static void NFS_STDCALL __attribute__((force_align_arg_pointer))
        DestroyNative(unsigned char* elements, unsigned stride, int count,
                      VoidDestructor* destroy);
};

} // namespace nfs::input
