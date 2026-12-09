#pragma once

#include <cstddef>

namespace nfs::math {

// HeliSheetCoordinate, as its methods read it. Offsets are from the bodies at
// 0x00754290; the size is not known (no constructor read). A field is declared
// only where every body reads it as one type; the rest stay At<>.
struct HeliSheetCoordinate {
    float field_0;
    unsigned char field_4;
    unsigned char pad_5[0x1b];
    float field_20;
    float field_24;
    float field_28;
    unsigned char pad_2c[0x4];
    float field_30;
    float field_34;
    float field_38;
};
static_assert(offsetof(HeliSheetCoordinate, field_0) == 0x0);
static_assert(offsetof(HeliSheetCoordinate, field_4) == 0x4);
static_assert(offsetof(HeliSheetCoordinate, field_20) == 0x20);
static_assert(offsetof(HeliSheetCoordinate, field_24) == 0x24);
static_assert(offsetof(HeliSheetCoordinate, field_28) == 0x28);
static_assert(offsetof(HeliSheetCoordinate, field_30) == 0x30);
static_assert(offsetof(HeliSheetCoordinate, field_34) == 0x34);
static_assert(offsetof(HeliSheetCoordinate, field_38) == 0x38);

}  // namespace nfs::math
