#include "game/camera/controllers/camera_motion_curves.h"

#include "core/hook.h"
#include <bit>

namespace nfs::camera {
namespace {

// Keep both FLD32 reads before the raw publication. A signaling NaN must
// retain its payload in the destination even though the comparison uses x87.
void PublishCompared(volatile unsigned& destination,
                     const volatile unsigned& previous,
                     volatile unsigned short& phase,
                     const volatile CameraMotionWord& actualValue) {
#if defined(__i386__)
    unsigned status;
    unsigned word;
    asm volatile("flds (%%ecx)\n\t"
                 "movl (%%edx),%1\n\t"
                 "flds (%%edx)\n\t"
                 "movl %1,(%%eax)\n\t"
                 "fucompp\n\t"
                 "fnstsw %%ax"
                 : "=a"(status), "=&r"(word)
                 : "0"(&destination), "c"(&previous), "d"(&actualValue)
                 : "cc", "memory", "st", "st(1)");
    // Native TEST AH,44 / JNP: equal leaves phase intact; unordered changes it.
    if ((status & 0x4400u) != 0x4000u) phase = 2;
#else
    const float heldPrevious = std::bit_cast<float>(unsigned(previous));
    const unsigned word = actualValue;
    const float heldValue = std::bit_cast<float>(word);
    destination = word;
    if (heldValue != heldPrevious) phase = 2;
#endif
}

struct VectorWords {
    CameraMotionWord x, y, z;
};
VectorWords CaptureVector(const float* source) {
    const auto* words = reinterpret_cast<const volatile CameraMotionWord*>(source);
    // All three source words are held before the first destination write.
    const unsigned z = words[2];
    const unsigned y = words[1];
    const unsigned x = words[0];
    return {x, y, z};
}

#if defined(__i386__)
__attribute__((noipa))
void PublishCurrentIncoming(CameraMotionCurve* self,
                            const volatile CameraMotionWord* actual) {
    self->PublishCurrentValue(*actual);
}
__attribute__((noipa))
void PublishTargetIncoming(CameraMotionCurve* self,
                           const volatile CameraMotionWord* actual) {
    self->PublishTargetValue(*actual);
}
__attribute__((noipa))
void PublishTargetsIncoming(CameraMotionCurves3* self,
                            const volatile CameraMotionWord* actual) {
    self->PublishTargetValues(actual);
}
#endif

}  // namespace

void CameraMotionCurve::PublishCurrentValue(
    const volatile CameraMotionWord& actualValue) {
    PublishCompared(currentValueWord, targetValueWord, phase, actualValue);
}
void CameraMotionCurve::PublishTargetValue(
    const volatile CameraMotionWord& actualValue) {
    PublishCompared(targetValueWord, currentValueWord, phase, actualValue);
}
void CameraMotionCurves3::PublishTargetValues(
    const volatile CameraMotionWord* actualValues) {
    // Each original incoming cell is read only when its axis is published.
    // Earlier destination/phase stores may alias a later incoming cell.
    axis[0].PublishTargetValue(actualValues[0]);
    axis[1].PublishTargetValue(actualValues[1]);
    axis[2].PublishTargetValue(actualValues[2]);
}
void CameraMotionCurves3::PublishCurrentVector(const float* source) {
    const VectorWords held = CaptureVector(source);
    axis[0].PublishCurrentValue(held.x);
    axis[1].PublishCurrentValue(held.y);
    axis[2].PublishCurrentValue(held.z);
}
void CameraMotionCurves3::PublishSlopeVector(const float* source) {
    const VectorWords held = CaptureVector(source);
    PublishCompared(axis[0].currentSlopeWord, axis[0].targetSlopeWord,
                    axis[0].phase, held.x);
    PublishCompared(axis[1].currentSlopeWord, axis[1].targetSlopeWord,
                    axis[1].phase, held.y);
    PublishCompared(axis[2].currentSlopeWord, axis[2].targetSlopeWord,
                    axis[2].phase, held.z);
}
void CameraMotionCurves3::PublishTargetVector(const float* source) {
    const VectorWords held = CaptureVector(source);
    axis[0].PublishTargetValue(held.x);
    axis[1].PublishTargetValue(held.y);
    axis[2].PublishTargetValue(held.z);
}

// These fronts pass the address of the real incoming packet to C++. EBP
// anchors CFA while the private cdecl2 packet is pending; no adjacent C++
// parameter objects are indexed as an array.
#if defined(__i386__)
#define MOTION_PUBLICATION_FRONT(helper, cleanup) \
    asm volatile("pushl %%ebp\n\t" \
                 ".cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t" \
                 "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t" \
                 "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t" \
                 "call %c[body]\n\taddl $8,%%esp\n\t" \
                 "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\t" \
                 "ret $" #cleanup \
                 : : [body] "i"(&helper) : "memory")

__attribute__((naked, noipa))
void NFS_THISCALL PublishCameraMotionCurrent(CameraMotionCurve*, unsigned) {
    MOTION_PUBLICATION_FRONT(PublishCurrentIncoming, 4);
}
__attribute__((naked, noipa))
void NFS_THISCALL PublishCameraMotionTarget(CameraMotionCurve*, unsigned) {
    MOTION_PUBLICATION_FRONT(PublishTargetIncoming, 4);
}

// This existing symbol is also the 649CB0 entry used by floatfields.cpp.
// Keep its ABI front; the former address-template body is replaced above.
template <unsigned S0, unsigned C0, unsigned F0, unsigned S1, unsigned C1,
          unsigned F1, unsigned S2, unsigned C2, unsigned F2>
void NFS_THISCALL WriteThreeMarked(void*, float, float, float);
template <>
__attribute__((naked, noipa)) void NFS_THISCALL
WriteThreeMarked<8, 0, 0x28, 0x34, 0x2c, 0x54, 0x60, 0x58, 0x80>(
    void*, float, float, float) {
    MOTION_PUBLICATION_FRONT(PublishTargetsIncoming, 12);
}
#undef MOTION_PUBLICATION_FRONT
#else
void NFS_THISCALL PublishCameraMotionCurrent(CameraMotionCurve* self, unsigned value) {
    self->PublishCurrentValue(value);
}
void NFS_THISCALL PublishCameraMotionTarget(CameraMotionCurve* self, unsigned value) {
    self->PublishTargetValue(value);
}
#endif

void NFS_THISCALL PublishCameraMotionCurrentVector(CameraMotionCurves3* self, const float* source) {
    self->PublishCurrentVector(source);
}
void NFS_THISCALL PublishCameraMotionSlopeVector(CameraMotionCurves3* self, const float* source) {
    self->PublishSlopeVector(source);
}
void NFS_THISCALL PublishCameraMotionTargetVector(CameraMotionCurves3* self, const float* source) {
    self->PublishTargetVector(source);
}

}  // namespace nfs::camera

