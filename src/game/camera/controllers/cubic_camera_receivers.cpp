#if defined(__i386__)
#include "game/camera/controllers/camera_receiver_records.h"
#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/camera/original_data/camera_mover_slots.h"
#include "game/time/published_clock_ticks.h"
#include "game/race/session/session_race_settings.h"
#include "game/render/postprocess/accumulation_buffer.h"
#include "game/camera/controllers/camera_blend_graph.h"
#include "game/camera/controllers/cubiccameramover.h"
#include "game/camera/controllers/camera_motion_curves.h"

#include "core/hook.h"
#include "game/math/scalar/sine.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
float* MultiplyAdd3IntoFirst(float*, const float*, const float*, float);
void NormaliseThree(float*, const float*);
void CrossIntoFirst(float*, const float*, const float*);
void ComposeTransform(void*, const void*, const float*);
void* eMulVector(void*, const void*, const void*);
float* ClampVectorBetween(float*, const float*, const float*);
float* NFS_THISCALL AccumulateNearbyPull(void*, const float*, const float*);
long double NFS_THISCALL InterpolateKeyedTable(const void*, float);
}
namespace nfs::world { bool NFS_THISCALL AnyEntryEncloses_4741f0(void*); }
namespace nfs::camera {
void* InvertRigidTransform_6bde60(void*, const void*);

// Only fields consumed by this phase are named. These are views into the
// anchor's record and the existing sampled 0xB0 tuning block, not allocations.
// Shared scratch holds the same logical slots across all publication calls.
// Its addresses remain stable when a receiver callback retains a vector.
struct CameraReceiverFrame {
    unsigned char unknown00[0x1b];
    volatile unsigned char linked;
    float lifted;
    float up[3];
    unsigned char unknown2C[4];
    float basis[3];
    unsigned char unknown3C[4];
    float carried[4];
    unsigned char unknown50[0xc];
    float dropped;
    float eye[3];
    unsigned char unknown6C[4];
    float look[3];
    unsigned char unknown7C[0x14];
    float inverse[16];
    unsigned turn;
};
static_assert(offsetof(CameraReceiverFrame, linked) == 0x1b);
static_assert(offsetof(CameraReceiverFrame, basis) == 0x30);
static_assert(offsetof(CameraReceiverFrame, carried) == 0x40);
static_assert(offsetof(CameraReceiverFrame, eye) == 0x60);
static_assert(offsetof(CameraReceiverFrame, inverse) == 0x90);
static_assert(offsetof(CameraReceiverFrame, turn) == 0xd0);

namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> const volatile T& Global(unsigned address) {
    return *reinterpret_cast<const volatile T*>(address);
}
bool IsLinked(short kind) {
    return kind == 2 || kind == 3 || kind == 4 || kind == 6 || kind == 5;
}
using PublishTarget = void NFS_THISCALL(void*, const float*);
constexpr auto kPublishTarget = &PublishCameraMotionTargetVector;
// Private kernels below keep the original x87 operations and the intervals
// with outgoing words already pending. EBP fixes CFA while ESP moves.
__attribute__((naked, noipa))
void BlendRequestedAxis(CubicCameraMover*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "push esi\n\t"
        ".cfi_offset 6,-12\n\t"
        "push edi\n\t"
        ".cfi_offset 7,-16\n\t"
        "sub esp,32\n\t"
        "mov esi,DWORD PTR [ebp+8]\n\t"
        "B46b228_%=:\n\tmov    eax,DWORD PTR [esi+0x80]\n\t"
        "B46b22e_%=:\n\tfld    DWORD PTR [eax+0x4]\n\t"
        "B46b231_%=:\n\tmov    ecx,DWORD PTR [eax]\n\t"
        "B46b233_%=:\n\tfld    DWORD PTR [eax+0x8]\n\t"
        "B46b236_%=:\n\tlea    edi,[eax+0x50]\n\t"
        "B46b239_%=:\n\tfld    st(1)\n\t"
        "B46b23b_%=:\n\tmov    DWORD PTR [esp+0x10],ecx\n\t"
        "B46b23f_%=:\n\tfstp   DWORD PTR [esp+0x14]\n\t"
        "B46b243_%=:\n\tfst    DWORD PTR [esp+0x18]\n\t"
        "B46b247_%=:\n\tfmul   DWORD PTR [edi+0x8]\n\t"
        "B46b24a_%=:\n\tfxch   st(1)\n\t"
        "B46b24c_%=:\n\tfmul   DWORD PTR [edi+0x4]\n\t"
        "B46b24f_%=:\n\tfaddp  st(1),st\n\t"
        "B46b251_%=:\n\tfld    DWORD PTR [esp+0x10]\n\t"
        "B46b255_%=:\n\tfmul   DWORD PTR [edi]\n\t"
        "B46b257_%=:\n\tfaddp  st(1),st\n\t"
        "B46b259_%=:\n\tfcom   DWORD PTR [%c[zero]]\n\t"
        "B46b25f_%=:\n\tfnstsw ax\n\t"
        "B46b261_%=:\n\ttest   ah,0x5\n\t"
        "B46b264_%=:\n\tjp     B46b283_%=\n\t"
        "B46b266_%=:\n\tfmul   DWORD PTR [%c[two]]\n\t"
        "B46b26c_%=:\n\tpush   ecx\n\t"
        "B46b26d_%=:\n\tlea    edx,[esp+0x14]\n\t"
        "B46b271_%=:\n\tmov    eax,edx\n\t"
        "B46b273_%=:\n\tfstp   DWORD PTR [esp]\n\t"
        "B46b276_%=:\n\tpush   edi\n\t"
        "B46b277_%=:\n\tpush   edx\n\t"
        "B46b278_%=:\n\tpush   eax\n\t"
        "B46b279_%=:\n\tcall   %c[combine]\n\t"
        "B46b27e_%=:\n\tadd    esp,0x10\n\t"
        "B46b281_%=:\n\tjmp    B46b285_%=\n\t"
        "B46b283_%=:\n\tfstp   st(0)\n\t"
        "B46b285_%=:\n\tmov    ecx,DWORD PTR [esi+0x80]\n\t"
        "B46b28b_%=:\n\tmov    edx,DWORD PTR [ecx+0x10]\n\t"
        "B46b28e_%=:\n\tmov    eax,edx\n\t"
        "B46b290_%=:\n\tpush   eax\n\t"
        "B46b291_%=:\n\tlea    ecx,[%c[curve]]\n\t"
        "B46b296_%=:\n\tmov    DWORD PTR [esp+0x10],edx\n\t"
        "B46b29a_%=:\n\tcall   %c[sample]\n\t"
        "B46b29f_%=:\n\tfstp   DWORD PTR [esp+0xc]\n\t"
        "B46b2a3_%=:\n\tlea    ecx,[esp+0x10]\n\t"
        "B46b2a7_%=:\n\tpush   ecx\n\t"
        "B46b2a8_%=:\n\tmov    edx,ecx\n\t"
        "B46b2aa_%=:\n\tpush   edx\n\t"
        "B46b2ab_%=:\n\tcall   %c[normalize]\n\t"
        "B46b2b0_%=:\n\tfld    DWORD PTR [esp+0x18]\n\t"
        "B46b2b4_%=:\n\tfmul   DWORD PTR [esp+0x14]\n\t"
        "B46b2b8_%=:\n\tadd    esp,0x4\n\t"
        "B46b2bb_%=:\n\tlea    eax,[esp+0x14]\n\t"
        "B46b2bf_%=:\n\tmov    ecx,eax\n\t"
        "B46b2c1_%=:\n\tfstp   DWORD PTR [esp+0x14]\n\t"
        "B46b2c5_%=:\n\tfld    DWORD PTR [esp+0x18]\n\t"
        "B46b2c9_%=:\n\tfmul   DWORD PTR [esp+0x10]\n\t"
        "B46b2cd_%=:\n\tfstp   DWORD PTR [esp+0x18]\n\t"
        "B46b2d1_%=:\n\tfld    DWORD PTR [esp+0x1c]\n\t"
        "B46b2d5_%=:\n\tfmul   DWORD PTR [esp+0x10]\n\t"
        "B46b2d9_%=:\n\tfstp   DWORD PTR [esp+0x1c]\n\t"
        "B46b2dd_%=:\n\tfld    DWORD PTR [%c[one]]\n\t"
        "B46b2e3_%=:\n\tfsub   DWORD PTR [esp+0x10]\n\t"
        "B46b2e7_%=:\n\tfstp   DWORD PTR [esp]\n\t"
        "B46b2ea_%=:\n\tpush   edi\n\t"
        "B46b2eb_%=:\n\tpush   eax\n\t"
        "B46b2ec_%=:\n\tpush   ecx\n\t"
        "B46b2ed_%=:\n\tcall   %c[combine]\n\t"
        "B46b2f2_%=:\n\tmov    eax,DWORD PTR [esi+0xa8]\n\t"
        "B46b2f8_%=:\n\tmov    edx,DWORD PTR [%c[clock]]\n\t"
        "B46b2fe_%=:\n\tsub    edx,eax\n\t"
        "B46b300_%=:\n\tmov    DWORD PTR [esp+0x1c],edx\n\t"
        "B46b304_%=:\n\tfild   DWORD PTR [esp+0x1c]\n\t"
        "B46b308_%=:\n\tadd    esp,0x10\n\t"
        "B46b30b_%=:\n\tfmul   DWORD PTR [%c[rate]]\n\t"
        "B46b311_%=:\n\tfmul   DWORD PTR [%c[half]]\n\t"
        "B46b317_%=:\n\tfsubr  DWORD PTR [%c[one]]\n\t"
        "B46b31d_%=:\n\tfst    DWORD PTR [esp+0xc]\n\t"
        "B46b321_%=:\n\tfcomp  DWORD PTR [%c[zero]]\n\t"
        "B46b327_%=:\n\tfnstsw ax\n\t"
        "B46b329_%=:\n\ttest   ah,0x41\n\t"
        "B46b32c_%=:\n\tjne    B46b39a_%=\n\t"
        "B46b32e_%=:\n\tfld    DWORD PTR [esp+0xc]\n\t"
        "B46b332_%=:\n\tfld    DWORD PTR [%c[one]]\n\t"
        "B46b338_%=:\n\tfcomp  DWORD PTR [esp+0xc]\n\t"
        "B46b33c_%=:\n\tfnstsw ax\n\t"
        "B46b33e_%=:\n\ttest   ah,0x5\n\t"
        "B46b341_%=:\n\tjp     B46b34b_%=\n\t"
        "B46b343_%=:\n\tfstp   st(0)\n\t"
        "B46b345_%=:\n\tfld    DWORD PTR [%c[one]]\n\t"
        "B46b34b_%=:\n\tfmul   DWORD PTR [esp+0x18]\n\t"
        "B46b34f_%=:\n\tmov    eax,DWORD PTR [esi+0x80]\n\t"
        "B46b355_%=:\n\tlea    ecx,[esp+0x10]\n\t"
        "B46b359_%=:\n\tpush   ecx\n\t"
        "B46b35a_%=:\n\tmov    ecx,DWORD PTR [esi+0x90]\n\t"
        "B46b360_%=:\n\tfstp   DWORD PTR [esp+0x1c]\n\t"
        "B46b364_%=:\n\tfld    DWORD PTR [eax+0x58]\n\t"
        "B46b367_%=:\n\tfld    st(0)\n\t"
        "B46b369_%=:\n\tfmul   st,st(1)\n\t"
        "B46b36b_%=:\n\tfsubr  DWORD PTR [%c[one]]\n\t"
        "B46b371_%=:\n\tfmul   DWORD PTR [esp+0x1c]\n\t"
        "B46b375_%=:\n\tfstp   DWORD PTR [esp+0x1c]\n\t"
        "B46b379_%=:\n\tfstp   st(0)\n\t"
        "B46b37b_%=:\n\tcall   %c[publish]\n\t"
        "jmp BlendDone_%=\n\tB46b39a_%=:\n\tfld DWORD PTR [%c[zero]]\n\tjmp B46b34b_%=\n\tBlendDone_%=:\n\t"
        "lea esp,[ebp-8]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        : : [zero] "i"(NFS_AT(sharedFloatZero)), [two] "i"(NFS_AT(earlySharedFloatNegativeTwo)),
            [curve] "i"(BlendGraph()), [sample] "i"(&math::InterpolateKeyedTable),
            [combine] "i"(&math::MultiplyAdd3IntoFirst), [normalize] "i"(&math::NormaliseThree),
            [clock] "i"(NFS_AT(publishedWorldClockTicks)), [rate] "i"(NFS_AT(sharedQuarterMillisecond)),
            [publish] "i"(kPublishTarget),
            [half] "i"(NFS_AT(cameraCurveHalfRecord)), [one] "i"(NFS_AT(sharedUnitAndBaseInterface)) : "memory");
}

