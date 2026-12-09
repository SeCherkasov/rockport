#pragma once

#include "core/original.h"
#if defined(__i386__)
#include "core/original_data/shared/objects.h"
#endif
#include <cstdint>

namespace nfs::world {

struct RoadLaneOffsetScaleRecord {
    float packedOffsetScale;
    std::uint32_t unknownWord;
};
static_assert(sizeof(RoadLaneOffsetScaleRecord) == 8);

extern RoadLaneOffsetScaleRecord roadLaneOffsetScale __asm__("roadLaneOffsetScale");

inline std::uintptr_t RoadLaneOffsetScaleAddress() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return NFS_AT(data_008EB33C);
#else
    return reinterpret_cast<std::uintptr_t>(&roadLaneOffsetScale.packedOffsetScale);
#endif
}

}  // namespace nfs::world
