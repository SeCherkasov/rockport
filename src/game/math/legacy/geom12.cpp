#include "game/math/geometry/legacy_geometry.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// The twelfth slice of the band.
//
// Two of these build a rotation matrix out of a quaternion and they are each
// other's transpose, so they are kept apart rather than folded: the original
// has both, at addresses far away from one another, and the caller of one is
// not the caller of the other.
//
// Several of the functions below round an intermediate to a float and then go
// on using the extended value that produced it — the `fst` that keeps the top
// of the stack. Where that happens there are two names for the one quantity,
// one float and one long double, and which of them a later line reads is the
// difference between our result and the original's.
//
// The window function keeps a comparison the original spells out twice with
// two different flag masks. The second of the pair can only be reached with a
// NaN, and it is written here the way it is written there.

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

inline long double Sine(long double value) {
    long double result;
    __asm__("fsin" : "=t"(result) : "0"(value));
    return result;
}

inline long double Cosine(long double value) {
    long double result;
    __asm__("fcos" : "=t"(result) : "0"(value));
    return result;
}

// `fadd st(0),st` — the doubling the quaternion conversions lean on.
inline long double Doubled(long double value) { return value + value; }

}  // namespace

// The vector crossed into each of three rows of a matrix laid out with a
// stride of sixteen. Every one of the nine cells is computed before any of
// them is written, which is what lets the result share a block with either
// source; the original buffers them on the stack and in registers for the
// same reason.


// A four-component row carried through a four-by-four, three components out.
// The original tests the source pointer against the destination and takes one
// of two paths that compute the very same three expressions — the equal path
// buffers them, the unequal path stores them as it goes. Both are kept: they
// differ only when the two blocks partly overlap, and the original chose to
// distinguish that case.


// Whether two segments cross, using the first two components of each end and
// ignoring the third. The parameters are the two ends of the first segment
// and then the two ends of the second. A determinant of nought answers no —
// the segments are parallel — and a NaN falls through every test and answers
// yes, which is what the original answers.
bool SegmentsCrossXY(const void* firstStart, const void* firstEnd,
                     const void* secondStart, const void* secondEnd) {
    // The run of the first segment is parked in a slot because the original
    // parks it: `fstp [esp+0x18]` at 0x00722996 rounds it, and both the
    // determinant at 0x007229A4 and the second parameter at 0x00722A1A read
    // that slot back. Naming the variable `float` does not round it -- the
    // difference is already float-typed, so at -O3 it stays on the x87 stack
    // at full width. The run of the second segment is not parked: the original
    // keeps it in st from 0x0072299C right through to 0x007229E8.
    volatile float firstRunSlot =
        At<float>(firstEnd, 0x00) - At<float>(firstStart, 0x00);
    const float firstRun = firstRunSlot;
    const long double secondRun =
        Wide(At<float>(secondEnd, 0x00)) - At<float>(secondStart, 0x00);

    // The three rises are named, and named `long double`, because each of
    // them is read twice and the original recomputes it both times -- `fld`,
    // `fsub`, and straight into the multiply, never through memory. Written
    // out twice in float-typed form they are one expression to the compiler,
    // and GCC spills it: `fsts 0xc(%esp)` for the first rise, rounding what
    // the original keeps wide. That single spill answered "no crossing" for
    // two segments meeting at (0.9, 0.9), where the original answers "yes".
    const long double firstRise =
        Wide(At<float>(firstEnd, 0x04)) - At<float>(firstStart, 0x04);
    const long double secondRise =
        Wide(At<float>(secondEnd, 0x04)) - At<float>(secondStart, 0x04);
    const long double startRise =
        Wide(At<float>(firstStart, 0x04)) - At<float>(secondStart, 0x04);

    const long double determinant = secondRise * firstRun - firstRise * secondRun;
    if (determinant == Constant(NFS_AT_INT(sharedFloatZero))) { return false; }

    // Two more slots of the original's own: `fstp [esp+0x14]` at 0x007229D0
    // and `fstp [esp+0x10]` at 0x007229DC. The reciprocal is taken of the
    // WIDE determinant and only then rounded; the division itself never sees
    // a float.
    volatile float acrossSlot =
        At<float>(firstStart, 0x00) - At<float>(secondStart, 0x00);
    volatile float inverseSlot =
        static_cast<float>(Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) / determinant);
    const float across = acrossSlot;
    const float inverse = inverseSlot;

    const long double along =
        (secondRun * startRise - secondRise * across) * inverse;
    if (along < Constant(NFS_AT_INT(sharedFloatZero))) { return false; }
    if (along > Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) { return false; }

    const long double other =
        (startRise * firstRun - firstRise * across) * inverse;
    if (other < Constant(NFS_AT_INT(sharedFloatZero))) { return false; }
    if (other > Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) { return false; }

    return true;
}

// The shoelace sum over a ring of two-component points, halved. The original
// unrolls the walk by four and computes the wrap with a division; the loop
// below is the same arithmetic in the same order, and the sum never leaves
// the stack, so it accumulates wider than a float throughout. A count of
// nought or less answers nought without ever reaching the division.
//
// The answer is wider than a float: the original halves the sum with `fmul`
// at 0x004601A4 and returns on the next instruction but one, without ever
// storing it. Declaring the return `float` makes GCC round it -- `fstps
// (%esp); flds (%esp)` right before the `ret` -- and hands the caller a
// number the original never produced. Who calls it is not known -- the body
// was found by padding, not by a call -- so the width is taken from the
// original itself and not from what a caller does with it.


