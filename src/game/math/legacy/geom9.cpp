#include "game/math/geometry/legacy_geometry.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/math/matrices/matrix.h"
#include "game/render/lighting/pooled_flare_renderer.h"
#include "game/world/legacy/rain.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// The ninth slice of the band. Two pairs here look like duplicates and are
// not. 0x00493850 and 0x005c69e0 both carry a point through a four by four
// with translation, but they add the second and third components up in
// different orders — the first pairs the row's third term with its first, the
// second pairs it with its second — and they disagree on which way the
// aliasing branch points. Written out separately for that reason, not out of
// caution.
//
// On precision: the module is built for i686 without SSE, so every float
// expression is already evaluated on the x87 stack in extended precision and
// rounded only where it is stored. That matches the original, and it is why
// the transcriptions below are plain float arithmetic. The exception is the
// `fst` idiom — store a float copy and carry on with the extended value — and
// wherever the original does that, both values are named here, because the two
// are used in different places and are not the same number.
//
// Naming the narrow one `float` is not enough on its own, and the stand caught
// the difference in three of these bodies. A conversion from `long double` down
// to `float` is a real narrowing and GCC performs it; an assignment between two
// values that are already `float` by type is not, and at -O3 the value simply
// stays on the stack at its full width. So wherever the rounded value comes out
// of a float-times-float product -- `bothCosine` and `bothSine` below, the
// third cross term of the quaternion product, every candidate gap -- the slot
// has to be a `volatile float` and not merely a named one.

