#pragma once

#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include <cstddef>

namespace nfs::frontend {
// Factory allocation0x30; only the shared prefix and cleared word are proved.
struct __attribute__((may_alias)) DiscErrorPC {
    BaseScreen base;
    unsigned unk_2c;

    static DiscErrorPC* __attribute__((naked, noipa)) Create(void* setup);
    static DiscErrorPC* NFS_THISCALL __attribute__((naked, noipa))
        Construct(DiscErrorPC* self, void* setup);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        Destroy(DiscErrorPC* self);
    static DiscErrorPC* NFS_THISCALL __attribute__((naked, noipa))
        Delete(DiscErrorPC* self, unsigned flags);
private:
    struct Construction;
    static DiscErrorPC* __attribute__((noipa, force_align_arg_pointer))
        CreateBorrowed(void* const volatile& setup);
    static DiscErrorPC* __attribute__((noipa, force_align_arg_pointer))
        ConstructFromCell(DiscErrorPC* self, volatile unsigned& setup);
    static DiscErrorPC* __attribute__((noipa, force_align_arg_pointer))
        DeleteFromFlags(DiscErrorPC* self, const volatile unsigned char& flags);
    void RequestMarketingTexture(volatile unsigned& key);
    void HideMarketingBlurb();
};
static_assert(offsetof(DiscErrorPC, base) == 0);
static_assert(offsetof(DiscErrorPC, unk_2c) == 0x2c);
static_assert(sizeof(DiscErrorPC) == 0x30);
}  // namespace nfs::frontend
