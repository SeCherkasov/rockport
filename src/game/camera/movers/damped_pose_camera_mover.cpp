#include "game/math/native_exponent.h"
#if defined(__i386__)
#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/view_state_publication_gate.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "game/camera/original_data/interface_tables.h"
#include "game/camera/movers/damped_pose_camera_mover.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void NFS_THISCALL PublishFrameDeltas_4700d0(void*, const void*, float);
}  // namespace nfs::math

namespace nfs::camera {
void BuildTransformFromAngles_46b7e0(void* matrix, const void* angles);
void* NFS_THISCALL Construct_470890(void*, unsigned recordIndex, unsigned kind);
void NFS_THISCALL Destroy_470a10(void*);
namespace {
using RawFloatWord = unsigned __attribute__((may_alias));
void StoreFloatWord(volatile float& destination, unsigned word) {
    *reinterpret_cast<volatile RawFloatWord*>(&destination) = word;
}
}  // namespace

struct alignas(16) DampedPoseCameraMover::FrameState {
    unsigned unk_00[2];
    float ratio, nextElapsed, productX, productY;
    unsigned unk_18[4];
    float roundedZ;
    unsigned unk_2c;
    float matrix[16];
};

void DampedPoseCameraMover::CopyInitialEndpoint(DampedCameraEndpoint& endpoint) {
    endpoint.pose.unk_00 = pose.unk_00;
    endpoint.pose.heading = pose.heading;
    endpoint.pose.rigValue = pose.rigValue;
    endpoint.pose.roll = pose.roll;
    endpoint.pose.lensAngle = pose.lensAngle;
    // 476903..476923 and476965..476985: two FLD32 reads precede the
    // raw X read/store, then FXCH and the two ordered FSTP32 stores.
    asm volatile("flds 4(%%esi)\n\t"
        "flds 8(%%esi)\n\t"
        "movl (%%esi), %%eax\n\t"
        "movl %%eax, (%%edi)\n\t"
        "fxch %%st(1)\n\t"
        "fstps 4(%%edi)\n\t"
        "fstps 8(%%edi)"
        : : "S"(&eye), "D"(&endpoint.eye)
        : "eax", "memory", "st", "st(1)");
}

DampedPoseCameraMover* DampedPoseCameraMover::Construct(unsigned recordIndex) {
    Construct_470890(this, recordIndex, 9);
    table = ::nfs::camera::interface_tables::kDampedPoseMover.Address();
    mode = Mode::Spin;
    unk_88 = 0;
    pose.unk_00 = 0; pose.heading = 0; pose.rigValue = 0;
    pose.roll = 0; pose.lensAngle = 0;
    eye.x = 0; eye.y = 0; eye.z = 0;
    CopyInitialEndpoint(from);
    CopyInitialEndpoint(to);
    StoreFloatWord(rigValueRate, 0);
    StoreFloatWord(firstChannelRate, 0);
    StoreFloatWord(headingRate, 0);
    StoreFloatWord(elapsed, 0);
    StoreFloatWord(duration, 0x3f800000u);
    StoreFloatWord(damping, 0x41200000u);
    oscillations = 2;
    return this;
}
void DampedPoseCameraMover::Destroy() {
    table = ::nfs::camera::interface_tables::kDampedPoseMover.Address();
    Destroy_470a10(this);
}
DampedPoseCameraMover* DampedPoseCameraMover::DeleteArgument(
    DampedPoseCameraMover* self, const volatile unsigned& actualFlags) {
    self->Destroy();
    if ((actualFlags & 1) != 0) memory::runtime::Release(self);
    return self;
}

__attribute__((always_inline)) inline
void DampedPoseCameraMover::AdvanceTransition(const volatile unsigned& actualStep,
    FrameState& frame) {
    asm volatile(
        "flds (%%edi)\n\t"
        "movl $0x3f800000, 0x8(%%ebx)\n\t"
        "fadds 0x134(%%esi)\n\t"
        "fstps 0xc(%%ebx)\n\t"
        "flds 0x138(%%esi)\n\t"
        "movl 0xc(%%ebx), %%eax\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "movl %%eax, 0x134(%%esi)\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne .L4769_476a53_%=\n\t"
        "flds 0xc(%%ebx)\n\t"
        "fcomps 0x138(%%esi)\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x5, %%ah\n\t"
        "jp .L4769_476a53_%=\n\t"
        "flds 0xc(%%ebx)\n\t"
        "fdivs 0x138(%%esi)\n\t"
        "fstps 0x8(%%ebx)\n\t"
        ".L4769_476a53_%=:\n\t"
        :
        : "S"(this), "b"(&frame), "D"(&actualStep)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// Native x87 stage: the ST(0) boundary remains extended precision.
__attribute__((always_inline)) inline
long double DampedPoseCameraMover::DampingWeight(FrameState& frame) const {
    long double weight;
    asm volatile(
        "flds 0x8(%%ebx)\n\t"
        "fmuls 0x8(%%ebx)\n\t"
        "fildl 0x130(%%esi)\n\t"
        "fadds " NFS_ASM_AT(cameraCurveHalfRecord, +0x0, 0x00894594) "\n\t"
        "fmul %%st(1), %%st\n\t"
        "fmuls " NFS_ASM_AT(rdata_00894EDC, +0x0, 0x00894edc) "\n\t"
        "fcos\n\t"
        "fld %%st(1)\n\t"
        "fmuls 0x12c(%%esi)\n\t"
        "fchs\n\t"
        "fldl2e\n\t"
        "fmulp %%st, %%st(1)\n\t"
        "fld %%st(0)\n\t"
        "frndint\n\t"
        "fxch %%st(1)\n\t"
        "fsub %%st(1), %%st\n\t"
        "f2xm1\n\t"
        "fld1\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fscale\n\t"
        "fstp %%st(1)\n\t"
        "fstp %%st(2)\n\t"
        "fxch %%st(1)\n\t"
        "fmulp %%st, %%st(1)\n\t"
        "fsubrs " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        : "=t"(weight)
        : "S"(this), "b"(&frame)
        : "eax", "ecx", "edx", "cc", "memory", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return weight;
}

// Native x87 stage: the ST(0) boundary remains extended precision.
__attribute__((always_inline)) inline
long double DampedPoseCameraMover::IntegrateSpin(const volatile unsigned& actualStep, long double incomingWeight) {
    long double weight;
    asm volatile(
        "flds (%%edi)\n\t"
        "fmuls " NFS_ASM_AT(sharedFloat60, +0x0, 0x00894ed8) "\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x128(%%esi)\n\t"
        "fadds 0x94(%%esi)\n\t"
        "fstps 0x94(%%esi)\n\t"
        "movb " NFS_ASM_AT(bss_00926134, +0x0, 0x00926134) ", %%al\n\t"
        "testb %%al, %%al\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0x124(%%esi)\n\t"
        "fadds 0x90(%%esi)\n\t"
        "jne .L4769_476b02_%=\n\t"
        "fcoms " NFS_ASM_AT(rdata_008947F0, +0x0, 0x008947f0) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne .L4769_476aed_%=\n\t"
        "fstp %%st(0)\n\t"
        "flds " NFS_ASM_AT(rdata_008947F0, +0x0, 0x008947f0) "\n\t"
        "jmp .L4769_476b02_%=\n\t"
        ".L4769_476aed_%=:\n\t"
        "fcoms " NFS_ASM_AT(rdata_008947F4, +0x0, 0x008947f4) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x5, %%ah\n\t"
        "jp .L4769_476b02_%=\n\t"
        "fstp %%st(0)\n\t"
        "flds " NFS_ASM_AT(rdata_008947F4, +0x0, 0x008947f4) "\n\t"
        ".L4769_476b02_%=:\n\t"
        "fstps 0x90(%%esi)\n\t"
        "movb " NFS_ASM_AT(bss_00926134, +0x0, 0x00926134) ", %%al\n\t"
        "testb %%al, %%al\n\t"
        "fmuls 0x120(%%esi)\n\t"
        "fmuls " NFS_ASM_AT(rdata_008947EC, +0x0, 0x008947ec) "\n\t"
        "fadds 0x98(%%esi)\n\t"
        "jne .L4769_476b4b_%=\n\t"
        "fcoms " NFS_ASM_AT(rdata_008947F8, +0x0, 0x008947f8) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne .L4769_476b36_%=\n\t"
        "fstp %%st(0)\n\t"
        "flds " NFS_ASM_AT(rdata_008947F8, +0x0, 0x008947f8) "\n\t"
        "jmp .L4769_476b4b_%=\n\t"
        ".L4769_476b36_%=:\n\t"
        "fcoms " NFS_ASM_AT(rdata_008947FC, +0x0, 0x008947fc) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x5, %%ah\n\t"
        "jp .L4769_476b4b_%=\n\t"
        "fstp %%st(0)\n\t"
        "flds " NFS_ASM_AT(rdata_008947FC, +0x0, 0x008947fc) "\n\t"
        ".L4769_476b4b_%=:\n\t"
        "fstps 0x98(%%esi)\n\t"
        : "=t"(weight)
        : "S"(this), "D"(&actualStep), "0"(incomingWeight)
        : "eax", "ecx", "edx", "cc", "memory", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return weight;
}

// Native x87 stage: the ST(0) boundary remains extended precision.
__attribute__((always_inline)) inline
long double DampedPoseCameraMover::BlendSecondaryPose(long double incomingWeight) {
    long double weight;
    asm volatile(
        "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        "fsub %%st(1), %%st\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0xcc(%%esi)\n\t"
        "fld %%st(2)\n\t"
        "fmuls 0xfc(%%esi)\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fstps 0x9c(%%esi)\n\t"
        "fmuls 0xd0(%%esi)\n\t"
        "fld %%st(1)\n\t"
        "fmuls 0x100(%%esi)\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fstps 0xa0(%%esi)\n\t"
        : "=t"(weight)
        : "S"(this), "0"(incomingWeight)
        : "eax", "ecx", "edx", "cc", "memory", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return weight;
}

// Native x87 stage: the ST(0) boundary remains extended precision.
__attribute__((always_inline)) inline
long double DampedPoseCameraMover::BlendPose(long double incomingWeight) {
    long double weight;
    asm volatile(
        "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        "fsub %%st(1), %%st\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0xc0(%%esi)\n\t"
        "fld %%st(2)\n\t"
        "fmuls 0xf0(%%esi)\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fstps 0x90(%%esi)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0xc4(%%esi)\n\t"
        "fld %%st(2)\n\t"
        "fmuls 0xf4(%%esi)\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fstps 0x94(%%esi)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0xc8(%%esi)\n\t"
        "fld %%st(2)\n\t"
        "fmuls 0xf8(%%esi)\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fstps 0x98(%%esi)\n\t"
        "fld %%st(0)\n\t"
        "fmuls 0xcc(%%esi)\n\t"
        "fld %%st(2)\n\t"
        "fmuls 0xfc(%%esi)\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fstps 0x9c(%%esi)\n\t"
        "fmuls 0xd0(%%esi)\n\t"
        "fld %%st(1)\n\t"
        "fmuls 0x100(%%esi)\n\t"
        "faddp %%st, %%st(1)\n\t"
        "fstps 0xa0(%%esi)\n\t"
        : "=t"(weight)
        : "S"(this), "0"(incomingWeight)
        : "eax", "ecx", "edx", "cc", "memory", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return weight;
}

__attribute__((always_inline)) inline
void DampedPoseCameraMover::BlendEye(FrameState& frame, long double weight) {
    asm volatile(
        "flds 0x110(%%esi)\n\t"
        "fsubs 0xe0(%%esi)\n\t"
        "flds 0x114(%%esi)\n\t"
        "fsubs 0xe4(%%esi)\n\t"
        "flds 0x118(%%esi)\n\t"
        "fsubs 0xe8(%%esi)\n\t"
        "fstps 0x28(%%ebx)\n\t"
        "fxch %%st(1)\n\t"
        "fmul %%st(2), %%st\n\t"
        "fstps 0x10(%%ebx)\n\t"
        "fmul %%st(1), %%st\n\t"
        "fstps 0x14(%%ebx)\n\t"
        "fmuls 0x28(%%ebx)\n\t"
        "flds 0x10(%%ebx)\n\t"
        "fadds 0xe0(%%esi)\n\t"
        "flds 0x14(%%ebx)\n\t"
        "fadds 0xe4(%%esi)\n\t"
        "fxch %%st(2)\n\t"
        "fadds 0xe8(%%esi)\n\t"
        "fstps 0x28(%%ebx)\n\t"
        "movl 0x28(%%ebx), %%ecx\n\t"
        "movl %%ecx, 0xb8(%%esi)\n\t"
        "fstps 0xb0(%%esi)\n\t"
        "fstps 0xb4(%%esi)\n\t"
        :
        : "S"(this), "b"(&frame), "t"(weight)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((always_inline)) inline
void DampedPoseCameraMover::WrapAngle(volatile unsigned& actualAngle) {
    // 476BF7..476C45 (heading),476D86..476DD0 (roll). A single
    // subtract/add is intentional; unordered takes neither adjustment.
    asm volatile("flds (%%esi)\n\t"
        "fcomps " NFS_ASM_AT(sharedDegreesPerTurn, +0x0, 0x00890960) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne 1f\n\t"
        "flds (%%esi)\n\t"
        "fsubs " NFS_ASM_AT(sharedDegreesPerTurn, +0x0, 0x00890960) "\n\t"
        "fstps (%%esi)\n\t"
        "1: flds (%%esi)\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x5, %%ah\n\t"
        "jp 2f\n\t"
        "flds (%%esi)\n\t"
        "fadds " NFS_ASM_AT(sharedDegreesPerTurn, +0x0, 0x00890960) "\n\t"
        "fstps (%%esi)\n\t"
        "2:"
        : : "S"(&actualAngle) : "eax", "cc", "memory", "st");
}
void DampedPoseCameraMover::FinishTransition(const FrameState& frame) {
    // Native476DD0 rereads mode after both angle publications.
    if (mode != Mode::Transition) return;
    unsigned char reached;
    asm volatile("flds %1\n\t"
        "fcomps " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x1, %%ah\n\t"
        "sete %0"
        : "=qm"(reached) : "m"(frame.ratio)
        : "eax", "cc", "memory", "st");
    if (reached != 0) mode = Mode::Complete;
}

// All calls with pending outgoing words have an EBP-rooted CFA.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned DampedPoseCameraMover::BuildFrameAndReadQuiet(FrameState& frame) {
    unsigned quiet;
    asm volatile("leal 0x30(%%ebx), %%eax\n\t"
        "leal 0x90(%%esi), %%edx\n\t"
        "pushl %%edx\n\t"
        "pushl %%eax\n\t"
        "call %c[build]\n\t"
        "movl " NFS_ASM_AT(viewStatePublicationGate, +0x0, 0x00911020) ", %%eax\n\t"
        "addl $8, %%esp"
        : "=a"(quiet) : "S"(this), "b"(&frame),
          [build] "i"(&BuildTransformFromAngles_46b7e0)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return quiet;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void DampedPoseCameraMover::PublishLens() {
    // Keep the product wide into native_ftol and native signed /360.
    asm volatile("flds 0xa0(%%esi)\n\t"
        "fmuls " NFS_FIXED_POINT16_SCALE_ASM "\n\t"
        "call %c[convert]\n\t"
        "movl %%eax, %%ecx\n\t"
        "movl $0xb60b60b7, %%eax\n\t"
        "imull %%ecx\n\t"
        "addl %%ecx, %%edx\n\t"
        "sarl $8, %%edx\n\t"
        "movl %%edx, %%ecx\n\t"
        "shrl $31, %%ecx\n\t"
        "addl %%edx, %%ecx\n\t"
        "movl 0x1c(%%esi), %%edx\n\t"
        "movw %%cx, 0xc4(%%edx)"
        : : "S"(this), [convert] "i"(&::nfs::math::TruncateX87ToInt64)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void DampedPoseCameraMover::SubmitFrame(FrameState& frame,
    const volatile unsigned& actualStep) {
    asm volatile("movl (%%edi), %%edx\n\t"
        "movl 0x1c(%%esi), %%ecx\n\t"
        "pushl %%edx\n\t"
        "leal 0x30(%%ebx), %%eax\n\t"
        "pushl %%eax\n\t"
        "call %c[submit]"
        : : "S"(this), "b"(&frame), "D"(&actualStep),
          [submit] "i"(&math::PublishFrameDeltas_4700d0)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void DampedPoseCameraMover::UpdateArgument(const volatile unsigned& actualStep) {
    static_assert(offsetof(FrameState, ratio) == 0x08);
    static_assert(offsetof(FrameState, roundedZ) == 0x28);
    static_assert(offsetof(FrameState, matrix) == 0x30);
    FrameState frame;
    const Mode activeMode = mode;
    if (activeMode != Mode::Complete) {
        AdvanceTransition(actualStep, frame);
        long double weight = DampingWeight(frame);
        if (activeMode == Mode::Spin) {
            weight = IntegrateSpin(actualStep, weight);
            weight = BlendSecondaryPose(weight);
            BlendEye(frame, weight);
            WrapAngle(pose.heading);
        } else if (activeMode == Mode::Transition) {
            weight = BlendPose(weight);
            BlendEye(frame, weight);
            WrapAngle(pose.heading);
            WrapAngle(pose.roll);
            FinishTransition(frame);
        }
    }
    if (BuildFrameAndReadQuiet(frame) == 0) {
        PublishLens();
        if (*reinterpret_cast<const volatile unsigned*>(NFS_AT(viewStatePublicationGate)) == 0) {
            // Fresh renderer read and raw source read follow the lens store.
            void* output = renderer;
            const unsigned value = pose.rigValue;
            StoreWord(output, 0xb0, value);
        }
    }
    SubmitFrame(frame, actualStep);
}

void* NFS_THISCALL ConstructDampedPoseCameraMover(void* self, unsigned recordIndex) {
    return static_cast<DampedPoseCameraMover*>(self)->Construct(recordIndex);
}
void NFS_THISCALL DestroyDampedPoseCameraMover(void* self) {
    static_cast<DampedPoseCameraMover*>(self)->Destroy();
}
void __attribute__((noipa)) NFS_THISCALL UpdateDampedPoseCameraMover(void* self,
    float actualStep) {
    const volatile unsigned* cell;
    asm volatile("leal %1, %0" : "=r"(cell) : "m"(actualStep) : "memory");
    static_cast<DampedPoseCameraMover*>(self)->UpdateArgument(*cell);
}
void* __attribute__((noipa)) NFS_THISCALL DeleteDampedPoseCameraMover(void* self,
    unsigned actualFlags) {
    const volatile unsigned* cell;
    asm volatile("leal %1, %0" : "=r"(cell) : "m"(actualFlags) : "memory");
    return DampedPoseCameraMover::DeleteArgument(
        static_cast<DampedPoseCameraMover*>(self), *cell);
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x00476870, nfs::camera::ConstructDampedPoseCameraMover);
NFS_DIAGNOSTIC_CODE(0x00476870, nfs::camera::ConstructDampedPoseCameraMover);
NFS_BIND_CODE(0x004769e0, nfs::camera::UpdateDampedPoseCameraMover);
NFS_DIAGNOSTIC_CODE(0x004769e0, nfs::camera::UpdateDampedPoseCameraMover);
NFS_BIND_CODE(0x004769d0, nfs::camera::DestroyDampedPoseCameraMover);
NFS_DIAGNOSTIC_CODE(0x004769d0, nfs::camera::DestroyDampedPoseCameraMover);
NFS_BIND_CODE(0x0047af00, nfs::camera::DeleteDampedPoseCameraMover);
NFS_DIAGNOSTIC_CODE(0x0047af00, nfs::camera::DeleteDampedPoseCameraMover);
#else
#include "game/camera/movers/damped_pose_camera_mover.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <cmath>
#include <cstring>
#include <limits>

namespace nfs::camera {
namespace {
float Value(const volatile unsigned& word) { return std::bit_cast<float>(unsigned(word)); }
void Store(volatile unsigned& word, math::Calculation value) {
    word = std::bit_cast<unsigned>(math::StoreCalculation32(value));
}
}
void DampedPoseCameraMover::UpdateArgument(const volatile unsigned& actualStep) {
    math::WithPrecision([&]<class Real>() {
        using C = math::Calculation;
        const auto round = [](C value) { return math::RoundCalculation<Real>(value); };
        const auto multiply = [&](C a, C b) { return round(a * b); };
        const auto add = [&](C a, C b) { return round(a + b); };
        const auto subtract = [&](C a, C b) { return round(a - b); };
        const Mode activeMode = mode;
        if (activeMode != Mode::Complete) {
            float ratio = 1;
            const float nextElapsed = math::StoreCalculation32(add(Value(actualStep), elapsed));
            elapsed = nextElapsed;
            if (duration > 0 && nextElapsed < duration)
                ratio = math::StoreCalculation32(round(C(nextElapsed) / duration));
            const C square = multiply(ratio, ratio);
            const C turns = add(oscillations, 0.5);
            const C angle = multiply(multiply(turns, square), std::bit_cast<float>(0x40490fdau));
            const C cosine = nfs::Cosine(angle);
            const C exponent = multiply(-multiply(square, damping), 0x1.71547652b82fep0);
            const C whole = std::nearbyint(exponent);
            const C fraction = subtract(exponent, whole);
            const C mantissa = add(std::expm1(fraction * 0x1.62e42fefa39efp-1), 1);
            C exponential;
            if (std::isnan(whole)) exponential = mantissa;
            else if (whole > 16384) exponential = std::numeric_limits<C>::infinity();
            else if (whole < -16384) exponential = 0;
            else exponential = ::nfs::math::NativeScalbn(mantissa, static_cast<int>(whole));
            const C weight = subtract(1, multiply(cosine, exponential));
            const C complement = subtract(1, weight);
            const auto blend = [&](volatile unsigned& result, const volatile unsigned& first,
                                   const volatile unsigned& second) {
                Store(result, add(multiply(complement, Value(first)), multiply(weight, Value(second))));
            };
            if (activeMode == Mode::Spin) {
                const C step = multiply(Value(actualStep), 60);
                Store(pose.heading, add(multiply(step, headingRate), Value(pose.heading)));
                C first = add(multiply(step, firstChannelRate), Value(pose.unk_00));
                if (limitsDisabled == 0) {
                    if (first > 110) first = 110;
                    else if (first < 94.5f) first = 94.5f;
                }
                Store(pose.unk_00, first);
                C rig = add(multiply(multiply(step, rigValueRate), 0.125f), Value(pose.rigValue));
                if (limitsDisabled == 0) {
                    if (rig > std::bit_cast<float>(0x40d4cccdu)) rig = std::bit_cast<float>(0x40d4cccdu);
                    else if (rig < std::bit_cast<float>(0x4094cccdu)) rig = std::bit_cast<float>(0x4094cccdu);
                }
                Store(pose.rigValue, rig);
                blend(pose.roll, from.pose.roll, to.pose.roll);
                blend(pose.lensAngle, from.pose.lensAngle, to.pose.lensAngle);
            } else if (activeMode == Mode::Transition) {
                blend(pose.unk_00, from.pose.unk_00, to.pose.unk_00);
                blend(pose.heading, from.pose.heading, to.pose.heading);
                blend(pose.rigValue, from.pose.rigValue, to.pose.rigValue);
                blend(pose.roll, from.pose.roll, to.pose.roll);
                blend(pose.lensAngle, from.pose.lensAngle, to.pose.lensAngle);
            }
            if (activeMode == Mode::Spin || activeMode == Mode::Transition) {
                const C dx = subtract(Value(to.eye.x), Value(from.eye.x));
                const C dy = subtract(Value(to.eye.y), Value(from.eye.y));
                const float dz = math::StoreCalculation32(subtract(Value(to.eye.z), Value(from.eye.z)));
                const float px = math::StoreCalculation32(multiply(dx, weight));
                const float py = math::StoreCalculation32(multiply(dy, weight));
                Store(eye.z, add(multiply(weight, dz), Value(from.eye.z)));
                Store(eye.x, add(px, Value(from.eye.x)));
                Store(eye.y, add(py, Value(from.eye.y)));
                const auto wrap = [&](volatile unsigned& word) {
                    if (Value(word) > 360) Store(word, subtract(Value(word), 360));
                    if (Value(word) < 0) Store(word, add(Value(word), 360));
                };
                wrap(pose.heading);
                if (activeMode == Mode::Transition) {
                    wrap(pose.roll);
                    if (mode == Mode::Transition && ratio >= 1) mode = Mode::Complete;
                }
            }
        }
        DampedCameraEndpoint endpoint{};
        endpoint.pose.unk_00 = pose.unk_00;
        endpoint.pose.heading = pose.heading;
        endpoint.pose.rigValue = pose.rigValue;
        endpoint.pose.roll = pose.roll;
        endpoint.pose.lensAngle = pose.lensAngle;
        endpoint.eye.x = eye.x; endpoint.eye.y = eye.y; endpoint.eye.z = eye.z;
        float matrix[16];
        BuildTransformFromAngles_46b7e0(matrix, &endpoint);
        if (publication.gate == 0) {
            const int lens = math::IntegerConversion::ToInt32(multiply(Value(pose.lensAngle), 65536));
            renderer->projectionAngle = static_cast<unsigned short>(lens / 360);
            if (publication.gate == 0) {
                CameraFrame* const output = renderer;
                const unsigned value = pose.rigValue;
                std::memcpy(const_cast<float*>(&output->focusDistance), &value, 4);
            }
        }
        CameraFrame* const output = renderer;
        const unsigned step = actualStep;
        PublishCameraFrame(*output, matrix, step, publication);
    });
}
}
#endif
