#pragma once

#include <cstddef>

namespace nfs::frontend {

// NumOpponents, as its methods read it. Offsets are from the bodies at
// 0x007ABFD0, 0x007AC080; `this` is the object itself in each. The size is
// not known.
// Further fields are from the bodies at 0x007ABFB0.
struct NumOpponents {
    unsigned field_0;
    unsigned char pad_4[0x26];
    unsigned char field_2a;
    unsigned char pad_2b[0x1];
    void* field_2c;
    void* field_30;
};
static_assert(offsetof(NumOpponents, field_0) == 0x0);
static_assert(offsetof(NumOpponents, field_2a) == 0x2a);
static_assert(offsetof(NumOpponents, field_2c) == 0x2c);
static_assert(offsetof(NumOpponents, field_30) == 0x30);

}  // namespace nfs::frontend
