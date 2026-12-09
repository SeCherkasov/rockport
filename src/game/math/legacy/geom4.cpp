#include "game/math/geometry/legacy_geometry.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "core/hook.h"
#include "game/world/spatial/ground_shadow_reference.h"
#include "core/original.h"
#include "game/car/legacy/class_008abd88.h"
#include "game/camera/original_data/objects.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// The fourth slice of the band, and the first one to reach the trigonometry
// the hardware does rather than the series the game carries. The three turn
// matrices below are the same code three times over with different cells
// filled, and they are kept apart for the same reason the normalises were:
// which cell gets the negated sine is the whole of what each one is.
//
// Those three also take the cosine of a value that was never rounded to a
// float and the sine of one that was — the original stores the product,
// takes the cosine of what is still on the stack, and reloads for the sine.
// The wide intermediate is what keeps the cosine true; the round before the
// sine has to be forced, because a named float is not one at -O3.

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

inline long double Wide(float value) { return value; }

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline float SquareRoot(float value) {
    float result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

inline long double Cosine(long double value) {
    long double result;
    __asm__("fcos" : "=t"(result) : "0"(value));
    return result;
}

inline long double Sine(long double value) {
    long double result;
    __asm__("fsin" : "=t"(result) : "0"(value));
    return result;
}

// The three turn matrices differ only in which cells the cosine and the two
// sines land in, so the body they share is written once and given the four
// offsets. The sixteen words are cleared first and the two ones written
// after, exactly as the original does it.
inline void MakeTurn(float* matrix, float turns, unsigned cosineFirst,
                     unsigned cosineSecond, unsigned positiveSine,
                     unsigned negativeSine, unsigned firstOne,
                     unsigned secondOne) {
    const long double wide =
        static_cast<long double>(turns) * Constant(NFS_AT_INT(rdata_008A2F94));
    // `fst DWORD PTR [esp+0x8]` at 0x005CB3C4 rounds the product to a float
    // and keeps the wide copy: the cosine is taken of what is still on the
    // stack, the sine of what is reloaded at 0x005CB404. A plain float here
    // does not round at -O3 -- the value stays in an x87 register at its full
    // width -- so the round is forced through a volatile slot. Without it the
    // three sine cells come out one or two units in the last place away from
    // the original, which is what the stand caught.
    volatile float slot = static_cast<float>(wide);
    const float angle = slot;
    for (unsigned index = 0; index < 16; ++index) {
        At<unsigned>(matrix, index * 4) = 0;
    }
    const float cosine = static_cast<float>(Cosine(wide));
    At<unsigned>(matrix, firstOne) = 0x3f800000;
    At<unsigned>(matrix, secondOne) = 0x3f800000;
    const float sine = static_cast<float>(Sine(angle));
    At<float>(matrix, cosineFirst) = cosine;
    At<float>(matrix, cosineSecond) = cosine;
    At<float>(matrix, positiveSine) = sine;
    At<float>(matrix, negativeSine) = -sine;
}

}  // namespace

// A four-component rotation brought back to unit length in place. The test is
// on the reciprocal rather than the length, so anything long enough to make
// the reciprocal small — and anything that produced a NaN on the way — comes
// back as the identity instead.


// Two inputs written into the object: the first held inside the symmetric
// band the object carries, the second held between nought and one. A NaN in
// the first comes out as the band's own limit; a NaN in the second comes out
// as one.


// Signed sixteen-bit words widened to floats, walked backwards eight at a
// time with the odd tail taken first. A count of nothing runs the unrolled
// body over the words before the arrays, the same as the original does.


// A sphere against the upright column the body keeps: inside the circle in
// the plane that drops the second component, and overlapping the band the
// body's own height cuts out of it.


// The same test with the two vertical reaches given apart rather than taken
// from one radius.


// Twelve fields of a block reached through two pointers, each brought down by
// what is left of one after the argument is taken off it.


// The fourth component of a unit rotation put back from the other three. A
// vector already longer than one is normalised instead and given a fourth
// component of nought; otherwise the fourth is what is left under the root,
// with the sign the flag asks for.


// The vector from one point to another, and one over the square of its
// length. A zero-length difference leaves the reciprocal at nought rather
// than dividing.


// The same in the plane that drops the second component, which is cleared in
// the difference rather than carried.


// The first two columns of four rows accumulated from one matrix into
// another. The other two columns are not touched, which is why this is not a
// matrix add.


