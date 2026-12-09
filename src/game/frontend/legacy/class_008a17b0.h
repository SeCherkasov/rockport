#pragma once

#include <cstddef>

namespace nfs::frontend {

// Class_008A17B0: the object whose table at +0 is 0x008A17B0; 0x0056AA70 is
// one of its slots. Offsets are from the bodies at 0x0056AA70. The size is
// not known (no allocation read). A field is declared only where every body
// reads it as one type; the rest stay At<>.
struct Class_008A17B0 {
    unsigned char pad_0[0x10];
    void* field_10;
    unsigned char pad_14[0x18];
    void* field_2c;
};
static_assert(offsetof(Class_008A17B0, field_10) == 0x10);
static_assert(offsetof(Class_008A17B0, field_2c) == 0x2c);

}  // namespace nfs::frontend