__attribute__((naked, noipa))
void BuildAimBasis(CubicCameraMover*, float*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "push ebx\n\t"
        ".cfi_offset 3,-12\n\t"
        "push esi\n\t"
        ".cfi_offset 6,-16\n\t"
        "push edi\n\t"
        ".cfi_offset 7,-20\n\t"
        "sub esp,32\n\t"
        "mov ecx,DWORD PTR [ebp+8]\n\t"
        "mov DWORD PTR [esp+12],ecx\n\t"
        "mov esi,DWORD PTR [ebp+12]\n\t"
        "M46b46c_%=:\n\tmov    eax,DWORD PTR [ecx+0x90]\n\t"
        "M46b472_%=:\n\tfld    DWORD PTR [eax+0x58]\n\t"
        "M46b475_%=:\n\tmov    edx,DWORD PTR [eax]\n\t"
        "M46b477_%=:\n\tfld    DWORD PTR [eax+0x2c]\n\t"
        "M46b47a_%=:\n\tlea    edi,[esi+0x10]\n\t"
        "M46b47d_%=:\n\tlea    ebx,[esi+0x20]\n\t"
        "M46b480_%=:\n\tfstp   DWORD PTR [esp+0x14]\n\t"
        "M46b484_%=:\n\tlea    eax,[esp+0x10]\n\t"
        "M46b488_%=:\n\tpush   eax\n\t"
        "M46b489_%=:\n\tfstp   DWORD PTR [esp+0x1c]\n\t"
        "M46b48d_%=:\n\tpush   esi\n\t"
        "M46b48e_%=:\n\tmov    DWORD PTR [esp+0x18],edx\n\t"
        "M46b492_%=:\n\tcall   %c[normalize]\n\t"
        "M46b497_%=:\n\tpush   esi\n\t"
        "M46b498_%=:\n\tpush   ebx\n\t"
        "M46b499_%=:\n\tpush   edi\n\t"
        "M46b49a_%=:\n\tcall   %c[cross]\n\t"
        "M46b49f_%=:\n\tpush   edi\n\t"
        "M46b4a0_%=:\n\tpush   esi\n\t"
        "M46b4a1_%=:\n\tpush   ebx\n\t"
        "M46b4a2_%=:\n\tcall   %c[cross]\n\t"
        "M46b4a7_%=:\n\tmov    ecx,DWORD PTR [esp+0x2c]\n\t"
        "M46b4ab_%=:\n\tmov    eax,DWORD PTR [ecx+0x80]\n\t"
        "M46b4b1_%=:\n\tfld    DWORD PTR [eax+0x24]\n\t"
        "M46b4b4_%=:\n\tmov    edx,DWORD PTR [eax+0x20]\n\t"
        "M46b4b7_%=:\n\tfld    DWORD PTR [eax+0x28]\n\t"
        "M46b4ba_%=:\n\tadd    esp,0x20\n\t"
        "M46b4bd_%=:\n\tadd    eax,0x20\n\t"
        "M46b4c0_%=:\n\tfxch   st(1)\n\t"
        "M46b4c2_%=:\n\tfstp   DWORD PTR [esi+0x34]\n\t"
        "M46b4c5_%=:\n\tmov    DWORD PTR [esi+0x30],edx\n\t"
        "M46b4c8_%=:\n\tmov    DWORD PTR [esi+0x3c],0x3f800000\n\t"
        "M46b4cf_%=:\n\tfstp   DWORD PTR [esi+0x38]\n\t"
        "lea esp,[ebp-12]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        "pop ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        : : [normalize] "i"(&math::NormaliseThree), [cross] "i"(&math::CrossIntoFirst) : "memory");
}

