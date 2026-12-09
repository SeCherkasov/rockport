#include "game/world/roads/road_lane_offset_scale.h"
#include "game/math/scalar/turn_units.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/ai/racing/vehicle_nos_potential.h"
#include <bit>
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double UMath_Normalize(float* vector);
}  // namespace nfs::math
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// Angle, Bounds, Clamped, CopyNormalised and others, zAI.obj.

namespace nfs::ai {
// 0x00401270, 25 bytes (the database gave 57: from 0x00401289 on lies a
// stub that calls the trampoline 0x004015C3 and, at 0x00401290, a twin of
// Larger; both are separate bodies, protect/returnjumps.cpp). The lesser
// of two floats: `fcomp`, `test ah,0x5`, `jp` to the second, so the first
// comes back only when it is strictly less --
// equal or unordered pairs answer the second. The answer is a plain `fld`
// of the chosen word. Cdecl, bare `ret`.
__attribute__((naked)) float Min_401270(float first, float second) {
    asm volatile(
        "flds 4(%esp)\n\tfcomps 8(%esp)\n\tfnstsw %ax\n\t"
        "testb $5,%ah\n\tjp 1f\n\tflds 4(%esp)\n\tret\n\t"
        "1: flds 8(%esp)\n\tret");
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// 0x005CB5D0, VU0_Atan2: cdecl, two float words handed over raw, answer
// on the x87 stack.
using Atan401850Fn = long double(unsigned first, unsigned second);

}  // namespace

// 0x00401850, 25 bytes. VU0_Atan2 (0x005CB5D0) of the two words times the
// float at 0x00890510, left wide on the x87 stack. Cdecl, two words, bare
// `ret`.
long double Angle_401850(unsigned first, unsigned second) {
    return ::nfs::CodeAt<Atan401850Fn>(0x005cb5d0u)(first, second) *
           ::nfs::math::turnUnits.radiansPerTurn;
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {


}  // namespace

// 0x00401FD0, 35 bytes. Floor through _ftol: the truncated value, less
// [0x0089096C] (1.0) when it lies above `value` -- mask 0x41 with `jne` at
// 0x00401FE9 skips the subtraction on "below", "equal" and "unordered".
// The answer stays wide in st(0). Cdecl, bare `ret`.
__attribute__((naked)) long double Floor_401fd0(float value) {
    asm volatile(
        "pushl %ecx\n\tflds 8(%esp)\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"  // 0x007C4B80
        "movl %eax,(%esp)\n\tfildl (%esp)\n\tfcoms 8(%esp)\n\t"
        "fnstsw %ax\n\ttestb $65,%ah\n\tjne 1f\n\t"
        "fsubs " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"  // 0x0089096C
        "1: popl %ecx\n\tret"
    );
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

union Range4078a0 {
    float values[2];
    unsigned bits[2];
};
static_assert(sizeof(Range4078a0) == 8);

// 0x004078A0, 81 bytes. Narrows the range {+0x0, +0x4} by the one NosTor
// builds from the argument (0x004077D0, thiscall, `ret 0x4`, writes two
// floats). Mask 0x5: `jnp` at 0x004078BF keeps +0x0 only when it is
// strictly below the new low; `jp` at 0x004078D5 keeps +0x4 only when it
// is strictly below the new high, and otherwise copies the new high's
// word with `mov`. Unordered takes the new value both times.
// Thiscall, `ret 0x4`.
__attribute__((naked)) void NFS_THISCALL Narrow_4078a0(void* self, void* source) {
    asm volatile(
        "movl 4(%%esp),%%eax\n\tsubl $8,%%esp\n\tpushl %%esi\n\t"
        "movl %%ecx,%%esi\n\tpushl %%eax\n\tleal 8(%%esp),%%ecx\n\t"
        "call %P0\n\t"  // 0x004077D0
        "flds (%%esi)\n\tfcoms 4(%%esp)\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\t"
        "jnp 1f\n\tfstp %%st(0)\n\tflds 4(%%esp)\n\t"
        "1: fstps (%%esi)\n\tflds 4(%%esi)\n\tfcoms 8(%%esp)\n\t"
        "fnstsw %%ax\n\ttestb $5,%%ah\n\tjp 2f\n\tfstps 4(%%esi)\n\t"
        "popl %%esi\n\taddl $8,%%esp\n\tret $4\n\t"
        "2: movl 8(%%esp),%%ecx\n\tfstp %%st(0)\n\tmovl %%ecx,4(%%esi)\n\t"
        "popl %%esi\n\taddl $8,%%esp\n\tret $4"
        : : "i"(&VehicleNosPotential::QueryNative));
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x004096F0, 64 bytes. The value of the index-th channel clamped to its
// limits: the pair of floats at +0x4/+0x8 of the 8-byte entry is copied
// before the vtable slot +0x4 (thiscall, `ret 0x4`, wide answer) is asked
// for the value; a value that is not above the low limit (mask 0x41 with
// `je`, so NaN included) becomes the low one, and then one the high limit
// is below (mask 0x5 with `jp`, NaN kept) becomes the high one. The
// answer is left wide. Thiscall, `ret 0x4`.
using Clamp4096f0ValueFn = long double NFS_THISCALL(void* self, int index);

__attribute__((naked)) long double NFS_THISCALL Clamped_4096f0(
    void* self, int index) {
    asm volatile(
        "pushl %ecx\n\tmovl 8(%esp),%eax\n\tflds 8(%ecx,%eax,8)\n\t"
        "movl (%ecx),%edx\n\tfstps (%esp)\n\tpushl %eax\n\t"
        "flds 4(%ecx,%eax,8)\n\tfstps 12(%esp)\n\tcall *4(%edx)\n\t"
        "fcoms 8(%esp)\n\tfnstsw %ax\n\ttestb $65,%ah\n\tje 1f\n\t"
        "fstp %st(0)\n\tflds 8(%esp)\n\t"
        "1: flds (%esp)\n\tfcomp %st(1)\n\tfnstsw %ax\n\t"
        "testb $5,%ah\n\tjp 2f\n\tfstp %st(0)\n\tflds (%esp)\n\t"
        "2: popl %ecx\n\tret $4");
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x0040E820, 19 bytes. Swaps the bytes at `first` and `second`; `first`
// stays in eax. Cdecl, two words, bare `ret`.
unsigned char* Swap_40e820(unsigned char* first, unsigned char* second) {
    const unsigned char kept = *first;
    *first = *second;
    *second = kept;
    return first;
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x00410650, 20 bytes. The word at +0x0 shifted right by 18 (arithmetic)
// times the float at 0x008EB33C, left wide. Thiscall, bare `ret`.
long double NFS_THISCALL Scaled_410650(void* self) {
    const int value = At<int>(self, 0x0) >> 18;
    return static_cast<long double>(value) * Global<float>(::nfs::world::RoadLaneOffsetScaleAddress());
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {// 0x00409C40, SaturatedRatio: thiscall, one float word handed over raw,
// `ret 0x4`, answer on the x87 stack.
using Ratio416810Fn = long double NFS_THISCALL(void* self, unsigned divisor);

}  // namespace

// 0x00416810, 20 bytes. SaturatedRatio (0x00409C40, a tail jump that
// reuses the stack word) on this object by the word at +0xC of the record
// in slot `index` of the table at +0x64. Thiscall, one stack word,
// `ret 0x4`.
long double NFS_THISCALL Ratio_416810(void* self, int index) {
    void* const record = At<void*>(self, 0x64 + index * 4);
    return ::nfs::CodeAt<Ratio416810Fn>(0x00409c40u)(self,
                                                     At<unsigned>(record, 0xc));
}

}  // namespace nfs::ai

namespace nfs::ai {
// 0x00418D30, 41 bytes. Copies the three words of `source` into
// `answer`, then tail-jumps to the normaliser 0x0040FE20 with `answer` as
// both source and destination; eax is its answer. Cdecl, bare `ret`.
using Normalise418d30Fn = float*(const float* source, float* answer);

float* CopyNormalised_418d30(float* answer, const unsigned* source) {
    unsigned* const words = reinterpret_cast<unsigned*>(answer);
    words[0] = source[0];
    words[1] = source[1];
    words[2] = source[2];
    return ::nfs::Named<Normalise418d30Fn>(&::nfs::math::NormaliseIntoGated)(answer, answer);
}

}  // namespace nfs::ai

namespace nfs::ai {
namespace {
// 0x00890968 holds 0.0f; every body below compares against it.
constexpr unsigned kZero4214f0 = ::nfs::copy::at::sharedFloatZero;

}  // namespace

// 0x0041A230, 143 bytes. No stack words popped. dir = to - from, each
// component rounded, normalised by UMath::Normalize (0x00410220), whose
// length is kept rounded in the third argument's slot (`fst` at
// 0x0041A25F). A length at most zero answers 0.0 (`test ah,0x41` + `jnp`
// at 0x0041A271: less and equal leave, unordered goes on). Otherwise the
// wide dot product of (point - origin) with dir, summed x, z, then y; at
// most zero answers 0.0 again (`test ah,0x41` + `jp` at 0x0041A2A9:
// greater and unordered divide), else the rounded length divided by it,
// left wide in st(0). Arguments: from, point, to, origin. Cdecl, `ret`.
using Ratio41a230NormalizeFn = long double(float* vector);

__attribute__((naked)) long double Ratio_41a230(const float* from, const float* point,
                         const float* to, const float* origin) {
    asm volatile(
        "subl $12,%esp\n\tmovl 24(%esp),%eax\n\tmovl 16(%esp),%ecx\n\t"
        "flds (%eax)\n\tfsubs (%ecx)\n\tfstps (%esp)\n\tflds 4(%eax)\n\t"
        "fsubs 4(%ecx)\n\tfstps 4(%esp)\n\tflds 8(%eax)\n\tleal (%esp),%eax\n\t"
        "fsubs 8(%ecx)\n\tpushl %eax\n\tfstps 12(%esp)\n\t"
        "call " NFS_ASM_CODE(4260384) "\n\t"  // 0x00410220
        "fsts 28(%esp)\n\taddl $4,%esp\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
        "fnstsw %ax\n\ttestb $65,%ah\n\tjnp 1f\n\t"
        "movl 20(%esp),%eax\n\tmovl 28(%esp),%ecx\n\tflds (%eax)\n\tfsubs (%ecx)\n\t"
        "flds 4(%eax)\n\tfsubs 4(%ecx)\n\tflds 8(%eax)\n\tfsubs 8(%ecx)\n\t"
        "fxch %st(2)\n\tfmuls (%esp)\n\tfxch %st(2)\n\tfmuls 8(%esp)\n\t"
        "faddp %st,%st(2)\n\tfmuls 4(%esp)\n\tfaddp %st,%st(1)\n\t"
        "fcoms " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
        "fnstsw %ax\n\ttestb $65,%ah\n\tjp 2f\n\tfstp %st(0)\n\t"
        "1: flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
        "addl $12,%esp\n\tret\n\t2: fdivrs 24(%esp)\n\taddl $12,%esp\n\tret"
    );
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00401270, nfs::ai::Min_401270);
NFS_DIAGNOSTIC_CODE(0x00401270, nfs::ai::Min_401270);
NFS_BIND_CODE(0x00401850, nfs::ai::Angle_401850);
NFS_DIAGNOSTIC_CODE(0x00401850, nfs::ai::Angle_401850);
NFS_BIND_CODE(0x00401fd0, nfs::ai::Floor_401fd0);
NFS_DIAGNOSTIC_CODE(0x00401fd0, nfs::ai::Floor_401fd0);
NFS_BIND_CODE(0x004078a0, nfs::ai::Narrow_4078a0);
NFS_DIAGNOSTIC_CODE(0x004078a0, nfs::ai::Narrow_4078a0);
NFS_BIND_CODE(0x004096f0, nfs::ai::Clamped_4096f0);
NFS_DIAGNOSTIC_CODE(0x004096f0, nfs::ai::Clamped_4096f0);
NFS_BIND_CODE(0x0040e820, nfs::ai::Swap_40e820);
NFS_DIAGNOSTIC_CODE(0x0040e820, nfs::ai::Swap_40e820);
NFS_BIND_CODE(0x00410650, nfs::ai::Scaled_410650);
NFS_DIAGNOSTIC_CODE(0x00410650, nfs::ai::Scaled_410650);
NFS_BIND_CODE(0x00416810, nfs::ai::Ratio_416810);
NFS_DIAGNOSTIC_CODE(0x00416810, nfs::ai::Ratio_416810);
NFS_BIND_CODE(0x00418d30, nfs::ai::CopyNormalised_418d30);
NFS_DIAGNOSTIC_CODE(0x00418d30, nfs::ai::CopyNormalised_418d30);
NFS_BIND_CODE(0x0041a230, nfs::ai::Ratio_41a230);
NFS_DIAGNOSTIC_CODE(0x0041a230, nfs::ai::Ratio_41a230);
