#include "core/original_data/shared/audio_frontend_mixed_scalars.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/sim/clock.h"
#include "game/math/curves/shaker_presets.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/camera/motion/camera_impact_shake.h"
#include "core/hook.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void NormaliseThreeScaled(float* result, const float* source, float scale);
void* eMulVector(void* result, const void* matrix, const void* vector);
void* eRotateX(void* result, const void* source, unsigned angle);
void* eRotateY(void* result, const void* source, unsigned angle);
void* eRotateZ(void* result, const void* source, unsigned angle);
}
namespace nfs::world {
void* eMulMatrix(void* result, const void* left, const void* right);
}
namespace nfs::camera {
alignas(32) constinit CameraImpactShakeSlot detail::impactShakeSlots[kImpactShakeSlotCount]{};
static_assert(sizeof(detail::impactShakeSlots) == 0x40);

namespace {
struct alignas(16) ImpactBasis {
    float shake[4];
    float matrix[16];
};
struct ImpactEvaluation {
    float scaled[3];
    float phase;
    float strength;
    float direction[3];
    CameraImpactShakeSlot* slot;
    void* envelope;
};
static_assert(__builtin_offsetof(ImpactBasis, matrix) == 0x10);
static_assert(__builtin_offsetof(ImpactEvaluation, phase) == 0xC);
static_assert(__builtin_offsetof(ImpactEvaluation, strength) == 0x10);
static_assert(__builtin_offsetof(ImpactEvaluation, direction) == 0x14);
static_assert(__builtin_offsetof(ImpactEvaluation, slot) == 0x20);
static_assert(__builtin_offsetof(ImpactEvaluation, envelope) == 0x24);

// 64C42A..43A: compare the provider's ST0 directly, with unordered accepted.
__attribute__((naked, noipa))
unsigned SpeedAllowsImpactShake() {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "push ebx\n\t"
        ".cfi_offset 3,-12\n\t"
        "push esi\n\t"
        ".cfi_offset 6,-16\n\t"
        "push edi\n\t"
        ".cfi_offset 7,-20\n\t"
        "and esp,-16\n\t"
        "call %P[speed]\n\t"
        "fcomp DWORD PTR [" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "]\n\t"
        "fnstsw ax\n\t"
        "test ah,5\n\t"
        "setp al\n\t"
        "movzx eax,al\n\t"
        "lea esp,[ebp-12]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        "mov esp,ebp\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : [speed] "i"(&::nfs::sim::SimulationClock::TimeScale));
}

// 64C470..577: the transform packet precedes all identity stores. The five
// cdecl packets remain pending through the three wide _ftol conversions and
// the final multiply. Matrix W is restored after the four-word vector write.
__attribute__((naked, noipa))
void BuildAndComposeImpactBasis(ImpactBasis*, void*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "push ebx\n\t"
        ".cfi_offset 3,-12\n\t"
        "push esi\n\t"
        ".cfi_offset 6,-16\n\t"
        "push edi\n\t"
        ".cfi_offset 7,-20\n\t"
        "and esp,-16\n\t"
        "mov edi,DWORD PTR [ebp+8]\n\t"
        "mov esi,DWORD PTR [ebp+12]\n\t"
        "push edi\n\t"
        "push esi\n\t"
        "lea eax,[edi+0x40]\n\t"
        "push eax\n\t"
        "mov DWORD PTR [edi+0xc],0\n\t"
        "mov DWORD PTR [edi+0x10],0x3f800000\n\t"
        "mov DWORD PTR [edi+0x14],0\n\t"
        "mov DWORD PTR [edi+0x18],0\n\t"
        "mov DWORD PTR [edi+0x1c],0\n\t"
        "mov DWORD PTR [edi+0x20],0\n\t"
        "mov DWORD PTR [edi+0x24],0x3f800000\n\t"
        "mov DWORD PTR [edi+0x28],0\n\t"
        "mov DWORD PTR [edi+0x2c],0\n\t"
        "mov DWORD PTR [edi+0x30],0\n\t"
        "mov DWORD PTR [edi+0x34],0\n\t"
        "mov DWORD PTR [edi+0x38],0x3f800000\n\t"
        "mov DWORD PTR [edi+0x3c],0\n\t"
        "mov DWORD PTR [edi+0x40],0\n\t"
        "mov DWORD PTR [edi+0x44],0\n\t"
        "mov DWORD PTR [edi+0x48],0\n\t"
        "mov DWORD PTR [edi+0x4c],0x3f800000\n\t"
        "call %P[transform]\n\t"
        "fld DWORD PTR [edi+0x44]\n\t"
        "fadd DWORD PTR [edi+0x48]\n\t"
        "mov DWORD PTR [edi+0x4c],0x3f800000\n\t"
        "fmul DWORD PTR [" NFS_ASM_AT(data_008F8370, +0x0, 0x008f8370) "]\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"
        "push eax\n\t"
        "lea eax,[edi+0x10]\n\t"
        "push eax\n\t"
        "push eax\n\t"
        "call %P[turnX]\n\t"
        "fld DWORD PTR [" NFS_ASM_AT(data_008F8374, +0x0, 0x008f8374) "]\n\t"
        "fmul DWORD PTR [edi+0x40]\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"
        "push eax\n\t"
        "lea eax,[edi+0x10]\n\t"
        "push eax\n\t"
        "push eax\n\t"
        "call %P[turnY]\n\t"
        "fld DWORD PTR [edi+0x40]\n\t"
        "fadd DWORD PTR [edi+0x44]\n\t"
        "fmul DWORD PTR [" NFS_ASM_AT(data_008F8378, +0x0, 0x008f8378) "]\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"
        "push eax\n\t"
        "lea eax,[edi+0x10]\n\t"
        "push eax\n\t"
        "push eax\n\t"
        "call %P[turnZ]\n\t"
        "lea eax,[edi+0x10]\n\t"
        "push eax\n\t"
        "push esi\n\t"
        "push esi\n\t"
        "call %P[multiply]\n\t"
        "add esp,0x3c\n\t"
        "lea esp,[ebp-12]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        "mov esp,ebp\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : [transform] "i"(&::nfs::math::eMulVector),
            [turnX] "i"(&::nfs::math::eRotateX),
            [turnY] "i"(&::nfs::math::eRotateY),
            [turnZ] "i"(&::nfs::math::eRotateZ),
            [multiply] "i"(&::nfs::world::eMulMatrix));
}

