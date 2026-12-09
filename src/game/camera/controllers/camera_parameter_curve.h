#pragma once

#include "core/original.h"
#include "game/math/calculation.h"
#include <cstddef>

namespace nfs::camera {
#if defined(__i386__)
#define NFS_CAMERA_CURVE_ENTRY __attribute__((naked, noipa))
#else
#define NFS_CAMERA_CURVE_ENTRY
struct CameraParameterCurve;
struct CameraParameterCurveTable {
    math::Calculation (*evaluate)(CameraParameterCurve*, const volatile float&);
};
#endif

// Transport the constructor's words without converting NaNs or pointer bits.
struct __attribute__((may_alias)) CameraCurveArguments {
    volatile unsigned inputLow;
    volatile unsigned inputHigh;
    volatile unsigned outputLow;
    volatile unsigned outputHigh;
};
struct __attribute__((may_alias)) CameraParameterRange {
    volatile unsigned lowBits;
    volatile unsigned highBits;
};
struct __attribute__((may_alias)) CameraParameterCurve {
#if defined(__i386__)
    volatile unsigned table;
#else
    const CameraParameterCurveTable* volatile table;
#endif
    CameraParameterRange input;

    CameraParameterCurve* Initialize(const CameraCurveArguments& incoming);
    void Destroy();
    // Rounds the remapped parameter into its actual incoming float cell and
    // tail-transfers that same packet to the selected curve's evaluation slot.
    static math::Calculation NFS_THISCALL NFS_CAMERA_CURVE_ENTRY
        EvaluateMappedFraction(CameraParameterCurve*, float fraction);
#if defined(__x86_64__)
    math::Calculation EvaluateMappedArgument(volatile float& fraction);
#endif
};
struct __attribute__((may_alias)) SineCameraParameterCurve {
    CameraParameterCurve base;
    CameraParameterRange output;

    SineCameraParameterCurve* Initialize(const CameraCurveArguments& incoming);
    void Destroy();
#if defined(__i386__)
    SineCameraParameterCurve* Delete(const volatile unsigned& actualFlags);
#endif
    static math::Calculation NFS_THISCALL NFS_CAMERA_CURVE_ENTRY
        Evaluate(SineCameraParameterCurve*, float radians);
};
struct __attribute__((may_alias)) LinearCameraParameterCurve {
    CameraParameterCurve base;
    CameraParameterRange output;

    LinearCameraParameterCurve* Initialize(const CameraCurveArguments& incoming);
    void Destroy();
#if defined(__i386__)
    LinearCameraParameterCurve* Delete(const volatile unsigned& actualFlags);
#endif
    static math::Calculation NFS_THISCALL NFS_CAMERA_CURVE_ENTRY
        Evaluate(LinearCameraParameterCurve*, float fraction);
};
static_assert(sizeof(CameraCurveArguments) == 0x10);
static_assert(offsetof(CameraCurveArguments, outputLow) == 8);
static_assert(sizeof(CameraParameterRange) == 8);
#if defined(__i386__)
static_assert(offsetof(CameraParameterCurve, input) == 4);
static_assert(sizeof(CameraParameterCurve) == 0xc);
static_assert(offsetof(SineCameraParameterCurve, output) == 0xc);
static_assert(offsetof(LinearCameraParameterCurve, output) == 0xc);
static_assert(sizeof(SineCameraParameterCurve) == 0x14);
static_assert(sizeof(LinearCameraParameterCurve) == 0x14);
#endif
#undef NFS_CAMERA_CURVE_ENTRY

}  // namespace nfs::camera
