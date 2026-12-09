#pragma once

#include <cstddef>

namespace nfs::audio {

// Speech::RoadblockFlow, as its methods read it. Offsets are from the
// bodies at 0x00700B50; the size is not known (no constructor read).
struct Speech_RoadblockFlow {
    unsigned char pad_0[0x14];
    unsigned field_14;
    unsigned char pad_18[0xc];
    unsigned field_24;
};
static_assert(offsetof(Speech_RoadblockFlow, field_14) == 0x14);
static_assert(offsetof(Speech_RoadblockFlow, field_24) == 0x24);

}  // namespace nfs::audio
