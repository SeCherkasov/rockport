#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::camera {

// One native 0x2c motion record. Words that are only copied stay raw; the
// existing StepCurve provider owns the polynomial and its numeric state.
using CameraMotionWord = unsigned __attribute__((may_alias));
using CameraMotionTag = unsigned short __attribute__((may_alias));
struct __attribute__((may_alias)) CameraMotionCurve {
    volatile unsigned currentValueWord;
    volatile unsigned currentSlopeWord;
    volatile unsigned targetValueWord;
    volatile unsigned targetSlopeWord;
    volatile unsigned unknown10[4];
    volatile unsigned unknown20;
    volatile unsigned valueWord;
    volatile unsigned short phase;
    volatile unsigned short tag;

    CameraMotionCurve* Initialize(const volatile CameraMotionTag& actualTag,
                                  const volatile unsigned& actualValue);
    void Rewind();
    void PublishCurrentValue(const volatile CameraMotionWord& actualValue);
    void PublishTargetValue(const volatile CameraMotionWord& actualValue);

    // Separate head/tail publication phases are used by the three native
    // initializers; their tag and value stores occur at different boundaries.
    __attribute__((always_inline)) inline void ClearHead() {
        currentValueWord = 0;
        currentSlopeWord = 0;
        targetValueWord = 0;
        targetSlopeWord = 0;
        unknown20 = 0;
        phase = 0;
    }
    __attribute__((always_inline)) inline void ClearCoefficients() {
        unknown10[0] = 0;
        unknown10[1] = 0;
        unknown10[2] = 0;
        unknown10[3] = 0;
    }
};
static_assert(sizeof(CameraMotionCurve) == 0x2c);
static_assert(offsetof(CameraMotionCurve, targetValueWord) == 8);
static_assert(offsetof(CameraMotionCurve, unknown20) == 0x20);
static_assert(offsetof(CameraMotionCurve, valueWord) == 0x24);
static_assert(offsetof(CameraMotionCurve, phase) == 0x28);
static_assert(offsetof(CameraMotionCurve, tag) == 0x2a);

struct __attribute__((may_alias)) CameraMotionCurves3 {
    CameraMotionCurve axis[3];

    CameraMotionCurves3* InitializeUniform(
        const volatile CameraMotionTag& actualTag,
        const volatile unsigned& actualValue);
    CameraMotionCurves3* InitializeXYZ(
        const volatile CameraMotionTag& actualTag, const float* values);
    void Rewind();
    void SetValueWord(unsigned value);
    void PublishTargetValues(const volatile CameraMotionWord* actualValues);
    void PublishCurrentVector(const float* source);
    void PublishSlopeVector(const float* source);
    void PublishTargetVector(const float* source);
    void Step(unsigned stepWord, unsigned speedLimitWord,
              unsigned accelerationLimitWord);
};
static_assert(sizeof(CameraMotionCurves3) == 0x84);
static_assert(offsetof(CameraMotionCurves3, axis[1]) == 0x2c);
static_assert(offsetof(CameraMotionCurves3, axis[2]) == 0x58);

// Typed allocation-in-place APIs for the constructor's four receivers. These
// native fronts own the actual incoming tag/value cells used during setup.
__attribute__((noipa, optimize("no-optimize-sibling-calls")))
CameraMotionCurves3* NFS_THISCALL InitializeUniformCameraMotionCurves(
    CameraMotionCurves3*, unsigned tag, unsigned value);
__attribute__((noipa, optimize("no-optimize-sibling-calls")))
CameraMotionCurves3* NFS_THISCALL InitializeXYZCameraMotionCurves(
    CameraMotionCurves3*, unsigned tag, const float* values);

// Raw-word fronts retain the native incoming float cells without an x87 copy.
void NFS_THISCALL PublishCameraMotionCurrent(CameraMotionCurve*, unsigned);
void NFS_THISCALL PublishCameraMotionTarget(CameraMotionCurve*, unsigned);
void NFS_THISCALL PublishCameraMotionCurrentVector(CameraMotionCurves3*, const float*);
void NFS_THISCALL PublishCameraMotionSlopeVector(CameraMotionCurves3*, const float*);
void NFS_THISCALL PublishCameraMotionTargetVector(CameraMotionCurves3*, const float*);

}  // namespace nfs::camera