__attribute__((naked, noipa))
void ReflectMatrixRows(float*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "mov ebp,esp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "push esi\n\t"
        ".cfi_offset 6,-12\n\t"
        "push edi\n\t"
        ".cfi_offset 7,-16\n\t"
        "sub esp,32\n\t"
        "mov esi,DWORD PTR [ebp+8]\n\t"
        "R46b508_%=:\n\tfld    DWORD PTR [esi+0x14]\n\t"
        "R46b50b_%=:\n\tmov    eax,DWORD PTR [esi+0x1c]\n\t"
        "R46b50e_%=:\n\tfld    DWORD PTR [esi+0x18]\n\t"
        "R46b511_%=:\n\tmov    DWORD PTR [esp+0xc],eax\n\t"
        "R46b515_%=:\n\tfld    DWORD PTR [esi+0x10]\n\t"
        "R46b518_%=:\n\tfmul   DWORD PTR [%c[negativeOne]]\n\t"
        "R46b51e_%=:\n\tfstp   DWORD PTR [esi+0x10]\n\t"
        "R46b521_%=:\n\tfxch   st(1)\n\t"
        "R46b523_%=:\n\tfmul   DWORD PTR [%c[negativeOne]]\n\t"
        "R46b529_%=:\n\tfstp   DWORD PTR [esi+0x14]\n\t"
        "R46b52c_%=:\n\tfmul   DWORD PTR [%c[negativeOne]]\n\t"
        "R46b532_%=:\n\tfstp   DWORD PTR [esi+0x18]\n\t"
        "R46b535_%=:\n\tfld    DWORD PTR [esp+0xc]\n\t"
        "R46b539_%=:\n\tfmul   DWORD PTR [%c[negativeOne]]\n\t"
        "R46b53f_%=:\n\tfstp   DWORD PTR [esi+0x1c]\n\t"
        "R46b542_%=:\n\tmov    ecx,DWORD PTR [esi+0x2c]\n\t"
        "R46b545_%=:\n\tfld    DWORD PTR [esi+0x24]\n\t"
        "R46b548_%=:\n\tmov    DWORD PTR [esp+0xc],ecx\n\t"
        "R46b54c_%=:\n\tfld    DWORD PTR [esi+0x28]\n\t"
        "R46b54f_%=:\n\tfld    DWORD PTR [esi+0x20]\n\t"
        "R46b552_%=:\n\tfmul   DWORD PTR [%c[negativeOne]]\n\t"
        "R46b558_%=:\n\tfstp   DWORD PTR [esi+0x20]\n\t"
        "R46b55b_%=:\n\tfxch   st(1)\n\t"
        "R46b55d_%=:\n\tfmul   DWORD PTR [%c[negativeOne]]\n\t"
        "R46b563_%=:\n\tfstp   DWORD PTR [esi+0x24]\n\t"
        "R46b566_%=:\n\tfmul   DWORD PTR [%c[negativeOne]]\n\t"
        "R46b56c_%=:\n\tfstp   DWORD PTR [esi+0x28]\n\t"
        "R46b56f_%=:\n\tfld    DWORD PTR [esp+0xc]\n\t"
        "R46b573_%=:\n\tfmul   DWORD PTR [%c[negativeOne]]\n\t"
        "R46b579_%=:\n\tfstp   DWORD PTR [esi+0x2c]\n\t"
        "lea esp,[ebp-8]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        : : [negativeOne] "i"(NFS_AT(earlySharedFloatNegativeOne)) : "memory");
}

