#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089C814, as its methods read it.
// 0x005213C0 is in its slots. Offsets are from the bodies at 0x005213C0;
// the size is not known (no allocation read).
struct Class_0089C814 {
    unsigned char pad_0[0x2c];
    void* field_2c;
    void* field_30;
};
static_assert(offsetof(Class_0089C814, field_2c) == 0x2c);
static_assert(offsetof(Class_0089C814, field_30) == 0x30);

}  // namespace nfs::frontend
