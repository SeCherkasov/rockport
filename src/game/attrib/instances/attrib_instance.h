#pragma once

#include <cstddef>

namespace nfs::attrib {

// Attrib::Instance, as its methods read it. Offsets are from the bodies at
// 0x00452410; the size is not known.
struct Attrib_Instance {
    unsigned char pad_0[0x4];
    void* field_4;
};
static_assert(offsetof(Attrib_Instance, field_4) == 0x4);

}  // namespace nfs::attrib
