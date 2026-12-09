#pragma once

#include <cstddef>

namespace nfs::camera {

// The class whose vtable is at 0x00894BAC, as its methods read it. The
// constructor 0x004856E0 stores the table at +0 (at 0x00485713). Offsets are
// from the body at 0x00473FD0 (this-flow attribution); the size is not known
// (no allocation site read).
struct Class_00894BAC {
    unsigned char pad_0[0x2c0];
    void* field_2c0;
    unsigned char pad_2c4[0x8];
    void* field_2cc;
    unsigned char pad_2d0[0x8];
    void* field_2d8;
    unsigned char pad_2dc[0x4];
    void* field_2e0;
};
static_assert(offsetof(Class_00894BAC, field_2c0) == 0x2c0);
static_assert(offsetof(Class_00894BAC, field_2cc) == 0x2cc);
static_assert(offsetof(Class_00894BAC, field_2d8) == 0x2d8);
static_assert(offsetof(Class_00894BAC, field_2e0) == 0x2e0);

}  // namespace nfs::camera