// 64C5F9..693: X/Y round, Z stays wide against its rounded copy, then the
// length clamps. Read the actual slot index only after length subtraction;
// capture its envelope before publishing rounded phase and strength.
__attribute__((naked, noipa))
unsigned MeasureImpact(ImpactEvaluation*, CameraImpactShakeRequest*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "push ebx\n\t"
        ".cfi_offset 3,-12\n\t"
        "push esi\n\t"
        ".cfi_offset 6,-16\n\t"
        "push edi\n\t"
        ".cfi_offset 7,-20\n\t"
        "and esp,-16\n\t"
        "mov edi,DWORD PTR [ebp+8]\n\t"
        "mov ebx,DWORD PTR [ebp+12]\n\t"
        "mov edx,DWORD PTR [ebx+4]\n\t"
        "fld DWORD PTR [%c[scale]]\n\t"
        "fmul DWORD PTR [edx]\n\t"
        "fstp DWORD PTR [edi]\n\t"
        "fld DWORD PTR [%c[scale]+4]\n\t"
        "fmul DWORD PTR [edx+4]\n\t"
        "fstp DWORD PTR [edi+4]\n\t"
        "fld DWORD PTR [%c[scale]+8]\n\t"
        "fmul DWORD PTR [edx+8]\n\t"
        "fst DWORD PTR [edi+8]\n\t"
        "fmul DWORD PTR [edi+8]\n\t"
        "fld DWORD PTR [edi]\n\t"
        "fmul DWORD PTR [edi]\n\t"
        "faddp st(1),st\n\t"
        "fld DWORD PTR [edi+4]\n\t"
        "fmul DWORD PTR [edi+4]\n\t"
        "faddp st(1),st\n\t"
        "fsqrt\n\t"
        "fcom DWORD PTR [" NFS_ASM_AT(earlySharedFloatHundred, +0x0, 0x00890fc8) "]\n\t"
        "fnstsw ax\n\t"
        "test ah,5\n\t"
        "jnp 1f\n\t"
        "fcom DWORD PTR [" NFS_ASM_AT(sharedFloat600, +0x0, 0x00891988) "]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x41\n\t"
        "jne 2f\n\t"
        "fstp st(0)\n\t"
        "fld DWORD PTR [" NFS_ASM_AT(sharedFloat600, +0x0, 0x00891988) "]\n\t"
        "2:\n\t"
        "fsub DWORD PTR [" NFS_ASM_AT(earlySharedFloatHundred, +0x0, 0x00890fc8) "]\n\t"
        "mov esi,DWORD PTR [ebx]\n\t"
        "shl esi,5\n\t"
        "mov ecx,DWORD PTR [esi+%c[slots]+0x10]\n\t"
        "fmul DWORD PTR [" NFS_ASM_AT(sharedNumeric0p002, +0x0, 0x00897188) "]\n\t"
        "lea esi,[esi+%c[slots]]\n\t"
        "fst DWORD PTR [edi+0xc]\n\t"
        "fmul DWORD PTR [" NFS_ASM_AT(sharedFloat0p3, +0x0, 0x00894b58) "]\n\t"
        "fadd DWORD PTR [" NFS_ASM_AT(earlySharedFloat0p1, +0x0, 0x00890cd4) "]\n\t"
        "fstp DWORD PTR [edi+0x10]\n\t"
        "mov DWORD PTR [edi+0x20],esi\n\t"
        "mov DWORD PTR [edi+0x24],ecx\n\t"
        "mov eax,1\n\t"
        "jmp 3f\n\t"
        "1:\n\t"
        "fstp st(0)\n\t"
        "xor eax,eax\n\t"
        "3:\n\t"
        "lea esp,[ebp-12]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        "mov esp,ebp\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        :
        : [scale] "i"(math::kImpactShakeScale),
          [slots] "i"(detail::kImpactShakeSlotsOperand));
}

