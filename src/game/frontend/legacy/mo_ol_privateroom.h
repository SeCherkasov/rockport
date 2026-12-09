#pragma once

#include <cstddef>

namespace nfs::frontend {

// MO_OL_PrivateRoom, as its methods read it. Offsets are from the bodies at
// 0x007AB950, 0x007AB9B0; the size is not known (no constructor read). A field
// is declared only where every body reads it as one type; the rest stay At<>.
struct MO_OL_PrivateRoom {
    unsigned char pad_0[0x2a];
    unsigned char field_2a;
    unsigned char pad_2b[0x1];
    void* field_2c;
    void* field_30;
};
static_assert(offsetof(MO_OL_PrivateRoom, field_2a) == 0x2a);
static_assert(offsetof(MO_OL_PrivateRoom, field_2c) == 0x2c);
static_assert(offsetof(MO_OL_PrivateRoom, field_30) == 0x30);

}  // namespace nfs::frontend
