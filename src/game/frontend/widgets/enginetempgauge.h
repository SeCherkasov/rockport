#pragma once

#include <cstddef>

namespace nfs::frontend {

// EngineTempGauge, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The size is not known here.
// The constructor 0x0059E620 stores its vtable at +0x0.
struct EngineTempGauge {
    unsigned char pad_0[0x38];
    float field_38;
    unsigned char field_3c;
    unsigned char pad_3d[0x3];
    void* field_40;
    void* field_44;
};
static_assert(offsetof(EngineTempGauge, field_38) == 0x38);
static_assert(offsetof(EngineTempGauge, field_3c) == 0x3c);
static_assert(offsetof(EngineTempGauge, field_40) == 0x40);
static_assert(offsetof(EngineTempGauge, field_44) == 0x44);

}  // namespace nfs::frontend
