#if defined(__i386__)
#include "game/camera/controllers/cameramover.h"
#include "game/camera/controllers/camera_motion_curves.h"

#include "core/hook.h"
#include "game/camera/legacy/tcubic3d.h"

#include <cstdint>

namespace nfs::math {
float* MultiplyAdd3IntoFirst(float*, const float*, const float*, float);
void* eMulVector3(void*, const void*, const void*);
void* eMulVector(void*, const void*, const void*);
}  // namespace nfs::math

namespace nfs::camera {

namespace {

struct __attribute__((may_alias)) AnchorRecord {
    unsigned char unknown00[0x94];
    volatile unsigned id;
};
using ReadAnchor = AnchorRecord* NFS_THISCALL(void*);
struct __attribute__((may_alias)) AnchorCallbacks {
    void* unknown00[4];
    ReadAnchor* readAnchor;
};
static_assert(offsetof(AnchorRecord, id) == 0x94);
static_assert(offsetof(AnchorCallbacks, readAnchor) == 0x10);

// Only the source channels read by the two seeding entries are named here.
struct __attribute__((may_alias)) CubicSeedTarget {
    unsigned char unknown00[0x40];
    float eyePosition[3];
    unsigned char unknown4C[0x14];
    float lookPosition[3];
    unsigned char unknown6C[0x194];
    float eyeVelocity[3];
    unsigned char unknown20C[0x14];
    float lookVelocity[3];
};
static_assert(offsetof(CubicSeedTarget, eyePosition) == 0x40);
static_assert(offsetof(CubicSeedTarget, lookPosition) == 0x60);
static_assert(offsetof(CubicSeedTarget, eyeVelocity) == 0x200);
static_assert(offsetof(CubicSeedTarget, lookVelocity) == 0x220);

struct CubicSources {
    const float* position;
    const float* velocity;
};
struct CubicSlope {
    unsigned zWord;
    unsigned durationWord;
    float value[4];
};
static_assert(offsetof(CubicSlope, value) == 8);

// 468C61..468C7E (look: +E0): read the actual matrix cell AFTER the
// extrapolation callback and BEFORE removing its four pending words.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
const void* ExtrapolateValue(const CubicSources& source, float* value,
                             const void* const volatile& actualMatrix) {
    const void* matrix;
    asm volatile("pushl $0x3d088889\n\t"
                 "pushl 4(%%esi)\n\t"
                 "pushl (%%esi)\n\t"
                 "pushl %%edi\n\t"
                 "call %c[extrapolate]\n\t"
                 "movl (%%ebx),%%eax\n\t"
                 "addl $16,%%esp"
                 : "=a"(matrix)
                 : "S"(&source), "D"(value), "b"(&actualMatrix),
                   [extrapolate] "i"(&math::MultiplyAdd3IntoFirst)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return matrix;
}

// 468C96..468CA0: capture the late cubic argument before PUSH value. The
// held object, not a later reread of the caller cell, owns the duration.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
tCubic3D* PublishInitialValue(tCubic3D* const volatile& actualCubic,
                              const float* value) {
    tCubic3D* cubic;
    asm volatile("movl (%%ebx),%%edi\n\t"
                 "pushl %%esi\n\t"
                 "movl %%edi,%%ecx\n\t"
                 "call %c[publish]"
                 : "=&D"(cubic)
                 : "b"(&actualCubic), "S"(value),
                   [publish] "i"(&PublishCameraMotionCurrentVector)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return cubic;
}

// Preserve X/Y wide, raw Z until the optional offset subtraction, and only
// then load the held cubic's duration at +24. Every product has its native
// FSTP32; the zero W word precedes the first product publication.
__attribute__((noipa))
void ScaleInitialSlope(const float* velocity, tCubic3D* cubic,
                        const float* const volatile& actualOffset,
                        CubicSlope& slope) {
    const float* const volatile* offsetCell = &actualOffset;
    asm volatile("flds (%%esi)\n\t"
                 "flds 4(%%esi)\n\t"
                 "movl 8(%%esi),%%edx\n\t"
                 "movl %%edx,(%%ebx)\n\t"
                 "movl (%%eax),%%eax\n\t"
                 "testl %%eax,%%eax\n\t"
                 "jz 1f\n\t"
                 "fxch %%st(1)\n\t"
                 "fsubs (%%eax)\n\t"
                 "fxch %%st(1)\n\t"
                 "fsubs 4(%%eax)\n\t"
                 "flds (%%ebx)\n\t"
                 "fsubs 8(%%eax)\n\t"
                 "fstps (%%ebx)\n\t"
                 "1: fxch %%st(1)\n\t"
                 "movl 0x24(%%edi),%%ecx\n\t"
                 "movl %%ecx,4(%%ebx)\n\t"
                 "fmuls 4(%%ebx)\n\t"
                 "movl $0,20(%%ebx)\n\t"
                 "fstps 8(%%ebx)\n\t"
                 "fmuls 4(%%ebx)\n\t"
                 "fstps 12(%%ebx)\n\t"
                 "flds (%%ebx)\n\t"
                 "fmuls 4(%%ebx)\n\t"
                 "fstps 16(%%ebx)"
                 : "+a"(offsetCell)
                 : "S"(velocity), "D"(cubic), "b"(&slope)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)");
}

}  // namespace

unsigned CameraMover::AnchorId() {
    const auto* callbacks = reinterpret_cast<const AnchorCallbacks*>(table);
    AnchorRecord* const anchor = callbacks->readAnchor(this);
    return anchor == nullptr ? 0u : anchor->id;
}

void CameraMover::SeedCubic(CubicChannel channel,
                            tCubic3D* const volatile& actualCubic,
                            const void* const volatile& actualMatrix,
                            const float* const volatile& actualOffset) {
    auto* const initial = static_cast<CubicSeedTarget*>(target);
    const CubicSources source = channel == CubicChannel::Eye
        ? CubicSources{initial->eyePosition, initial->eyeVelocity}
        : CubicSources{initial->lookPosition, initial->lookVelocity};
    // Vec3 transform writes sixteen bytes, even though the cubic reads XYZ.
    float value[4];
    const void* const matrix = ExtrapolateValue(source, value, actualMatrix);
    if (matrix != nullptr) math::eMulVector3(value, matrix, value);
    tCubic3D* const cubic = PublishInitialValue(actualCubic, value);

    // SetValue may change the mover's target. Offset remains a borrowed
    // original argument until ScaleInitialSlope reads it after raw velocity.
    auto* const settled = static_cast<CubicSeedTarget*>(target);
    const float* const velocity = channel == CubicChannel::Eye
        ? settled->eyeVelocity : settled->lookVelocity;
    CubicSlope slope;
    ScaleInitialSlope(velocity, cubic, actualOffset, slope);
    if (matrix != nullptr) math::eMulVector(slope.value, matrix, slope.value);
    PublishCameraMotionSlopeVector(
        reinterpret_cast<CameraMotionCurves3*>(cubic), slope.value);
}

void CameraMover::SeedEyeCubic(tCubic3D* const volatile& actualCubic,
                               const void* const volatile& actualMatrix,
                               const float* const volatile& actualOffset) {
    SeedCubic(CubicChannel::Eye, actualCubic, actualMatrix, actualOffset);
}

void CameraMover::SeedLookCubic(tCubic3D* const volatile& actualCubic,
                                const void* const volatile& actualMatrix,
                                const float* const volatile& actualOffset) {
    SeedCubic(CubicChannel::Look, actualCubic, actualMatrix, actualOffset);
}

float* NFS_THISCALL GetCameraLookPosition(const CameraMover* mover) {
    // Slot +0x44 returns the address without accessing the target record.
    const auto targetAddress = reinterpret_cast<std::uintptr_t>(mover->target);
    return reinterpret_cast<float*>(targetAddress + offsetof(CubicSeedTarget, lookPosition));
}

unsigned NFS_THISCALL GetAnchorID_468bc0(void* self) {
    return static_cast<CameraMover*>(self)->AnchorId();
}

void __attribute__((noipa, optimize("no-optimize-sibling-calls")))
NFS_THISCALL SeedEyeCubic_468c50(void* self, tCubic3D* cubic,
                                const void* matrix, const float* offset) {
    tCubic3D* const volatile* cubicCell;
    const void* const volatile* matrixCell;
    const float* const volatile* offsetCell;
    asm volatile("leal %1,%0" : "=r"(cubicCell) : "m"(cubic) : "memory");
    asm volatile("leal %1,%0" : "=r"(matrixCell) : "m"(matrix) : "memory");
    asm volatile("leal %1,%0" : "=r"(offsetCell) : "m"(offset) : "memory");
    static_cast<CameraMover*>(self)->SeedEyeCubic(*cubicCell, *matrixCell, *offsetCell);
}

void __attribute__((noipa, optimize("no-optimize-sibling-calls")))
NFS_THISCALL SeedLookCubic_468d30(void* self, tCubic3D* cubic,
                                 const void* matrix, const float* offset) {
    tCubic3D* const volatile* cubicCell;
    const void* const volatile* matrixCell;
    const float* const volatile* offsetCell;
    asm volatile("leal %1,%0" : "=r"(cubicCell) : "m"(cubic) : "memory");
    asm volatile("leal %1,%0" : "=r"(matrixCell) : "m"(matrix) : "memory");
    asm volatile("leal %1,%0" : "=r"(offsetCell) : "m"(offset) : "memory");
    static_cast<CameraMover*>(self)->SeedLookCubic(*cubicCell, *matrixCell, *offsetCell);
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x00468020, nfs::camera::GetCameraLookPosition);
NFS_DIAGNOSTIC_CODE(0x00468020, nfs::camera::GetCameraLookPosition);
NFS_BIND_CODE(0x00468BC0, nfs::camera::GetAnchorID_468bc0);
NFS_DIAGNOSTIC_CODE(0x00468BC0, nfs::camera::GetAnchorID_468bc0);
NFS_BIND_CODE(0x00468C50, nfs::camera::SeedEyeCubic_468c50);
NFS_DIAGNOSTIC_CODE(0x00468C50, nfs::camera::SeedEyeCubic_468c50);
NFS_BIND_CODE(0x00468D30, nfs::camera::SeedLookCubic_468d30);
NFS_DIAGNOSTIC_CODE(0x00468D30, nfs::camera::SeedLookCubic_468d30);

#endif
