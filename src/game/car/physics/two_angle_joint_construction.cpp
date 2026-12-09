#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/car/physics/two_angle_joint.h"

#include "core/hook.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using MatrixToQuaternion = void(const void*, void*);

template<class T> T Held(T value) {
    asm volatile("" : "+r"(value) : : "memory");
    return value;
}

// 48B0F7..48B11C: axis loads are fresh after matrix conversion. The native
// fourth incoming word is the F32 publication, not a private local variable.
void PublishAxisSquared(const volatile Word* axis, volatile Word* scratch) {
    asm volatile("flds 8(%[axis])\n\t"
                 "flds 4(%[axis])\n\t"
                 "flds 0(%[axis])\n\t"
                 "fld %%st(0)\n\t"
                 "fmul %%st(1), %%st\n\t"
                 "fld %%st(2)\n\t"
                 "fmul %%st(3), %%st\n\t"
                 "faddp %%st, %%st(1)\n\t"
                 "fld %%st(3)\n\t"
                 "fmul %%st(4), %%st\n\t"
                 "faddp %%st, %%st(1)\n\t"
                 "fstps (%[scratch])\n\t"
                 "fstp %%st(0)\n\t"
                 "fstp %%st(0)\n\t"
                 "fstp %%st(0)"
                 : : [axis] "r"(axis), [scratch] "r"(scratch)
                 : "st", "st(1)", "st(2)", "st(3)", "st(4)", "memory");
}
} // namespace

void TwoAngleJoint::ClearConstraintRows() {
    firstRow.signedCosine = 0.0f;
    firstRow.zero0 = 0;
    firstRow.sine = 0.0f;
    firstRow.sineProjection = 0.0f;
    firstRow.zero1 = 0;
    firstRow.cosineProjection = 0.0f;
    secondRow.signedCosine = 0.0f;
    secondRow.zero0 = 0;
    secondRow.sine = 0.0f;
    secondRow.sineProjection = 0.0f;
    secondRow.zero1 = 0;
    secondRow.cosineProjection = 0.0f;
}

void TwoAngleJoint::CopyAxis(const volatile unsigned* axis,
                             volatile unsigned* incoming, unsigned& word64) {
    axisWords[0] = axis[0];
    const unsigned y = Held(axis[1]);
    word64 = Held(incoming[6]);
    axisWords[1] = y;
    axisWords[2] = axis[2];
}

void TwoAngleJoint::BuildConstraintRows(volatile unsigned* scratch,
                                        long double length) {
    const float& scale = *reinterpret_cast<const float*>(NFS_AT(turnConversionScales));
    // Keep sine/cosine and length wide across their F32 publications. Native
    // also writes cos(second) to original S16 before +2C, then reloads S16
    // for the final product; replacing either FST with FSTP changes that seam.
    asm volatile("fldt %[length]\n\t"
                 "flds 0x58(%[self])\n\t"
                 "fmuls %[scale]\n\t"
                 "movl $0, 0x18(%[self])\n\t"
                 "movl $0, 0x24(%[self])\n\t"
                 "fld %%st(0)\n\t"
                 "fcos\n\t"
                 "fld %%st(0)\n\t"
                 "fchs\n\t"
                 "fstps 0x14(%[self])\n\t"
                 "fxch %%st(1)\n\t"
                 "fsin\n\t"
                 "fsts 0x1c(%[self])\n\t"
                 "fmul %%st(2), %%st\n\t"
                 "fstps 0x20(%[self])\n\t"
                 "fmul %%st(1), %%st\n\t"
                 "fstps 0x28(%[self])\n\t"
                 "flds 0x5c(%[self])\n\t"
                 "movl $0, 0x30(%[self])\n\t"
                 "fmuls %[scale]\n\t"
                 "movl $0, 0x3c(%[self])\n\t"
                 "fld %%st(0)\n\t"
                 "fcos\n\t"
                 "fsts (%[scratch])\n\t"
                 "fstps 0x2c(%[self])\n\t"
                 "fsin\n\t"
                 "fsts 0x34(%[self])\n\t"
                 "fmul %%st(1), %%st\n\t"
                 "fchs\n\t"
                 "fstps 0x38(%[self])\n\t"
                 "flds (%[scratch])\n\t"
                 "fmul %%st(1), %%st\n\t"
                 "fstps 0x40(%[self])\n\t"
                 "fstp %%st(0)"
                 : : [self] "r"(this), [scratch] "r"(scratch),
                     [length] "m"(length), [scale] "m"(scale)
                 : "st", "st(1)", "st(2)", "st(3)", "memory");
}

struct TwoAngleJointConstructionEntries {
    __attribute__((used, noipa, force_align_arg_pointer))
    static void* Run(TwoAngleJoint* self, volatile unsigned* incoming) {
        const unsigned word44 = Held(incoming[3]);
        const float& scale = *reinterpret_cast<const float*>(NFS_AT(sharedTurnsPerDegree));
        long double first;
        asm volatile("flds %[input]\n\tfmuls %[scale]"
                     : "=t"(first) : [input] "m"(incoming[1]),
                       [scale] "m"(scale) : "memory");
        const auto* const axis = Held(
            reinterpret_cast<const volatile Word*>(incoming[5]));
        const unsigned word48 = Held(incoming[4]);

        self->table = NFS_AT(twoAngleJointDispatch);
        self->ClearConstraintRows();
        self->unk_44 = word44;
        self->unk_48 = word48;
        unsigned word64;
        self->CopyAxis(axis, incoming, word64);
        asm volatile("fstps %[output]" : [output] "=m"(self->firstLimit)
                     : "t"(first) : "st", "memory");

        long double second;
        asm volatile("flds %[input]\n\tfmuls %[scale]"
                     : "=t"(second) : [input] "m"(incoming[2]),
                       [scale] "m"(scale) : "memory");
        const void* const matrix = Held(reinterpret_cast<const void*>(incoming[0]));
        asm volatile("fstps %[output]" : [output] "=m"(self->secondLimit)
                     : "t"(second) : "st", "memory");
        self->enabled = 1;
        self->unk_64 = word64;
        CodeAt<MatrixToQuaternion>(0x005d06a0u)(matrix,
            const_cast<unsigned*>(self->quaternionWords));

        PublishAxisSquared(axis, &incoming[3]);
        const unsigned squaredWord = Held(incoming[3]);
        const long double length = Named<math::SquareRootRawFn>(
            &math::SquareRootRaw)(std::bit_cast<float>(squaredWord));
        self->BuildConstraintRows(&incoming[3], length);
        return self;
    }
};

// Both native S16 publications must reach the caller's original fourth word.
__attribute__((naked)) void* NFS_THISCALL TwoAngleJoint::Construct(
    TwoAngleJoint*, const void*, unsigned, unsigned, unsigned, unsigned,
    const float*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c[run]\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $28"
                 : : [run] "i"(&TwoAngleJointConstructionEntries::Run) : "memory");
}
} // namespace nfs::car

NFS_BIND_CODE(0x0048b070, nfs::car::TwoAngleJoint::Construct);
NFS_DIAGNOSTIC_CODE(0x0048b070, nfs::car::TwoAngleJoint::Construct);