// 64C697..6B7: use the held envelope, but fetch its key fresh. Its wide ST0
// is compared with the rounded strength; equality and unordered both reject.
__attribute__((naked, noipa))
unsigned ExceedsCurrentEnvelope(ImpactEvaluation*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "push ebx\n\t"
        ".cfi_offset 3,-12\n\t"
        "push esi\n\t"
        ".cfi_offset 6,-16\n\t"
        "push edi\n\t"
        ".cfi_offset 7,-20\n\t"
        "and esp,-16\n\t"
        "mov esi,DWORD PTR [ebp+8]\n\t"
        "mov ebx,DWORD PTR [esi+0x20]\n\t"
        "mov ecx,DWORD PTR [esi+0x24]\n\t"
        "test ecx,ecx\n\t"
        "jz 1f\n\t"
        "push DWORD PTR [ebx+0x14]\n\t"
        "call %P[envelope]\n\t"
        "jmp 2f\n\t"
        "1:\n\t"
        "fld DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"
        "2:\n\t"
        "fld DWORD PTR [esi+0x10]\n\t"
        "fcomp st(1)\n\t"
        "fnstsw ax\n\t"
        "fstp st(0)\n\t"
        "test ah,0x41\n\t"
        "setz al\n\t"
        "movzx eax,al\n\t"
        "lea esp,[ebp-12]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        "mov esp,ebp\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : [envelope] "i"(&::nfs::math::tEnvelope_GetValue));
}

