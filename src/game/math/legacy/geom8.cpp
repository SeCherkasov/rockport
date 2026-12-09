#include "game/math/vectors/vector_planar_turn.h"
#include "game/math/geometry/legacy_geometry.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/world/scenery/scenery_camera_position.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/class_00894ba4.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

// The second slice of the 161-400 byte band.
//
// Three families here come in pairs that differ only in who takes the
// arguments off the stack, and one of those pairs is three copies rather than
// two. The body is written once and the exported functions are thin: the
// convention is the whole of the difference, and it is the one thing that
// cannot be guessed.
//
// Two others carry the same aliasing question the spin functions did — the
// caller may hand in the same buffer twice — and the original answers it by
// comparing the two pointers and deferring its stores when they are equal.
// The comparison is for equality only, so a destination that overlaps the
// source without matching it is corrupted by the original as surely as by a
// naive transcription. Both branches are kept rather than folded into the
// safe one.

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

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline float SquareRoot(float value) {
    float result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

// The quaternion that turns one planar direction into another about the
// vertical: nought in the first and third components, the half-angle sine in
// the second and its cosine in the fourth. The sign of the sine follows the
// cross product. Three addresses share this; two of them clean their own
// arguments off the stack and one does not.


// Each component brought inside the pair of bounds: up to the low one first,
// then down to the high one. A NaN in the value survives the first step and
// is taken by the second, which is what the original's two tests do between
// them.
inline void ClampBetween(float* value, const float* low, const float* high) {
    float first = value[0] > low[0] ? value[0] : low[0];
    if (high[0] < first) {
        first = high[0];
    }
    float second = value[1] > low[1] ? value[1] : low[1];
    if (high[1] < second) {
        second = high[1];
    }
    float third = value[2] > low[2] ? value[2] : low[2];
    if (high[2] < third) {
        third = high[2];
    }

    value[0] = first;
    value[1] = second;
    value[2] = third;
}

}  // namespace

// The mean of the points the object holds, written into the three fields
// after them. The running sum is cleared by multiplying by nought rather than
// by storing it, which keeps a NaN that was already there; the divisor is the
// count held up to at least one, so an empty object divides by one and gets
// nought back.
void NFS_THISCALL AverageAttachedPoints(void* self) {
    auto* const points = static_cast<Class_00894BA4*>(self);
    // The running sum goes back out to the object on every step and comes
    // back off it on the next one (0x00478C8D loads, 0x00478C95 stores, and
    // the same twice more), so it is rounded to a float once per point. At
    // -O3 the three accumulators would otherwise live in x87 registers across
    // the whole loop and be rounded once at the end. Hence the slots: they
    // are not decoration, they are the round.
    //
    // The operand order is the original's and not ours to tidy: the first
    // sum has the object on the left and the point on the right, the other
    // two the other way about. It shows on two values that are both not a
    // number -- x87 keeps the one with the larger significand, and which of
    // them that is depends on which side each stands.
    volatile float slotX = points->field_10 * Constant(NFS_AT_INT(sharedFloatZero));
    volatile float slotY = points->field_14 * Constant(NFS_AT_INT(sharedFloatZero));
    volatile float slotZ = points->field_18 * Constant(NFS_AT_INT(sharedFloatZero));
    points->field_10 = slotX;
    points->field_14 = slotY;
    points->field_18 = slotZ;

    const int count = points->field_6;
    for (int index = 0; index < count; ++index) {
        const void* const point = points->field_8 + index * 0x10;
        slotX = points->field_10 + At<float>(point, 0x0);
        points->field_10 = slotX;
        slotY = At<float>(point, 0x4) + points->field_14;
        points->field_14 = slotY;
        slotZ = At<float>(point, 0x8) + points->field_18;
        points->field_18 = slotZ;
    }

    int divisor = 1;
    if (count >= 1) {
        divisor = count;
    }
    const float share = Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) / static_cast<float>(divisor);

    points->field_28 = share * points->field_18;
    points->field_20 = share * points->field_10;
    points->field_24 = share * points->field_14;
}

// Three components held between two bounds, the object itself handed back.


