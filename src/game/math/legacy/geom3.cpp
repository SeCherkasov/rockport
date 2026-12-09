#include "game/math/geometry/legacy_geometry.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/math/original_data/objects.h"
#include "game/math/scalar/trigonometric_series_coefficients.h"
#include "core/original_data/shared/objects.h"

// The third slice of the band. Four of these are the same normalise written
// twice over — three components, and three with a scale factor — and they are
// kept apart rather than folded, because what each does at zero length is the
// only thing that distinguishes them and folding would lose it.
//
// The cosine here is the game's own, not the library's: a twelfth-order series
// with a range reduction that only ever subtracts. It is safe for the angles
// the caller feeds it and not for anything else, which is why it is not a
// general cosine and is not named as one.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

inline long double Wide(float value) { return value; }

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline float SquareRoot(float value) {
    float result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

}  // namespace

// A four-wide point through the rotation with the translation taken off
// rather than put on — the transform a point makes going the other way when
// the rotation is already transposed.


// A two-dimensional range grown to hold one point, no margin.


// A scaled vector accumulated into another, walked backwards four at a time
// with the odd tail taken first. The count is not checked against zero: a
// count of nothing runs one round of the unrolled body over the four words
// before the arrays, which is what the original does and what the callers
// therefore must already avoid.


// The cosine the game carries with it: brought under a turn by repeated
// subtraction and then twelve orders of the series. Only positive angles
// reduce, so this is the cosine of what the callers pass and not of anything
// else.


// A point inside a box that has been grown by the same margin on every side.
// The tests are written as the negations the original tests, so a NaN
// anywhere leaves the point inside.
// The answer is a whole word, as the original's `mov eax,1` / `xor eax,eax`:
// its callers test eax, not al, and a bool left the upper bytes to chance.


