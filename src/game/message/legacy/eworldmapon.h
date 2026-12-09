#pragma once

#include <cstddef>

namespace nfs::message {

// EWorldMapOn, as its methods read it. Offsets are from the bodies at
// 0x00625AD0; the size is not known (no constructor read). A field is declared
// only where every body reads it as one type; the rest stay At<>.
struct EWorldMapOn {
    unsigned field_0;
    unsigned field_4;
};
static_assert(offsetof(EWorldMapOn, field_0) == 0x0);
static_assert(offsetof(EWorldMapOn, field_4) == 0x4);

}  // namespace nfs::message
