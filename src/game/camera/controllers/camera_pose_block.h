#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::camera {

// The pose track stores one four-component row and ten padded XYZ rows.
// The fourth word of each XYZ row belongs to the track and is not blended.
struct CameraPoseBlock {
    struct VectorRow {
        float xyz[3];
        unsigned retainedWord;
    };
    float primaryRow[4];
    VectorRow vectors[10];

    float* BlendFrom(const CameraPoseBlock& from, const CameraPoseBlock& onto,
                   const volatile float& amount);

private:
    using ScaledVectors = float[10][3];
    float BlendPrimaryRow(const CameraPoseBlock& from,
                           const CameraPoseBlock& onto,
                           const volatile float& amount);
    static void CaptureScaledVectors(ScaledVectors& scaled,
                                     const CameraPoseBlock& from,
                                     const volatile float& amount);
    float* BlendVectors(const ScaledVectors& scaled,
                      const CameraPoseBlock& onto, float complement);
};
static_assert(sizeof(CameraPoseBlock) == 0xb0);
static_assert(sizeof(CameraPoseBlock::VectorRow) == 16);
static_assert(offsetof(CameraPoseBlock, vectors) == 0x10);

// Native 46AB60 ignores ECX; all four stack words remain in the caller's
// packet. In particular, output writes may replace the amount word.
float* NFS_THISCALL BlendCameraPoseBlock(void*, CameraPoseBlock*,
                                     const CameraPoseBlock*,
                                     const CameraPoseBlock*, float);
} // namespace nfs::camera
