#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::anim {

// Proven prefix of the object published through vtable895BB0. This is not
// an allocation-size claim. The packed clip and cached-time roles are from
// Sample4A7590; its incoming publication remains the existing table slot6.
struct RotationClipSampler {
    unsigned char unknown00[0x0c];
    void* rotationClip;
    unsigned short cachedKey;
    unsigned char scaleTime;
    unsigned char timeScale;

    // ECX self, three original argument cells, RET0Ch. The physical answer
    // retains the last native EAX high24 and replaces only AL with one.
    static unsigned NFS_THISCALL Sample(void* self, float time,
                                        void* output, void* mask);
    static unsigned Run(volatile unsigned* frame, unsigned self,
                         unsigned initialScalingByte);
private:
    class Walk;
};
static_assert(offsetof(RotationClipSampler, rotationClip) == 0x0c);
static_assert(offsetof(RotationClipSampler, cachedKey) == 0x10);
static_assert(offsetof(RotationClipSampler, scaleTime) == 0x12);
static_assert(offsetof(RotationClipSampler, timeScale) == 0x13);

}  // namespace nfs::anim
