#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::world {

// WGrid, as its methods read it. Offsets are from the bodies at 0x00763690,
// 0x00764340. WGrid_Init allocates 0x24 bytes for the proved constructor.
// A field is declared
// only where every body reads it as one type; the rest stay At<>.
struct WGrid {
    // Global grid teardown; no instance receiver is passed to this entry.
    static void __attribute__((force_align_arg_pointer)) Shutdown();

    static WGrid* NFS_THISCALL __attribute__((force_align_arg_pointer)) Initialize(
        WGrid* self, const unsigned* bounds, int columns, int rows, unsigned sizeBits);
    static void __attribute__((force_align_arg_pointer)) Restart();
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) CollectCellsAroundPoint(
        WGrid* self, const float* point, float radius, void* sink);

    unsigned char pad_0[0x4];
    unsigned field_4;
    unsigned char pad_8[0x4];
    unsigned field_c;
    unsigned field_10;
    float field_14;
    unsigned field_18;
    unsigned field_1c;
    void* field_20;
};
static_assert(offsetof(WGrid, field_4) == 0x4);
static_assert(offsetof(WGrid, field_c) == 0xc);
static_assert(offsetof(WGrid, field_10) == 0x10);
static_assert(offsetof(WGrid, field_14) == 0x14);
static_assert(offsetof(WGrid, field_18) == 0x18);
static_assert(offsetof(WGrid, field_1c) == 0x1c);
static_assert(offsetof(WGrid, field_20) == 0x20);

}  // namespace nfs::world
