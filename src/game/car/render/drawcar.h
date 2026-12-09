#pragma once

#include <cstddef>

namespace nfs::car {

// DrawCar, as its methods read it. The destructor 0x006BBAE0 sets the
// tables at +0x00, +0x08, +0x4C, +0x54 and +0x60; a method reached through
// the table at +N is entered with `this` at +N. The size is not known here.
// Offsets written with two types stay At<> in the bodies and are not
// fields here.
struct DrawCar {
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x21];
    unsigned char field_2d;
    unsigned char pad_2e[0x6];
    void* field_34;
    unsigned char pad_38[0x10];
    void* field_48;
    unsigned field_4c;
    unsigned char pad_50[0x4];
    unsigned field_54;
    unsigned char pad_58[0x8];
    unsigned field_60;
    unsigned char pad_64[0x28];
    void* field_8c;
    void* field_90;
    void* field_94;
    void* field_98;
    void* field_9c;
    void* field_a0;
    unsigned char field_a4;
    unsigned char pad_a5[0x3];
    void* field_a8;
    unsigned field_ac;
    union { unsigned char field_b0; unsigned char inView; };
    unsigned char pad_b1[0x3];
    union { unsigned field_b4; float distanceToView; };
    unsigned char field_b8;
};

static_assert(offsetof(DrawCar, field_0) == 0x0);
static_assert(offsetof(DrawCar, field_8) == 0x8);
static_assert(offsetof(DrawCar, field_2d) == 0x2d);
static_assert(offsetof(DrawCar, field_34) == 0x34);
static_assert(offsetof(DrawCar, field_48) == 0x48);
static_assert(offsetof(DrawCar, field_4c) == 0x4c);
static_assert(offsetof(DrawCar, field_54) == 0x54);
static_assert(offsetof(DrawCar, field_60) == 0x60);
static_assert(offsetof(DrawCar, field_8c) == 0x8c);
static_assert(offsetof(DrawCar, field_90) == 0x90);
static_assert(offsetof(DrawCar, field_94) == 0x94);
static_assert(offsetof(DrawCar, field_98) == 0x98);
static_assert(offsetof(DrawCar, field_9c) == 0x9c);
static_assert(offsetof(DrawCar, field_a0) == 0xa0);
static_assert(offsetof(DrawCar, field_a4) == 0xa4);
static_assert(offsetof(DrawCar, field_a8) == 0xa8);
static_assert(offsetof(DrawCar, field_ac) == 0xac);
static_assert(offsetof(DrawCar, field_b0) == 0xb0);
static_assert(offsetof(DrawCar, field_b4) == 0xb4);
static_assert(offsetof(DrawCar, field_b8) == 0xb8);

}  // namespace nfs::car
