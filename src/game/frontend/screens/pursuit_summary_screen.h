#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {

// The class whose vtable is at 0x008A0EE4.
// It is written at +0 by 0x0058D340 (at 0x0058D36B).
// Offsets are from the body at 0x0058D340;
// The existing factory allocates the complete 0x2c-byte base-only screen.
struct PursuitSummaryScreen {
    static PursuitSummaryScreen* Create(void* setup)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static PursuitSummaryScreen* NFS_THISCALL Construct(PursuitSummaryScreen* self, void* setup)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));

    // Destroy publishes this screen's table before the shared base teardown.
    __attribute__((noipa, force_align_arg_pointer)) unsigned Destroy();
    __attribute__((noipa, force_align_arg_pointer))
    PursuitSummaryScreen* Release(const volatile unsigned char& flags);
    static __attribute__((noipa, force_align_arg_pointer,
                          optimize("no-optimize-sibling-calls")))
    unsigned NFS_THISCALL DestroyStorage(PursuitSummaryScreen* self);
    static __attribute__((noipa, force_align_arg_pointer,
                          optimize("no-optimize-sibling-calls")))
    PursuitSummaryScreen* NFS_THISCALL DeleteStorage(PursuitSummaryScreen* self, unsigned flags);

    BaseScreen base;

private:
    struct Creation;
    struct Initialization;
    static PursuitSummaryScreen* CreateBorrowed(void* const volatile* setup)
        __attribute__((noipa, force_align_arg_pointer));
};

static_assert(offsetof(PursuitSummaryScreen, base) == 0);
static_assert(sizeof(BaseScreen) == 0x2c);
static_assert(sizeof(PursuitSummaryScreen) == 0x2c);

}  // namespace nfs::frontend