// Native 47cf84..47cffe. The carried-motion flag is read while the
// inverse-transform packet is still pending.
__attribute__((naked, noipa))
void TransformCarriedMotion(CameraReceiverFrame*, CubicCameraMover*,
    const CameraReceiverRecord*, const float*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-8\n\t"
        "push esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-12\n\t"
        "push edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-16\n\t"
        "push ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-20\n\t"
        "mov ebp,DWORD PTR [esp+20]\n\t"
        "mov esi,DWORD PTR [esp+24]\n\t"
        "mov ebx,DWORD PTR [esp+28]\n\t"
        "mov edi,DWORD PTR [esp+32]\n\t"
        "push edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "lea ecx,[ebp+0x90]\n\t"
        "push ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[inverse]\n\t"
        "mov al,BYTE PTR [esi+0xa0]\n\t"
        "add esp,8\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "test al,al\n\t"
        "PTransformCarriedMotion47cf9d_%=:\n\t"
        "mov    DWORD PTR [ebp+0x40],0x0\n\t"
        "PTransformCarriedMotion47cfa5_%=:\n\t"
        "mov    DWORD PTR [ebp+0x44],0x0\n\t"
        "PTransformCarriedMotion47cfad_%=:\n\t"
        "mov    DWORD PTR [ebp+0x48],0x0\n\t"
        "PTransformCarriedMotion47cfb5_%=:\n\t"
        "mov    DWORD PTR [ebp+0x4c],0x0\n\t"
        "PTransformCarriedMotion47cfbd_%=:\n\t"
        "je     PTransformCarriedMotion47cfff_%=\n\t"
        "PTransformCarriedMotion47cfbf_%=:\n\t"
        "mov    eax,DWORD PTR [esi+0xe0]\n\t"
        "PTransformCarriedMotion47cfc5_%=:\n\t"
        "fld    DWORD PTR [eax+0x24]\n\t"
        "PTransformCarriedMotion47cfc8_%=:\n\t"
        "mov    edx,DWORD PTR [eax+0x20]\n\t"
        "PTransformCarriedMotion47cfcb_%=:\n\t"
        "fld    DWORD PTR [eax+0x28]\n\t"
        "PTransformCarriedMotion47cfce_%=:\n\t"
        "add    eax,0x20\n\t"
        "PTransformCarriedMotion47cfd1_%=:\n\t"
        "lea    eax,[ebp+0x40]\n\t"
        "PTransformCarriedMotion47cfd5_%=:\n\t"
        "fxch   st(1)\n\t"
        "PTransformCarriedMotion47cfd7_%=:\n\t"
        "push   eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PTransformCarriedMotion47cfd8_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x44]\n\t"
        "PTransformCarriedMotion47cfdc_%=:\n\t"
        "lea    ecx,[ebp+0x90]\n\t"
        "PTransformCarriedMotion47cfe3_%=:\n\t"
        "mov    DWORD PTR [ebp+0x40],edx\n\t"
        "PTransformCarriedMotion47cfe7_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x48]\n\t"
        "PTransformCarriedMotion47cfeb_%=:\n\t"
        "push   ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PTransformCarriedMotion47cfec_%=:\n\t"
        "mov    edx,eax\n\t"
        "PTransformCarriedMotion47cfee_%=:\n\t"
        "push   edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PTransformCarriedMotion47cfef_%=:\n\t"
        "mov    DWORD PTR [ebp+0x4c],0x0\n\t"
        "PTransformCarriedMotion47cff7_%=:\n\t"
        "call %c[transform]\n\t"
        "PTransformCarriedMotion47cffc_%=:\n\t"
        "add    esp,0xc\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "PTransformCarriedMotion47cfff_%=:\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : [inverse] "i"(&InvertRigidTransform_6bde60),
            [transform] "i"(&math::eMulVector) : "memory");
}

// Native 47cfff..47d05c; one own scratch publication phase.
__attribute__((naked, noipa))
unsigned ReadRecordBasis(CameraReceiverFrame*, CubicCameraMover*,
    const CameraReceiverRecord*, const CameraReceiverTuning*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-8\n\t"
        "push esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-12\n\t"
        "push edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-16\n\t"
        "push ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-20\n\t"
        "mov ebp,DWORD PTR [esp+20]\n\t"
        "mov esi,DWORD PTR [esp+24]\n\t"
        "mov ebx,DWORD PTR [esp+28]\n\t"
        "mov edi,DWORD PTR [esp+32]\n\t"
        "PReadRecordBasis47cfff_%=:\n\t"
        "mov    al,BYTE PTR [%c[overrideByte]]\n\t"
        "PReadRecordBasis47d004_%=:\n\t"
        "test   al,al\n\t"
        "PReadRecordBasis47d006_%=:\n\t"
        "jne    PReadRecordBasis47d011_%=\n\t"
        "PReadRecordBasis47d008_%=:\n\t"
        "mov    eax,DWORD PTR [%c[overrideWord]]\n\t"
        "PReadRecordBasis47d00d_%=:\n\t"
        "test   eax,eax\n\t"
        "PReadRecordBasis47d00f_%=:\n\t"
        "je     PReadRecordBasis47d036_%=\n\t"
        "PReadRecordBasis47d011_%=:\n\t"
        "mov    eax,DWORD PTR [%c[defaultX]]\n\t"
        "PReadRecordBasis47d016_%=:\n\t"
        "mov    ecx,DWORD PTR [%c[defaultY]]\n\t"
        "PReadRecordBasis47d01c_%=:\n\t"
        "mov    edx,DWORD PTR [%c[defaultZ]]\n\t"
        "PReadRecordBasis47d022_%=:\n\t"
        "mov    edi,DWORD PTR [%c[defaultTurn]]\n\t"
        "PReadRecordBasis47d028_%=:\n\t"
        "mov    DWORD PTR [ebp+0x30],eax\n\t"
        "PReadRecordBasis47d02c_%=:\n\t"
        "mov    DWORD PTR [ebp+0x34],ecx\n\t"
        "PReadRecordBasis47d030_%=:\n\t"
        "mov    DWORD PTR [ebp+0x38],edx\n\t"
        "PReadRecordBasis47d034_%=:\n\t"
        "jmp    PReadRecordBasis47d05d_%=\n\t"
        "PReadRecordBasis47d036_%=:\n\t"
        "mov    eax,DWORD PTR [ebx+0x4]\n\t"
        "PReadRecordBasis47d039_%=:\n\t"
        "mov    ecx,DWORD PTR [ebx+0xc]\n\t"
        "PReadRecordBasis47d03c_%=:\n\t"
        "mov    edx,DWORD PTR [ebx+0x8]\n\t"
        "PReadRecordBasis47d03f_%=:\n\t"
        "mov    DWORD PTR [ebp+0x30],eax\n\t"
        "PReadRecordBasis47d043_%=:\n\t"
        "lea    eax,[ebp+0x30]\n\t"
        "PReadRecordBasis47d047_%=:\n\t"
        "mov    DWORD PTR [ebp+0x34],ecx\n\t"
        "PReadRecordBasis47d04b_%=:\n\t"
        "push   eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PReadRecordBasis47d04c_%=:\n\t"
        "mov    ecx,esi\n\t"
        "PReadRecordBasis47d04e_%=:\n\t"
        "mov    DWORD PTR [ebp+0x38],edx\n\t"
        "PReadRecordBasis47d052_%=:\n\t"
        "call %c[scale]\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "PReadRecordBasis47d057_%=:\n\t"
        "xor    edi,edi\n\t"
        "PReadRecordBasis47d059_%=:\n\t"
        "mov    di,WORD PTR [ebx+0x2]\n\t"
        "PReadRecordBasis47d05d_%=:\n\t"
        "mov eax,edi\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : [overrideByte] "i"(::nfs::race::SessionRaceSettings::Address(offsetof(::nfs::race::SessionRaceSettings, unk_42))),
            [overrideWord] "i"(NFS_AT(cubicCameraDefaultBasisOverride)),
            [defaultX] "i"(NFS_AT(data_008EE120)),
            [defaultY] "i"(NFS_AT(data_008EE124)),
            [defaultZ] "i"(NFS_AT(data_008EE128)),
            [defaultTurn] "i"(NFS_AT(cubicCameraDefaultTurnWord)),
            [scale] "i"(&CubicCameraMover::ScaleByCurveEntry) : "memory");
}