// How far a point stands off the plane the globals describe, answered as a
// yes or no against twenty. The globals are written elsewhere each frame, so
// this reads them rather than caching.
int PointWithinReferenceSlab(const float* point) {
    const float dx = point[0] - NFS_OBJ(groundShadowReference, .originX);
    const float dy = point[1] - NFS_OBJ(groundShadowReference, .originY);
    const float dz = point[2] - NFS_OBJ(groundShadowReference, .originZ);

    float distance = dx * NFS_OBJ(groundShadowReference, .normalX) +
                     dz * NFS_OBJ(groundShadowReference, .normalZ) +
                     dy * NFS_OBJ(groundShadowReference, .normalY);
    if (distance < Constant(NFS_AT_INT(sharedFloatZero))) {
        distance = -distance;
    }
    return distance < Constant(NFS_AT_INT(referenceSlabHalfThickness)) ? 1 : 0;
}

// Two figures worked out of a pair of sixteen-bit fields and written into the
// target, with a word set to two if either has moved since the copy the
// target keeps. The comparison is an equality, so a NaN on either side counts
// as movement.
void NFS_THISCALL PublishViewportMetrics(void* self, void* target) {
    const void* const source = At<const void*>(self, 0x1c);
    const float wide =
        static_cast<float>(static_cast<int>(At<unsigned short>(source, 0x284)));
    const float narrow =
        static_cast<float>(static_cast<int>(At<unsigned short>(source, 0x0c4)));

    const float first = narrow + wide * Constant(NFS_AT_INT(sharedFloatOneThirtieth));
    const float second = wide * At<float>(target, 0x24);

    At<float>(target, 0x00) = first;
    if (first != At<float>(target, 0x08)) {
        At<unsigned short>(target, 0x28) = 2;
    }

    At<float>(target, 0x04) = second;
    if (second != At<float>(target, 0x0c)) {
        At<unsigned short>(target, 0x28) = 2;
    }
}

// A turn about the first axis, written as a full four-by-four.


// A turn about the second axis. The sine sits the other way round here, which
// is the whole of the difference.


// A turn about the third axis.


// Two points walked the same distance along the same direction, all three
// reached through pointers the object keeps.


// A timed entry filled in. A duration of nought means "take the one the owner
// keeps", and if that is nought too the entry is left alone entirely — which
// is why the stores are all after the second test and not before it.
void NFS_THISCALL ArmTimedEvent(void* self, float duration, char selector,
                                char second, char third) {
    float value = duration;
    if (value == Constant(NFS_AT_INT(sharedFloatZero))) {
        const void* const owner = At<const void*>(At<void*>(self, 0x00), 0x08);
        value = At<float>(owner, 0x44);
        if (value == Constant(NFS_AT_INT(sharedFloatZero))) {
            return;
        }
    }

    const int counter = selector != 0 ? NFS_OBJ(publishedWorldClockTicks)
                                      : NFS_OBJ(publishedWallClockTicks);
    At<char>(self, 0x0c) = selector;
    At<float>(self, 0x08) = value;
    At<float>(self, 0x04) =
        static_cast<float>(counter) * Constant(NFS_AT_INT(sharedQuarterMillisecond));
    At<char>(self, 0x0d) = second;
    At<char>(self, 0x0e) = third;
}

// One box wholly inside another, edges allowed to touch. A NaN anywhere
// answers no.


// Two boxes sharing any volume at all, edges not counted. A NaN anywhere
// answers no.


// A nought-to-one figure taken off two of the object's fields, with the first
// having to clear ten before anything is worked out at all.
float RatioFromField(const void* self) {
    const float value = At<float>(self, 0x70);
    if (!(value > Constant(NFS_AT_INT(sharedCameraAndMathFloat10)))) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }

    // Two widths, and the original wants both. `fst DWORD PTR [esp+0x4]` at
    // 0x0046EC23 stores the ratio and leaves it on the register stack, so the
    // guard against zero right below it (`fcomp` at 0x0046EC27) reads the
    // unrounded number, while everything after -- the comparison with one at
    // 0x0046EC3E and the answer itself -- reads the slot back. One variable
    // cannot say that: the slot is what forces the store, and `Wide` on the
    // first operand is what keeps the arithmetic above it at full width.
    const long double wide = Wide(value) / At<float>(self, 0x74) *
                                 Constant(NFS_AT_INT(rdata_008945E6, __builtin_offsetof(::nfs::copy::Rdata_008945E6, field_02))) +
                             Constant(NFS_AT_INT(sharedFloat0p3));
    volatile float slot = static_cast<float>(wide);
    const float ratio = slot;
    if (!(wide > Constant(NFS_AT_INT(sharedFloatZero)))) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    if (Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) < ratio) {
        return Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    }
    return ratio;
}

void NFS_THISCALL StoreBoundedInputs(void* self, float first, float second) {
    auto* const obj = static_cast<::nfs::car::Class_008ABD88*>(self);
    const float limit = obj->field_58;

    float bounded = limit;
    if (first < limit) {
        bounded = first;
    }
    if (-limit > bounded) {
        bounded = -limit;
    }
    At<float>(self, 0x60) = bounded;

    float ratio;
    if (!(second < Constant(NFS_AT_INT(sharedUnitAndBaseInterface)))) {
        ratio = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    } else if (Constant(NFS_AT_INT(sharedFloatZero)) > second) {
        ratio = Constant(NFS_AT_INT(sharedFloatZero));
    } else {
        ratio = second;
    }
    At<float>(self, 0x64) = ratio;
}

