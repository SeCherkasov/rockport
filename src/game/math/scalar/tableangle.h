#pragma once

#include "game/math/calculation.h"

namespace nfs::math {

namespace angle_tables {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const unsigned short kArcTangentSamples[260];
#endif

inline const unsigned short* ArcTangentSamples() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return kArcTangentSamples;
#else
    return reinterpret_cast<const unsigned short*>(0x008ecb70u);
#endif
}
}  // namespace angle_tables

int TableAngle(float first, float second);
Calculation TableAngleScrubbed(float first, float second);

// One DWORD per IEEE float; return the table angle in degrees at x87 width.
Calculation TableAngleDegreesFromWords(unsigned firstBits, unsigned secondBits);

}  // namespace nfs::math
