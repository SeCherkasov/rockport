#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
// 0x006A8F40 -- build the two vectors the pose asks for this tick and hand
// them to whatever the object at +0x34 gives back. Thiscall with one word on
// the stack (`ret 0x4`): the state the numbers are read from. Nothing comes
// back.
//
// The first thing the body does is refuse: with nothing at +0x54 it returns
// having done none of the above. Then two calls through tables -- slot 0x4C of
// the sub-object at +0x4C, which answers a small number this file calls the
// mode, and slot 0x80 of what sits at +0x54, which answers four floats. The
// first three of those are crossed against the state's rows further down; the
// fourth, negated, is the value called `down` here, and the three of them
// dotted against +0x10..+0x18 is the one called `along`.
//
// Two running vectors start at the same three globals (0x008A2FB4 and the two
// behind it) and end up at the sink: the one at +0x28 of the frame below and
// the one at +0x1C. Only the second of them is added to in the mode-zero
// paths; the first takes a single subtraction.
//
// Three of the comparisons below are read from the mask and not from the
// branch, because the two are not the same question:
//
//   `test ah,0x41` with `je` past the replacement leaves the value alone only
//   on "greater" -- so what is written here is `!(current > down)`, and an
//   unordered current is replaced, exactly as the original replaces it;
//   `test ah,0x41` with `jne` past a block runs the block only on "greater";
//   `test ah,0x5` with `jp` past a block runs it only on "less", which is
//   plain `<` and lets the unordered case out with the rest.
//
// Two dot products are stored with `fst` and not `fstp`: the branch is decided
// on what stayed wide on the register stack and the arithmetic after it reads
// the four bytes that were written. Both are written out here as two names,
// because one name cannot be both.
//
// The answers of 0x00401AE0 are taken wide where the original's next
// instruction is `fsubr` or `fmul`, and narrow where it is `fstp`.

#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/legacy/ramp.h"
#include "game/car/suspension/chassis.h"
#include "game/car/original_data/objects.h"
#include "game/car/suspension/chassis_response_graphs.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
const float* Multiply3(const float* left, const float* right, float* result);
long double NFS_THISCALL InterpolateKeyedTable(const void* self, float key);
void Cross_5d3bc0(const float* a, const float* b, float* out);
void Scale3(const float* v, float amount, float* result);
void TransformVector_401670(const void* vector, const void* matrix, void* out);
void UMath_ScaleAdd(const float* a, float amount, const float* b, float* result);
}  // namespace nfs::math



namespace nfs::posevectors {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<Fn**>(table + offset);
}

using ModeFn = int NFS_THISCALL(void*);
using PoseFn = void* NFS_THISCALL(void*);
using AskFn = bool NFS_THISCALL(void*);
using SinkFn = void* NFS_THISCALL(void*);
using ApplyFn = void NFS_THISCALL(void*, const float*, const float*);

using RatioWideFn = float(float, float, float);
using RatioFn = float(float, float, float);
using CurveFn = long double NFS_THISCALL(const void*, float);
using Multiply3Fn = const float*(const float*, const float*, float*);
using Scale3Fn = void(const float*, float, float*);
using MultiplyAdd3Fn = void(const float*, float, const float*, float*);
using RotateFn = void(const void*, const void*, void*);
using CrossFn = void(const float*, const float*, float*);

}  // namespace