// Native 47d05d..47d0ab; one own scratch publication phase.
__attribute__((naked, noipa))
void LiftRecordBasis(CameraReceiverFrame*, CubicCameraMover*,
    const CameraReceiverRecord*, const CameraReceiverTuning*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-8\n\t"
        "push esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-12\n\t"
        "push edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-16\n\t"
        "push ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-20\n\t"
        "mov ebp,DWORD PTR [esp+20]\n\t"
        "mov esi,DWORD PTR [esp+24]\n\t"
        "mov ebx,DWORD PTR [esp+28]\n\t"
        "mov edi,DWORD PTR [esp+32]\n\t"
        "mov edi,DWORD PTR [ebp+0xd0]\n\t"
        "PLiftRecordBasis47d05d_%=:\n\t"
        "push   edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PLiftRecordBasis47d05e_%=:\n\t"
        "call %c[sine]\n\t"
        "PLiftRecordBasis47d063_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x1c]\n\t"
        "PLiftRecordBasis47d067_%=:\n\t"
        "push   edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PLiftRecordBasis47d068_%=:\n\t"
        "call %c[cosine]\n\t"
        "PLiftRecordBasis47d06d_%=:\n\t"
        "fdivr  DWORD PTR [ebp+0x1c]\n\t"
        "PLiftRecordBasis47d071_%=:\n\t"
        "mov    al,BYTE PTR [ebp+0x1b]\n\t"
        "PLiftRecordBasis47d075_%=:\n\t"
        "add    esp,0x8\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "PLiftRecordBasis47d078_%=:\n\t"
        "test   al,al\n\t"
        "PLiftRecordBasis47d07a_%=:\n\t"
        "je     PLiftRecordBasis47d092_%=\n\t"
        "PLiftRecordBasis47d07c_%=:\n\t"
        "fmul   DWORD PTR [ebp+0x30]\n\t"
        "PLiftRecordBasis47d080_%=:\n\t"
        "mov    DWORD PTR [ebp+0x5c],0x0\n\t"
        "PLiftRecordBasis47d088_%=:\n\t"
        "fadd   DWORD PTR [ebp+0x38]\n\t"
        "PLiftRecordBasis47d08c_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x1c]\n\t"
        "PLiftRecordBasis47d090_%=:\n\t"
        "jmp    PLiftRecordBasis47d0ac_%=\n\t"
        "PLiftRecordBasis47d092_%=:\n\t"
        "fld    DWORD PTR [ebp+0x38]\n\t"
        "PLiftRecordBasis47d096_%=:\n\t"
        "fsub   st,st(1)\n\t"
        "PLiftRecordBasis47d098_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x1c]\n\t"
        "PLiftRecordBasis47d09c_%=:\n\t"
        "fstp   st(0)\n\t"
        "PLiftRecordBasis47d09e_%=:\n\t"
        "fld    DWORD PTR [ebp+0x30]\n\t"
        "PLiftRecordBasis47d0a2_%=:\n\t"
        "fadd   DWORD PTR [%c[one]]\n\t"
        "PLiftRecordBasis47d0a8_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x5c]\n\t"
        "PLiftRecordBasis47d0ac_%=:\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : [sine] "i"(&math::SineOfPackedAngle),
            [cosine] "i"(&math::CosineOfPackedAngle),
            [one] "i"(NFS_AT(sharedUnitAndBaseInterface)) : "memory");
}

// Owner-requested tuning: braking may return a rear chase eye to its prepared
// base/resting reference, but not pull it closer. Existing damping is retained.
__attribute__((noipa))
void LimitChaseBrakingApproach(CameraReceiverFrame* frame,
                              const CubicCameraMover* owner) {
    const auto* fields = static_cast<const volatile CubicCameraMover*>(owner);
    if (frame->linked != 0 && fields->field_a1 == 0 &&
        frame->basis[0] < 0.0f && frame->eye[0] > 0.0f) {
        frame->eye[0] = 0.0f;
    }
}

// Native 47d0af..47d118; one own scratch publication phase.
__attribute__((naked, noipa))
void PublishEyeTarget(CameraReceiverFrame*, CubicCameraMover*,
    const CameraReceiverRecord*, const CameraReceiverTuning*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-8\n\t"
        "push esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-12\n\t"
        "push edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-16\n\t"
        "push ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-20\n\t"
        "mov ebp,DWORD PTR [esp+20]\n\t"
        "mov esi,DWORD PTR [esp+24]\n\t"
        "mov ebx,DWORD PTR [esp+28]\n\t"
        "mov edi,DWORD PTR [esp+32]\n\t"
        "PPublishEyeTarget47d0af_%=:\n\t"
        "fld    DWORD PTR [ebp+0x40]\n\t"
        "PPublishEyeTarget47d0b3_%=:\n\t"
        "fmul   DWORD PTR [edi+0x40]\n\t"
        "PPublishEyeTarget47d0b6_%=:\n\t"
        "lea    ecx,[edi+0x60]\n\t"
        "PPublishEyeTarget47d0b9_%=:\n\t"
        "push   ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PPublishEyeTarget47d0ba_%=:\n\t"
        "lea    edx,[edi+0x50]\n\t"
        "PPublishEyeTarget47d0bd_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x60]\n\t"
        "PPublishEyeTarget47d0c1_%=:\n\t"
        "push   edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PPublishEyeTarget47d0c2_%=:\n\t"
        "fld    DWORD PTR [ebp+0x44]\n\t"
        "PPublishEyeTarget47d0c6_%=:\n\t"
        "lea    eax,[ebp+0x60]\n\t"
        "PPublishEyeTarget47d0ca_%=:\n\t"
        "fmul   DWORD PTR [edi+0x44]\n\t"
        "PPublishEyeTarget47d0cd_%=:\n\t"
        "push   eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PPublishEyeTarget47d0ce_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x64]\n\t"
        "PPublishEyeTarget47d0d2_%=:\n\t"
        "fld    DWORD PTR [ebp+0x48]\n\t"
        "PPublishEyeTarget47d0d6_%=:\n\t"
        "fmul   DWORD PTR [edi+0x48]\n\t"
        "PPublishEyeTarget47d0d9_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x68]\n\t"
        "PPublishEyeTarget47d0dd_%=:\n\t"
        "call %c[clamp]\n\t"
        // Clamp arguments remain pending; x87 is empty after the three stores.
        "push esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[limitApproach]\n\t"
        "add esp,8\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "PPublishEyeTarget47d0e2_%=:\n\t"
        "fld    DWORD PTR [ebp+0x60]\n\t"
        "PPublishEyeTarget47d0e6_%=:\n\t"
        "add    esp,0xc\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "PPublishEyeTarget47d0e9_%=:\n\t"
        "fadd   DWORD PTR [ebp+0x30]\n\t"
        "PPublishEyeTarget47d0ed_%=:\n\t"
        "lea    ecx,[ebp+0x60]\n\t"
        "PPublishEyeTarget47d0f1_%=:\n\t"
        "push   ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PPublishEyeTarget47d0f2_%=:\n\t"
        "mov    ecx,DWORD PTR [esi+0x88]\n\t"
        "PPublishEyeTarget47d0f8_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x60]\n\t"
        "PPublishEyeTarget47d0fc_%=:\n\t"
        "fld    DWORD PTR [ebp+0x64]\n\t"
        "PPublishEyeTarget47d100_%=:\n\t"
        "fadd   DWORD PTR [ebp+0x34]\n\t"
        "PPublishEyeTarget47d104_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x64]\n\t"
        "PPublishEyeTarget47d108_%=:\n\t"
        "fld    DWORD PTR [ebp+0x68]\n\t"
        "PPublishEyeTarget47d10c_%=:\n\t"
        "fadd   DWORD PTR [ebp+0x38]\n\t"
        "PPublishEyeTarget47d110_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x68]\n\t"
        "PPublishEyeTarget47d114_%=:\n\t"
        "call %c[publish]\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "PPublishEyeTarget47d119_%=:\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : [clamp] "i"(&math::ClampVectorBetween),
            [limitApproach] "i"(&LimitChaseBrakingApproach),
            [publish] "i"(kPublishTarget) : "memory");
}

