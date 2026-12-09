#pragma once

#include <cstddef>

namespace nfs::frontend {

// FERenderObject, as its methods read it. Offsets are from the bodies at
// 0x00582660, 0x00584800, 0x00591460, 0x00591A00; the size is not known (no
// constructor read).
struct FERenderObject {
    unsigned char pad_0[0xc];
    unsigned field_c;
    unsigned field_10;
    unsigned char pad_14[0x4];
    void* field_18;
    void* field_1c;
    unsigned char pad_20[0x20];
    float field_40;
    float field_44;
    float field_48;
    float field_4c;
};

static_assert(offsetof(FERenderObject, field_c) == 0xc);
static_assert(offsetof(FERenderObject, field_10) == 0x10);
static_assert(offsetof(FERenderObject, field_18) == 0x18);
static_assert(offsetof(FERenderObject, field_1c) == 0x1c);
static_assert(offsetof(FERenderObject, field_40) == 0x40);
static_assert(offsetof(FERenderObject, field_44) == 0x44);
static_assert(offsetof(FERenderObject, field_48) == 0x48);
static_assert(offsetof(FERenderObject, field_4c) == 0x4c);

}  // namespace nfs::frontend
