#pragma once

#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {
// EA_Trax.fng/Chyron_IG.fng share table8A1600 and preallocated storage91CF2C.
struct __attribute__((may_alias)) TraxChyronScreen {
    BaseScreen base;
    unsigned refreshStamp;

    TraxChyronScreen* __attribute__((force_align_arg_pointer)) Initialize(void* setup);
    static TraxChyronScreen* __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) ConstructCurrent(void* setup);

    // Both packages reuse held storage; this vtable slot only runs teardown.
    static TraxChyronScreen* NFS_THISCALL Retire(TraxChyronScreen*, unsigned)
        __attribute__((noipa, force_align_arg_pointer));

private:
    static TraxChyronScreen* __attribute__((noipa, force_align_arg_pointer))
        ConstructCurrentBorrowed(void* const volatile* setup);
};
static_assert(offsetof(TraxChyronScreen, base) == 0);
static_assert(offsetof(TraxChyronScreen, refreshStamp) == 0x2c);
}  // namespace nfs::frontend