// Native 47d119..47d18d; one own scratch publication phase.
__attribute__((naked, noipa))
void PublishLookTarget(CameraReceiverFrame*, CubicCameraMover*,
    const CameraReceiverRecord*, const CameraReceiverTuning*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-8\n\t"
        "push esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-12\n\t"
        "push edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-16\n\t"
        "push ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-20\n\t"
        "mov ebp,DWORD PTR [esp+20]\n\t"
        "mov esi,DWORD PTR [esp+24]\n\t"
        "mov ebx,DWORD PTR [esp+28]\n\t"
        "mov edi,DWORD PTR [esp+32]\n\t"
        "PPublishLookTarget47d119_%=:\n\t"
        "fld    DWORD PTR [ebp+0x40]\n\t"
        "PPublishLookTarget47d11d_%=:\n\t"
        "lea    edx,[edi+0x90]\n\t"
        "PPublishLookTarget47d123_%=:\n\t"
        "fmul   DWORD PTR [edi+0x70]\n\t"
        "PPublishLookTarget47d126_%=:\n\t"
        "push   edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PPublishLookTarget47d127_%=:\n\t"
        "lea    eax,[edi+0x80]\n\t"
        "PPublishLookTarget47d12d_%=:\n\t"
        "push   eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PPublishLookTarget47d12e_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x70]\n\t"
        "PPublishLookTarget47d132_%=:\n\t"
        "lea    ecx,[ebp+0x70]\n\t"
        "PPublishLookTarget47d136_%=:\n\t"
        "fld    DWORD PTR [ebp+0x44]\n\t"
        "PPublishLookTarget47d13a_%=:\n\t"
        "push   ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PPublishLookTarget47d13b_%=:\n\t"
        "fmul   DWORD PTR [edi+0x74]\n\t"
        "PPublishLookTarget47d13e_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x74]\n\t"
        "PPublishLookTarget47d145_%=:\n\t"
        "fld    DWORD PTR [ebp+0x48]\n\t"
        "PPublishLookTarget47d149_%=:\n\t"
        "fmul   DWORD PTR [edi+0x78]\n\t"
        "PPublishLookTarget47d14c_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x78]\n\t"
        "PPublishLookTarget47d153_%=:\n\t"
        "call %c[clamp]\n\t"
        "PPublishLookTarget47d158_%=:\n\t"
        "fld    DWORD PTR [ebp+0x70]\n\t"
        "PPublishLookTarget47d15c_%=:\n\t"
        "mov    edx,DWORD PTR [ebp+0x74]\n\t"
        "PPublishLookTarget47d163_%=:\n\t"
        "fadd   DWORD PTR [ebp+0x5c]\n\t"
        "PPublishLookTarget47d167_%=:\n\t"
        "mov    ecx,DWORD PTR [esi+0x8c]\n\t"
        "PPublishLookTarget47d16d_%=:\n\t"
        "add    esp,0xc\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "PPublishLookTarget47d170_%=:\n\t"
        "lea    eax,[ebp+0x70]\n\t"
        "PPublishLookTarget47d174_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x70]\n\t"
        "PPublishLookTarget47d178_%=:\n\t"
        "push   eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PPublishLookTarget47d179_%=:\n\t"
        "fld    DWORD PTR [ebp+0x78]\n\t"
        "PPublishLookTarget47d17d_%=:\n\t"
        "mov    DWORD PTR [ebp+0x74],edx\n\t"
        "PPublishLookTarget47d181_%=:\n\t"
        "fadd   DWORD PTR [ebp+0x1c]\n\t"
        "PPublishLookTarget47d185_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x78]\n\t"
        "PPublishLookTarget47d189_%=:\n\t"
        "call %c[publish]\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "PPublishLookTarget47d18e_%=:\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : [clamp] "i"(&math::ClampVectorBetween),
            [publish] "i"(kPublishTarget) : "memory");
}

