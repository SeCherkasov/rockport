#pragma once

#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089C9A4 (constructor 0x005219B0). Offsets
// are from the bodies at 0x00521A60, 0x00574480, 0x005744E0, 0x00574C80,
// 0x00574CD0, 0x00574D20, 0x00574D50, 0x00574D80, 0x00574DE0, 0x00589200; a
// word read under two types there stays At<>. The size is not known (no
// allocation site read).
struct Class_0089C9A4 {
    unsigned char pad_0[0x2c];
    void* field_2c;
    void* field_30;
};
static_assert(offsetof(Class_0089C9A4, field_2c) == 0x2c);
static_assert(offsetof(Class_0089C9A4, field_30) == 0x30);

}  // namespace nfs::frontend
