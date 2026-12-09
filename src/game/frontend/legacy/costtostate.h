#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::frontend {

// CostToState, as its methods read it. Offsets are from the bodies at
// 0x005668F0, 0x0059D1D0; the size is not known (no constructor read). A field
// is declared only where every body reads it as one type; the rest stay At<>.
// The fields at +0x0, +0x18, +0x1C, +0x20, +0x24, +0x28, +0x30, +0x34,
// +0x40 are from the body at 0x0059D0C0.
struct CostToState {
    unsigned field_0;
    unsigned char pad_4[0xc];
    void* field_10;
    unsigned char pad_14[0x4];
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned char field_28;
    unsigned char pad_29[0x7];
    unsigned field_30;
    void* field_34;
    unsigned char field_38;
    unsigned char pad_39[0x3];
    int field_3c;
    unsigned char field_40;
    unsigned char pad_41[0x3];
    int field_44;
    void* field_48;
    void* field_4c;

    static void NFS_THISCALL Update(CostToState* counter, void* unread);

private:
    void SelectPresentation(const char* state);
};
static_assert(offsetof(CostToState, field_0) == 0x0);
static_assert(offsetof(CostToState, field_10) == 0x10);
static_assert(offsetof(CostToState, field_18) == 0x18);
static_assert(offsetof(CostToState, field_1c) == 0x1c);
static_assert(offsetof(CostToState, field_20) == 0x20);
static_assert(offsetof(CostToState, field_24) == 0x24);
static_assert(offsetof(CostToState, field_28) == 0x28);
static_assert(offsetof(CostToState, field_30) == 0x30);
static_assert(offsetof(CostToState, field_34) == 0x34);
static_assert(offsetof(CostToState, field_38) == 0x38);
static_assert(offsetof(CostToState, field_3c) == 0x3c);
static_assert(offsetof(CostToState, field_40) == 0x40);
static_assert(offsetof(CostToState, field_44) == 0x44);
static_assert(offsetof(CostToState, field_48) == 0x48);
static_assert(offsetof(CostToState, field_4c) == 0x4c);

}  // namespace nfs::frontend
