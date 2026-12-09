#include "game/camera/controllers/camera_motion_curves.h"

#include "core/hook.h"
#include <bit>

namespace nfs::math {
void NFS_THISCALL StepCurve_46bdc0(void*, float, float, float);
}  // namespace nfs::math

namespace nfs::camera {
namespace {

// A plain integer copy would omit the native FLD/FSTP32 conversion (including
// its signalling-NaN behavior). No arithmetic or extra rounding is added.
__attribute__((always_inline)) inline void PublishValue(
    volatile unsigned& destination, const float& source) {
#if defined(__i386__)
    asm volatile("flds %1\n\tfstps %0"
                 : "=m"(destination) : "m"(source) : "memory", "st");
#else
    volatile double loaded = source;
    destination = std::bit_cast<unsigned>(static_cast<float>(loaded));
#endif
}
__attribute__((always_inline)) inline void PublishTaggedValue(
    CameraMotionCurve& destination, const float& source, unsigned short tag) {
    // Native Y/Z: load the source before publishing the tag, then FSTP32.
#if defined(__i386__)
    asm volatile("flds %2\n\tmovw %w3,%1\n\tfstps %0"
                 : "=m"(destination.valueWord), "=m"(destination.tag)
                 : "m"(source), "r"(tag) : "memory", "st");
#else
    volatile double loaded = source;
    destination.tag = tag;
    destination.valueWord = std::bit_cast<unsigned>(static_cast<float>(loaded));
#endif
}

// All three words are captured in nonvolatile registers before the first
// callback and forwarded raw. The native packet is callee-cleaned (RET12).
// This is the sole register/stack kernel; the owner methods below express
// initialization, rewind, and the three-axis operation.
#if defined(__i386__)
__attribute__((naked, noipa))
void NFS_THISCALL StepMotionCurvesPacket(CameraMotionCurves3*, unsigned,
                                        unsigned, unsigned) {
    asm volatile(
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
        "movl 12(%%esp),%%ebx\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-12\n\t"
        "movl 12(%%esp),%%ebp\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-16\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-20\n\t"
        "movl 28(%%esp),%%edi\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %%ecx,%%esi\n\tcall %c[step]\n\t.cfi_adjust_cfa_offset -12\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "leal 44(%%esi),%%ecx\n\tcall %c[step]\n\t.cfi_adjust_cfa_offset -12\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "leal 88(%%esi),%%ecx\n\tcall %c[step]\n\t.cfi_adjust_cfa_offset -12\n\t"
        "popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\tret $12"
        : : [step] "i"(&math::StepCurve_46bdc0) : "memory");
}
#else
void StepMotionCurvesPacket(CameraMotionCurves3* self, unsigned step,
                            unsigned speed, unsigned acceleration) {
    for (auto& axis : self->axis)
        math::StepCurve_46bdc0(&axis, std::bit_cast<float>(step),
                              std::bit_cast<float>(speed),
                              std::bit_cast<float>(acceleration));
}
#endif

}  // namespace

CameraMotionCurve* CameraMotionCurve::Initialize(
    const volatile CameraMotionTag& actualTag,
    const volatile unsigned& actualValue) {
    valueWord = actualValue;
    const unsigned short heldTag = actualTag;
    ClearHead();
    tag = heldTag;
    ClearCoefficients();
    return this;
}

void CameraMotionCurve::Rewind() {
    const unsigned value = targetValueWord;
    const unsigned slope = targetSlopeWord;
    currentValueWord = value;
    currentSlopeWord = slope;
    phase = 0;
}

CameraMotionCurves3* CameraMotionCurves3::InitializeUniform(
    const volatile CameraMotionTag& actualTag,
    const volatile unsigned& actualValue) {
    axis[0].valueWord = actualValue;
    const unsigned short heldTag = actualTag;
    axis[0].ClearHead();
    axis[0].tag = heldTag;
    axis[0].ClearCoefficients();
    axis[1].ClearHead();
    axis[1].tag = heldTag;
    axis[1].ClearCoefficients();
    // Native 467AD6 rereads the original second formal at this boundary.
    const unsigned remainingValue = actualValue;
    axis[1].valueWord = remainingValue;
    axis[2].valueWord = remainingValue;
    axis[2].ClearHead();
    axis[2].tag = heldTag;
    axis[2].ClearCoefficients();
    return this;
}

CameraMotionCurves3* CameraMotionCurves3::InitializeXYZ(
    const volatile CameraMotionTag& actualTag, const float* values) {
    PublishValue(axis[0].valueWord, values[0]);
    axis[0].ClearHead();
    axis[0].ClearCoefficients();
    const unsigned short heldTag = actualTag;
    axis[0].tag = heldTag;
    PublishTaggedValue(axis[1], values[1], heldTag);
    axis[1].ClearHead();
    axis[1].ClearCoefficients();
    PublishTaggedValue(axis[2], values[2], heldTag);
    axis[2].ClearHead();
    axis[2].ClearCoefficients();
    return this;
}

void CameraMotionCurves3::Rewind() {
    axis[0].Rewind();
    // Native second/third axes interleave each raw load with its store.
    axis[1].currentValueWord = axis[1].targetValueWord;
    axis[1].currentSlopeWord = axis[1].targetSlopeWord;
    axis[1].phase = 0;
    axis[2].currentValueWord = axis[2].targetValueWord;
    axis[2].currentSlopeWord = axis[2].targetSlopeWord;
    axis[2].phase = 0;
}
void CameraMotionCurves3::SetValueWord(unsigned value) {
    axis[0].valueWord = value;
    axis[1].valueWord = value;
    axis[2].valueWord = value;
}
void CameraMotionCurves3::Step(unsigned stepWord, unsigned speedLimitWord,
                               unsigned accelerationLimitWord) {
    StepMotionCurvesPacket(this, stepWord, speedLimitWord,
                           accelerationLimitWord);
}

__attribute__((noipa, optimize("no-optimize-sibling-calls")))
CameraMotionCurve* NFS_THISCALL InitializeCameraMotionCurve(
    CameraMotionCurve* self, unsigned tag, unsigned value) {
    return self->Initialize(
        *reinterpret_cast<const volatile CameraMotionTag*>(&tag), value);
}
void NFS_THISCALL RewindCameraMotionCurve(CameraMotionCurve* self) {
    self->Rewind();
}
__attribute__((noipa, optimize("no-optimize-sibling-calls")))
CameraMotionCurves3* NFS_THISCALL InitializeUniformCameraMotionCurves(
    CameraMotionCurves3* self, unsigned tag, unsigned value) {
    return self->InitializeUniform(
        *reinterpret_cast<const volatile CameraMotionTag*>(&tag), value);
}
__attribute__((noipa, optimize("no-optimize-sibling-calls")))
CameraMotionCurves3* NFS_THISCALL InitializeXYZCameraMotionCurves(
    CameraMotionCurves3* self, unsigned tag, const float* values) {
    return self->InitializeXYZ(
        *reinterpret_cast<const volatile CameraMotionTag*>(&tag), values);
}
void NFS_THISCALL RewindCameraMotionCurves(CameraMotionCurves3* self) {
    self->Rewind();
}
void NFS_THISCALL SetCameraMotionCurvesValue(CameraMotionCurves3* self,
                                            unsigned value) {
    self->SetValueWord(value);
}
void NFS_THISCALL StepCameraMotionCurves(CameraMotionCurves3* self,
                                       unsigned step, unsigned speedLimit,
                                       unsigned accelerationLimit) {
    self->Step(step, speedLimit, accelerationLimit);
}

}  // namespace nfs::camera

