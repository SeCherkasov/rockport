#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::camera {
struct __attribute__((may_alias)) CameraCurveTransformArguments {
    void* volatile output;
    volatile float parameter;
};

// Prefix of each TrackCameraChannel. The matrix at +10 maps cubic weights;
// the separately published matrix at +0 maps that intermediate into output.
struct __attribute__((may_alias)) CameraCurveTransform {
    void* volatile controlMatrix;
    unsigned char unk04[0x0c];
    volatile unsigned basis[16];

    CameraCurveTransform* InitializeBasis();
    void Evaluate(CameraCurveTransformArguments& incoming);

private:
    static void BuildComplementWeights(const volatile float& parameter,
                                       float* weights);
};
#if defined(__i386__)
static_assert(sizeof(CameraCurveTransform) == 0x50);
static_assert(offsetof(CameraCurveTransform, basis) == 0x10);
static_assert(sizeof(CameraCurveTransformArguments) == 8);
#endif

CameraCurveTransform* NFS_THISCALL InitializeCameraCurveTransform(CameraCurveTransform*);
__attribute__((noipa)) void NFS_THISCALL EvaluateCameraCurveTransform(
    CameraCurveTransform*, void* output, float parameter);
} // namespace nfs::camera