void NFS_THISCALL Chassis_DoJumpStabilizer(void* self, void* state) {
    void* const statePointer = state;
    auto* const chassis = static_cast<::nfs::car::Chassis*>(self);
    if (chassis->field_54 == nullptr) {
        return;
    }

    void* const owner = &chassis->field_4c;
    const int mode = Slot<ModeFn>(owner, 0x4cu)(owner);

    void* const holder = chassis->field_54;
    void* const pose = Slot<PoseFn>(holder, 0x80u)(holder);

    struct NumericFrame {
        float axis[4];
        float down;
        float along;
        float first[3];
        float second[3];
        void* formalAddress;
        float weight;
        float curve;
    } frame;
    static_assert(__builtin_offsetof(NumericFrame, formalAddress) == 48);
    frame.formalAddress = &state;
    float* const axis = frame.axis;
    float& down = frame.down;
    float& along = frame.along;
    float* const first = frame.first;
    float* const second = frame.second;
    // Raw axis/global snapshots and the original Z/Y/X dot order.
    asm volatile(
        "movl 4(%[pose]), %%edx\n\t"
        "movl (%[pose]), %%ecx\n\t"
        "movl %%edx, 4(%[frame])\n\t"
        "movl %%ecx, (%[frame])\n\t"
        "movl 12(%[pose]), %%edx\n\t"
        "movl %%edx, 12(%[frame])\n\t"
        "movl 8(%[pose]), %%ecx\n\t"
        "movl " NFS_ASM_AT(nfs_math_vector_constants, +0x00, 0x008a2fb4) ", %%eax\n\t"
        "flds 12(%[frame])\n\t"
        "fchs\n\t"
        "movl " NFS_ASM_AT(nfs_math_vector_constants, +0x08, 0x008a2fbc) ", %%edx\n\t"
        "fstps 16(%[frame])\n\t"
        "movl %%ecx, 8(%[frame])\n\t"
        "flds 8(%[frame])\n\t"
        "movl " NFS_ASM_AT(nfs_math_vector_constants, +0x04, 0x008a2fb8) ", %%ecx\n\t"
        "fmuls 0x18(%[pointer])\n\t"
        "flds 4(%[frame])\n\t"
        "fmuls 0x14(%[pointer])\n\t"
        "faddp %%st, %%st(1)\n\t"
        "flds (%[frame])\n\t"
        "fmuls 0x10(%[pointer])\n\t"
        "movl %%ecx, 28(%[frame])\n\t"
        "movl %%ecx, 40(%[frame])\n\t"
        "faddp %%st, %%st(1)\n\t"
        "movl %%eax, 24(%[frame])\n\t"
        "movl %%edx, 32(%[frame])\n\t"
        "fstps 20(%[frame])\n\t"
        "movl %%eax, 36(%[frame])\n\t"
        "movl %%edx, 44(%[frame])"
        : [storage] "+m"(frame)
        : [pose] "r"(pose), [pointer] "r"(statePointer), [frame] "r"(&frame)
        : "eax", "ecx", "edx", "memory", "st", "st(1)");

    bool touched = false;
    if (mode == 0) {
        // Keep the factor wide beneath the ordered guards. The proven Ramp
        // calls use raw words; both cap and room overwrite the true formal.
        asm volatile(
            "flds 0xc0(%[pointer])\n\t"
            "fadds 0x84(%[self])\n\t"
            "fstps 0x84(%[self])\n\t"
            "flds 0x88(%[self])\n\t"
            "fcoms 16(%[frame])\n\t"
            "fnstsw %%ax\n\t"
            "testb $0x41, %%ah\n\t"
            "je 1f\n\t"
            "fstp %%st(0)\n\t"
            "flds 16(%[frame])\n\t"
            "1: movl 48(%[frame]), %%eax\n\t"
            "fsts (%%eax)\n\t"
            "fstps 0x88(%[self])\n\t"
            "flds " NFS_ASM_AT(rdata_008AAC70, +0x0, 0x008aac70) "\n\t"
            "flds 0x84(%[self])\n\t"
            "fcomps " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
            "fnstsw %%ax\n\t"
            "testb $0x41, %%ah\n\t"
            "jne 9f\n\t"
            "flds 20(%[frame])\n\t"
            "fcomps " NFS_ASM_AT(rdata_008AACC8, +0x0, 0x008aacc8) "\n\t"
            "fnstsw %%ax\n\t"
            "testb $0x41, %%ah\n\t"
            "jne 9f\n\t"
            "movl 48(%[frame]), %%eax\n\t"
            "flds (%%eax)\n\t"
            "fcomps " NFS_ASM_AT(rdata_008AAC9C, +0x0, 0x008aac9c) "\n\t"
            "fnstsw %%ax\n\t"
            "testb $0x41, %%ah\n\t"
            "jne 9f\n\t"
            "flds 0x54(%[pointer])\n\t"
            "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
            "fnstsw %%ax\n\t"
            "testb $0x5, %%ah\n\t"
            "jp 9f\n\t"
            "flds 16(%[frame])\n\t"
            "fcomps " NFS_ASM_AT(sharedCarAndMathFloat6, +0x0, 0x008aac74) "\n\t"
            "fnstsw %%ax\n\t"
            "testb $0x5, %%ah\n\t"
            "jp 9f\n\t"
            "movl 16(%[frame]), %%eax\n\t"
            "fstp %%st(0)\n\t"
            "pushl $0x40c00000\n\t"
            "pushl $0\n\t"
            "pushl %%eax\n\t"
            "call " NFS_ASM_CODE(4201184) "\n\t"
            "fsubrs " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
            "movl 0xbc(%[pointer]), %%ecx\n\t"
            "pushl $0x41a00000\n\t"
            "pushl $0\n\t"
            "movl 48(%[frame]), %%eax\n\t"
            "fstps (%%eax)\n\t"
            "pushl %%ecx\n\t"
            "call " NFS_ASM_CODE(4201184) "\n\t"
            "movl 48(%[frame]), %%eax\n\t"
            "fmuls (%%eax)\n\t"
            "addl $24, %%esp\n\t"
            "fmuls " NFS_ASM_AT(rdata_008AAC84, +0x0, 0x008aac84) "\n\t"
            "fadds " NFS_ASM_AT(rdata_008AAC70, +0x0, 0x008aac70) "\n\t"
            "9: fmuls 0xac(%[pointer])\n\t"
            "movl 36(%[frame]), %%edx\n\t"
            "movl 44(%[frame]), %%eax\n\t"
            "movl %%edx, 36(%[frame])\n\t"
            "fchs\n\t"
            "movl %%eax, 44(%[frame])\n\t"
            "flds 40(%[frame])\n\t"
            "fadd %%st(1), %%st\n\t"
            "fstps 40(%[frame])\n\t"
            "fstp %%st(0)"
            : [storage] "+m"(frame)
            : [self] "r"(self), [pointer] "r"(statePointer), [frame] "r"(&frame)
            : "eax", "ecx", "edx", "cc", "memory",
              "st", "st(1)", "st(2)", "st(3)",
              "st(4)", "st(5)", "st(6)", "st(7)");
        touched = true;
    } else {
        asm volatile("movl $0, 0x84(%[self])\n\t"
                     "movl $0, 0x88(%[self])"
                     : : [self] "r"(self) : "memory");
    }

    if (mode < 2) {
        unsigned char elevated;
        asm volatile(
            "flds 0x14(%[pointer])\n\t"
            "fcomps " NFS_ASM_AT(sharedFloat0p8, +0x0, 0x0089119c) "\n\t"
            "fnstsw %%ax\n\t"
            "testb $0x41, %%ah\n\t"
            "setz %[elevated]"
            : [elevated] "=qm"(elevated) : [pointer] "r"(statePointer)
            : "eax", "cc", "memory", "st");
        if (elevated != 0) {
            void* const asked = chassis->field_54;
            if (!Slot<AskFn>(asked, 0x78u)(asked)) {
                volatile unsigned speedWord;
                volatile unsigned zeroWord = 0;
                volatile unsigned fiveWord = 0x40a00000u;
                asm volatile("movl 0xbc(%[pointer]), %%eax\n\t"
                             "movl %%eax, %[word]"
                             : [word] "=m"(speedWord) : [pointer] "r"(statePointer)
                             : "eax", "memory");
                asm volatile("fstps %[weight]"
                    : [weight] "=m"(frame.weight)
                    : "t"(::nfs::Named<::nfs::math::RampFn>(
                              &::nfs::math::InverseLerp_401ae0)(
                              __builtin_bit_cast(float, speedWord),
                              __builtin_bit_cast(float, zeroWord),
                              __builtin_bit_cast(float, fiveWord)))
                    : "memory", "st");
                volatile unsigned spanWord;
                asm volatile(
                    "fstps %[formal]\n\t"
                    "movl %[formal], %%eax\n\t"
                    "movl %%eax, %[span]"
                    : [formal] "+m"(state), [span] "=m"(spanWord)
                    : "t"(::nfs::Named<::nfs::math::LengthOf_410180Fn>(
                              &::nfs::math::LengthOf_410180)(
                              &At<float>(statePointer, 0x90u)))
                    : "eax", "memory", "st");
                asm volatile("fmuls %[weight]\n\t"
                             "fstps %[curve]"
                    : [curve] "=m"(frame.curve)
                    : "t"(::nfs::Named<CurveFn>(&::nfs::math::InterpolateKeyedTable)(
                              car::ChassisResponseGraphs::JumpStabilizerGain(),
                              __builtin_bit_cast(float, spanWord))),
                      [weight] "m"(frame.weight)
                    : "memory", "st");

                float work[3];
                ::nfs::Named<Multiply3Fn>(&::nfs::math::Multiply3)(
                    &At<float>(statePointer, 0x90u), &At<float>(statePointer, 0xa0u), work);
                volatile unsigned scaleWord;
                asm volatile("flds %[curve]\n\t"
                             "fchs\n\t"
                             "fstps %[word]"
                    : [word] "=m"(scaleWord) : [curve] "m"(frame.curve)
                    : "memory", "st");
                ::nfs::Named<Scale3Fn>(&::nfs::math::Scale3)(
                    work, __builtin_bit_cast(float, scaleWord), work);
                asm volatile("movl $0, %[y]" : [y] "=m"(work[1]) : : "memory");
                ::nfs::Named<RotateFn>(&::nfs::math::TransformVector_401670)(
                    work, statePointer, work);
                asm volatile(
                    "flds %[firstX]\n\t"
                    "fadds %[workX]\n\t"
                    "fstps %[firstX]\n\t"
                    "flds %[firstY]\n\t"
                    "fadds %[workY]\n\t"
                    "fstps %[firstY]\n\t"
                    "flds %[workZ]\n\t"
                    "fadds %[firstZ]\n\t"
                    "fstps %[firstZ]"
                    : [firstX] "+m"(first[0]), [firstY] "+m"(first[1]),
                      [firstZ] "+m"(first[2])
                    : [workX] "m"(work[0]), [workY] "m"(work[1]), [workZ] "m"(work[2])
                    : "memory", "st");
                touched = true;
            }
        }
    }

    bool published = false;
    if (mode == 0) {
        unsigned char supported;
        asm volatile(
            "flds %[axisY]\n\t"
            "fcomps " NFS_ASM_AT(sharedFloat0p9, +0x0, 0x00899124) "\n\t"
            "fnstsw %%ax\n\t"
            "testb $0x41, %%ah\n\t"
            "jne 1f\n\t"
            "flds 0x14(%[pointer])\n\t"
            "fcomps " NFS_ASM_AT(earlySharedFloat0p1, +0x0, 0x00890cd4) "\n\t"
            "fnstsw %%ax\n\t"
            "testb $0x41, %%ah\n\t"
            "jne 1f\n\t"
            "flds %[along]\n\t"
            "fcomps " NFS_ASM_AT(sharedFloat0p8, +0x0, 0x0089119c) "\n\t"
            "fnstsw %%ax\n\t"
            "testb $0x41, %%ah\n\t"
            "jne 1f\n\t"
            "flds %[down]\n\t"
            "fcomps " NFS_ASM_AT(sharedVehicleAndMathEpsilon, +0x0, 0x008aabe0) "\n\t"
            "fnstsw %%ax\n\t"
            "testb $0x41, %%ah\n\t"
            "1: setz %[supported]"
            : [supported] "=qm"(supported)
            : [axisY] "m"(axis[1]), [along] "m"(along), [down] "m"(down),
              [pointer] "r"(statePointer)
            : "eax", "cc", "memory", "st");
        if (supported != 0) {
            volatile unsigned downWord;
            volatile unsigned speedWord;
            volatile unsigned zeroWord = 0;
            volatile unsigned fifteenWord = 0x41700000u;
            volatile unsigned fiveWord = 0x40a00000u;
            asm volatile("movl %[down], %%eax\n\t"
                         "movl %%eax, %[word]"
                : [word] "=m"(downWord) : [down] "m"(down)
                : "eax", "memory");
            asm volatile(
                "fsubrs " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
                "movl 0xbc(%[pointer]), %%eax\n\t"
                "movl %%eax, %[speed]\n\t"
                "fstps %[down]"
                : [speed] "=m"(speedWord), [down] "=m"(down)
                : "t"(::nfs::Named<::nfs::math::RampFn>(
                          &::nfs::math::InverseLerp_401ae0)(
                          __builtin_bit_cast(float, downWord),
                          __builtin_bit_cast(float, zeroWord),
                          __builtin_bit_cast(float, fifteenWord))),
                  [pointer] "r"(statePointer)
                : "eax", "memory", "st");
            asm volatile("fstps %[along]"
                : [along] "=m"(along)
                : "t"(::nfs::Named<::nfs::math::RampFn>(
                          &::nfs::math::InverseLerp_401ae0)(
                          __builtin_bit_cast(float, speedWord),
                          __builtin_bit_cast(float, zeroWord),
                          __builtin_bit_cast(float, fiveWord)))
                : "memory", "st");

            float work[3];
            ::nfs::Named<CrossFn>(&::nfs::math::Cross_5d3bc0)(
                &At<float>(statePointer, 0x0u), axis, work);
            unsigned char inward;
            asm volatile(
                "flds %[z]\n\t"
                "fmuls 0x28(%[pointer])\n\t"
                "flds %[y]\n\t"
                "fmuls 0x24(%[pointer])\n\t"
                "faddp %%st, %%st(1)\n\t"
                "flds %[x]\n\t"
                "fmuls 0x20(%[pointer])\n\t"
                "faddp %%st, %%st(1)\n\t"
                "fsts %[formal]\n\t"
                "fcomps " NFS_ASM_AT(sharedFloat0p99, +0x0, 0x00895c40) "\n\t"
                "fnstsw %%ax\n\t"
                "testb $0x5, %%ah\n\t"
                "setnp %[inward]"
                : [formal] "+m"(state), [inward] "=qm"(inward)
                : [x] "m"(work[0]), [y] "m"(work[1]), [z] "m"(work[2]),
                  [pointer] "r"(statePointer)
                : "eax", "cc", "memory", "st", "st(1)");
            if (inward != 0) {
                float side[3];
                ::nfs::Named<CrossFn>(&::nfs::math::Cross_5d3bc0)(
                    work, &At<float>(statePointer, 0x20u), side);
                volatile unsigned pushWord;
                asm volatile(
                    "flds %[formal]\n\t"
                    "fsubs " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
                    "fmuls 0xac(%[pointer])\n\t"
                    "fmuls %[along]\n\t"
                    "fmuls %[down]\n\t"
                    "fmuls " NFS_ASM_AT(rdata_00891184, +0x0, 0x00891184) "\n\t"
                    "fstps %[word]"
                    : [word] "=m"(pushWord)
                    : [formal] "m"(state), [pointer] "r"(statePointer),
                      [along] "m"(along), [down] "m"(down)
                    : "memory", "st");
                ::nfs::Named<MultiplyAdd3Fn>(&::nfs::math::UMath_ScaleAdd)(
                    side, __builtin_bit_cast(float, pushWord), first, first);
                touched = true;
            }

            ::nfs::Named<CrossFn>(&::nfs::math::Cross_5d3bc0)(
                axis, &At<float>(statePointer, 0x20u), work);
            unsigned char twisted;
            asm volatile(
                "flds %[z]\n\t"
                "fmuls 8(%[pointer])\n\t"
                "flds %[y]\n\t"
                "fmuls 4(%[pointer])\n\t"
                "faddp %%st, %%st(1)\n\t"
                "flds %[x]\n\t"
                "fmuls (%[pointer])\n\t"
                "faddp %%st, %%st(1)\n\t"
                "fsts %[formal]\n\t"
                "fcomps " NFS_ASM_AT(sharedFloat0p99, +0x0, 0x00895c40) "\n\t"
                "fnstsw %%ax\n\t"
                "testb $0x5, %%ah\n\t"
                "setnp %[twisted]"
                : [formal] "+m"(state), [twisted] "=qm"(twisted)
                : [x] "m"(work[0]), [y] "m"(work[1]), [z] "m"(work[2]),
                  [pointer] "r"(statePointer)
                : "eax", "cc", "memory", "st", "st(1)");
            if (twisted != 0) {
                float side[3];
                ::nfs::Named<CrossFn>(&::nfs::math::Cross_5d3bc0)(
                    work, &At<float>(statePointer, 0x0u), side);
                volatile unsigned pushWord;
                asm volatile(
                    "flds %[formal]\n\t"
                    "fsubs " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
                    "fmuls 0xac(%[pointer])\n\t"
                    "fmuls %[along]\n\t"
                    "fmuls %[down]\n\t"
                    "fmuls " NFS_ASM_AT(rdata_008AAD94, +0x0, 0x008aad94) "\n\t"
                    "fstps %[word]"
                    : [word] "=m"(pushWord)
                    : [formal] "m"(state), [pointer] "r"(statePointer),
                      [along] "m"(along), [down] "m"(down)
                    : "memory", "st");
                ::nfs::Named<MultiplyAdd3Fn>(&::nfs::math::UMath_ScaleAdd)(
                    side, __builtin_bit_cast(float, pushWord), first, first);
                published = true;
            }
        }
    }

    if (!published && !touched) {
        return;
    }

    void* const sinkOwner = chassis->field_34;
    void* const sink = Slot<SinkFn>(sinkOwner, 0x54u)(sinkOwner);
    Slot<ApplyFn>(sink, 0x84u)(sink, second, first);
}

}  // namespace nfs::posevectors

NFS_BIND_CODE(0x006a8f40, nfs::posevectors::Chassis_DoJumpStabilizer);
NFS_DIAGNOSTIC_CODE(0x006a8f40, nfs::posevectors::Chassis_DoJumpStabilizer);
