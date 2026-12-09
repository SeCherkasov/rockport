#pragma once

#include <cstddef>

namespace nfs::anim {

// The class whose vtable is at 0x00895A38 (constructor 0x00499900). Offsets
// are from the bodies at 0x004A5EC0 and 0x004A63C0; the size is not known
// here.
struct Class_00895A38 {
    unsigned char pad_0[0x18];
    void* field_18;
    void* field_1c;
    float field_20;
    float field_24;
    unsigned char pad_28[0x48];
    float field_70;
    float field_74;
    float field_78;
    unsigned char field_7c;
    unsigned char field_7d;
};

static_assert(offsetof(Class_00895A38, field_18) == 0x18);
static_assert(offsetof(Class_00895A38, field_1c) == 0x1c);
static_assert(offsetof(Class_00895A38, field_20) == 0x20);
static_assert(offsetof(Class_00895A38, field_24) == 0x24);
static_assert(offsetof(Class_00895A38, field_70) == 0x70);
static_assert(offsetof(Class_00895A38, field_74) == 0x74);
static_assert(offsetof(Class_00895A38, field_78) == 0x78);
static_assert(offsetof(Class_00895A38, field_7c) == 0x7c);
static_assert(offsetof(Class_00895A38, field_7d) == 0x7d);

}  // namespace nfs::anim