// Native 47d18e..47d274; one own scratch publication phase.
__attribute__((naked, noipa))
void PublishUpTarget(CameraReceiverFrame*, CubicCameraMover*,
    const CameraReceiverRecord*, const CameraReceiverTuning*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-8\n\t"
        "push esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-12\n\t"
        "push edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-16\n\t"
        "push ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-20\n\t"
        "mov ebp,DWORD PTR [esp+20]\n\t"
        "mov esi,DWORD PTR [esp+24]\n\t"
        "mov ebx,DWORD PTR [esp+28]\n\t"
        "mov edi,DWORD PTR [esp+32]\n\t"
        "PPublishUpTarget47d18e_%=:\n\t"
        "cmp    WORD PTR [ebx+0x18],0x0\n\t"
        "PPublishUpTarget47d193_%=:\n\t"
        "mov    DWORD PTR [ebp+0x20],0x0\n\t"
        "PPublishUpTarget47d19b_%=:\n\t"
        "mov    DWORD PTR [ebp+0x24],0x0\n\t"
        "PPublishUpTarget47d1a3_%=:\n\t"
        "mov    DWORD PTR [ebp+0x28],0x3f800000\n\t"
        "PPublishUpTarget47d1ab_%=:\n\t"
        "je     PPublishUpTarget47d209_%=\n\t"
        "PPublishUpTarget47d1ad_%=:\n\t"
        "mov    eax,DWORD PTR [esi+0xe0]\n\t"
        "PPublishUpTarget47d1b3_%=:\n\t"
        "fld    DWORD PTR [edi+0x10]\n\t"
        "PPublishUpTarget47d1b6_%=:\n\t"
        "fmul   DWORD PTR [eax+0x20]\n\t"
        "PPublishUpTarget47d1b9_%=:\n\t"
        "add    eax,0x20\n\t"
        "PPublishUpTarget47d1bc_%=:\n\t"
        "fld    DWORD PTR [edi+0x14]\n\t"
        "PPublishUpTarget47d1bf_%=:\n\t"
        "lea    edx,[edi+0x30]\n\t"
        "PPublishUpTarget47d1c2_%=:\n\t"
        "fmul   DWORD PTR [eax+0x4]\n\t"
        "PPublishUpTarget47d1c5_%=:\n\t"
        "push   edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PPublishUpTarget47d1c6_%=:\n\t"
        "fld    DWORD PTR [edi+0x18]\n\t"
        "PPublishUpTarget47d1c9_%=:\n\t"
        "add    edi,0x20\n\t"
        "PPublishUpTarget47d1cc_%=:\n\t"
        "fmul   DWORD PTR [eax+0x8]\n\t"
        "PPublishUpTarget47d1cf_%=:\n\t"
        "lea    eax,[ebp+0x20]\n\t"
        "PPublishUpTarget47d1d3_%=:\n\t"
        "push   edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PPublishUpTarget47d1d4_%=:\n\t"
        "push   eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PPublishUpTarget47d1d5_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x38]\n\t"
        "PPublishUpTarget47d1d9_%=:\n\t"
        "fxch   st(1)\n\t"
        "PPublishUpTarget47d1db_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x80]\n\t"
        "PPublishUpTarget47d1e2_%=:\n\t"
        "mov    ecx,DWORD PTR [ebp+0x80]\n\t"
        "PPublishUpTarget47d1e9_%=:\n\t"
        "fld    DWORD PTR [ebp+0x38]\n\t"
        "PPublishUpTarget47d1ed_%=:\n\t"
        "mov    DWORD PTR [ebp+0x20],ecx\n\t"
        "PPublishUpTarget47d1f1_%=:\n\t"
        "fadd   DWORD PTR [%c[one]]\n\t"
        "PPublishUpTarget47d1f7_%=:\n\t"
        "fxch   st(1)\n\t"
        "PPublishUpTarget47d1f9_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x24]\n\t"
        "PPublishUpTarget47d1fd_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x28]\n\t"
        "PPublishUpTarget47d201_%=:\n\t"
        "call %c[clamp]\n\t"
        "PPublishUpTarget47d206_%=:\n\t"
        "add    esp,0xc\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "PPublishUpTarget47d209_%=:\n\t"
        "mov    ecx,DWORD PTR [esi+0x80]\n\t"
        "PPublishUpTarget47d20f_%=:\n\t"
        "fld    DWORD PTR [ecx+0x10]\n\t"
        "PPublishUpTarget47d212_%=:\n\t"
        "fcomp  DWORD PTR [%c[pullThreshold]]\n\t"
        "PPublishUpTarget47d218_%=:\n\t"
        "fnstsw ax\n\t"
        "PPublishUpTarget47d21a_%=:\n\t"
        "test   ah,0x41\n\t"
        "PPublishUpTarget47d21d_%=:\n\t"
        "jne    PPublishUpTarget47d255_%=\n\t"
        "PPublishUpTarget47d21f_%=:\n\t"
        "mov    eax,ecx\n\t"
        "PPublishUpTarget47d221_%=:\n\t"
        "push   eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PPublishUpTarget47d222_%=:\n\t"
        "add    eax,0x20\n\t"
        "PPublishUpTarget47d225_%=:\n\t"
        "push   eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PPublishUpTarget47d226_%=:\n\t"
        "mov    ecx,esi\n\t"
        "PPublishUpTarget47d228_%=:\n\t"
        "call %c[pull]\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "PPublishUpTarget47d22d_%=:\n\t"
        "fld    DWORD PTR [eax+0x4]\n\t"
        "PPublishUpTarget47d230_%=:\n\t"
        "fld    DWORD PTR [eax+0x8]\n\t"
        "PPublishUpTarget47d233_%=:\n\t"
        "fld    DWORD PTR [ebp+0x20]\n\t"
        "PPublishUpTarget47d237_%=:\n\t"
        "fadd   DWORD PTR [eax]\n\t"
        "PPublishUpTarget47d239_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x20]\n\t"
        "PPublishUpTarget47d23d_%=:\n\t"
        "fld    DWORD PTR [ebp+0x24]\n\t"
        "PPublishUpTarget47d241_%=:\n\t"
        "fadd   st,st(2)\n\t"
        "PPublishUpTarget47d243_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x24]\n\t"
        "PPublishUpTarget47d247_%=:\n\t"
        "fld    DWORD PTR [ebp+0x28]\n\t"
        "PPublishUpTarget47d24b_%=:\n\t"
        "fadd   st,st(1)\n\t"
        "PPublishUpTarget47d24d_%=:\n\t"
        "fstp   DWORD PTR [ebp+0x28]\n\t"
        "PPublishUpTarget47d251_%=:\n\t"
        "fstp   st(0)\n\t"
        "PPublishUpTarget47d253_%=:\n\t"
        "fstp   st(0)\n\t"
        "PPublishUpTarget47d255_%=:\n\t"
        "lea    edx,[ebp+0x20]\n\t"
        "PPublishUpTarget47d259_%=:\n\t"
        "push   edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PPublishUpTarget47d25a_%=:\n\t"
        "mov    eax,edx\n\t"
        "PPublishUpTarget47d25c_%=:\n\t"
        "push   eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PPublishUpTarget47d25d_%=:\n\t"
        "call %c[normalize]\n\t"
        "PPublishUpTarget47d262_%=:\n\t"
        "add    esp,0x8\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "PPublishUpTarget47d265_%=:\n\t"
        "lea    ecx,[ebp+0x20]\n\t"
        "PPublishUpTarget47d269_%=:\n\t"
        "push   ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "PPublishUpTarget47d26a_%=:\n\t"
        "mov    ecx,DWORD PTR [esi+0x94]\n\t"
        "PPublishUpTarget47d270_%=:\n\t"
        "call %c[publish]\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "PPublishUpTarget47d275_%=:\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        ".att_syntax prefix\n\t"
        : : [one] "i"(NFS_AT(sharedUnitAndBaseInterface)),
            [clamp] "i"(&math::ClampVectorBetween),
            [pullThreshold] "i"(NFS_AT(rdata_00894820)),
            [pull] "i"(&math::AccumulateNearbyPull),
            [normalize] "i"(&math::NormaliseThree),
            [publish] "i"(kPublishTarget) : "memory");
}

