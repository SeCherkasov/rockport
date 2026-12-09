#pragma once

#include "core/original.h"

namespace nfs::copy::raw {
extern unsigned char data_009053D0[] __asm__("data_009053D0");
}

namespace nfs::copy::at {
inline constexpr unsigned data_009053D0 = 0x009053D0u;
}

namespace nfs::car {

struct __attribute__((may_alias)) RoadNoiseShape {
    volatile float frequency;
    volatile float depth;
    volatile float rampStart;
    volatile float rampEnd;
};
static_assert(sizeof(RoadNoiseShape) == 0x10);

inline const RoadNoiseShape* FixedRoadNoiseShape() {
    return reinterpret_cast<const RoadNoiseShape*>(NFS_AT(data_009053D0));
}

}  // namespace nfs::car
