#pragma once

#include <cstddef>

namespace nfs::car {

// PerfLevel, as its methods read it. Offsets are from the bodies at
// 0x006794B0; the size is not known (no constructor read). A field is declared
// only where every body reads it as one type; the rest stay At<>.
struct PerfLevel {
    unsigned char pad_0[0x28];
    unsigned char field_28;
};
static_assert(offsetof(PerfLevel, field_28) == 0x28);

}  // namespace nfs::car
