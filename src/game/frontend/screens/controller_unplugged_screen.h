#pragma once

#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {
// ControllerUnplugged.fng registry, ctor5493A0 installs table89B220.
// Observed layout/storage prefix within the factory allocation bound;
// unnamed fields keep native offsets. sizeof asserts this layout, not completeness.
struct __attribute__((may_alias)) ControllerUnpluggedScreen {
    BaseScreen base;
    int field_2c;

    static ControllerUnpluggedScreen* __attribute__((force_align_arg_pointer, noipa,
        optimize("no-optimize-sibling-calls"))) Create(void* setup);
    static ControllerUnpluggedScreen* __attribute__((force_align_arg_pointer, noipa))
        CreateBorrowed(void* const volatile& setup);
    static ControllerUnpluggedScreen* NFS_THISCALL Construct(ControllerUnpluggedScreen* self, void* setup)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    unsigned __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Destroy();
    ControllerUnpluggedScreen* __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Delete(const unsigned& flags);
    static unsigned NFS_THISCALL DestroyStorage(ControllerUnpluggedScreen* self)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static ControllerUnpluggedScreen* NFS_THISCALL DeleteStorage(ControllerUnpluggedScreen* self, unsigned flags)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
};
static_assert(offsetof(ControllerUnpluggedScreen, base) == 0);
static_assert(offsetof(ControllerUnpluggedScreen, field_2c) == 0x2c);
static_assert(sizeof(ControllerUnpluggedScreen) == 0x30);
}  // namespace nfs::frontend