// The same with nothing handed back.
void ClampVectorInPlace(float* value, const float* low, const float* high) {
    // The original reuses the true incoming low/high pointer words as float
    // scratch after capturing their pointers. Keep those slots, not copies.
    const float** lowWord;
    const float** highWord;
    asm volatile("leal %2, %0\n\t"
                 "leal %3, %1"
                 : "=&r"(lowWord), "=&r"(highWord)
                 : "m"(low), "m"(high) : "memory");
    const float** lowSlot = lowWord;
    const float** highSlot = highWord;
    // ESI is saved/restored at the original points; all three selected
    // coordinates remain wide until the final X/Y/Z publication.
    asm volatile(
        "movl %[value], %%ecx\n\t"
        "movl (%%edi), %%edx\n\t"
        "movl (%%edx), %%eax\n\t"
        "pushl %%esi\n\t"
        "movl (%%ebx), %%esi\n\t"
        "flds (%%esi)\n\t"
        "movl %%eax, (%%edi)\n\t"
        "flds (%%ecx)\n\t"
        "fsts (%%ebx)\n\t"
        "fcomp %%st(1)\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne .Lclamp_46941a_%=\n\t"
        "fstp %%st(0)\n\t"
        "flds (%%ebx)\n\t"
        ".Lclamp_46941a_%=:\n\t"
        "flds (%%edi)\n\t"
        "fcomp %%st(1)\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x5, %%ah\n\t"
        "jp .Lclamp_46942d_%=\n\t"
        "fstp %%st(0)\n\t"
        "flds (%%edi)\n\t"
        ".Lclamp_46942d_%=:\n\t"
        "flds 0x4(%%esi)\n\t"
        "movl 0x4(%%edx), %%eax\n\t"
        "flds 0x4(%%ecx)\n\t"
        "movl %%eax, (%%edi)\n\t"
        "fsts (%%ebx)\n\t"
        "fcomp %%st(1)\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne .Lclamp_46944d_%=\n\t"
        "fstp %%st(0)\n\t"
        "flds (%%ebx)\n\t"
        ".Lclamp_46944d_%=:\n\t"
        "flds (%%edi)\n\t"
        "fcomp %%st(1)\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x5, %%ah\n\t"
        "jp .Lclamp_469460_%=\n\t"
        "fstp %%st(0)\n\t"
        "flds (%%edi)\n\t"
        ".Lclamp_469460_%=:\n\t"
        "flds 0x8(%%esi)\n\t"
        "movl 0x8(%%edx), %%edx\n\t"
        "flds 0x8(%%ecx)\n\t"
        "movl %%edx, (%%edi)\n\t"
        "fsts (%%ebx)\n\t"
        "popl %%esi\n\t"
        "fcomp %%st(1)\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne .Lclamp_469481_%=\n\t"
        "fstp %%st(0)\n\t"
        "flds (%%ebx)\n\t"
        ".Lclamp_469481_%=:\n\t"
        "flds (%%edi)\n\t"
        "fcomp %%st(1)\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x5, %%ah\n\t"
        "jp .Lclamp_469494_%=\n\t"
        "fstp %%st(0)\n\t"
        "flds (%%edi)\n\t"
        ".Lclamp_469494_%=:\n\t"
        "fxch %%st(2)\n\t"
        "fstps (%%ecx)\n\t"
        "fstps 0x4(%%ecx)\n\t"
        "fstps 0x8(%%ecx)\n\t"
        : "+b"(lowSlot), "+D"(highSlot), "+m"(low), "+m"(high)
        : [value] "m"(value)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// The planar turn, in the form that leaves its arguments for the caller.


// And in the form that takes them off itself. Two addresses hold byte for
// byte the same code as this one.


// The sphere around a pair of points: its middle in the first three fields
// and the reach from the middle to the second point in the fourth.
void NFS_THISCALL PublishSphereFromPair(void* self, const void* pair) {
    // Three rounds have to be forced here, and none of them is visible in the
    // source without the disassembly. The third sum goes out to a scratch
    // slot at 0x006C860B and comes back at 0x006C862F, so it is halved
    // rounded while the other two are halved wide. The three halves are then
    // read back out of the object rather than carried, and each difference is
    // parked in a float slot before it is squared (0x006C864D and the two
    // after it). At -O3 a plain float does none of this: the sums stay wide
    // in x87 registers and the stores are forwarded to the reads, and the
    // reach came out one unit in the last place away from the original.
    const float x = At<float>(pair, 0x00) + At<float>(pair, 0x0c);
    const float y = At<float>(pair, 0x10) + At<float>(pair, 0x04);
    volatile float zSlot = At<float>(pair, 0x14) + At<float>(pair, 0x08);
    const float z = zSlot;

    volatile float middleX = x * Constant(NFS_AT_INT(sharedGeneralHalf));
    volatile float middleY = y * Constant(NFS_AT_INT(sharedGeneralHalf));
    volatile float middleZ = z * Constant(NFS_AT_INT(sharedGeneralHalf));
    At<float>(self, 0x0) = middleX;
    At<float>(self, 0x4) = middleY;
    At<float>(self, 0x8) = middleZ;

    volatile float dxSlot = At<float>(pair, 0x0c) - middleX;
    volatile float dySlot = At<float>(pair, 0x10) - middleY;
    volatile float dzSlot = At<float>(pair, 0x14) - middleZ;
    const float dx = dxSlot;
    const float dy = dySlot;
    const float dz = dzSlot;

    At<float>(self, 0xc) = SquareRoot(dz * dz + dy * dy + dx * dx);
}

// A box grown to take in another. Both of the incoming corners are read out
// whole before anything is written, so the caller may pass a box that shares
// its storage with the one being grown.


// A run of three-component points through a four-by-four, four components
// coming out. As with the other strided walk, a step of nought stands for the
// tight layout on each side: twelve bytes in, sixteen out.


// Six sixteen-bit fields and a byte opened out into a record. The first four
// are read against a fixed scale, two of them shifted down by one; the last
// two are angles, taken through a global turn and a full circle taken off
// them.
void NFS_THISCALL UnpackSixteenBitFields(const void* self, void* result) {
    const float scale = Constant(NFS_AT_INT(sharedFloat0p000030518044));

    At<float>(result, 0x08) =
        static_cast<float>(At<unsigned short>(self, 0x4)) * scale -
        Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    At<float>(result, 0x0c) =
        static_cast<float>(At<unsigned short>(self, 0x6)) * scale -
        Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    At<float>(result, 0x10) =
        static_cast<float>(At<unsigned short>(self, 0x8)) * scale;
    At<float>(result, 0x14) =
        static_cast<float>(At<unsigned short>(self, 0xa)) * scale;
    At<char>(result, 0x18) = At<char>(self, 0xc);

    const float turn = NFS_OBJ(bss_009117FC);
    At<float>(result, 0x00) =
        static_cast<float>(At<unsigned short>(self, 0x0)) * turn *
            Constant(NFS_AT_INT(sharedFloat0p000015259022)) -
        Constant(NFS_AT_INT(rdata_00895444));
    At<float>(result, 0x04) =
        static_cast<float>(At<unsigned short>(self, 0x2)) * turn *
            Constant(NFS_AT_INT(sharedFloat0p000015259022)) -
        Constant(NFS_AT_INT(rdata_00895444));
}

// One of the three leading components filled from the high nibble of a byte
// and the fourth always from the low one, the other two left at nought. Which
// of the three it is comes out of the table, not out of the object.
void NFS_THISCALL UnpackAxisAndBlend(const void* self, const void* table,
                                     void* result) {
    const float scale = Constant(NFS_AT_INT(rdata_00895504));

    ::nfs::StoreWord<unsigned>(result, 0x8, 0);
    ::nfs::StoreWord<unsigned>(result, 0x4, 0);
    ::nfs::StoreWord<unsigned>(result, 0x0, 0);

    const float leading =
        static_cast<float>(At<unsigned char>(self, 0x0) >> 4) *
            At<float>(table, 0x10) * scale +
        At<float>(table, 0x8);

    const char axis = At<char>(table, 0x18);
    if (axis == 0) {
        At<float>(result, 0x0) = leading;
    } else if (axis == 1) {
        At<float>(result, 0x4) = leading;
    } else {
        At<float>(result, 0x8) = leading;
    }

    At<float>(result, 0xc) =
        static_cast<float>(At<unsigned char>(self, 0x0) & 0xf) *
            At<float>(table, 0x14) * scale +
        At<float>(table, 0xc);
}

// Four components walked the given fraction of the way from one to another
// and then brought to a length of one. The arguments arrive in registers:
// MSVC handed this one three pointers of its own accord and left the fraction
// on the stack.


// Whether the first object stands no farther from the reference point than
// the second. Both distances are taken whole, roots and all, rather than
// compared squared; a NaN in either answers no.
bool FirstNotFartherThanSecond(const void* first, const void* second) {
    // Only the first component of each difference is rounded: the original
    // parks it in a float slot (0x00729F57 and 0x00729F92) and squares it
    // from there, while the other two stay wide in x87 registers. The two
    // distances are then compared wide, never stored. Written without the
    // slots all six stay wide, and the answer flipped on points that stand
    // very nearly the same distance away.
    volatile float axSlot = At<float>(first, 0x58) - ::nfs::world::PublishedSceneryCameraPosition().x;
    const float ax = axSlot;
    const float ay = At<float>(first, 0x5c) - ::nfs::world::PublishedSceneryCameraPosition().y;
    const float az = At<float>(first, 0x60) - ::nfs::world::PublishedSceneryCameraPosition().z;
    const float toFirst = SquareRoot(az * az + ay * ay + ax * ax);

    volatile float bxSlot = At<float>(second, 0x58) - ::nfs::world::PublishedSceneryCameraPosition().x;
    const float bx = bxSlot;
    const float by = At<float>(second, 0x5c) - ::nfs::world::PublishedSceneryCameraPosition().y;
    const float bz = At<float>(second, 0x60) - ::nfs::world::PublishedSceneryCameraPosition().z;
    const float toSecond = SquareRoot(bz * bz + by * by + bx * bx);

    return toSecond >= toFirst;
}

// A single three-component vector through the rotating part of a four-by-four,
// with no translation. The original has one loop-free body twice over, once
// storing as it goes and once holding the three results back, and picks
// between them on whether the two pointers are equal.


// Fixed startup table callback. Keep the original packed cell and value.
void InitializePackedAngleTurn() {
    NFS_OBJ(bss_009117FC) = std::bit_cast<float>(0x40c90fdbu);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00478c40, nfs::math::AverageAttachedPoints);
NFS_DIAGNOSTIC_CODE(0x00478c40, nfs::math::AverageAttachedPoints);
NFS_BIND_CODE(0x0046ae40, nfs::math::ClampVectorBetween);
NFS_DIAGNOSTIC_CODE(0x0046ae40, nfs::math::ClampVectorBetween);
NFS_BIND_CODE(0x004693f0, nfs::math::ClampVectorInPlace);
NFS_DIAGNOSTIC_CODE(0x004693f0, nfs::math::ClampVectorInPlace);
NFS_BIND_CODE(0x0048e870, nfs::math::PublishPlanarTurn);
NFS_DIAGNOSTIC_CODE(0x0048e870, nfs::math::PublishPlanarTurn);
NFS_BIND_CODE(0x0049aab0, nfs::math::PublishPlanarTurnOwned);
NFS_DIAGNOSTIC_CODE(0x0049aab0, nfs::math::PublishPlanarTurnOwned);
NFS_BIND_CODE(0x0049c520, nfs::math::PublishPlanarTurnOwned);
NFS_DIAGNOSTIC_CODE(0x0049c520, nfs::math::PublishPlanarTurnOwned);
NFS_BIND_CODE(0x006c85f0, nfs::math::PublishSphereFromPair);
NFS_DIAGNOSTIC_CODE(0x006c85f0, nfs::math::PublishSphereFromPair);
NFS_BIND_CODE(0x0045fd30, nfs::math::MergeRangeWithRange);
NFS_DIAGNOSTIC_CODE(0x0045fd30, nfs::math::MergeRangeWithRange);
NFS_BIND_CODE(0x00493330, nfs::math::TransformPointsStridedToFour);
NFS_DIAGNOSTIC_CODE(0x00493330, nfs::math::TransformPointsStridedToFour);
NFS_BIND_CODE(0x00494bc0, nfs::math::UnpackSixteenBitFields);
NFS_DIAGNOSTIC_CODE(0x00494bc0, nfs::math::UnpackSixteenBitFields);
NFS_BIND_CODE(0x00494d10, nfs::math::UnpackAxisAndBlend);
NFS_DIAGNOSTIC_CODE(0x00494d10, nfs::math::UnpackAxisAndBlend);
NFS_BIND_CODE(0x00496c10, nfs::math::LerpFourAndNormalise);
NFS_DIAGNOSTIC_CODE(0x00496c10, nfs::math::LerpFourAndNormalise);
NFS_BIND_CODE(0x00729f30, nfs::math::FirstNotFartherThanSecond);
NFS_DIAGNOSTIC_CODE(0x00729f30, nfs::math::FirstNotFartherThanSecond);
NFS_BIND_CODE(0x004935c0, nfs::math::RotateVectorByMatrix);
NFS_DIAGNOSTIC_CODE(0x004935c0, nfs::math::RotateVectorByMatrix);

NFS_BIND_CODE(0x00885260, nfs::math::InitializePackedAngleTurn);
NFS_DIAGNOSTIC_CODE(0x00885260, nfs::math::InitializePackedAngleTurn);
