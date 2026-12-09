#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089ECBC, as its methods read it. The
// constructor 0x00557030 stores the table at +0 (at 0x0055704D). Offsets are
// from the bodies at 0x00557030, 0x005570E0, 0x0055EB40, 0x0055ED30
// (this-flow attribution); the size is not known (no allocation site read).
struct Class_0089ECBC {
    unsigned field_0;
    unsigned char pad_4[0x34];
    int field_38;
    unsigned char pad_3c[0x228];
    unsigned char field_264;
    unsigned char pad_265[0x3];
    unsigned field_268;
    unsigned field_26c;
    unsigned field_270;
    unsigned field_274;
    unsigned char pad_278[0x58];
    int field_2d0;
    unsigned char pad_2d4[0x4];
    unsigned char field_2d8;
    unsigned char pad_2d9[0x13];
    void* field_2ec;
};
static_assert(offsetof(Class_0089ECBC, field_0) == 0x0);
static_assert(offsetof(Class_0089ECBC, field_38) == 0x38);
static_assert(offsetof(Class_0089ECBC, field_264) == 0x264);
static_assert(offsetof(Class_0089ECBC, field_268) == 0x268);
static_assert(offsetof(Class_0089ECBC, field_26c) == 0x26c);
static_assert(offsetof(Class_0089ECBC, field_270) == 0x270);
static_assert(offsetof(Class_0089ECBC, field_274) == 0x274);
static_assert(offsetof(Class_0089ECBC, field_2d0) == 0x2d0);
static_assert(offsetof(Class_0089ECBC, field_2d8) == 0x2d8);
static_assert(offsetof(Class_0089ECBC, field_2ec) == 0x2ec);

}  // namespace nfs::frontend