// 64C6B9..6F0: normalization's three words remain pending through phase
// multiplication. Arm's duration/period words precede the final FADD/FSTP.
__attribute__((naked, noipa))
void NormalizeAndArmImpact(ImpactEvaluation*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "push ebx\n\t"
        ".cfi_offset 3,-12\n\t"
        "push esi\n\t"
        ".cfi_offset 6,-16\n\t"
        "push edi\n\t"
        ".cfi_offset 7,-20\n\t"
        "and esp,-16\n\t"
        "mov esi,DWORD PTR [ebp+8]\n\t"
        "mov ebx,DWORD PTR [esi+0x20]\n\t"
        "push DWORD PTR [esi+0x10]\n\t"
        "push esi\n\t"
        "lea eax,[esi+0x14]\n\t"
        "push eax\n\t"
        "call %P[normalize]\n\t"
        "fld DWORD PTR [esi+0xc]\n\t"
        "fmul DWORD PTR [" NFS_ASM_AT(rdata_008A89E4, +0x0, 0x008a89e4) "]\n\t"
        "add esp,12\n\t"
        "push 0x413be1e5\n\t"
        "push ecx\n\t"
        "fadd DWORD PTR [" NFS_ASM_AT(sharedFloat0p3, +0x0, 0x00894b58) "]\n\t"
        "lea ecx,[esi+0x14]\n\t"
        "fstp DWORD PTR [esp]\n\t"
        "push ecx\n\t"
        "mov ecx,ebx\n\t"
        "call %P[arm]\n\t"
        "lea esp,[ebp-12]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        "mov esp,ebp\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : [normalize] "i"(&::nfs::math::NormaliseThreeScaled),
            [arm] "i"(&::nfs::math::StoreNegatedTriple));
}

__attribute__((noipa)) void ApplyImpactTarget(CameraImpactShakeTarget* actual) {
    CameraImpactShakeBank::ApplyToBasis(*actual);
}
__attribute__((noipa)) void SubmitImpactRequest(CameraImpactShakeRequest* actual) {
    CameraImpactShakeBank::SubmitImpact(*actual);
}
}  // namespace

CameraImpactShakeSlot* CameraImpactShakeBank::ForCameraKind(int kind) {
    if (kind == 1 || kind == 3) return &At(0);
    if (kind == 2) return &At(1);
    return nullptr;
}
void CameraImpactShakeBank::ApplyToBasis(CameraImpactShakeTarget& actual) {
    if (!SpeedAllowsImpactShake()) return;
    auto* slot = ForCameraKind(actual.kind);
    if (slot == nullptr) return;
    ImpactBasis frame;
    math::tShaker_GetValue(slot, frame.shake);
    void* const basis = actual.basis;
    BuildAndComposeImpactBasis(&frame, basis);
}
void CameraImpactShakeBank::SubmitImpact(CameraImpactShakeRequest& actual) {
    ImpactEvaluation evaluation;
    if (!MeasureImpact(&evaluation, &actual)) return;
    if (!ExceedsCurrentEnvelope(&evaluation)) return;
    NormalizeAndArmImpact(&evaluation);
}

// These fronts lend actual ESP+4 rather than indexing adjacent C++ parameters.
__attribute__((naked, noipa))
void ApplyCameraImpactShake(int, void*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "lea eax,[ebp+8]\n\t"
        "push eax\n\t"
        "call %P[dispatch]\n\t"
        "add esp,4\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : [dispatch] "i"(&ApplyImpactTarget));
}
__attribute__((naked, noipa))
void SubmitCameraImpactShake(int, const float*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "lea eax,[ebp+8]\n\t"
        "push eax\n\t"
        "call %P[dispatch]\n\t"
        "add esp,4\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : [dispatch] "i"(&SubmitImpactRequest));
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x0064c420, nfs::camera::ApplyCameraImpactShake);
NFS_DIAGNOSTIC_CODE(0x0064c420, nfs::camera::ApplyCameraImpactShake);
NFS_BIND_CODE(0x0064c5f0, nfs::camera::SubmitCameraImpactShake);
NFS_DIAGNOSTIC_CODE(0x0064c5f0, nfs::camera::SubmitCameraImpactShake);
