#pragma once

#include <cstddef>

namespace nfs::car {

// The class whose vtable is at 0x008AB6E0, as its methods read it. The
// table is tied to the class: it holds 0x006A0370, 0x006A0410, 0x006A0430
// and 0x006A0890 in its slots. The other bodies get `this` passed on from
// those; each link is checked against the original. Offsets are from the
// bodies at 0x00691CB0, 0x006A0360, 0x006A03B0, 0x006A03C0, 0x006A03D0,
// 0x006A03E0, 0x006A0890; the size is not known (no allocation read). The
// words at +0x12C are read with different types and stay At<> in the
// bodies.
struct Class_008AB6E0 {
    unsigned char pad_0[0x30];
    int field_30;
    int field_34;
    float field_38;
    unsigned char pad_3c[0x64];
    float field_a0;
    unsigned char pad_a4[0x14];
    int field_b8;
    unsigned char pad_bc[0x3c];
    void* field_f8;
    unsigned char pad_fc[0x40];
    float field_13c;
    float field_140;
};
static_assert(offsetof(Class_008AB6E0, field_30) == 0x30);
static_assert(offsetof(Class_008AB6E0, field_34) == 0x34);
static_assert(offsetof(Class_008AB6E0, field_38) == 0x38);
static_assert(offsetof(Class_008AB6E0, field_a0) == 0xa0);
static_assert(offsetof(Class_008AB6E0, field_b8) == 0xb8);
static_assert(offsetof(Class_008AB6E0, field_f8) == 0xf8);
static_assert(offsetof(Class_008AB6E0, field_13c) == 0x13c);
static_assert(offsetof(Class_008AB6E0, field_140) == 0x140);

}  // namespace nfs::car