// Compose has three pending words when the fresh anchor and its bank are
// loaded; ADD12 occurs between FLD and the status comparison.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
bool ComposeAnchorMatrix(CubicCameraMover* owner, float* matrix) {
    unsigned negative;
    asm volatile("movl 0x80(%%esi),%%eax\n\t"
                 "leal 0x20(%%eax),%%ecx\n\tpushl %%ecx\n\t"
                 "addl $0x50,%%eax\n\tpushl %%eax\n\tpushl %%edi\n\t"
                 "call %c[compose]\n\tmovl 0x80(%%esi),%%edx\n\t"
                 "flds 0x78(%%edx)\n\taddl $12,%%esp\n\t"
                 "fcomps %[zero]\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\t"
                 "setnp %%al\n\tmovzbl %%al,%%eax"
                 : "=&a"(negative)
                 : "S"(owner), "D"(matrix), [compose] "i"(&math::ComposeTransform),
                   [zero] "m"(Global<float>(NFS_AT(sharedFloatZero)))
                 : "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return negative != 0;
}

// Native blend reset loads BOTH words before the first store of every pair.
// Refresh's later axes instead interleave each load and store.
void RewindAim(CameraMotionCurves3* receiver) {
    for (unsigned i = 0; i != 3; ++i) {
        CameraMotionCurve& axis = receiver->axis[i];
        const unsigned value = axis.targetValueWord;
        const unsigned slope = axis.targetSlopeWord;
        axis.currentValueWord = value;
        axis.currentSlopeWord = slope;
        axis.phase = 0;
    }
}
void RewindTriple(CameraMotionCurves3* receiver) {
    receiver->Rewind();
}
using ReceiverMode = bool NFS_THISCALL(void*);
}  // namespace

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void CubicCameraMover::ResetAimToTarget() {
    unsigned live;
    // One held null predicate, then the receiver load before PUSH target.
    asm volatile("xorl %%ebx,%%ebx\n\tmovl 0x80(%%esi),%%eax\n\t"
                 "testl %%eax,%%eax\n\tjz 1f\n\tmovl $1,%%ebx\n\t"
                 "movl 0x90(%%esi),%%ecx\n\taddl $0x50,%%eax\n\t"
                 "pushl %%eax\n\tcall %c[publish]\n\t1:"
                 : "=&b"(live)
                 : "S"(this), [publish] "i"(kPublishTarget)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    if (live != 0) RewindAim(aimReceiver);
}

void CubicCameraMover::BlendAimRequest(const CameraReceiverRecord* request,
                                        const volatile unsigned& actualFinish) {
    if (request == nullptr || !IsLinked(request->kind)) {
        ResetAimToTarget();
        return;
    }
    BlendRequestedAxis(this);
    // This is the callee's original SECOND formal, read after publication.
    if ((actualFinish & 0xffu) != 0) {
        aimReceiver->Rewind();
    }
}

void CubicCameraMover::BuildReceiverTransform(
    float* const volatile& actualMatrix) {
    void* const table = At<void*>(this, 0);
    auto* const isLinked = *reinterpret_cast<ReceiverMode**>(
        static_cast<unsigned char*>(table) + 0x24);
    const bool linked = isLinked(this);
    float* matrix = actualMatrix;
    asm volatile("" : "+r"(matrix) : : "memory");
    if (linked) {
        auto* words = reinterpret_cast<volatile unsigned*>(matrix);
        words[0] = 0x3f800000u;
        words[5] = 0x3f800000u;
        words[10] = 0x3f800000u;
        words[15] = 0x3f800000u;
        words[1] = 0; words[2] = 0; words[3] = 0; words[4] = 0;
        words[6] = 0; words[7] = 0; words[8] = 0; words[9] = 0;
        words[11] = 0; words[12] = 0; words[13] = 0; words[14] = 0;
        BuildAimBasis(this, matrix);
    } else if (ComposeAnchorMatrix(this, matrix)) {
        ReflectMatrixRows(matrix);
    }
}

void CubicCameraMover::UpdateReceiverStamps() {
    void* anchor = receiverAnchor;
    if (At<unsigned char>(anchor, 0xc0) != 0)
        requestStamp = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
    if (world::AnyEntryEncloses_4741f0(this))
        enclosureStamp = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
}

void CubicCameraMover::PublishRoll(const CameraReceiverRecord* record,
                                   bool linked) {
    unsigned roll = record->roll;
    if (linked) {
        void* const anchor = receiverAnchor;
        if (At<unsigned char>(anchor, 0xbc) != 0) {
            unsigned positive;
            asm volatile("flds 0x10(%%edx)\n\tfcomps %[zero]\n\t"
                         "fnstsw %%ax\n\ttestb $0x41,%%ah\n\t"
                         "sete %%al\n\tmovzbl %%al,%%eax"
                         : "=&a"(positive)
                         : "d"(anchor),
                           [zero] "m"(Global<float>(NFS_AT(sharedFloatZero)))
                         : "cc", "memory", "st");
            if (positive != 0)
                roll += Global<unsigned>(NFS_AT(bss_0091112C));
        }
    }
    const int angle = static_cast<unsigned short>(roll);
    CameraMotionCurve* const receiver = rollReceiver;
    asm volatile("fildl %[angle]\n\tfsts 8(%%ecx)\n\tflds (%%ecx)\n\t"
                 "fxch %%st(1)\n\tfucompp\n\tfnstsw %%ax\n\t"
                 "testb $0x44,%%ah\n\tjnp 1f\n\tmovw $2,0x28(%%ecx)\n\t1:"
                 : : "c"(receiver), [angle] "m"(angle)
                 : "eax", "cc", "memory", "st", "st(1)");
}

void CubicCameraMover::RewindReceivers(bool linked) {
    if (At<unsigned char>(this, 0xa2) != 0 || !linked) {
        RewindTriple(upReceiver);
        CameraMotionCurve* const roll = rollReceiver;
        roll->currentValueWord = roll->targetValueWord;
        roll->currentSlopeWord = roll->targetSlopeWord;
        roll->phase = 0;
        RewindTriple(eyeReceiver);
        RewindTriple(lookReceiver);
    }
    if (At<unsigned char>(this, 0xa2) != 0)
        render::AccumulationBuffer::RequestFlush();
}

void CubicCameraMover::RefreshReceivers(
    float* const volatile& actualMatrix, const CameraReceiverRecord* record,
    const CameraReceiverTuning* const volatile& actualTuning,
    const volatile unsigned& actualFinish) {
    CameraReceiverFrame frame;
    const bool linked = IsLinked(record->kind);
    frame.linked = linked;
    UpdateReceiverStamps();
    // Separate native fronts retain their OWN borrowed incoming cells.
    BlendCubicCameraAim(this, record, actualFinish);
    float* matrix = actualMatrix;
    asm volatile("" : "+D"(matrix) : : "memory");
    BuildCubicCameraTransform(this, matrix);
    TransformCarriedMotion(&frame, this, record, matrix);
    frame.turn = ReadRecordBasis(&frame, this, record, nullptr);
    LiftRecordBasis(&frame, this, record, nullptr);
    // Native reads the original THIRD cell only after the trig phase.
    const CameraReceiverTuning* tuning = actualTuning;
    asm volatile("" : "+r"(tuning) : : "memory");
    PublishEyeTarget(&frame, this, record, tuning);
    PublishLookTarget(&frame, this, record, tuning);
    PublishUpTarget(&frame, this, record, tuning);
    const bool heldLinked = frame.linked != 0;
    PublishRoll(record, heldLinked);
    RewindReceivers(heldLinked);
}

__attribute__((noipa, optimize("no-optimize-sibling-calls")))
void NFS_THISCALL BlendCubicCameraAim(CubicCameraMover* owner,
    const CameraReceiverRecord* request, unsigned finish) {
    owner->BlendAimRequest(request, finish);
}
__attribute__((noipa, optimize("no-optimize-sibling-calls")))
void NFS_THISCALL BuildCubicCameraTransform(CubicCameraMover* owner,
                                            float* matrix) {
    owner->BuildReceiverTransform(matrix);
}
__attribute__((noipa, optimize("no-optimize-sibling-calls")))
void NFS_THISCALL RefreshCubicCameraReceivers(CubicCameraMover* owner,
    float* matrix, const CameraReceiverRecord* record,
    const CameraReceiverTuning* tuning, unsigned finish) {
    owner->RefreshReceivers(matrix, record, tuning, finish);
}
}  // namespace nfs::camera

NFS_BIND_CODE(0x0046B1F0, nfs::camera::BlendCubicCameraAim);
NFS_DIAGNOSTIC_CODE(0x0046B1F0, nfs::camera::BlendCubicCameraAim);
NFS_BIND_CODE(0x0046B410, nfs::camera::BuildCubicCameraTransform);
NFS_DIAGNOSTIC_CODE(0x0046B410, nfs::camera::BuildCubicCameraTransform);
NFS_BIND_CODE(0x0047CF00, nfs::camera::RefreshCubicCameraReceivers);
NFS_DIAGNOSTIC_CODE(0x0047CF00, nfs::camera::RefreshCubicCameraReceivers);

#endif