namespace nfs::math {
namespace {

// The width the original keeps on the coprocessor stack. A `long double` name
// over an expression built out of floats does not widen it: by type the
// operation is still narrow, and GCC is free to round it when it spills. One
// wide operand per operation is what makes the arithmetic wide, and this is
// how that operand is spelled.
inline long double Wide(float value) { return value; }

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

inline long double SquareRoot(long double value) {
    long double result;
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

inline int RoundToInt(float value) {
    int result;
    __asm__ volatile("fistpl %0" : "=m"(result) : "t"(value) : "st");
    return result;
}

}  // namespace

// A value read off a ramp of integers spread evenly between two bounds. Below
// the low bound the first entry, at or above the high bound the last, and in
// between the two neighbours walked between. The index is the rounded
// position corrected down by the sign of what the rounding threw away, which
// is a floor written without a branch. A NaN position falls past both bounds
// and lands in the interpolating path, where it stays a NaN to the end.
int NFS_THISCALL SampleIntegerRampBetween(const void* self, float position) {
    const int count = At<int>(self, 0x0c);
    if (count < 1) {
        return 0;
    }

    const float low = At<float>(self, 0x04);
    if (position <= low) {
        return At<const int*>(self, 0x1c)[0];
    }

    const float high = At<float>(self, 0x08);
    if (position >= high) {
        return At<const int*>(self, 0x1c)[count];
    }

    // `fstp DWORD PTR [esp]` at 0x004e13ab rounds the position along the ramp
    // and 0x004e13ae reads it straight back; everything below -- the rounding
    // to an index, the remainder that gives its sign, and the walk between the
    // two neighbours -- works from the slot.
    volatile float slot = (position - low) * count / (high - low);
    const float fraction = slot;

    const int nearest = RoundToInt(fraction);
    const float remainder = fraction - nearest;
    const int index = nearest + (At<int>(&remainder, 0) >> 31);

    const int* const table = At<const int*>(self, 0x1c);
    const int base = table[index];
    const int step = table[index + 1] - base;

    // The same again for the answer: `fstp DWORD PTR [esp+0x10]` at 0x004e13f5
    // and `fld` at 0x004e13f9 stand between the sum and the `fistp` that turns
    // it into the integer returned.
    volatile float answer = step * (fraction - index) + base;
    const float value = answer;
    return RoundToInt(value);
}

// Every row of a four by four with its own fourth component times a vector
// added on, the fourth column left as the product alone. Nothing is buffered:
// the original reads each row's fourth afresh for every column and writes
// straight through, so a result that overlaps the source comes out the way it
// comes out.


// Three timers carried forward by the frame's own step, each flipping the bits
// of its own word once its own threshold is passed and starting over. The
// fourth word is cleared every call whatever the timers do, and it is cleared
// between the second timer and the third, which is where the original puts it.
void AdvanceToggleTimers() {
    // Each flip holds the old word across its timer reset.
    auto& flareControl = *::nfs::Opaque(&::nfs::render::PooledFlareRenderer::Control());
    // The first timer is stored with `fst` at 0x004fc80c and stays on the
    // stack, so its own threshold is asked of the extended value. The other two
    // are stored with `fstp` and read back out of the global at 0x004fc859 and
    // 0x004fc884, so theirs is asked of the rounded one -- and rounded it has
    // to be made, because a sum of two floats stays wide at -O3 and the two
    // answers differ right on the threshold.
    const long double step = NFS_OBJ(bss_00925970);
    const long double first = NFS_OBJ(bss_0091C194) + step;
    ::nfs::StoreWordAt<float>(NFS_AT_INT(bss_0091C194), first);
    volatile float second = NFS_OBJ(bss_0091C198) + step;
    ::nfs::StoreWordAt<float>(NFS_AT_INT(bss_0091C198), second);
    volatile float third = NFS_OBJ(bss_0091C19C) + step;
    ::nfs::StoreWordAt<float>(NFS_AT_INT(bss_0091C19C), third);

    if (first > Constant(NFS_AT_INT(sharedGeneralHalf))) {
        const unsigned flipped = ~flareControl.gates[0];
        Global<unsigned>(NFS_AT(bss_0091C194)) = 0;
        flareControl.gates[0] = flipped;
    }

    if (second > Constant(NFS_AT_INT(sharedFloat0p4))) {
        const unsigned flipped = ~flareControl.gates[1];
        Global<unsigned>(NFS_AT(bss_0091C198)) = 0;
        flareControl.gates[1] = flipped;
    }

    flareControl.count = 0;

    if (third > Constant(NFS_AT_INT(rdata_00899D6C))) {
        const unsigned flipped = ~flareControl.gates[2];
        Global<unsigned>(NFS_AT(bss_0091C19C)) = 0;
        flareControl.gates[2] = flipped;
    }
}

// Four points laid into the block at a stride of sixteen, and the distance
// between the first two written after them. The words are copied as words:
// the caller's arguments are whatever they are, and only the first two points
// are read back as floats.
void NFS_THISCALL StoreFourPointsAndSpan(void* self, unsigned firstX,
                                         unsigned firstY, unsigned firstZ,
                                         unsigned secondX, unsigned secondY,
                                         unsigned secondZ, unsigned thirdX,
                                         unsigned thirdY, unsigned thirdZ,
                                         unsigned fourthX, unsigned fourthY,
                                         unsigned fourthZ) {
    auto* const rain = static_cast<::nfs::world::Rain*>(self);
    ::nfs::StoreWord(self, 0x3830, firstX);
    ::nfs::StoreWord(self, 0x3834, firstY);
    ::nfs::StoreWord(self, 0x3838, firstZ);
    ::nfs::StoreWord(self, 0x3840, secondX);
    ::nfs::StoreWord(self, 0x3844, secondY);
    ::nfs::StoreWord(self, 0x3848, secondZ);
    rain->field_3850 = thirdX;
    rain->field_3854 = thirdY;
    rain->field_3858 = thirdZ;
    rain->field_3860 = fourthX;
    rain->field_3864 = fourthY;
    rain->field_3868 = fourthZ;

    const long double alongX =
        rain->field_3840 - static_cast<long double>(rain->field_3830);
    const long double alongY =
        rain->field_3844 - static_cast<long double>(rain->field_3834);
    const long double alongZ =
        rain->field_3848 - static_cast<long double>(rain->field_3838);

    rain->field_3870 =
        SquareRoot((alongX * alongX + alongZ * alongZ) + alongY * alongY);
}

// Three angles into a quaternion. The halves of the first two stay on the
// stack at their full width; the half of the third is rounded to a float
// before its sine and cosine are taken, so the third angle is the one that
// loses something. Two of the six products are rounded as well — the pair
// that is used twice each — and the other two are not.


// A point carried through a four by four with translation. The branch is for
// a destination that is the source: the first component is buffered rather
// than written, because the other two still have to read the source. The
// second and third components pair the third row's term with the first row's
// before the second row's, which is not the order the sibling below uses.


// The same carriage through the same shape of matrix, summed the other way
// round — each row's own terms in order — and with the buffered path taken
// when the source and the destination are the same rather than when they are
// not.


// The product of the object's own quaternion with another. The three cross
// terms are worked out first and held, but only the third of them is put down
// as a float and picked back up; the other two stay at their full width. The
// scalar part is last and is the one subtraction.
// The original returns the destination: the last thing it puts in eax
// is the out pointer, and its callers dereference it right after the
// call. A void replacement drops that -- the same defect that crashed
// 0x0077A740 in a challenge. See `make retval`.


// How far a point lies from a segment, squared, with the height ignored. Past
// either end the shortfall along the segment is added back in squared, so the
// answer keeps growing beyond the ends instead of flattening out. The two
// tests are written the way the original's flags read them: a position that
// came out a NaN is neither at nor before the near end and neither at nor
// past the far one, and so contributes nothing.
float SquaredDistanceToSegmentXZBody(const float* point, const float* origin,
                                 const float* target) {
    const long double spanX = target[0] - static_cast<long double>(origin[0]);
    const long double spanZ = target[2] - static_cast<long double>(origin[2]);
    const float lengthSquared = spanZ * spanZ + spanX * spanX;

    const long double reachX = point[0] - static_cast<long double>(origin[0]);
    const long double reachZ = point[2] - static_cast<long double>(origin[2]);
    const float reachZNarrow = reachZ;

    const long double position =
        (reachZ * spanZ + reachX * spanX) / lengthSquared;
    const float positionNarrow = position;

    const float offAxis = reachX - position * spanX;
    const long double offPlane = reachZNarrow - positionNarrow * spanZ;

    long double beyond;
    if (positionNarrow <= Constant(NFS_AT_INT(sharedFloatZero))) {
        beyond = positionNarrow * positionNarrow * lengthSquared;
    } else if (!(positionNarrow >= Constant(NFS_AT_INT(sharedUnitAndBaseInterface)))) {
        beyond = Constant(NFS_AT_INT(sharedFloatZero));
    } else {
        const long double past = Wide(positionNarrow) - Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
        beyond = past * past * lengthSquared;
    }

    return (offPlane * offPlane + offAxis * offAxis) + beyond;
}

// Three turns of a full circle each, composed into the upper three by three
// of a matrix whose rows are sixteen bytes apart. The second turn's cosine
// and the third turn's sine are the two values put down as floats and used
// again from there; everything else stays on the stack at its full width.


// The largest of the six gaps between a point and the two corners it sits
// between — three above it, three below. The running largest starts on the
// stack at its full width and is replaced by a float the moment any of the
// five later gaps is not smaller, ties and NaNs included.
//
// The answer is `long double`, and it has to be: the running largest starts as
// the extended difference and is only replaced by a four-byte slot when one of
// the five later gaps wins. Declared `float`, the function rounded the winner
// on the path where nothing replaced it -- a number 0x0045FF40 never produces,
// because on that path it returns what `fsub` at 0x0045FF5C left in st(0).


// The thunk. 0x005ca150 keeps a pointer in edx across two calls to this in a
// row -- it hands the same edx over as the third argument both times -- and
// then reads [edx] and [edx+8] out of it. See core/preserve.h.
NFS_KEEP_EDX_CDECL_R(3, float, SquaredDistanceToSegmentXZ,
                     (const float*, const float*, const float*),
                     SquaredDistanceToSegmentXZBody)

}  // namespace nfs::math

NFS_BIND_CODE(0x004e1350, nfs::math::SampleIntegerRampBetween);
NFS_DIAGNOSTIC_CODE(0x004e1350, nfs::math::SampleIntegerRampBetween);
NFS_BIND_CODE(0x005c68e0, nfs::math::AccumulateFourthTimesVector);
NFS_DIAGNOSTIC_CODE(0x005c68e0, nfs::math::AccumulateFourthTimesVector);
NFS_BIND_CODE(0x004fc800, nfs::math::AdvanceToggleTimers);
NFS_DIAGNOSTIC_CODE(0x004fc800, nfs::math::AdvanceToggleTimers);
NFS_BIND_CODE(0x00749fb0, nfs::math::StoreFourPointsAndSpan);
NFS_DIAGNOSTIC_CODE(0x00749fb0, nfs::math::StoreFourPointsAndSpan);
NFS_BIND_CODE(0x00493850, nfs::math::TransformPointByMatrix);
NFS_DIAGNOSTIC_CODE(0x00493850, nfs::math::TransformPointByMatrix);
NFS_BIND_CODE(0x005c69e0, nfs::math::TransformPointThroughMatrix);
NFS_DIAGNOSTIC_CODE(0x005c69e0, nfs::math::TransformPointThroughMatrix);
NFS_BIND_CODE(0x005c9d90, nfs::math::SquaredDistanceToSegmentXZ);
NFS_DIAGNOSTIC_CODE(0x005c9d90, nfs::math::SquaredDistanceToSegmentXZ);
NFS_BIND_CODE(0x005cb510, nfs::math::MakeTurnMatrixFromThree);
NFS_DIAGNOSTIC_CODE(0x005cb510, nfs::math::MakeTurnMatrixFromThree);
NFS_BIND_CODE(0x0045ff40, nfs::math::LargestGapEitherSide);
NFS_DIAGNOSTIC_CODE(0x0045ff40, nfs::math::LargestGapEitherSide);
