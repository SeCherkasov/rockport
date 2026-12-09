#include "game/anim/world_scene/animation_origin.h"
#include "game/math/transforms/transform.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::anim { bool GetWorldHeight_44a3c0(const float*, float*, float*); }
namespace nfs::sweep12 { void InitTransform_bddf0(void*, const unsigned*); }
namespace nfs::math { void* eRotateZ(void*, const void*, unsigned); }

namespace nfs::anim {
namespace {
using AliasWord = unsigned __attribute__((may_alias));
struct __attribute__((aligned(16), may_alias)) InitialMatricesScratch {
    unsigned savedEDI, savedESI, savedEBX;
    float height;
    unsigned turn;
    float up[3], offset[3];
    unsigned unknown2C;
    float heading[3];
    unsigned unknown3C;
    float turned[16];
};
static_assert(sizeof(InitialMatricesScratch) == 0x80);
static_assert(offsetof(InitialMatricesScratch, height) == 0x0c);
static_assert(offsetof(InitialMatricesScratch, turn) == 0x10);
static_assert(offsetof(InitialMatricesScratch, up) == 0x14);
static_assert(offsetof(InitialMatricesScratch, offset) == 0x20);
static_assert(offsetof(InitialMatricesScratch, heading) == 0x30);
static_assert(offsetof(InitialMatricesScratch, turned) == 0x40);

volatile AliasWord* Words(void* p) { return reinterpret_cast<volatile AliasWord*>(p); }
void WriteDiagonal(float* p) {
    auto* const out = Words(p);
    out[0] = 0x3f800000u;
    out[5] = 0x3f800000u;
    out[10] = 0x3f800000u;
    out[15] = 0x3f800000u;
}
void ClearOffDiagonal(float* p) {
    auto* const out = Words(p);
    out[1] = 0u; out[2] = 0u; out[3] = 0u; out[4] = 0u;
    out[6] = 0u; out[7] = 0u; out[8] = 0u; out[9] = 0u;
    out[11] = 0u; out[12] = 0u; out[13] = 0u; out[14] = 0u;
}

// The two wide values survive their first FST32. The height/heading stores
// consume those same x87 values, including signaling-NaN conversion and -0.
__attribute__((noipa, force_align_arg_pointer))
void PreparePlacement(InitialMatricesScratch* frame, bool active) {
#define PLACEMENT_TAIL \
    "fsts 0x28(%0)\n\t" \
    "flds 0x24(%0)\n\tfchs\n\tfstps 0x30(%0)\n\t" \
    "fsts 0x34(%0)\n\tfxch %%st(1)\n\tmovl $0,0x14(%0)\n\t" \
    "fstps 0x38(%0)\n\tmovl $0x3f800000,0x18(%0)\n\t" \
    "movl $0,0x1c(%0)\n\tfstps 0x0c(%0)"
    if (active) {
        const auto* const position = reinterpret_cast<const volatile float*>(NFS_AT(data_0090DAA0));
        const auto* const turn = reinterpret_cast<const volatile unsigned*>(NFS_AT(data_0090DA08));
        asm volatile("flds 0(%1)\n\tmovl 4(%1),%%eax\n\tmovl (%2),%%ecx\n\t"
                     "fsts 0x20(%0)\n\tflds 8(%1)\n\tmovl %%eax,0x24(%0)\n\t"
                     "movl %%ecx,0x10(%0)\n\t" PLACEMENT_TAIL
                     :: "r"(frame), "r"(position), "r"(turn)
                     : "eax", "ecx", "st", "st(1)", "st(2)", "memory");
    } else {
        const auto* const zero = reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
        asm volatile("flds (%1)\n\tmovl $0,0x24(%0)\n\tfsts 0x20(%0)\n\t"
                     "movl $0,0x10(%0)\n\tflds (%1)\n\t" PLACEMENT_TAIL
                     :: "r"(frame), "r"(zero)
                     : "st", "st(1)", "st(2)", "memory");
    }
#undef PLACEMENT_TAIL
}

// These accepted provider signatures return bool/void/pointer in C++. The
// native caller also carries their physical EAX, so capture it without a
// language-level bool conversion. Each outgoing call has an aligned stack.
__attribute__((naked, noipa)) unsigned QueryHeight(InitialMatricesScratch*) {
    asm volatile("push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $4,%%esp\n\t"
                 "mov 8(%%ebp),%%edx\n\tadd $0x14,%%edx\n\tpush %%edx\n\t"
                 "mov 8(%%ebp),%%eax\n\tadd $0xc,%%eax\n\tpush %%eax\n\t"
                 "mov 8(%%ebp),%%ecx\n\tadd $0x30,%%ecx\n\tpush %%ecx\n\tcall %P0\n\t"
                 "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
                 :: "i"(&GetWorldHeight_44a3c0));
}
__attribute__((naked, noipa)) unsigned MakeShift(float*, const float*) {
    asm volatile("push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
                 "mov 12(%%ebp),%%eax\n\tpush %%eax\n\tpush 8(%%ebp)\n\tcall %P0\n\t"
                 "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
                 :: "i"(&sweep12::InitTransform_bddf0));
}
__attribute__((naked, noipa)) unsigned TurnMatrix(float*, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $4,%%esp\n\t"
                 "mov 12(%%ebp),%%ecx\n\tpush %%ecx\n\tmov 8(%%ebp),%%edx\n\tpush %%edx\n\t"
                 "mov %%edx,%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
                 :: "i"(&math::eRotateZ));
}
__attribute__((naked, noipa)) unsigned CopyTurn(float*, const float*, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
                 "mov 12(%%ebp),%%ecx\n\tpush %%ecx\n\tpush 8(%%ebp)\n\tmov 16(%%ebp),%%eax\n\tcall %P0\n\t"
                 "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
                 :: "i"(&math::CopyMatrix4x4_444fe0));
}
}  // namespace

