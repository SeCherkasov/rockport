#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "game/camera/motion/camera_shake_noise.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/camera/motion/camera_shake_rig.h"
#include "game/camera/controllers/cubiccameramover.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/attrib/instances/default_value.h"
#include "core/hook.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::camera {
unsigned NFS_THISCALL Angle_4673c0(void* self, unsigned angle);
}
namespace nfs::math {
void* eRotateX(void* result, const void* source, unsigned angle);
void* eRotateY(void* result, const void* source, unsigned angle);
}
namespace nfs::world {
void* eMulMatrix(void* result, const void* left, const void* right);
}
namespace nfs::camera {
namespace {
// Native 47BF06: five four-channel keyframes sampled by the cubic camera.
constexpr float kShakeSourceFrames[][4] = {
    {0.0f, 0.0f, 0.6f, 1.0f},
    {0.005f, 0.5f, 1.1f, 1.1f},
    {0.03f, 0.8f, 1.2f, 1.2f},
    {0.07f, 1.0f, 1.3f, 1.3f},
    {0.02f, 1.0f, 1.0f, 1.4f},
};
static_assert(sizeof(kShakeSourceFrames) == 80);

// Native 47C0C0..47C1D7. The assembly keeps the original x87 widths.
constexpr float kFirstBankRates[] = {1.8f, 2.0f, 2.125f, 2.0f};
constexpr float kFirstBankAmplitudes[] = {0.03f, 0.025f, 0.68f, 0.28f};
constexpr float kSecondBankRates[] = {3.0f, 5.0f, 7.0f, 5.5f};
constexpr float kSecondBankAmplitudes[] = {0.007f, 0.01f, 0.3f, 0.4f};

struct alignas(16) ShakeEvaluation {
    unsigned matrix[16];
    unsigned firstAngle;
    unsigned secondAngle;
};
struct alignas(16) ShakeSamples { unsigned words[4]; };
struct alignas(16) ShakeParameters {
    unsigned firstAmount;
    unsigned firstRate;
    unsigned secondAmount;
    unsigned secondRate;
};
using FullAmplitude = bool NFS_THISCALL(void*);
struct ShakePolicy {
    unsigned char unk_00[0x24];
    FullAmplitude* fullAmplitude;
};

// Native467420..46760B: all eight outgoing noise words stay pending until
// the final product. Channel B0 then remains wide through translation X;
// the three other sums round before spread, and both angles round again.
__attribute__((naked, noipa))
void DriveOscillatorBanks(CameraShakeRig*, volatile unsigned*, ShakeEvaluation*) {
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
        "sub esp,0x80\n\t"
        "mov esi,DWORD PTR [ebp+8]\n\t"
        "mov ebx,DWORD PTR [ebp+12]\n\t"
        "mov edi,DWORD PTR [ebp+16]\n\t"
        "fld DWORD PTR [esi+0x70]\n\t"
        "mov eax,DWORD PTR [esi+0x78]\n\t"
        "fld DWORD PTR [esi+0x74]\n\t"
        "mov ecx,DWORD PTR [esi+0x7c]\n\t"
        "fxch st(1)\n\t"
        "mov DWORD PTR [esp+0x18],eax\n\t"
        "fmul DWORD PTR [ebx+4]\n\t"
        "mov DWORD PTR [esp+0x1c],ecx\n\t"
        "fstp DWORD PTR [esp+0x10]\n\t"
        "mov edx,DWORD PTR [esp+0x10]\n\t"
        "push edx\n\t"
        "fmul DWORD PTR [ebx+4]\n\t"
        "fstp DWORD PTR [esp+0x18]\n\t"
        "fld DWORD PTR [esp+0x1c]\n\t"
        "fmul DWORD PTR [ebx+4]\n\t"
        "fstp DWORD PTR [esp+0x1c]\n\t"
        "fld DWORD PTR [esp+0x20]\n\t"
        "fmul DWORD PTR [ebx+4]\n\t"
        "fstp DWORD PTR [esp+0x20]\n\t"
        "call %P[noise]\n\t"  // 0x00467350
        "mov eax,DWORD PTR [esp+0x18]\n\t"
        "fstp DWORD PTR [esp+0x24]\n\t"
        "push eax\n\t"
        "call %P[noise]\n\t"  // 0x00467350
        "fstp DWORD PTR [esp+0x2c]\n\t"
        "mov ecx,DWORD PTR [esp+0x20]\n\t"
        "push ecx\n\t"
        "call %P[noise]\n\t"  // 0x00467350
        "fstp DWORD PTR [esp+0x34]\n\t"
        "mov edx,DWORD PTR [esp+0x28]\n\t"
        "push edx\n\t"
        "call %P[noise]\n\t"  // 0x00467350
        "fld DWORD PTR [esp+0x30]\n\t"
        "fmul DWORD PTR [esi+0x80]\n\t"
        "mov eax,DWORD PTR [esi+0x98]\n\t"
        "mov ecx,DWORD PTR [esi+0x9c]\n\t"
        "mov DWORD PTR [esp+0x28],eax\n\t"
        "fstp DWORD PTR [esp+0x30]\n\t"
        "mov DWORD PTR [esp+0x2c],ecx\n\t"
        "fld DWORD PTR [esp+0x34]\n\t"
        "fmul DWORD PTR [esi+0x84]\n\t"
        "fstp DWORD PTR [esp+0x34]\n\t"
        "fld DWORD PTR [esp+0x38]\n\t"
        "fmul DWORD PTR [esi+0x88]\n\t"
        "fstp DWORD PTR [esp+0x38]\n\t"
        "fmul DWORD PTR [esi+0x8c]\n\t"
        "fstp DWORD PTR [esp+0x3c]\n\t"
        "fld DWORD PTR [esi+0x90]\n\t"
        "fld DWORD PTR [esi+0x94]\n\t"
        "fxch st(1)\n\t"
        "fmul DWORD PTR [ebx+4]\n\t"
        "fstp DWORD PTR [esp+0x20]\n\t"
        "mov edx,DWORD PTR [esp+0x20]\n\t"
        "push edx\n\t"
        "fmul DWORD PTR [ebx+4]\n\t"
        "fstp DWORD PTR [esp+0x28]\n\t"
        "fld DWORD PTR [esp+0x2c]\n\t"
        "fmul DWORD PTR [ebx+4]\n\t"
        "fstp DWORD PTR [esp+0x2c]\n\t"
        "fld DWORD PTR [esp+0x30]\n\t"
        "fmul DWORD PTR [ebx+4]\n\t"
        "fstp DWORD PTR [esp+0x30]\n\t"
        "call %P[noise]\n\t"  // 0x00467350
        "mov eax,DWORD PTR [esp+0x28]\n\t"
        "fstp DWORD PTR [esp+0x44]\n\t"
        "push eax\n\t"
        "call %P[noise]\n\t"  // 0x00467350
        "fstp DWORD PTR [esp+0x4c]\n\t"
        "mov ecx,DWORD PTR [esp+0x30]\n\t"
        "push ecx\n\t"
        "call %P[noise]\n\t"  // 0x00467350
        "fstp DWORD PTR [esp+0x54]\n\t"
        "mov edx,DWORD PTR [esp+0x38]\n\t"
        "push edx\n\t"
        "call %P[noise]\n\t"  // 0x00467350
        "fld DWORD PTR [esp+0x50]\n\t"
        "fmul DWORD PTR [esi+0xa0]\n\t"
        "add esp,0x20\n\t"
        "fld DWORD PTR [esp+0x34]\n\t"
        "fmul DWORD PTR [esi+0xa4]\n\t"
        "mov DWORD PTR [esp+0x40],0x3f800000\n\t"
        "mov DWORD PTR [esp+0x44],0x0\n\t"
        "mov DWORD PTR [esp+0x48],0x0\n\t"
        "fstp DWORD PTR [esp+0x34]\n\t"
        "mov DWORD PTR [esp+0x4c],0x0\n\t"
        "fld DWORD PTR [esp+0x38]\n\t"
        "mov DWORD PTR [esp+0x50],0x0\n\t"
        "fmul DWORD PTR [esi+0xa8]\n\t"
        "mov DWORD PTR [esp+0x54],0x3f800000\n\t"
        "mov DWORD PTR [esp+0x58],0x0\n\t"
        "mov DWORD PTR [esp+0x5c],0x0\n\t"
        "fstp DWORD PTR [esp+0x38]\n\t"
        "mov DWORD PTR [esp+0x60],0x0\n\t"
        "fxch st(1)\n\t"
        "mov DWORD PTR [esp+0x64],0x0\n\t"
        "fmul DWORD PTR [esi+0xac]\n\t"
        "mov DWORD PTR [esp+0x68],0x3f800000\n\t"
        "mov DWORD PTR [esp+0x6c],0x0\n\t"
        "mov DWORD PTR [esp+0x78],0x0\n\t"
        "fstp DWORD PTR [esp+0x3c]\n\t"
        "mov DWORD PTR [esp+0x7c],0x3f800000\n\t"
        "fadd DWORD PTR [esp+0x20]\n\t"
        "fld DWORD PTR [esp+0x34]\n\t"
        "fadd DWORD PTR [esp+0x24]\n\t"
        "fstp DWORD PTR [esp+0x14]\n\t"
        "fld DWORD PTR [esp+0x38]\n\t"
        "fadd DWORD PTR [esp+0x28]\n\t"
        "fstp DWORD PTR [esp+0x18]\n\t"
        "fld DWORD PTR [esp+0x3c]\n\t"
        "fadd DWORD PTR [esp+0x2c]\n\t"
        "fstp DWORD PTR [esp+0x1c]\n\t"
        "fmul DWORD PTR [ebx+8]\n\t"
        "fld DWORD PTR [esp+0x14]\n\t"
        "fmul DWORD PTR [ebx+8]\n\t"
        "fld DWORD PTR [esp+0x18]\n\t"
        "fmul DWORD PTR [ebx+8]\n\t"
        "fstp DWORD PTR [esp+0x18]\n\t"
        "fld DWORD PTR [esp+0x1c]\n\t"
        "fmul DWORD PTR [ebx+8]\n\t"
        "fstp DWORD PTR [esp+0x1c]\n\t"
        "fxch st(1)\n\t"
        "fstp DWORD PTR [esp+0x70]\n\t"
        "fstp DWORD PTR [esp+0x74]\n\t"
        "mov eax,DWORD PTR [esp+0x40]\n\t"
        "mov DWORD PTR [edi+0x0],eax\n\t"
        "mov eax,DWORD PTR [esp+0x44]\n\t"
        "mov DWORD PTR [edi+0x4],eax\n\t"
        "mov eax,DWORD PTR [esp+0x48]\n\t"
        "mov DWORD PTR [edi+0x8],eax\n\t"
        "mov eax,DWORD PTR [esp+0x4c]\n\t"
        "mov DWORD PTR [edi+0xc],eax\n\t"
        "mov eax,DWORD PTR [esp+0x50]\n\t"
        "mov DWORD PTR [edi+0x10],eax\n\t"
        "mov eax,DWORD PTR [esp+0x54]\n\t"
        "mov DWORD PTR [edi+0x14],eax\n\t"
        "mov eax,DWORD PTR [esp+0x58]\n\t"
        "mov DWORD PTR [edi+0x18],eax\n\t"
        "mov eax,DWORD PTR [esp+0x5c]\n\t"
        "mov DWORD PTR [edi+0x1c],eax\n\t"
        "mov eax,DWORD PTR [esp+0x60]\n\t"
        "mov DWORD PTR [edi+0x20],eax\n\t"
        "mov eax,DWORD PTR [esp+0x64]\n\t"
        "mov DWORD PTR [edi+0x24],eax\n\t"
        "mov eax,DWORD PTR [esp+0x68]\n\t"
        "mov DWORD PTR [edi+0x28],eax\n\t"
        "mov eax,DWORD PTR [esp+0x6c]\n\t"
        "mov DWORD PTR [edi+0x2c],eax\n\t"
        "mov eax,DWORD PTR [esp+0x70]\n\t"
        "mov DWORD PTR [edi+0x30],eax\n\t"
        "mov eax,DWORD PTR [esp+0x74]\n\t"
        "mov DWORD PTR [edi+0x34],eax\n\t"
        "mov eax,DWORD PTR [esp+0x78]\n\t"
        "mov DWORD PTR [edi+0x38],eax\n\t"
        "mov eax,DWORD PTR [esp+0x7c]\n\t"
        "mov DWORD PTR [edi+0x3c],eax\n\t"
        "mov eax,DWORD PTR [esp+0x18]\n\t"
        "mov DWORD PTR [edi+0x40],eax\n\t"
        "mov eax,DWORD PTR [esp+0x1c]\n\t"
        "mov DWORD PTR [edi+0x44],eax\n\t"
        "lea esp,[ebp-12]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        : : [noise] "i"(&CameraShakeNoise::Fractal)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// Native46760B..4676A4: keep ST0 through _ftol and preserve signed /360.
// The second wide angle is loaded while RotateX's three words are pending.
__attribute__((naked, noipa))
unsigned RotateFirstAndResolveSecond(CameraShakeRig*, ShakeEvaluation*) {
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
        "mov esi,DWORD PTR [ebp+8]\n\t"
        "mov edi,DWORD PTR [ebp+12]\n\t"
        "fld DWORD PTR [edi+0x40]\n\t"
        "fmul DWORD PTR [" NFS_FIXED_POINT16_SCALE_ASM "]\n\t"  // 0x00893348
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"  // 0x007C4B80
        "mov ecx,eax\n\t"
        "mov eax,0xb60b60b7\n\t"
        "imul ecx\n\t"
        "add edx,ecx\n\t"
        "sar edx,0x8\n\t"
        "mov eax,edx\n\t"
        "shr eax,0x1f\n\t"
        "add eax,edx\n\t"
        "push eax\n\t"
        "mov ecx,esi\n\t"
        "call %P[angle]\n\t"  // 0x004673C0
        "mov ecx,edi\n\t"
        "mov edx,ecx\n\t"
        "push eax\n\t"
        "push ecx\n\t"
        "push edx\n\t"
        "call %P[rotateX]\n\t"  // 0x006BDBB0
        "fld DWORD PTR [edi+0x44]\n\t"
        "fmul DWORD PTR [" NFS_FIXED_POINT16_SCALE_ASM "]\n\t"  // 0x00893348
        "add esp,0xc\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"  // 0x007C4B80
        "mov ecx,eax\n\t"
        "mov eax,0xb60b60b7\n\t"
        "imul ecx\n\t"
        "add edx,ecx\n\t"
        "sar edx,0x8\n\t"
        "mov eax,edx\n\t"
        "shr eax,0x1f\n\t"
        "add eax,edx\n\t"
        "push eax\n\t"
        "mov ecx,esi\n\t"
        "call %P[angle]\n\t"  // 0x004673C0
        "lea esp,[ebp-12]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        : : [angle] "i"(&Angle_4673c0), [rotateX] "i"(&math::eRotateX)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// Native4676A7..4676C7: the final matrix word is fetched from the original
// frame after the RotateY packet and the first multiply word are pending.
__attribute__((naked, noipa))
void* RotateSecondAndCompose(ShakeEvaluation*, volatile unsigned*, unsigned) {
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
        "mov edi,DWORD PTR [ebp+8]\n\t"
        "mov esi,DWORD PTR [ebp+12]\n\t"
        "push DWORD PTR [ebp+16]\n\t"
        "push edi\n\t"
        "push edi\n\t"
        "call %P[rotateY]\n\t"
        "push edi\n\t"
        "mov eax,DWORD PTR [esi]\n\t"
        "push eax\n\t"
        "push eax\n\t"
        "call %P[multiply]\n\t"
        "add esp,24\n\t"
        "lea esp,[ebp-12]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        : : [rotateY] "i"(&math::eRotateY), [multiply] "i"(&world::eMulMatrix)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// Sample descriptor is rebuilt after both outgoing words have been placed.
__attribute__((naked, noipa))
void SampleSource(void*, ShakeSamples*) {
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
        "sub esp,32\n\t"
        "mov esi,DWORD PTR [ebp+8]\n\t"
        "mov edi,DWORD PTR [ebp+12]\n\t"
        "mov eax,DWORD PTR [esi+0x10]\n\t"
        "push eax\n\t"
        "push edi\n\t"
        "lea ecx,[ebp-32]\n\t"
        "mov DWORD PTR [ebp-32],5\n\t"
        "mov DWORD PTR [ebp-28],0\n\t"
        "mov DWORD PTR [ebp-24],0x42a00000\n\t"
        "mov DWORD PTR [ebp-20],0x3d4ccccd\n\t"
        "mov DWORD PTR [ebp-16],OFFSET FLAT:%c[frames]\n\t"
        "call %P[sample]\n\t"
        "lea esp,[ebp-12]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        : : [sample] "i"(&CubicCameraSampleTable::ReadVector4), [frames] "i"(kShakeSourceFrames)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// Attribute0 is held raw before Get(index1), while attribute1 stays wide
// beneath calibration until the second rate. Preserve ordered status masks,
// FST-without-pop dot rounding and the late two original scale-word reads.
__attribute__((naked, noipa))
ShakePolicy* CalibrateSource(CameraShakeController*, void*, volatile unsigned*, const ShakeSamples*, ShakeParameters*) {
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
        "sub esp,0x60\n\t"
        "mov ebx,DWORD PTR [ebp+8]\n\t"
        "mov esi,DWORD PTR [ebp+12]\n\t"
        "push   0x0\n\t"
        "lea    edi,[esi+0x98]\n\t"
        "push   0xf0c9e498\n\t"
        "mov    ecx,edi\n\t"
        "call %P[get]\n\t"
        "test   eax,eax\n\t"
        "jne L_cal_47bf35_%=\n\t"
        "push   0x4\n\t"
        "call %P[defaultValue]\n\t"
        "add    esp,0x4\n\t"
        "L_cal_47bf35_%=:\n\t"
        "mov    edx,DWORD PTR [eax]\n\t"
        "push   0x1\n\t"
        "push   0xf0c9e498\n\t"
        "mov    ecx,edi\n\t"
        "mov    DWORD PTR [esp+0x20],edx\n\t"
        "call %P[get]\n\t"
        "test   eax,eax\n\t"
        "jne L_cal_47bf57_%=\n\t"
        "push   0x4\n\t"
        "call %P[defaultValue]\n\t"
        "add    esp,0x4\n\t"
        "L_cal_47bf57_%=:\n\t"
        "fld    DWORD PTR [eax]\n\t"
        "mov edi,DWORD PTR [ebp+20]\n\t"
        "mov    eax,DWORD PTR [edi+8]\n\t"
        "fld    DWORD PTR [edi]\n\t"
        "mov    DWORD PTR [esp+0x14],eax\n\t"
        "mov eax,DWORD PTR [ebp+16]\n\t"
        "fmul   DWORD PTR [eax+8]\n\t"
        "mov    al,BYTE PTR [esi+0xbe]\n\t"
        "test   al,al\n\t"
        "fstp   DWORD PTR [esp+0x10]\n\t"
        "je L_cal_47bf84_%=\n\t"
        "fld    DWORD PTR [esp+0x10]\n\t"
        "fmul   DWORD PTR [" NFS_ASM_AT(earlySharedFloat1p5, +0x0, 0x00890d44) "]\n\t"
        "fstp   DWORD PTR [esp+0x10]\n\t"
        "L_cal_47bf84_%=:\n\t"
        "fld    DWORD PTR [esi+0x10]\n\t"
        "fcomp  DWORD PTR [" NFS_ASM_AT(rdata_00894820, +0x0, 0x00894820) "]\n\t"
        "fnstsw ax\n\t"
        "test   ah,0x41\n\t"
        "jne L_cal_47c008_%=\n\t"
        "fld    DWORD PTR [esi+0x58]\n\t"
        "fmul   DWORD PTR [esi+0x48]\n\t"
        "fld    DWORD PTR [esi+0x54]\n\t"
        "fmul   DWORD PTR [esi+0x44]\n\t"
        "faddp  st(1),st\n\t"
        "fld    DWORD PTR [esi+0x50]\n\t"
        "fmul   DWORD PTR [esi+0x40]\n\t"
        "faddp  st(1),st\n\t"
        "fst    DWORD PTR [esp+0x1c]\n\t"
        "fcomp  DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"
        "fnstsw ax\n\t"
        "test   ah,0x41\n\t"
        "jne L_cal_47c23f_%=\n\t"
        "fld    DWORD PTR [esp+0x1c]\n\t"
        "fld    DWORD PTR [" NFS_ASM_AT(sharedFloat20, +0x0, 0x00894b64) "]\n\t"
        "fcomp  DWORD PTR [esp+0x1c]\n\t"
        "fnstsw ax\n\t"
        "test   ah,0x5\n\t"
        "jp L_cal_47bfdc_%=\n\t"
        "fstp   st(0)\n\t"
        "fld    DWORD PTR [" NFS_ASM_AT(sharedFloat20, +0x0, 0x00894b64) "]\n\t"
        "L_cal_47bfdc_%=:\n\t"
        "fmul   DWORD PTR [" NFS_ASM_AT(earlySharedFloat0p05, +0x0, 0x00890ea8) "]\n\t"
        "fld    DWORD PTR [" NFS_ASM_AT(rdata_008945B4, +0x0, 0x008945b4) "]\n\t"
        "fmul   st,st(1)\n\t"
        "fadd   DWORD PTR [esp+0x10]\n\t"
        "fstp   DWORD PTR [esp+0x10]\n\t"
        "fld    DWORD PTR [" NFS_ASM_AT(cameraCurveHalfRecord, +0x0, 0x00894594) "]\n\t"
        "fsub   DWORD PTR [edi+8]\n\t"
        "fmul   st,st(1)\n\t"
        "fadd   DWORD PTR [edi+8]\n\t"
        "fstp   DWORD PTR [esp+0x14]\n\t"
        "fstp   st(0)\n\t"
        "L_cal_47c008_%=:\n\t"
        "mov    al,BYTE PTR [esi+0xbf]\n\t"
        "test   al,al\n\t"
        "je L_cal_47c02e_%=\n\t"
        "fld    DWORD PTR [esp+0x10]\n\t"
        "fadd   DWORD PTR [" NFS_ASM_AT(rdata_008945B4, +0x0, 0x008945b4) "]\n\t"
        "fstp   DWORD PTR [esp+0x10]\n\t"
        "fld    DWORD PTR [esp+0x14]\n\t"
        "fmul   DWORD PTR [%c[flagRate]]\n\t"
        "fstp   DWORD PTR [esp+0x14]\n\t"
        "L_cal_47c02e_%=:\n\t"
        "mov    al,BYTE PTR [esi+0xbc]\n\t"
        "test   al,al\n\t"
        "je L_cal_47c058_%=\n\t"
        "fld    DWORD PTR [esi+0x10]\n\t"
        "fcomp  DWORD PTR [" NFS_ASM_AT(rdata_00894820, +0x0, 0x00894820) "]\n\t"
        "fnstsw ax\n\t"
        "test   ah,0x41\n\t"
        "jne L_cal_47c058_%=\n\t"
        "mov    DWORD PTR [esp+0x10],0x3e99999a\n\t"
        "mov    DWORD PTR [esp+0x14],0x40000000\n\t"
        "L_cal_47c058_%=:\n\t"
        "mov    al,BYTE PTR [esi+0xbd]\n\t"
        "test   al,al\n\t"
        "je L_cal_47c082_%=\n\t"
        "fld    DWORD PTR [esi+0x10]\n\t"
        "fcomp  DWORD PTR [" NFS_ASM_AT(rdata_00894820, +0x0, 0x00894820) "]\n\t"
        "fnstsw ax\n\t"
        "test   ah,0x41\n\t"
        "jne L_cal_47c082_%=\n\t"
        "mov    DWORD PTR [esp+0x10],0x3e99999a\n\t"
        "mov    DWORD PTR [esp+0x14],0x40a00000\n\t"
        "L_cal_47c082_%=:\n\t"
        "fld    DWORD PTR [edi+4]\n\t"
        "mov    edx,DWORD PTR [ebx]\n\t"
        "fmul   DWORD PTR [esp+0x18]\n\t"
        "mov    ecx,ebx\n\t"
        "mov eax,DWORD PTR [ebp+16]\n\t"
        "fmul   DWORD PTR [eax+12]\n\t"
        "fstp   DWORD PTR [esp+0x18]\n\t"
        "fld    DWORD PTR [edi+12]\n\t"
        "fmul   st,st(1)\n\t"
        "fstp   DWORD PTR [esp+0x1c]\n\t"
        "fstp   st(0)\n\t"
        "mov edi,DWORD PTR [ebp+24]\n\t"
        "mov ecx,DWORD PTR [esp+0x10]\n\t"
        "mov DWORD PTR [edi+0],ecx\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov DWORD PTR [edi+4],ecx\n\t"
        "mov ecx,DWORD PTR [esp+0x18]\n\t"
        "mov DWORD PTR [edi+8],ecx\n\t"
        "mov ecx,DWORD PTR [esp+0x1c]\n\t"
        "mov DWORD PTR [edi+12],ecx\n\t"
        "mov eax,edx\n\t"
        ".cfi_remember_state\n\t"
        "lea esp,[ebp-12]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        ".cfi_restore_state\n\t"
        "L_cal_47c23f_%=:\n\t"
        "fld    DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"
        "jmp L_cal_47bfdc_%=\n\t"
        ".att_syntax prefix"
        : : [get] "i"(&attrib::GetValuePtr), [defaultValue] "i"(&attrib::DefaultValuePtr),
            [flagRate] "i"(NFS_AT(rdata_008945E6, __builtin_offsetof(
                ::nfs::copy::Rdata_008945E6, field_02)))
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// Banks use a publication order different from a simple channel loop:
// raw rate2/rate3 precede rounded rate0/rate1, with fresh controller+1C
// reads between bank sections. First amount remains wide through all four
// products; second amount rounds after the optional quartering.
__attribute__((naked, noipa))
void PublishBanks(CameraShakeController*, ShakeParameters*, bool) {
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
        "sub esp,0x60\n\t"
        "mov ebx,DWORD PTR [ebp+8]\n\t"
        "mov edi,DWORD PTR [ebp+12]\n\t"
        "mov edx,DWORD PTR [edi+0]\n\t"
        "mov DWORD PTR [esp+0x10],edx\n\t"
        "mov edx,DWORD PTR [edi+4]\n\t"
        "mov DWORD PTR [esp+0x14],edx\n\t"
        "mov edx,DWORD PTR [edi+8]\n\t"
        "mov DWORD PTR [esp+0x18],edx\n\t"
        "mov edx,DWORD PTR [edi+12]\n\t"
        "mov DWORD PTR [esp+0x1c],edx\n\t"
        "mov eax,DWORD PTR [ebp+16]\n\t"
        "test   al,al\n\t"
        "fld    DWORD PTR [esp+0x10]\n\t"
        "jne L_pub_47c0c0_%=\n\t"
        "fmul   DWORD PTR [" NFS_ASM_AT(sharedFloatQuarter, +0x0, 0x008910f0) "]\n\t"
        "fld    DWORD PTR [esp+0x18]\n\t"
        "fmul   DWORD PTR [" NFS_ASM_AT(sharedFloatQuarter, +0x0, 0x008910f0) "]\n\t"
        "fstp   DWORD PTR [esp+0x18]\n\t"
        "L_pub_47c0c0_%=:\n\t"
        "fld    DWORD PTR [%c[firstRates]]\n\t"
        "mov    eax,DWORD PTR [ebx+0x1c]\n\t"
        "fmul   DWORD PTR [esp+0x14]\n\t"
        "add    eax,0x70\n\t"
        "fld    DWORD PTR [%c[firstRates]+4]\n\t"
        "fmul   DWORD PTR [esp+0x14]\n\t"
        "fld    DWORD PTR [%c[firstRates]+8]\n\t"
        "fmul   DWORD PTR [esp+0x14]\n\t"
        "fstp   DWORD PTR [esp+0x48]\n\t"
        "mov    ecx,DWORD PTR [esp+0x48]\n\t"
        "fld    DWORD PTR [%c[firstRates]+12]\n\t"
        "fmul   DWORD PTR [esp+0x14]\n\t"
        "fstp   DWORD PTR [esp+0x4c]\n\t"
        "mov    edx,DWORD PTR [esp+0x4c]\n\t"
        "fld    DWORD PTR [%c[firstAmplitudes]]\n\t"
        "fmul   st,st(3)\n\t"
        "fstp   DWORD PTR [esp+0x20]\n\t"
        "fld    DWORD PTR [%c[firstAmplitudes]+4]\n\t"
        "fmul   st,st(3)\n\t"
        "fstp   DWORD PTR [esp+0x24]\n\t"
        "fld    DWORD PTR [%c[firstAmplitudes]+8]\n\t"
        "fmul   st,st(3)\n\t"
        "fstp   DWORD PTR [esp+0x28]\n\t"
        "fld    DWORD PTR [%c[firstAmplitudes]+12]\n\t"
        "mov    DWORD PTR [eax+0x8],ecx\n\t"
        "fmul   st,st(3)\n\t"
        "mov    ecx,DWORD PTR [esp+0x20]\n\t"
        "mov    DWORD PTR [eax+0xc],edx\n\t"
        "mov    edx,DWORD PTR [esp+0x24]\n\t"
        "fstp   DWORD PTR [esp+0x2c]\n\t"
        "fxch   st(1)\n\t"
        "fstp   DWORD PTR [eax]\n\t"
        "fstp   DWORD PTR [eax+0x4]\n\t"
        "mov    eax,DWORD PTR [ebx+0x1c]\n\t"
        "mov    DWORD PTR [eax+0x80],ecx\n\t"
        "mov    ecx,DWORD PTR [esp+0x28]\n\t"
        "fstp   st(0)\n\t"
        "mov    DWORD PTR [eax+0x84],edx\n\t"
        "mov    edx,DWORD PTR [esp+0x2c]\n\t"
        "mov    DWORD PTR [eax+0x88],ecx\n\t"
        "mov    DWORD PTR [eax+0x8c],edx\n\t"
        "fld    DWORD PTR [%c[secondRates]]\n\t"
        "fmul   DWORD PTR [esp+0x1c]\n\t"
        "add    eax,0x80\n\t"
        "fld    DWORD PTR [%c[secondRates]+4]\n\t"
        "mov    eax,DWORD PTR [ebx+0x1c]\n\t"
        "fmul   DWORD PTR [esp+0x1c]\n\t"
        "add    eax,0x90\n\t"
        "fld    DWORD PTR [%c[secondRates]+8]\n\t"
        "fmul   DWORD PTR [esp+0x1c]\n\t"
        "fstp   DWORD PTR [esp+0x48]\n\t"
        "mov    ecx,DWORD PTR [esp+0x48]\n\t"
        "fld    DWORD PTR [%c[secondRates]+12]\n\t"
        "fmul   DWORD PTR [esp+0x1c]\n\t"
        "fstp   DWORD PTR [esp+0x4c]\n\t"
        "mov    edx,DWORD PTR [esp+0x4c]\n\t"
        "fld    DWORD PTR [%c[secondAmplitudes]]\n\t"
        "fmul   DWORD PTR [esp+0x18]\n\t"
        "fstp   DWORD PTR [esp+0x20]\n\t"
        "fld    DWORD PTR [%c[secondAmplitudes]+4]\n\t"
        "fmul   DWORD PTR [esp+0x18]\n\t"
        "fstp   DWORD PTR [esp+0x24]\n\t"
        "fld    DWORD PTR [%c[secondAmplitudes]+8]\n\t"
        "fmul   DWORD PTR [esp+0x18]\n\t"
        "fstp   DWORD PTR [esp+0x28]\n\t"
        "fld    DWORD PTR [%c[secondAmplitudes]+12]\n\t"
        "mov    DWORD PTR [eax+0x8],ecx\n\t"
        "fmul   DWORD PTR [esp+0x18]\n\t"
        "mov    ecx,DWORD PTR [esp+0x20]\n\t"
        "mov    DWORD PTR [eax+0xc],edx\n\t"
        "mov    edx,DWORD PTR [esp+0x24]\n\t"
        "fstp   DWORD PTR [esp+0x2c]\n\t"
        "fxch   st(1)\n\t"
        "fstp   DWORD PTR [eax]\n\t"
        "fstp   DWORD PTR [eax+0x4]\n\t"
        "mov    eax,DWORD PTR [ebx+0x1c]\n\t"
        "add    eax,0xa0\n\t"
        "mov    DWORD PTR [eax],ecx\n\t"
        "mov    ecx,DWORD PTR [esp+0x28]\n\t"
        "mov    DWORD PTR [eax+0x4],edx\n\t"
        "mov    DWORD PTR [eax+0x8],ecx\n\t"
        "mov    edx,DWORD PTR [esp+0x2c]\n\t"
        "mov    DWORD PTR [eax+0xc],edx\n\t"
        "lea esp,[ebp-12]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        : : [firstRates] "i"(kFirstBankRates), [firstAmplitudes] "i"(kFirstBankAmplitudes),
            [secondRates] "i"(kSecondBankRates), [secondAmplitudes] "i"(kSecondBankAmplitudes)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// Keep the two-word packet through fresh rig capture and the phase FSTP.
__attribute__((naked, noipa))
void ApplyAtCurrentTick(CameraShakeController*, volatile unsigned*) {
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
        "mov ebx,DWORD PTR [ebp+8]\n\t"
        "mov esi,DWORD PTR [ebp+12]\n\t"
        "fild DWORD PTR [" NFS_ASM_AT(publishedWorldClockTicks, +0x0, 0x00925ae8) "]\n\t"
        "mov eax,DWORD PTR [esi]\n\t"
        "push 0x3f800000\n\t"
        "fmul DWORD PTR [" NFS_ASM_AT(sharedQuarterMillisecond, +0x0, 0x00890984) "]\n\t"
        "push ecx\n\t"
        "mov ecx,DWORD PTR [ebx+0x1c]\n\t"
        "fstp DWORD PTR [esp]\n\t"
        "push eax\n\t"
        "call %P[apply]\n\t"
        "lea esp,[ebp-12]\n\t"
        "pop edi\n\t"
        ".cfi_restore 7\n\t"
        "pop esi\n\t"
        ".cfi_restore 6\n\t"
        "pop ebx\n\t"
        ".cfi_restore 3\n\t"
        "pop ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        : : [apply] "i"(&ApplyCameraShakeRig)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

}  // namespace

void* CameraShakeRig::Apply(volatile unsigned* actualWords) {
    ShakeEvaluation evaluated;
    DriveOscillatorBanks(this, actualWords, &evaluated);
    const unsigned secondAngle = RotateFirstAndResolveSecond(this, &evaluated);
    return RotateSecondAndCompose(&evaluated, actualWords, secondAngle);
}

void CameraShakeController::Prepare(volatile unsigned* actualWords) {
    void* const source = reinterpret_cast<void*>(actualWords[1]);
    if (source == nullptr) return;
    ShakeSamples sampled;
    SampleSource(source, &sampled);
    ShakeParameters parameters;
    ShakePolicy* const policy = CalibrateSource(this, source, actualWords, &sampled,
                                                &parameters);
    const bool fullAmplitude = policy->fullAmplitude(this);
    PublishBanks(this, &parameters, fullAmplitude);
    ApplyAtCurrentTick(this, actualWords);
}

namespace {
// The native front supplies a raw ABI packet, not the address of a C++
// parameter object. Keeping this boundary out of IPA also keeps its origin
// opaque while the owner performs late reads across callbacks.
__attribute__((noipa))
void* ApplyActualShakePacket(CameraShakeRig* self, volatile unsigned* actualWords) {
    return self->Apply(actualWords);
}
__attribute__((noipa))
void PrepareActualShakePacket(CameraShakeController* self,
                              volatile unsigned* actualWords) {
    self->Prepare(actualWords);
}
}  // namespace

// Native entry ESP+4 is the first actual word; preserve its address across
// the private cdecl call without forming an array from a formal object.
__attribute__((naked, noipa, optimize("no-optimize-sibling-calls")))
void* NFS_THISCALL ApplyCameraShakeRig(CameraShakeRig*, void*, float, float) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "leal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\tpushl %%ecx\n\tcall %c[owner]\n\taddl $8,%%esp\n\t"
        "leave\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $12"
        : : [owner] "i"(&ApplyActualShakePacket) : "memory");
}
// Native entry ESP+4 is the first actual word; preserve its address across
// the private cdecl call without forming an array from a formal object.
__attribute__((naked, noipa, optimize("no-optimize-sibling-calls")))
void NFS_THISCALL PrepareCameraShakeRig(CameraShakeController*, void*,
                                       void*, unsigned, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "leal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\tpushl %%ecx\n\tcall %c[owner]\n\taddl $8,%%esp\n\t"
        "leave\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $16"
        : : [owner] "i"(&PrepareActualShakePacket) : "memory");
}
}  // namespace nfs::camera
NFS_BIND_CODE(0x00467420, nfs::camera::ApplyCameraShakeRig);
NFS_DIAGNOSTIC_CODE(0x00467420, nfs::camera::ApplyCameraShakeRig);
NFS_BIND_CODE(0x0047BEC0, nfs::camera::PrepareCameraShakeRig);
NFS_DIAGNOSTIC_CODE(0x0047BEC0, nfs::camera::PrepareCameraShakeRig);
