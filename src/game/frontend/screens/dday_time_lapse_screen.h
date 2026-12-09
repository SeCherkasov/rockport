#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {

// Table0x8A17B0; fields read/written by the whole constructor58E820.
// The factory allocates0x34 bytes; no unobserved base layout is inferred.
struct DdayTimeLapseScreen {
    static DdayTimeLapseScreen* Create(void* setup)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static DdayTimeLapseScreen* NFS_THISCALL Construct(DdayTimeLapseScreen* self, void* setup)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));

    // Destroy publishes this screen's table before the shared base teardown.
    __attribute__((noipa, force_align_arg_pointer)) unsigned Destroy();
    __attribute__((noipa, force_align_arg_pointer))
    DdayTimeLapseScreen* Release(const volatile unsigned char& flags);
    static __attribute__((noipa, force_align_arg_pointer,
                          optimize("no-optimize-sibling-calls")))
    unsigned NFS_THISCALL DestroyStorage(DdayTimeLapseScreen* self);
    static __attribute__((noipa, force_align_arg_pointer,
                          optimize("no-optimize-sibling-calls")))
    DdayTimeLapseScreen* NFS_THISCALL DeleteStorage(DdayTimeLapseScreen* self, unsigned flags);

    BaseScreen base;
    void* field_2c;
    int field_30;

private:
    struct Creation;
    struct Initialization;
    static DdayTimeLapseScreen* CreateBorrowed(void* const volatile* setup)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(offsetof(DdayTimeLapseScreen, base) == 0);
static_assert(sizeof(BaseScreen) == 0x2c);
static_assert(sizeof(DdayTimeLapseScreen) == 0x34);
static_assert(offsetof(DdayTimeLapseScreen, field_2c) == 0x2c);
static_assert(offsetof(DdayTimeLapseScreen, field_30) == 0x30);

}  // namespace nfs::frontend
