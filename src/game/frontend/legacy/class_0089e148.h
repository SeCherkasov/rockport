#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089E148 (0x0053E190 stores it at +0x0).
// Offsets are from the body at 0x0053E190; the size is not known (no
// allocation site read).
struct Class_0089E148 {
    unsigned field_0;
    unsigned char pad_4[0x8];
    void* field_c;
    unsigned char pad_10[0x4];
    unsigned char field_14;
    unsigned char pad_15[0x23];
    unsigned field_38;
    unsigned char field_3c;
};

static_assert(offsetof(Class_0089E148, field_0) == 0x0);
static_assert(offsetof(Class_0089E148, field_c) == 0xc);
static_assert(offsetof(Class_0089E148, field_14) == 0x14);
static_assert(offsetof(Class_0089E148, field_38) == 0x38);
static_assert(offsetof(Class_0089E148, field_3c) == 0x3c);

}  // namespace nfs::frontend