#if defined(__i386__)
NFS_BIND_CODE(0x00467990, nfs::camera::InitializeCameraMotionCurve);
NFS_DIAGNOSTIC_CODE(0x00467990, nfs::camera::InitializeCameraMotionCurve);
NFS_BIND_CODE(0x004679D0, nfs::camera::RewindCameraMotionCurve);
NFS_DIAGNOSTIC_CODE(0x004679D0, nfs::camera::RewindCameraMotionCurve);
NFS_BIND_CODE(0x00467A80, nfs::camera::InitializeUniformCameraMotionCurves);
NFS_DIAGNOSTIC_CODE(0x00467A80, nfs::camera::InitializeUniformCameraMotionCurves);
NFS_BIND_CODE(0x0046A300, nfs::camera::InitializeUniformCameraMotionCurves);
NFS_DIAGNOSTIC_CODE(0x0046A300, nfs::camera::InitializeUniformCameraMotionCurves);
NFS_BIND_CODE(0x00467B10, nfs::camera::InitializeXYZCameraMotionCurves);
NFS_DIAGNOSTIC_CODE(0x00467B10, nfs::camera::InitializeXYZCameraMotionCurves);
NFS_BIND_CODE(0x00467BB0, nfs::camera::RewindCameraMotionCurves);
NFS_DIAGNOSTIC_CODE(0x00467BB0, nfs::camera::RewindCameraMotionCurves);
NFS_BIND_CODE(0x00467BF0, nfs::camera::SetCameraMotionCurvesValue);
NFS_DIAGNOSTIC_CODE(0x00467BF0, nfs::camera::SetCameraMotionCurvesValue);
NFS_BIND_CODE(0x0046C380, nfs::camera::StepCameraMotionCurves);
NFS_DIAGNOSTIC_CODE(0x0046C380, nfs::camera::StepCameraMotionCurves);
#endif