#if defined(__i386__)
NFS_BIND_CODE(0x00467A30, nfs::camera::PublishCameraMotionTarget);
NFS_DIAGNOSTIC_CODE(0x00467A30, nfs::camera::PublishCameraMotionTarget);
NFS_BIND_CODE(0x0046A190, nfs::camera::PublishCameraMotionTarget);
NFS_DIAGNOSTIC_CODE(0x0046A190, nfs::camera::PublishCameraMotionTarget);
NFS_BIND_CODE(0x0046A150, nfs::camera::PublishCameraMotionCurrent);
NFS_DIAGNOSTIC_CODE(0x0046A150, nfs::camera::PublishCameraMotionCurrent);
NFS_BIND_CODE(0x0046A480, nfs::camera::WriteThreeMarked<8, 0, 0x28, 0x34, 0x2c, 0x54, 0x60, 0x58, 0x80>);
NFS_DIAGNOSTIC_CODE(0x0046A480, nfs::camera::WriteThreeMarked<8, 0, 0x28, 0x34, 0x2c, 0x54, 0x60, 0x58, 0x80>);
NFS_BIND_CODE(0x00651750, nfs::camera::PublishCameraMotionCurrentVector);
NFS_DIAGNOSTIC_CODE(0x00651750, nfs::camera::PublishCameraMotionCurrentVector);
NFS_BIND_CODE(0x00651770, nfs::camera::PublishCameraMotionSlopeVector);
NFS_DIAGNOSTIC_CODE(0x00651770, nfs::camera::PublishCameraMotionSlopeVector);
NFS_BIND_CODE(0x00651790, nfs::camera::PublishCameraMotionTargetVector);
NFS_DIAGNOSTIC_CODE(0x00651790, nfs::camera::PublishCameraMotionTargetVector);
#endif
