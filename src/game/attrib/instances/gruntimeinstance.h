#pragma once

#include <cstddef>

namespace nfs::attrib {

// GRuntimeInstance, as its methods read it. Offsets are from the bodies at
// 0x005E2850; the size is not known (no constructor read). A field is declared
// only where every body reads it as one type; the rest stay At<>.
struct GRuntimeInstance {
    unsigned char pad_0[0x1a];
    unsigned short field_1a;
};
static_assert(offsetof(GRuntimeInstance, field_1a) == 0x1a);

}  // namespace nfs::attrib