__attribute__((noipa, force_align_arg_pointer))
unsigned AnimationOrigin::InitialMatricesIncoming(const volatile unsigned* words, void* scratch) {
    auto& frame = *static_cast<InitialMatricesScratch*>(scratch);
    // Shift is held before spin; neither output pointer is reloaded later.
    auto* const shift = reinterpret_cast<float*>(words[1]);
    auto* const spin = reinterpret_cast<float*>(words[0]);
    WriteDiagonal(spin);
    ClearOffDiagonal(spin);
    WriteDiagonal(shift);
    const unsigned char initiallyActive = *reinterpret_cast<const volatile unsigned char*>(words + 2);
    ClearOffDiagonal(shift);
    PreparePlacement(&frame, initiallyActive != 0u);
    unsigned reply = QueryHeight(&frame);
    if ((reply & 0xffu) != 0u) Words(frame.offset)[2] = *Words(&frame.height);
    reply = MakeShift(shift, frame.offset);
    const unsigned char finallyActive = *reinterpret_cast<const volatile unsigned char*>(words + 2);
    // Native fills this identity in row order, even when it will not be used.
    auto* const turned = Words(frame.turned);
    for (unsigned i = 0; i != 16u; ++i) {
        turned[i] = (i == 0u || i == 5u || i == 10u || i == 15u) ? 0x3f800000u : 0u;
    }
    if (finallyActive != 0u) {
        const unsigned turn = *Words(&frame.turn) + 0xffffc000u;
        reply = TurnMatrix(frame.turned, turn);
        reply = CopyTurn(spin, frame.turned, reply);
    }
    return (reply & 0xffffff00u) | 1u;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned AnimationOrigin::GetInitialMatrices(float* spin, float* shift, unsigned active) {
    const volatile unsigned words[] = {reinterpret_cast<unsigned>(spin), reinterpret_cast<unsigned>(shift), active};
    InitialMatricesScratch frame;
    return InitialMatricesIncoming(words, &frame);
}

// Reproduce the native aligned scratch F=(original EBP&~15)-128, including
// actual saved EDI/ESI/EBX cells F+0/+4/+8 and the true three incoming words.
__attribute__((naked, noipa))
unsigned AnimationOrigin::GetInitialMatricesEntry(float*, float*, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $0x74,%%esp\n\t"
                 "push %%ebx\n\t.cfi_escape 0x10,3,8,0x75,0,0x09,0xf0,0x1a,0x09,0x88,0x22\n\t"
                 "push %%esi\n\t.cfi_escape 0x10,6,8,0x75,0,0x09,0xf0,0x1a,0x09,0x84,0x22\n\t"
                 "push %%edi\n\t.cfi_escape 0x10,7,8,0x75,0,0x09,0xf0,0x1a,0x09,0x80,0x22\n\t"
                 "mov %%esp,%%edx\n\tlea 8(%%ebp),%%ecx\n\tsub $8,%%esp\n\tpush %%edx\n\tpush %%ecx\n\tcall %P0\n\t"
                 "add $16,%%esp\n\tpop %%edi\n\t.cfi_restore 7\n\tpop %%esi\n\t.cfi_restore 6\n\t"
                 "pop %%ebx\n\t.cfi_restore 3\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
                 ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
                 :: "i"(&AnimationOrigin::InitialMatricesIncoming));
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x00446f00, nfs::anim::AnimationOrigin::GetInitialMatricesEntry);
NFS_DIAGNOSTIC_CODE(0x00446f00, nfs::anim::AnimationOrigin::GetInitialMatricesEntry);