// A ring of sixteen-byte samples with a running sum beside it: the sample
// about to be overwritten is taken back out of the sum, the new one is added
// in, and the mean is published. The fill count climbs to the capacity and
// stops there; the write cursor wraps. Both live in single bytes, and the
// comparison that holds the count down is unsigned.
void NFS_THISCALL PushRingSampleAndAverage(void* self, const void* sample) {
    if (At<unsigned char>(self, 0x06) < At<unsigned char>(self, 0x05)) {
        At<unsigned char>(self, 0x06) = At<unsigned char>(self, 0x06) + 1;
    }

    void* slot = reinterpret_cast<char*>(At<void*>(self, 0x08)) +
                 At<unsigned char>(self, 0x07) * 0x10;

    const float leavingSecond = At<float>(slot, 0x04);
    const float leavingThird = At<float>(slot, 0x08);
    At<float>(self, 0x10) = At<float>(self, 0x10) - At<float>(slot, 0x00);
    At<float>(self, 0x14) = At<float>(self, 0x14) - leavingSecond;
    At<float>(self, 0x18) = At<float>(self, 0x18) - leavingThird;

    const float arrivingSecond = At<float>(sample, 0x04);
    const float arrivingThird = At<float>(sample, 0x08);
    At<float>(self, 0x10) = At<float>(sample, 0x00) + At<float>(self, 0x10);
    At<float>(self, 0x14) = arrivingSecond + At<float>(self, 0x14);
    At<float>(self, 0x18) = arrivingThird + At<float>(self, 0x18);

    slot = reinterpret_cast<char*>(At<void*>(self, 0x08)) +
           At<unsigned char>(self, 0x07) * 0x10;
    At<unsigned>(slot, 0x00) = At<unsigned>(sample, 0x00);
    At<float>(slot, 0x04) = arrivingSecond;
    At<float>(slot, 0x08) = arrivingThird;

    const int filled = At<unsigned char>(self, 0x06);
    const long double inverse = Wide(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) / filled;

    const float meanThird = static_cast<float>(inverse * At<float>(self, 0x18));
    At<float>(self, 0x28) = meanThird;
    At<float>(self, 0x20) = inverse * At<float>(self, 0x10);
    At<float>(self, 0x24) = inverse * At<float>(self, 0x14);

    const unsigned char cursor = At<unsigned char>(self, 0x07) + 1;
    At<unsigned char>(self, 0x07) = cursor;
    if (!(cursor < At<unsigned char>(self, 0x05))) {
        At<unsigned char>(self, 0x07) = 0;
    }
}

// A quaternion turned into a tightly packed three-by-three — nine floats, no
// padding between the rows. The doubled third component is rounded to a float
// and reloaded for every product that uses it, while the doubled first and
// second stay on the stack; the last cell reads the float copy of one minus
// twice the first squared rather than the value that copy was made from.


// The same conversion transposed: every off-diagonal pair has its signs the
// other way round. The squares here are doubled after the multiplication
// rather than before it, and the cross products are held differently, so this
// is not the sibling with its stores permuted.


// A trapezoid centred on the second argument: nought outside a band half as
// wide as the third argument to either side, one across a plateau of a unit
// and a half either way, and a straight ramp between. The half-width is
// rounded to a float before the lower edge and the two divisions read it,
// while the upper edge is built from the value that rounding was taken from.
// The fourth argument is never read; the original takes it and drops it.
//
// The answer is wider than a float on both ramps: the original divides at
// 0x0057347F and 0x005734B5 and returns two instructions later without ever
// storing the quotient. The two flat answers are exact either way.


// The middle member of the three row turns: the first and third components of
// every row mixed, the second and fourth copied across untouched. The angle
// arrives in turns, as it does for the other two, and the component that is
// about to be overwritten is taken into a local first so that the result may
// share its block with the source.


}  // namespace nfs::math

NFS_BIND_CODE(0x006bdfa0, nfs::math::CrossVectorWithRows);
NFS_DIAGNOSTIC_CODE(0x006bdfa0, nfs::math::CrossVectorWithRows);
NFS_BIND_CODE(0x005c6000, nfs::math::CarryFourThroughMatrix);
NFS_DIAGNOSTIC_CODE(0x005c6000, nfs::math::CarryFourThroughMatrix);
NFS_BIND_CODE(0x00722980, nfs::math::SegmentsCrossXY);
NFS_DIAGNOSTIC_CODE(0x00722980, nfs::math::SegmentsCrossXY);
NFS_BIND_CODE(0x004600e0, nfs::math::bGetPolyArea);
NFS_DIAGNOSTIC_CODE(0x004600e0, nfs::math::bGetPolyArea);
NFS_BIND_CODE(0x00478b70, nfs::math::PushRingSampleAndAverage);
NFS_DIAGNOSTIC_CODE(0x00478b70, nfs::math::PushRingSampleAndAverage);
NFS_BIND_CODE(0x00573410, nfs::math::TrapezoidWindow);
NFS_DIAGNOSTIC_CODE(0x00573410, nfs::math::TrapezoidWindow);
NFS_BIND_CODE(0x005c6bb0, nfs::math::TurnRowsAboutSecondAxis);
NFS_DIAGNOSTIC_CODE(0x005c6bb0, nfs::math::TurnRowsAboutSecondAxis);
