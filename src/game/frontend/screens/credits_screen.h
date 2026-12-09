#pragma once

#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {
// Credits.fng registry, ctor532E90 installs table89DAEC.
// Observed layout/storage prefix within the factory allocation bound;
// unnamed fields keep native offsets. sizeof asserts this layout, not completeness.
struct __attribute__((may_alias)) CreditsScreen {
    BaseScreen base;
    unsigned char field_2c;
    unsigned char unk_2d[3];
    unsigned field_30;
    unsigned char unk_34[4];
    unsigned field_38;
    unsigned field_3c;
    unsigned field_40;
    unsigned field_44;

    static CreditsScreen* __attribute__((force_align_arg_pointer, noipa,
        optimize("no-optimize-sibling-calls"))) Create(void* setup);
    static CreditsScreen* __attribute__((force_align_arg_pointer, noipa))
        CreateBorrowed(void* const volatile& setup);
    static CreditsScreen* NFS_THISCALL Construct(CreditsScreen* self, void* setup)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Destroy();
    CreditsScreen* __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Delete(const unsigned& flags);
    static void NFS_THISCALL DestroyStorage(CreditsScreen* self)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static CreditsScreen* NFS_THISCALL DeleteStorage(CreditsScreen* self, unsigned flags)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
};
static_assert(offsetof(CreditsScreen, base) == 0);
static_assert(offsetof(CreditsScreen, field_2c) == 0x2c);
static_assert(sizeof(CreditsScreen) == 0x48);
}  // namespace nfs::frontend