// The inverse of a rigid transform written back over itself. The three
// off-diagonal pairs swap and then the translation is carried back through
// what the swap left behind, so the reads below are of the transposed values,
// not the original ones.
void InvertRigidTransformInPlace([[maybe_unused]] void* matrix) {
    // Retain the third transposed value on x87, then publish the three
    // translation components in the original load/arithmetic/store order.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax,DWORD PTR [esp+0x4]\n\t"
        "fld DWORD PTR [eax+0x4]\n\t"
        "mov ecx,DWORD PTR [eax+0x10]\n\t"
        "fstp DWORD PTR [eax+0x10]\n\t"
        "mov edx,DWORD PTR [eax+0x20]\n\t"
        "fld DWORD PTR [eax+0x8]\n\t"
        "mov DWORD PTR [eax+0x4],ecx\n\t"
        "fstp DWORD PTR [eax+0x20]\n\t"
        "mov ecx,DWORD PTR [eax+0x24]\n\t"
        "fld DWORD PTR [eax+0x18]\n\t"
        "mov DWORD PTR [eax+0x8],edx\n\t"
        "fst DWORD PTR [eax+0x24]\n\t"
        "mov DWORD PTR [eax+0x18],ecx\n\t"
        "fld DWORD PTR [eax+0x30]\n\t"
        "fld DWORD PTR [eax+0x34]\n\t"
        "fld DWORD PTR [eax+0x38]\n\t"
        "fld st(2)\n\t"
        "fmul DWORD PTR [eax]\n\t"
        "fchs\n\t"
        "fld st(2)\n\t"
        "fmul DWORD PTR [eax+0x10]\n\t"
        "fsubp st(1),st\n\t"
        "fld st(1)\n\t"
        "fmul DWORD PTR [eax+0x20]\n\t"
        "fsubp st(1),st\n\t"
        "fstp DWORD PTR [eax+0x30]\n\t"
        "fld st(2)\n\t"
        "fmul DWORD PTR [eax+0x4]\n\t"
        "fchs\n\t"
        "fld st(2)\n\t"
        "fmul DWORD PTR [eax+0x14]\n\t"
        "fsubp st(1),st\n\t"
        "fld st(1)\n\t"
        "fmul st,st(5)\n\t"
        "fsubp st(1),st\n\t"
        "fstp DWORD PTR [eax+0x34]\n\t"
        "fxch st(2)\n\t"
        "fmul DWORD PTR [eax+0x8]\n\t"
        "fchs\n\t"
        "fxch st(1)\n\t"
        "fmul DWORD PTR [eax+0x18]\n\t"
        "fsubp st(1),st\n\t"
        "fxch st(1)\n\t"
        "fmul DWORD PTR [eax+0x28]\n\t"
        "fsubp st(1),st\n\t"
        "fstp DWORD PTR [eax+0x38]\n\t"
        "fstp st(0)\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// A record opened out of ten arguments: four words copied straight through,
// three vectors unpacked into rows of four, and three more words at the end.
void NFS_THISCALL FillTenFieldRecord(void* self, unsigned first,
                                     unsigned second, unsigned third,
                                     unsigned fourth, const float* firstRow,
                                     const float* secondRow,
                                     const float* thirdRow, unsigned eighth,
                                     unsigned ninth, unsigned tenth) {
    At<unsigned>(self, 0x00) = first;
    At<unsigned>(self, 0x04) = second;
    At<unsigned>(self, 0x08) = third;
    At<unsigned>(self, 0x0c) = fourth;

    At<unsigned>(self, 0x10) = At<unsigned>(firstRow, 0x0);
    At<float>(self, 0x14) = firstRow[1];
    At<float>(self, 0x18) = firstRow[2];

    At<unsigned>(self, 0x20) = At<unsigned>(secondRow, 0x0);
    At<float>(self, 0x24) = secondRow[1];
    At<float>(self, 0x28) = secondRow[2];

    At<unsigned>(self, 0x30) = At<unsigned>(thirdRow, 0x0);
    At<float>(self, 0x34) = thirdRow[1];
    At<float>(self, 0x38) = thirdRow[2];

    At<unsigned>(self, 0x40) = eighth;
    At<unsigned>(self, 0x44) = ninth;
    At<unsigned>(self, 0x48) = tenth;
}

// Both ends of a segment strictly inside the sphere the object keeps. Either
// end on the surface, or a NaN anywhere, answers no.


// 0x0045F490. Keep Z/Y/X loads, wide FSQRT and FUCOMPP status gating.
// The nonzero path snapshots Y and raw Z before the first destination store;
// raw Z replaces the actual source argument slot. EAX replies with result,
// ECX with source (or zero on the fallback), and EDX remains unchanged.
void NormaliseThree(float* result, const float* source) {
    asm volatile("movl 8(%%esp), %%ecx\n\t"
                 "flds 8(%%ecx)\n\t"
                 "flds 4(%%ecx)\n\t"
                 "flds 0(%%ecx)\n\t"
                 "fld %%st(0)\n\t"
                 "fmul %%st(1), %%st\n\t"
                 "fld %%st(2)\n\t"
                 "fmul %%st(3), %%st\n\t"
                 "faddp %%st, %%st(1)\n\t"
                 "fld %%st(3)\n\t"
                 "fmul %%st(4), %%st\n\t"
                 "faddp %%st, %%st(1)\n\t"
                 "fsqrt\n\t"
                 "fstp %%st(3)\n\t"
                 "fstp %%st(0)\n\t"
                 "fstp %%st(0)\n\t"
                 "flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
                 "fld %%st(1)\n\t"
                 "fucompp\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x44, %%ah\n\t"
                 "jnp 1f\n\t"
                 "fdivrs " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"  // 0x0089096C
                 "movl 8(%%ecx), %%eax\n\t"
                 "movl %%eax, 8(%%esp)\n\t"
                 "movl 4(%%esp), %%eax\n\t"
                 "flds 4(%%ecx)\n\t"
                 "fld %%st(1)\n\t"
                 "fmuls 0(%%ecx)\n\t"
                 "fstps 0(%%eax)\n\t"
                 "fmul %%st(1), %%st\n\t"
                 "fstps 4(%%eax)\n\t"
                 "flds 8(%%esp)\n\t"
                 "fmul %%st(1), %%st\n\t"
                 "fstps 8(%%eax)\n\t"
                 "fstp %%st(0)\n\t"
                 "ret\n\t"
                 "1: movl 4(%%esp), %%eax\n\t"
                 "fstp %%st(0)\n\t"
                 "xorl %%ecx, %%ecx\n\t"
                 "movl $0x3f800000, 0(%%eax)\n\t"
                 "movl %%ecx, 4(%%eax)\n\t"
                 "movl %%ecx, 8(%%eax)\n\t"
                 "ret"
                 : "+m"(source)
                 : "m"(result)
                 : "eax", "ecx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// The same, with the length divided by a scale first. At zero the answer is
// the scale itself along the first axis, not one — the caller uses that to
// tell a degenerate vector apart from a unit one.


// The point on a line nearest another, worked in the plane that drops the
// middle component and written back with that component cleared. A
// degenerate line gives its own start.
//
// Only one of the two differences is rounded, and it is not rounded
// everywhere. `fst DWORD PTR [esp+0x8]` at 0x00767654 parks the second one as
// a float while leaving the wide copy on the stack: the length at 0x0076765a
// squares the wide value, the numerator at 0x0076767d and the answer at
// 0x00767695 both reload the slot. The first difference never leaves the
// coprocessor and stays wide throughout. A difference of two floats is exact
// in the coprocessor's own width and need not be one as a float, so the two
// are genuinely different numbers and the asymmetry has to be repeated.


// The same with the line given as one object holding both ends sixteen bytes
// apart, rather than as two pointers.


// Whether a pair of values has reached the ends its mode expects. Mode two
// wants them exactly nought and one; the others want them either side of a
// mark, and which mark depends on the sign the mode carries.
bool NFS_THISCALL PairHasReachedEnds(const void* self) {
    const int mode = At<int>(self, 0x00);
    const float first = *At<const float*>(self, 0x0c);
    const float second = *At<const float*>(self, 0x08);

    if (mode == 2) {
        return first == Constant(NFS_AT_INT(sharedFloatZero)) && second == Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    }

    const float mark =
        mode == 1 ? Constant(NFS_AT_INT(sharedGeneralHalf)) : Constant(NFS_AT_INT(sharedFloatNegativeHalf));
    if (!(first < mark)) {
        return false;
    }
    return second >= mark;
}

// How far outside a two-dimensional range a point has got, taken as the
// largest of the four overhangs. The comparison is written the way the
// original writes it, so a NaN candidate replaces whatever was standing.
// Two widths in one body, the same shape as LargestGapEitherSide in geom9.cpp.
// The first overhang (`fsub` at 0x0045FB05) is never stored and stays on the
// register stack at full width; each of the three candidates goes out through
// the one slot `[esp+0x14]` (`fstp` at 0x0045FB13, 0x0045FB31, 0x0045FB4D) and
// is read back rounded, and it is the slot that replaces the running largest.
// So the answer is extended when the first overhang wins and rounded when it
// does not, and the return type has to be the wider of the two.


// The thunk. 0x00770960 hands edx straight on as the second argument of the
// call it makes next. See core/preserve.h.
NFS_KEEP_EDX_CDECL(3, ClosestPointOnSegmentXZ,
                   (const float*, const void*, float*),
                   ClosestPointOnSegmentXZBody)

}  // namespace nfs::math

NFS_BIND_CODE(0x005cabd0, nfs::math::UntranslateAndRotate);
NFS_DIAGNOSTIC_CODE(0x005cabd0, nfs::math::UntranslateAndRotate);
NFS_BIND_CODE(0x0045f850, nfs::math::MergeRangeWithPoint2D);
NFS_DIAGNOSTIC_CODE(0x0045f850, nfs::math::MergeRangeWithPoint2D);
NFS_BIND_CODE(0x008251f0, nfs::math::ScaleAndAccumulate);
NFS_DIAGNOSTIC_CODE(0x008251f0, nfs::math::ScaleAndAccumulate);
NFS_BIND_CODE(0x00824349, nfs::math::CosineOfAngle);
NFS_DIAGNOSTIC_CODE(0x00824349, nfs::math::CosineOfAngle);
NFS_BIND_CODE(0x0045fde0, nfs::math::PointInsideGrownBox);
NFS_DIAGNOSTIC_CODE(0x0045fde0, nfs::math::PointInsideGrownBox);
NFS_BIND_CODE(0x005c8cc0, nfs::math::InvertRigidTransformInPlace);
NFS_DIAGNOSTIC_CODE(0x005c8cc0, nfs::math::InvertRigidTransformInPlace);
NFS_BIND_CODE(0x00736f60, nfs::math::FillTenFieldRecord);
NFS_DIAGNOSTIC_CODE(0x00736f60, nfs::math::FillTenFieldRecord);
NFS_BIND_CODE(0x00762f80, nfs::math::SegmentInsideSphere);
NFS_DIAGNOSTIC_CODE(0x00762f80, nfs::math::SegmentInsideSphere);
NFS_BIND_CODE(0x0045f490, nfs::math::NormaliseThree);
NFS_DIAGNOSTIC_CODE(0x0045f490, nfs::math::NormaliseThree);
NFS_BIND_CODE(0x0045f510, nfs::math::NormaliseThreeScaled);
NFS_DIAGNOSTIC_CODE(0x0045f510, nfs::math::NormaliseThreeScaled);
NFS_BIND_CODE(0x00767640, nfs::math::ClosestPointOnLineXZ);
NFS_DIAGNOSTIC_CODE(0x00767640, nfs::math::ClosestPointOnLineXZ);
NFS_BIND_CODE(0x007675c0, nfs::math::ClosestPointOnSegmentXZ);
NFS_DIAGNOSTIC_CODE(0x007675c0, nfs::math::ClosestPointOnSegmentXZ);
NFS_BIND_CODE(0x00626f70, nfs::math::PairHasReachedEnds);
NFS_DIAGNOSTIC_CODE(0x00626f70, nfs::math::PairHasReachedEnds);
NFS_BIND_CODE(0x0045faf0, nfs::math::LargestOverhang2D);
NFS_DIAGNOSTIC_CODE(0x0045faf0, nfs::math::LargestOverhang2D);
