#pragma once

namespace nfs::math {

// 0x008f5928 mask and the 0x0091dd50/54 fixed-point scale pair.
// PublishUnitShift updates all three before packed rotation is consumed.
struct PackedRotationState {
    unsigned mask;
    float packScale;
    float unpackScale;
};

#if defined(__x86_64__)
inline PackedRotationState packedRotationState{~0u, 0.0f, 0.0f};
#endif

void PublishUnitShift(unsigned shift);

} // namespace nfs::math
