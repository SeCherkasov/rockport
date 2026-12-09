#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x008B7FA0, as its methods read it. Offsets
// are from the body at 0x007B4580; the size is not known (no constructor
// read).
// Fields at 0x2C, 0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F, 0x50,
// 0x51, 0x54, 0x58 are from the bodies at 0x0056E5B0, 0x007AA4B0,
// 0x007B42B0, 0x007BA1A0.
// 0x0056E5B0 is handed `this+0x44` (call @007bf2c6 in 0x007BF270, which
// stores the table at +0); its offsets are counted back to the start here.
struct Class_008B7FA0 {
    unsigned char pad_0[0x10];
    const char* field_10;
    unsigned char pad_14[0x18];
    void* field_2c;
    unsigned char pad_30[0x4];
    void* field_34;
    unsigned char pad_38[0x8];
    void* field_40;
    unsigned char pad_44[0x4];
    unsigned char field_48;
    unsigned char field_49;
    unsigned char field_4a;
    unsigned char field_4b;
    unsigned char field_4c;
    unsigned char field_4d;
    unsigned char field_4e;
    unsigned char field_4f;
    unsigned char field_50;
    unsigned char field_51;
    unsigned char pad_52[0x2];
    unsigned field_54;
    unsigned field_58;
    int field_5c;
};
static_assert(offsetof(Class_008B7FA0, field_10) == 0x10);
static_assert(offsetof(Class_008B7FA0, field_2c) == 0x2c);
static_assert(offsetof(Class_008B7FA0, field_34) == 0x34);
static_assert(offsetof(Class_008B7FA0, field_40) == 0x40);
static_assert(offsetof(Class_008B7FA0, field_48) == 0x48);
static_assert(offsetof(Class_008B7FA0, field_49) == 0x49);
static_assert(offsetof(Class_008B7FA0, field_4a) == 0x4a);
static_assert(offsetof(Class_008B7FA0, field_4b) == 0x4b);
static_assert(offsetof(Class_008B7FA0, field_4c) == 0x4c);
static_assert(offsetof(Class_008B7FA0, field_4d) == 0x4d);
static_assert(offsetof(Class_008B7FA0, field_4e) == 0x4e);
static_assert(offsetof(Class_008B7FA0, field_4f) == 0x4f);
static_assert(offsetof(Class_008B7FA0, field_50) == 0x50);
static_assert(offsetof(Class_008B7FA0, field_51) == 0x51);
static_assert(offsetof(Class_008B7FA0, field_54) == 0x54);
static_assert(offsetof(Class_008B7FA0, field_58) == 0x58);
static_assert(offsetof(Class_008B7FA0, field_5c) == 0x5c);

}  // namespace nfs::frontend
