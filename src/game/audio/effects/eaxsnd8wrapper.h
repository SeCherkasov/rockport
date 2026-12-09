#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {

// Observed EAXSND8Wrapper prefix used by initialization. The constructor also
// writes raw vtable/pointer words; no complete allocation layout is asserted.
struct EAXSND8Wrapper {
    // Semantic deletion borrows the flags cell through the destructor call.
    static EAXSND8Wrapper* Delete(EAXSND8Wrapper* self, const volatile unsigned& flags)
        __attribute__((force_align_arg_pointer, noipa));
    static void ReleaseOwned(EAXSND8Wrapper* self) __attribute__((noipa));
    static EAXSND8Wrapper* NFS_THISCALL DeleteNative(EAXSND8Wrapper* self, unsigned flags)
        __attribute__((force_align_arg_pointer, noipa,
                       optimize("no-optimize-sibling-calls")));

    // Borrow existing storage; neither operation changes its allocation.
    static void* NFS_THISCALL Construct(void* storage);
    static void NFS_THISCALL Destroy(void* self)
        __attribute__((force_align_arg_pointer));

    static unsigned char NFS_THISCALL Initialize(void* self)
        __attribute__((force_align_arg_pointer));

    unsigned char pad_0[0x4];
    unsigned field_4;
    unsigned char pad_8[0x4];
    unsigned field_c;
    unsigned char pad_10[0x4];
    int field_14;
    int field_18;
};
static_assert(offsetof(EAXSND8Wrapper, field_4) == 0x4);
static_assert(offsetof(EAXSND8Wrapper, field_c) == 0xc);
static_assert(offsetof(EAXSND8Wrapper, field_14) == 0x14);
static_assert(offsetof(EAXSND8Wrapper, field_18) == 0x18);

}  // namespace nfs::audio