void NFS_THISCALL ScaleFieldsByComplement(void* self, float amount) {
    void* const block = *At<void**>(self, 0x28);
    const float factor = Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) - amount;
    static const unsigned kOffsets[] = {0x20, 0x24, 0x28, 0x30, 0x34, 0x38,
                                        0x50, 0x54, 0x58, 0x60, 0x64, 0x68};
    for (unsigned index = 0; index < 12; ++index) {
        At<float>(block, kOffsets[index]) =
            factor * At<float>(block, kOffsets[index]);
    }
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006ae150, nfs::math::StoreBoundedInputs);
NFS_DIAGNOSTIC_CODE(0x006ae150, nfs::math::StoreBoundedInputs);
NFS_BIND_CODE(0x00825310, nfs::math::ConvertShortsToFloats);
NFS_DIAGNOSTIC_CODE(0x00825310, nfs::math::ConvertShortsToFloats);
NFS_BIND_CODE(0x00766fd0, nfs::math::SphereOverlapsColumn);
NFS_DIAGNOSTIC_CODE(0x00766fd0, nfs::math::SphereOverlapsColumn);
NFS_BIND_CODE(0x00767050, nfs::math::ExtentsOverlapColumn);
NFS_DIAGNOSTIC_CODE(0x00767050, nfs::math::ExtentsOverlapColumn);
NFS_BIND_CODE(0x00699fb0, nfs::math::ScaleFieldsByComplement);
NFS_DIAGNOSTIC_CODE(0x00699fb0, nfs::math::ScaleFieldsByComplement);
NFS_BIND_CODE(0x006e9390, nfs::math::GuardedDifferenceAndInverseSquare);
NFS_DIAGNOSTIC_CODE(0x006e9390, nfs::math::GuardedDifferenceAndInverseSquare);
NFS_BIND_CODE(0x00763f10, nfs::math::GuardedPlanarDifferenceAndInverseSquare);
NFS_DIAGNOSTIC_CODE(0x00763f10, nfs::math::GuardedPlanarDifferenceAndInverseSquare);
NFS_BIND_CODE(0x0073dfe0, nfs::math::AccumulateScaledPlanarRows);
NFS_DIAGNOSTIC_CODE(0x0073dfe0, nfs::math::AccumulateScaledPlanarRows);
NFS_BIND_CODE(0x00743390, nfs::math::PointWithinReferenceSlab);
NFS_DIAGNOSTIC_CODE(0x00743390, nfs::math::PointWithinReferenceSlab);
NFS_BIND_CODE(0x00468be0, nfs::math::PublishViewportMetrics);
NFS_DIAGNOSTIC_CODE(0x00468be0, nfs::math::PublishViewportMetrics);
NFS_BIND_CODE(0x0046dca0, nfs::math::PublishViewportMetrics);
NFS_DIAGNOSTIC_CODE(0x0046dca0, nfs::math::PublishViewportMetrics);
NFS_BIND_CODE(0x005cb3b0, nfs::math::MakeTurnAboutFirstAxis);
NFS_DIAGNOSTIC_CODE(0x005cb3b0, nfs::math::MakeTurnAboutFirstAxis);
NFS_BIND_CODE(0x005cb420, nfs::math::MakeTurnAboutSecondAxis);
NFS_DIAGNOSTIC_CODE(0x005cb420, nfs::math::MakeTurnAboutSecondAxis);
NFS_BIND_CODE(0x005cb490, nfs::math::MakeTurnAboutThirdAxis);
NFS_DIAGNOSTIC_CODE(0x005cb490, nfs::math::MakeTurnAboutThirdAxis);
NFS_BIND_CODE(0x0073b790, nfs::math::AdvanceBothPointsAlongDelta);
NFS_DIAGNOSTIC_CODE(0x0073b790, nfs::math::AdvanceBothPointsAlongDelta);
NFS_BIND_CODE(0x0073db40, nfs::math::ArmTimedEvent);
NFS_DIAGNOSTIC_CODE(0x0073db40, nfs::math::ArmTimedEvent);
NFS_BIND_CODE(0x0045fe60, nfs::math::BoxContainsBox);
NFS_DIAGNOSTIC_CODE(0x0045fe60, nfs::math::BoxContainsBox);
NFS_BIND_CODE(0x0045fed0, nfs::math::BoxesOverlap);
NFS_DIAGNOSTIC_CODE(0x0045fed0, nfs::math::BoxesOverlap);
NFS_BIND_CODE(0x0046ebf0, nfs::math::RatioFromField);
NFS_DIAGNOSTIC_CODE(0x0046ebf0, nfs::math::RatioFromField);
