#pragma once
#if defined(__x86_64__)
#include "game/frontend/widgets/tach_numeric.h"
#else

#include <cstddef>

namespace nfs::frontend {

// DragTachometer, from the start of the object. The constructor at
// 0x005A0EF0 plants the table 0x008A261C at +0x00, 0x008A2630 at +0x30 and
// 0x008A2618 at +0x38. The body at 0x0057D130 stands in the first table and
// is entered with the object; the body at 0x005A1260 stands only in
// 0x008A2630 (slot 3) and is entered with `this` at +0x30. The size is not
// known (no allocation site read).
struct DragTachometer {
    unsigned char pad_0[0x40];
    void* field_40;
    unsigned char pad_44[0xc];
    void* field_50;
    float field_54;
    union { float redlineRpm; unsigned redlineRpmWord; };
    union { float scaleRpm; unsigned scaleRpmWord; };
    int field_60;
    unsigned char field_64;
    unsigned char field_65;
    unsigned char field_66;
    unsigned char pad_67[0x1];
    float field_68;
    float field_6c;
};

static_assert(offsetof(DragTachometer, field_40) == 0x40);
static_assert(offsetof(DragTachometer, field_50) == 0x50);
static_assert(offsetof(DragTachometer, field_54) == 0x54);
static_assert(offsetof(DragTachometer, redlineRpm) == 0x58);
static_assert(offsetof(DragTachometer, scaleRpm) == 0x5c);
static_assert(offsetof(DragTachometer, field_60) == 0x60);
static_assert(offsetof(DragTachometer, field_64) == 0x64);
static_assert(offsetof(DragTachometer, field_65) == 0x65);
static_assert(offsetof(DragTachometer, field_66) == 0x66);
static_assert(offsetof(DragTachometer, field_68) == 0x68);
static_assert(offsetof(DragTachometer, field_6c) == 0x6c);

}  // namespace nfs::frontend

#endif
