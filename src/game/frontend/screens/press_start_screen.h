#pragma once

#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {
// PressStart.fng registry, ctor7AE580 installs table8B72CC.
// Observed layout/storage prefix within the factory allocation bound;
// unnamed fields keep native offsets. sizeof asserts this layout, not completeness.
struct __attribute__((may_alias)) PressStartScreen {
    BaseScreen base;
    unsigned field_2c;
    unsigned field_30;

    static PressStartScreen* __attribute__((force_align_arg_pointer, noipa,
        optimize("no-optimize-sibling-calls"))) Create(void* setup);
    static PressStartScreen* __attribute__((force_align_arg_pointer, noipa))
        CreateBorrowed(void* const volatile& setup);
    static PressStartScreen* NFS_THISCALL Construct(PressStartScreen* self, void* setup)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    unsigned __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Destroy();
    PressStartScreen* __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Delete(const unsigned& flags);
    static unsigned NFS_THISCALL DestroyStorage(PressStartScreen* self)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static PressStartScreen* NFS_THISCALL DeleteStorage(PressStartScreen* self, unsigned flags)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
};
static_assert(offsetof(PressStartScreen, base) == 0);
static_assert(offsetof(PressStartScreen, field_2c) == 0x2c);
static_assert(sizeof(PressStartScreen) == 0x34);
}  // namespace nfs::frontend
