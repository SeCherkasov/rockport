#pragma once

#include <cstddef>

namespace nfs::math {

// GinsuSynthData, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The size is not known here.
struct GinsuSynthData {
    unsigned char pad_0[0x2c];
    float field_2c;
    float field_30;
    unsigned char pad_34[0x78];
    int field_ac;
};
static_assert(offsetof(GinsuSynthData, field_2c) == 0x2c);
static_assert(offsetof(GinsuSynthData, field_30) == 0x30);
static_assert(offsetof(GinsuSynthData, field_ac) == 0xac);

}  // namespace nfs::math
