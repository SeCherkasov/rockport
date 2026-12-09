#pragma once

#include <cstddef>

namespace nfs::world {

// ParameterMapLayer, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The size is not known here.
struct ParameterMapLayer {
    unsigned char pad_0[0xc];
    unsigned field_c;
    unsigned field_10;
};
static_assert(offsetof(ParameterMapLayer, field_c) == 0xc);
static_assert(offsetof(ParameterMapLayer, field_10) == 0x10);

}  // namespace nfs::world
