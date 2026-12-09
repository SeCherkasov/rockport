#include "core/original_data/shared/audio_frontend_mixed_scalars.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "game/math/original_data/split_scalar_operands.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/unit_conversion_data.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/field.h"
#include "core/original_data/location.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/camera/legacy/tcubic1d.h"
#include "game/anim/channels/child_channel_group.h"
#include "game/car/damage/damageheli.h"
#include "game/math/legacy/class_008ab7ac.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// The scalar half of the same band: the small functions that read and write a
// float or two inside an object rather than a vector.
//
// Almost all of them are one of four shapes. A value clamped into a range and
// stored. A counter run down by an amount and cleared when it would go past
// zero. A field compared against what it was and a two written into a short
// beside it when it has changed. And a handful of curves — a cubic through
// four coefficients, a Bezier through four control points, a hyperbola with a
// shaping parameter.
//
// What is not interchangeable between them is how each treats a comparison
// that is neither true nor false. The original spells its tests through
// fcom/fcomp and a mask over the status word, and the four masks it uses do
// not agree about NaN: some send it down the true side and some down the
// false. Each test below is written as the negation the original tests, so the
// unordered case lands where it lands there rather than where it would land if
// the same predicate were written the obvious way round. That is why several
// of these read as `if (!(a < b))` where `if (a >= b)` would be shorter.

namespace nfs::math {
namespace {

inline float Absolute(float value) {
    float result;
    __asm__("fabs" : "=t"(result) : "0"(value));
    return result;
}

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

}  // namespace

// -------------------------------------------------------------- clamping ----

// A value into the unit range, with an unordered comparison against the top
// coming out as one. The three that share this shape read their input from
// three different places and are otherwise the same function.
namespace {
inline float ClampToUnitHighWins(float value) {
    if (!(value < Constant(NFS_AT_INT(sharedUnitAndBaseInterface)))) {
        return Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    }
    if (0.0f > value) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    return value;
}
}  // namespace

float NFS_STDCALL ClampToUnit(float value) {
    if (!(value < Constant(NFS_AT_INT(sharedUnitAndBaseInterface)))) {
        return Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    }
    if (value > Constant(NFS_AT_INT(sharedFloatZero))) {
        return value;
    }
    return Constant(NFS_AT_INT(sharedFloatZero));
}

// The same clamp, but the value is worked out here rather than read, and that
// splits it in two. `fst DWORD PTR [esp]` at 0x006B895A stores the difference
// and keeps it, so the comparison with one right below reads the unrounded
// number while the comparison with nought and the answer read the slot back.
// `ClampToUnitHighWins` cannot say that: it has one value, and the parameter
// gives GCC no reason to round at -O3.
float NFS_THISCALL ComplementOfField(const void* self) {
    const long double wide =
        Wide(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) - At<float>(self, 0x3c);
    volatile float slot = static_cast<float>(wide);
    const float value = slot;
    if (!(wide < Constant(NFS_AT_INT(sharedUnitAndBaseInterface)))) {
        return Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    }
    if (0.0f > value) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    return value;
}

float NFS_THISCALL ClampedField(const void* self) {
    return ClampToUnitHighWins(At<float>(self, 0x20));
}

// The interpolation parameter of a segment, clamped. Unlike the three above
// this one sends an unordered comparison to zero, because the test it is
// written through is the other way round.
float NFS_THISCALL SegmentParameter(const void* self, unsigned) {
    // `fst DWORD PTR [esp]` at 0x004B06DF, so the guard against nought below
    // it reads the quotient itself and the comparison with one and the answer
    // read the four-byte slot.
    const long double wide = (Wide(At<float>(self, 0x10)) -
                              At<float>(self, 0x08)) /
                             (Wide(At<float>(self, 0x0c)) -
                              At<float>(self, 0x08));
    volatile float slot = static_cast<float>(wide);
    const float value = slot;
    if (!(wide > Constant(NFS_AT_INT(sharedFloatZero)))) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    if (Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) < value) {
        return Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    }
    return value;
}

// A packed short read out as a fraction and clamped into the signed unit
// range.
float NFS_THISCALL ClampedPackedFraction(const void* self) {
    // `fst DWORD PTR [esp]` at 0x005DB4E1: the product is guarded wide and
    // used narrow, the same two widths as the segment parameter above.
    const long double wide =
        static_cast<long double>(At<short>(self, 0x10)) *
        Constant(NFS_AT_INT(sharedSigned16NormalizationScale));
    volatile float slot = static_cast<float>(wide);
    const float value = slot;
    if (!(wide > Constant(NFS_AT_INT(earlySharedFloatNegativeOne)))) {
        return Constant(NFS_AT_INT(earlySharedFloatNegativeOne));
    }
    if (Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) < value) {
        return Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    }
    return value;
}

// An amount added to a field and the sum clamped. The three below differ only
// in the offset and in the top of the range.
template <unsigned Field>
void NFS_THISCALL AccumulateIntoUnit(void* self, float amount) {
    const float value = amount + At<float>(self, Field);
    if (!(value < Constant(NFS_AT_INT(sharedUnitAndBaseInterface)))) {
        At<float>(self, Field) = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
        return;
    }
    if (0.0f > value) {
        At<unsigned>(self, Field) = 0;
        return;
    }
    At<float>(self, Field) = value;
}

template <unsigned Field>
void NFS_THISCALL AccumulateAboveZero(void* self, float amount) {
    const float value = amount + At<float>(self, Field);
    ::nfs::StoreWord(self, Field, value);
    if (Constant(NFS_AT_INT(sharedFloatZero)) > value) {
        At<unsigned>(self, Field) = 0;
        return;
    }
    At<float>(self, Field) = value;
}

template <unsigned Field, auto Ceiling>
void NFS_THISCALL StoreClampedBelow(void* self, float value) {
    if (!(value < Constant(Ceiling.Address()))) {
        At<float>(self, Field) = Constant(Ceiling.Address());
        return;
    }
    if (0.0f > value) {
        At<unsigned>(self, Field) = 0;
        return;
    }
    At<float>(self, Field) = value;
}

// A value held between two the object keeps and written to a third. The upper
// bound is copied across as a raw word when it wins, which is what makes this
// one worth writing out rather than folding into the shape above.
template <unsigned Lower, unsigned Upper, unsigned Destination>
void NFS_THISCALL StoreBetweenFields(void* self, float value) {
    const float lower = At<float>(self, Lower);
    const float held = value > lower ? value : lower;
    const unsigned upper = At<unsigned>(self, Upper);
    float ceiling;
    __builtin_memcpy(&ceiling, &upper, sizeof ceiling);
    if (!(held < ceiling)) {
        At<unsigned>(self, Destination) = upper;
        return;
    }
    At<float>(self, Destination) = held;
}

// The staircase the engine speed is quantised onto: four steps and nothing
// between them.
float StepOfRevs(float value) {
    if (!(value < Constant(NFS_AT_INT(sharedNumeric7000)))) {
        if (!(value < Constant(NFS_AT_INT(sharedFloat8000)))) {
            if (!(value < Constant(NFS_AT_INT(sharedFloat9000)))) {
                return Constant(NFS_AT_INT(sharedFloat10000));
            }
            return Constant(NFS_AT_INT(sharedFloat9000));
        }
        return Constant(NFS_AT_INT(sharedFloat8000));
    }
    return Constant(NFS_AT_INT(sharedNumeric7000));
}

// --------------------------------------------------------------- curves ----

// A cubic through four coefficients laid out backwards, and its result held to
// the unit range. An unordered comparison comes out as one at the top and is
// then let through at the bottom, so a NaN returns one rather than zero.
//
// The two tests are not asked of the same value. `fst DWORD PTR [esp+0x4]` at
// 0x0076899B puts the sum down as a float and leaves the unrounded copy on the
// x87 stack: the test against the top is asked of that copy, and the test
// against the bottom -- and the answer -- of what is reloaded from the slot.
// The volatile is what forces the round here; at -O3 GCC is otherwise free to
// keep everything at eighty bits, and the two differ wherever the rounding
// crosses a comparison. The stand caught it on a sum that underflows to a
// negative zero: rounded it is -0.0 and the original gives that back, wide it
// is a tiny negative and the bottom test sends it to +0.0 instead.
float CubicClamped(float x, const void* coefficients) {
    const float wide = ((x * At<float>(coefficients, 0x0c) +
                         At<float>(coefficients, 0x08)) *
                            x +
                        At<float>(coefficients, 0x04)) *
                           x +
                       At<float>(coefficients, 0x00);
    volatile float slot = wide;
    const float rounded = slot;
    if (!(wide < Constant(NFS_AT_INT(sharedUnitAndBaseInterface)))) {
        return Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    }
    if (Constant(NFS_AT_INT(sharedFloatZero)) > rounded) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    return rounded;
}

// 0x0046DE90: the result remains wide in ST0. Retain the original
// coefficient/input reads and branch-before-FLD order.
long double NFS_THISCALL CurveOrLine([[maybe_unused]] const void* self, [[maybe_unused]] float x) {
    __asm__ volatile(
        "movl 0xc4(%%ecx), %%eax\n\t"
        "testl %%eax, %%eax\n\t"
        "je 1f\n\t"
        "movb 2(%%eax), %%dl\n\t"
        "testb %%dl, %%dl\n\t"
        "je 1f\n\t"
        "movl 0x8c(%%ecx), %%eax\n\t"
        "flds 4(%%esp)\n\t"
        "fmuls 0x10(%%eax)\n\t"
        "fadds 0x14(%%eax)\n\t"
        "fmuls 4(%%esp)\n\t"
        "fadds 0x18(%%eax)\n\t"
        "fmuls 4(%%esp)\n\t"
        "fadds 0x1c(%%eax)\n\t"
        "ret $4\n\t"
        "1:\n\t"
        "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        "movl 0x8c(%%ecx), %%ecx\n\t"
        "fsubs 4(%%esp)\n\t"
        "fmuls (%%ecx)\n\t"
        "flds 4(%%esp)\n\t"
        "fmuls 8(%%ecx)\n\t"
        "faddp %%st, %%st(1)\n\t"
        "ret $4\n\t"
        ::: "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
            "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// A cubic Bezier over four control points, with the two ends read from the
// first and last and the two handles from the middle.
//
// Nothing here ever leaves the coprocessor: `u` is made by `fsub` on
// 0x0073DABA and stays in a register to the end, and the sum built by the two
// `faddp` on 0x0073DAE1 and 0x0073DAF2 is what `ret` leaves in st(0). The
// answer is therefore as wide as the coprocessor makes it, and a `float`
// return would put an `fstp`/`fld` pair in front of the `ret` that the
// original does not have. Of the four callers three take the answer wide
// (`fmul` on 0x0073DC6C, `fcom` three times in 0x006C3B20) and one narrows it
// itself (`fstp DWORD PTR [ecx+0x8]` on 0x0073DD32).
long double BezierAt(float t, const void* control) {
    const long double u = Wide(Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) - t;
    const long double middle =
        (u * At<float>(control, 0x14) + Wide(t) * At<float>(control, 0x24)) *
        u * t * Constant(NFS_AT_INT(sharedFloat3));
    return middle + u * u * u * At<float>(control, 0x04) +
           Wide(t) * t * t * At<float>(control, 0x34);
}

// The shaping curve the difficulty sliders run through: zero and one are fixed
// points and the parameter bends everything between them. A NaN falls past the
// upper test and comes out of the division rather than being clamped, which is
// what the original's mask does and is easy to write the other way by mistake.
float ShapeUnit(float x, float parameter) {
    if (x <= Constant(NFS_AT_INT(sharedFloatZero))) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    if (x >= Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) {
        return Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    }
    return x / ((Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) / parameter - Constant(NFS_AT_INT(earlySharedFloatTwo))) *
                    (Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) - x) +
                Constant(NFS_AT_INT(sharedUnitAndBaseInterface)));
}

// The slope of a cubic at the end of its range, held to a limit and written
// back scaled. The reciprocal is taken once and multiplied back in, so the
// result is not quite what dividing twice would give.


// ------------------------------------------------------------- counters ----

// A counter run down by an amount, cleared rather than allowed to go negative.
// The two below differ in whether the amount is scaled by a rate the owner
// keeps.
void NFS_THISCALL SpendCounter(void* self, float amount) {
    if (!(At<float>(self, 0xb0) > Constant(NFS_AT_INT(sharedFloatZero)))) {
        At<unsigned>(self, 0xb0) = 0;
        return;
    }
    if (!(amount < At<float>(self, 0xb0))) {
        At<unsigned>(self, 0xb0) = 0;
        return;
    }
    At<float>(self, 0xb0) = At<float>(self, 0xb0) - amount;
}

void NFS_THISCALL SpendCounterAtRate(void* self, float amount) {
    auto* const obj = static_cast<::nfs::car::DamageHeli*>(self);
    if (!(At<float>(self, 0x68) > Constant(NFS_AT_INT(sharedFloatZero)))) {
        At<unsigned>(self, 0x68) = 0;
        return;
    }
    void* const owner = obj->field_78;
    if (!(At<float>(owner, 0x50) > Constant(NFS_AT_INT(sharedFloatZero)))) {
        At<unsigned>(self, 0x68) = 0;
        return;
    }
    const float spent = amount / At<float>(owner, 0x50);
    if (!(spent < At<float>(self, 0x68))) {
        At<unsigned>(self, 0x68) = 0;
        return;
    }
    At<float>(self, 0x68) = At<float>(self, 0x68) - spent;
}

// A running average of the last value, held to the unit range and given back.
// The average is written before the clamp and again after it, so a caller that
// reads the field between the two sees the unclamped one — which nothing does,
// but it is what is there.
float NFS_THISCALL AverageAndClamp(void* self, float sample) {
    // Two stores of the same sum, both rounding: the field at 0x00700DC5 and
    // a stack slot at 0x00700DC8. The guard against nought at 0x00700DCC then
    // reads what is still on the register stack -- the unrounded sum -- while
    // the comparison with one at 0x00700DE3 and the answer read the slot.
    const long double wide = Wide(sample) * Constant(NFS_AT_INT(earlySharedFloat0p01)) +
                             Wide(At<float>(self, 0x28)) *
                                 Constant(NFS_AT_INT(sharedFloat0p99));
    volatile float slot = static_cast<float>(wide);
    float value = slot;
    At<float>(self, 0x28) = value;
    if (!(wide > Constant(NFS_AT_INT(sharedFloatZero)))) {
        At<float>(self, 0x28) = Constant(NFS_AT_INT(sharedFloatZero));
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    if (Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) < value) {
        value = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    }
    At<float>(self, 0x28) = value;
    return value;
}

// The two-frame history of a value: the previous sample kept beside the
// current one and a slow average beside both.
void NFS_THISCALL TrackSampleAndAverage(void* self, float sample) {
    At<unsigned>(self, 0x11c) = At<unsigned>(self, 0x118);
    const float average = At<float>(self, 0x120) * Constant(NFS_AT_INT(sharedFloat0p95)) +
                          sample * Constant(NFS_AT_INT(earlySharedFloat0p05));
    unsigned bits;
    __builtin_memcpy(&bits, &sample, sizeof bits);
    At<unsigned>(self, 0x118) = bits;
    At<float>(self, 0x120) = average;
}

// A timer advanced by a global step and pulled back once it passes a mark.
void NFS_THISCALL AdvanceGuardedTimer(void* self) {
    if (At<unsigned char>(self, 0x17c0) == 0) {
        return;
    }
    const float value = *reinterpret_cast<const float*>(NFS_AT_INT(bss_009259BC)) +
                        At<float>(self, 0x17c4);
    At<float>(self, 0x17c4) = value;
    if (value > Constant(NFS_AT_INT(sharedFloat0p05))) {
        At<float>(self, 0x17c4) = value - Constant(NFS_AT_INT(guardedTimerWrapAmount));
    }
}

// A cursor walked along a table of pairs and dropped once it leaves either
// end. The table's length is kept beside the pointer to it, and the last key
// is one stride back from the end.
void NFS_THISCALL AdvanceTableCursor(void* self, float step) {
    void* const owner = At<void*>(self, 0x10);
    if (owner == nullptr) {
        return;
    }
    const float now = step / At<float>(self, 0x18) + At<float>(self, 0x14);
    At<float>(self, 0x14) = now;
    const float* const table = *reinterpret_cast<const float* const*>(owner);
    if (now < table[0]) {
        At<unsigned>(self, 0x10) = 0;
        return;
    }
    const unsigned count = At<unsigned>(owner, 0x04);
    if (now >= *reinterpret_cast<const float*>(
                   reinterpret_cast<const char*>(table) + count * 8 - 8)) {
        At<unsigned>(self, 0x10) = 0;
    }
}

// An index mapped onto a range through a scale and an offset, held inside it.
// The index is read as unsigned by adding two to the thirty-second when the
// sign bit is set, which is how the original gets an unsigned load out of an
// instruction that has only the signed one.
float NFS_THISCALL RangeOfIndex(const void* self, int index) {
    float position = static_cast<float>(index);
    if (index < 0) {
        position += Constant(NFS_AT_INT(sharedUnsigned32WrapFloat));
    }
    float value =
        position * At<float>(self, 0x13c) + At<float>(self, 0x130);
    if (value < At<float>(self, 0x130)) {
        value = At<float>(self, 0x130);
    }
    if (value > At<float>(self, 0x134)) {
        value = At<float>(self, 0x134);
    }
    return value;
}

// A hold that only ever rises, floored at a fifth and capped at one, and only
// while the owner has a positive scale.
void NFS_THISCALL RaiseHold(void* self, float value) {
    const void* const owner = At<const void*>(self, 0x2c);
    if (!(At<float>(owner, 0x50) > Constant(NFS_AT_INT(sharedFloatZero)))) {
        return;
    }
    if (!(value > Constant(NFS_AT_INT(sharedFloat0p2)))) {
        return;
    }
    float held = At<float>(self, 0x1c) > value ? At<float>(self, 0x1c) : value;
    if (!(held < Constant(NFS_AT_INT(sharedUnitAndBaseInterface)))) {
        held = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    }
    At<float>(self, 0x1c) = held;
}

// A value stepped toward another and stopped there. Which way it steps is
// decided before the step, and the arrival test differs between the two
// directions in the same way the original's two masks differ.
float StepToward(float value, float target, float step) {
    if (!(target < value)) {
        const float raised = value + step;
        return raised > target ? target : raised;
    }
    const float lowered = value - step;
    return !(lowered < target) ? lowered : target;
}

// The smaller of two by magnitude when they point the same way, and the first
// of them when they do not.
float SmallerOfSameSign(float first, float second) {
    if (!(first * second > Constant(NFS_AT_INT(sharedFloatZero)))) {
        return first;
    }
    if (first > Constant(NFS_AT_INT(sharedFloatZero))) {
        return first < second ? first : second;
    }
    return !(first > second) ? second : first;
}

// ---------------------------------------------------------------- flags ----

// The change flags. Two fields are written and each is compared against what
// its neighbour holds; a two goes into a short beside them when the two differ,
// and equality is the only thing that leaves the short alone — an unordered
// comparison sets it.
//
// There are three offset layouts and two ways of being called: one takes the
// two values loose and copies them across as raw words, the other takes a
// pointer to them and moves them through the x87 stack. The two are not the
// same for a signalling NaN, so both are written out.
template <unsigned StoreA, unsigned RefA, unsigned StoreB, unsigned RefB>
void NFS_THISCALL PublishPair(void* self, float first, float second) {
    unsigned bits;
    __builtin_memcpy(&bits, &first, sizeof bits);
    const float previousA = At<float>(self, RefA);
    At<unsigned>(self, StoreA) = bits;
    if (!(previousA == first)) {
        At<short>(self, 0x28) = 2;
    }
    __builtin_memcpy(&bits, &second, sizeof bits);
    const float previousB = At<float>(self, RefB);
    At<unsigned>(self, StoreB) = bits;
    if (!(previousB == second)) {
        At<short>(self, 0x54) = 2;
    }
}

template <unsigned StoreA, unsigned RefA, unsigned StoreB, unsigned RefB>
void NFS_THISCALL PublishPairFrom(void* self, const float* source) {
    const float second = source[1];
    const float first = source[0];
    At<float>(self, StoreA) = first;
    if (!(At<float>(self, RefA) == first)) {
        At<short>(self, 0x28) = 2;
    }
    At<float>(self, StoreB) = second;
    if (!(At<float>(self, RefB) == second)) {
        At<short>(self, 0x54) = 2;
    }
}

// The same pair cleared rather than set, with the flag raised when what was
// there was not already zero.
void NFS_STDCALL ClearPairWithFlags(void* record) {
    const float first = At<float>(record, 0x08);
    At<unsigned>(record, 0x00) = 0;
    if (!(first == Constant(NFS_AT_INT(sharedFloatZero)))) {
        At<short>(record, 0x28) = 2;
    }
    const float second = At<float>(record, 0x0c);
    At<unsigned>(record, 0x04) = 0;
    if (!(second == Constant(NFS_AT_INT(sharedFloatZero)))) {
        At<short>(record, 0x28) = 2;
    }
}

// A field published to a block behind a pointer, with a timestamp taken from a
// global when it has changed. The flag chooses between one and zero and also
// primes three neighbouring fields when it is set.
void NFS_THISCALL PublishFlagAsFraction(void* self, char flag) {
    float value;
    if (flag != 0) {
        void* const block = At<void*>(self, 0x1d4);
        At<unsigned>(block, 0x08) = 0x3f800000;
        ::nfs::StoreWord(block, 0x0c, 0x3f800000u);
        At<unsigned>(block, 0x04) = 0;
        value = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    } else {
        value = Constant(NFS_AT_INT(sharedFloatZero));
    }
    void* const block = At<void*>(self, 0x1d4);
    if (!(value == At<float>(block, 0x0c))) {
        At<float>(block, 0x0c) = value;
        At<unsigned>(block, 0x04) = *reinterpret_cast<const unsigned*>(NFS_AT_INT(data_008F8308));
    }
}

// A field written only when it differs, and a negative one written as zero.
void NFS_THISCALL StoreNonNegativeWhenChanged(void* self, float value) {
    if (At<float>(self, 0x1c) == value) {
        return;
    }
    if (!(value >= Constant(NFS_AT_INT(sharedFloatZero)))) {
        At<unsigned>(self, 0x1c) = 0;
        return;
    }
    unsigned bits;
    __builtin_memcpy(&bits, &value, sizeof bits);
    At<unsigned>(self, 0x1c) = bits;
}

// --------------------------------------------------------------- states ----

// A spring pulled toward a target and stopped once it is close enough. The
// state word runs two, one, zero: two arms it and clears the working fields,
// one runs it, zero is done.
void RunSettlingSpring(void* record) {
    const short state = At<short>(record, 0x28);
    if (state == 0) {
        return;
    }
    if (state == 2) {
        // Both stores are read back as floats below, so they have to go
        // through StoreWord: at -O3 a plain word store is a different type
        // from the float read and the compiler is free to reorder them.
        ::nfs::StoreWord<unsigned>(record, 0x20, 0);
        ::nfs::StoreWord<unsigned>(record, 0x04, 0);
        At<short>(record, 0x28) = 1;
    } else if (state != 1) {
        return;
    }

    const float velocity =
        ((At<float>(record, 0x08) - At<float>(record, 0x00)) *
             At<float>(record, 0x24) -
         At<float>(record, 0x04) * Constant(NFS_AT_INT(sharedGeneralHalf))) +
        At<float>(record, 0x04);
    At<float>(record, 0x04) = velocity;
    const float position = velocity + At<float>(record, 0x00);
    At<float>(record, 0x00) = position;
    if (Absolute(At<float>(record, 0x08) - position) < Constant(NFS_AT_INT(earlySharedFloat0p001))) {
        At<short>(record, 0x28) = 0;
    }
}

// The four fields of a settled interval, with the two ends pushed apart when
// they have collapsed onto each other. Two copies exist; one gives the object
// back and the other does not.
void* NFS_THISCALL StoreInterval(void* self, float a, float b, float c,
                                 float d) {
    unsigned bits;
    __builtin_memcpy(&bits, &a, sizeof bits);
    At<unsigned>(self, 0x00) = bits;
    __builtin_memcpy(&bits, &c, sizeof bits);
    At<unsigned>(self, 0x08) = bits;
    __builtin_memcpy(&bits, &b, sizeof bits);
    At<unsigned>(self, 0x04) = bits;
    __builtin_memcpy(&bits, &d, sizeof bits);
    ::nfs::StoreWord<unsigned>(self, 0x0c, bits);
    if (Absolute(d - c) < Constant(NFS_AT_INT(sharedAudioAndMathFloat1eMinus6))) {
        At<float>(self, 0x0c) = d + Constant(NFS_AT_INT(sharedAudioAndMathFloat1eMinus6));
    }
    __builtin_memcpy(&bits, &a, sizeof bits);
    At<unsigned>(self, 0x14) = bits;
    At<unsigned>(self, 0x10) = 0;
    return self;
}


// The working fields of a run cleared out, with one of them held back when
// either of two thresholds is still positive.
void NFS_THISCALL ResetRunFields(void* self, unsigned) {
    const bool clear = At<float>(self, 0xcc) > Constant(NFS_AT_INT(sharedFloatZero)) ||
                       At<float>(self, 0xc8) > Constant(NFS_AT_INT(sharedFloatZero));
    At<unsigned>(self, 0xd4) = 0;
    At<unsigned>(self, 0xe4) = 0;
    At<unsigned char>(self, 0x100) = 0;
    if (clear) {
        At<unsigned>(self, 0xd0) = 0;
    }
    At<unsigned>(self, 0xd8) = 0;
    At<unsigned>(self, 0xdc) = 0;
}

// The same for the wheel-rate block, with the rate itself taken from the owner
// and converted from revolutions to radians as it goes past.
void NFS_THISCALL ResetRateFields(void* self) {
    auto* const obj = static_cast<::nfs::math::Class_008AB7AC*>(self);
    const void* const owner = obj->field_80;
    obj->field_e0 = 0;
    obj->field_e4 = 0;
    obj->field_e8 = 0;
    obj->field_ec = 0;
    const float rate = At<float>(owner, 0x5c);
    obj->field_dc = rate;
    obj->field_14 = 0;
    obj->field_68 = rate * Constant(NFS_AT_INT(sharedRpmToRadiansPerSecond));
}

// ----------------------------------------------------------- predicates ----

// A field tested against zero, a half or a minus half, depending on which of
// three kinds the record says it is. Only the first of the three asks for
// equality; the other two ask whether it is below the mark.
bool NFS_THISCALL FieldBelowKindMark(const void* self) {
    const int kind = At<int>(self, 0x00);
    const float* const value = At<const float*>(self, 0x0c);
    if (kind == 2) {
        return *value == Constant(NFS_AT_INT(sharedFloatZero));
    }
    if (kind == 1) {
        return *value < Constant(NFS_AT_INT(sharedGeneralHalf));
    }
    return *value < Constant(NFS_AT_INT(sharedFloatNegativeHalf));
}

// Which of three states a block is in, by the sign of three of its fields.
int StateOfBlock(const void* owner) {
    const void* const block = At<const void*>(owner, 0x08);
    if (!(At<float>(block, 0x18) > Constant(NFS_AT_INT(sharedFloatZero))) &&
        !(At<float>(block, 0x00) > Constant(NFS_AT_INT(sharedFloatZero)))) {
        return 0;
    }
    return At<float>(block, 0x0c) > Constant(NFS_AT_INT(sharedFloatZero)) ? 1 : 2;
}

// Two values within a tolerance of each other, ordered first so that the
// difference is never negative. An unordered comparison comes out as true.
bool NFS_STDCALL WithinTolerance(float first, float second, float tolerance) {
    if (first < second) {
        const float swap = first;
        first = second;
        second = swap;
    }
    return !((first - second) > tolerance);
}

// ---------------------------------------------------------------- rates ----

// A rate written through, with everything that was scaled by it scaled by the
// ratio of the new to the old. The reciprocal is kept beside it.
void NFS_THISCALL RescaleByNewRate(void* self, float rate) {
    void* const owner = *At<void**>(self, 0x30);
    if (At<float>(owner, 0x2c) == rate) {
        return;
    }
    if (!(rate > Constant(NFS_AT_INT(sharedFloatZero)))) {
        return;
    }
    const float ratio = rate / At<float>(owner, 0x2c);
    unsigned bits;
    __builtin_memcpy(&bits, &rate, sizeof bits);
    At<unsigned>(owner, 0x2c) = bits;
    At<float>(owner, 0x3c) = Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) / rate;
    At<float>(owner, 0x40) = ratio * At<float>(owner, 0x40);
    At<float>(owner, 0x44) = ratio * At<float>(owner, 0x44);
    At<float>(owner, 0x48) = ratio * At<float>(owner, 0x48);
}

// The rate one of a set of blocks is running at, or zero when it is stopped
// and its resting value when it has not spun up.
float NFS_THISCALL RateOfBlock(const void* self, unsigned index) {
    const void* const block = At<const void*>(self, index * 4 + 0x168);
    if (At<unsigned char>(block, 0x134) != 0) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    if (!(At<float>(block, 0x78) > Constant(NFS_AT_INT(sharedFloatZero)))) {
        return At<float>(block, 0xd0);
    }
    if (At<float>(block, 0x110) < Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) {
        return At<float>(block, 0xd0);
    }
    return At<float>(block, 0xfc) / At<float>(block, 0xc4);
}

// The steering angle a wheel is allowed, in turns. Forty-five degrees unless
// the owner says otherwise, and always taken back through the degrees-in-a-
// turn constant at the end.
float NFS_THISCALL SteeringLimit(void* self, const void* other) {
    ::nfs::StoreWord(self, 0x128, 0x42340000u);
    if (At<short>(other, 0xc8) != 1) {
        const void* const owner = At<const void*>(self, 0xa0);
        At<float>(self, 0x128) =
            At<float>(owner, 0x48) * Constant(NFS_AT_INT(rdata_008A0DBC));
    }
    return At<float>(other, 0x8c) * At<float>(self, 0x128) *
           Constant(NFS_AT_INT(sharedTurnsPerDegree));
}

// The rate a wheel is dragged back at, which is zero unless it is being driven
// backwards.
float NFS_THISCALL BackwardsDragRate(const void* self, unsigned index,
                                     float amount) {
    if (!(amount < Constant(NFS_AT_INT(sharedFloatZero)))) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    const void* const table = At<const void*>(self, 0x2c);
    const float scale = At<float>(table, (index >> 1) * 4 + 0x38) *
                        Constant(NFS_AT_INT(sharedFloat175p1268));
    return Constant(NFS_AT_INT(sharedVehicleAndMathNegativeOne)) / scale * (amount * Constant(NFS_AT_INT(sharedFloatQuarter)));
}

// A value read between the two ends of a range the owner keeps, with the
// parameter itself nudged by a third field first when one is supplied.
//
// 0x0066BC60 does not store a float anywhere: the parameter is loaded once
// with `fld DWORD PTR [ecx+0xC]` on 0x0066BC67 and every step after it --
// the nudge, the span, the multiply and the final `fadd DWORD PTR [eax+0x5C]`
// on 0x0066BCB6 -- happens on the register stack, so the answer leaves at
// eighty bits and so does everything on the way to it. Both callers see the
// difference: 0x0066BCC0 rounds it itself at `fstp DWORD PTR [esp+0x30]`, but
// 0x00692C50 takes it straight into `fcomp DWORD PTR [esp+0x20]` on
// 0x00692CDF without rounding at all, and a `float` here decides that compare
// on the rounded value where MSVC decides it on the wide one.
long double LerpBetweenOwnerEnds(const void* first, const void* second,
                                 const void* nudge) {
    long double t = At<float>(At<const void*>(second, 0x08), 0x0c);
    if (nudge != nullptr && t > Constant(NFS_AT_INT(sharedFloatZero))) {
        const float amount = At<float>(nudge, 0x18);
        const long double base = !(amount < Constant(NFS_AT_INT(sharedFloatZero)))
                                     ? Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) - t
                                     : t;
        t += (base * Constant(NFS_AT_INT(sharedFloatQuarter))) * amount;
    }
    const void* const owner = At<const void*>(first, 0x08);
    return (Wide(At<float>(owner, 0x58)) - At<float>(owner, 0x5c)) * t +
           At<float>(owner, 0x5c);
}

// A packed count read out as a float, divided by a second one when a flag says
// the first is a total rather than a value.
bool NFS_THISCALL ReadPackedCount(const void* self, float* result) {
    const auto* const obj = static_cast<const ::nfs::anim::ChildChannelGroup*>(self);
    const void* const block = At<const void*>(self, 0x0c);
    const float value = static_cast<float>(At<unsigned short>(block, 0x0a));
    *result = value;
    if (obj->field_14 != 0) {
        *result = value / static_cast<float>(obj->field_15);
    }
    return true;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006bf250, nfs::math::ClampToUnit);
NFS_DIAGNOSTIC_CODE(0x006bf250, nfs::math::ClampToUnit);
NFS_BIND_CODE(0x006b8950, nfs::math::ComplementOfField);
NFS_DIAGNOSTIC_CODE(0x006b8950, nfs::math::ComplementOfField);
NFS_BIND_CODE(0x006b3ce0, nfs::math::ClampedField);
NFS_DIAGNOSTIC_CODE(0x006b3ce0, nfs::math::ClampedField);
NFS_BIND_CODE(0x004b06d0, nfs::math::SegmentParameter);
NFS_DIAGNOSTIC_CODE(0x004b06d0, nfs::math::SegmentParameter);
NFS_BIND_CODE(0x005db4d0, nfs::math::ClampedPackedFraction);
NFS_DIAGNOSTIC_CODE(0x005db4d0, nfs::math::ClampedPackedFraction);
NFS_BIND_CODE(0x006a11c0, nfs::math::AccumulateIntoUnit<0xfcu>);
NFS_DIAGNOSTIC_CODE(0x006a11c0, nfs::math::AccumulateIntoUnit<0xfcu>);
NFS_BIND_CODE(0x006f8f60, nfs::math::AccumulateIntoUnit<0x38u>);
NFS_DIAGNOSTIC_CODE(0x006f8f60, nfs::math::AccumulateIntoUnit<0x38u>);
NFS_BIND_CODE(0x005dc6d0, nfs::math::AccumulateAboveZero<0x120u>);
NFS_DIAGNOSTIC_CODE(0x005dc6d0, nfs::math::AccumulateAboveZero<0x120u>);
NFS_BIND_CODE(0x006ae110, nfs::math::StoreClampedBelow<0x74u, NFS_COPY_LOCATION(rdata_008AADEC)>);
NFS_DIAGNOSTIC_CODE(0x006ae110, nfs::math::StoreClampedBelow<0x74u, NFS_COPY_LOCATION(rdata_008AADEC)>);
NFS_BIND_CODE(0x007aa2a0, nfs::math::StoreBetweenFields<0x14u, 0x18u, 0x1cu>);
NFS_DIAGNOSTIC_CODE(0x007aa2a0, nfs::math::StoreBetweenFields<0x14u, 0x18u, 0x1cu>);
NFS_BIND_CODE(0x00569730, nfs::math::StepOfRevs);
NFS_DIAGNOSTIC_CODE(0x00569730, nfs::math::StepOfRevs);

NFS_BIND_CODE(0x00768980, nfs::math::CubicClamped);
NFS_DIAGNOSTIC_CODE(0x00768980, nfs::math::CubicClamped);
NFS_BIND_CODE(0x0046de90, nfs::math::CurveOrLine);
NFS_DIAGNOSTIC_CODE(0x0046de90, nfs::math::CurveOrLine);
NFS_BIND_CODE(0x0073dab0, nfs::math::BezierAt);
NFS_DIAGNOSTIC_CODE(0x0073dab0, nfs::math::BezierAt);
NFS_BIND_CODE(0x006c3500, nfs::math::ShapeUnit);
NFS_DIAGNOSTIC_CODE(0x006c3500, nfs::math::ShapeUnit);

NFS_BIND_CODE(0x0066a460, nfs::math::SpendCounter);
NFS_DIAGNOSTIC_CODE(0x0066a460, nfs::math::SpendCounter);
NFS_BIND_CODE(0x0068cb50, nfs::math::SpendCounterAtRate);
NFS_DIAGNOSTIC_CODE(0x0068cb50, nfs::math::SpendCounterAtRate);
NFS_BIND_CODE(0x0068cdb0, nfs::math::SpendCounterAtRate);
NFS_DIAGNOSTIC_CODE(0x0068cdb0, nfs::math::SpendCounterAtRate);
NFS_BIND_CODE(0x00700db0, nfs::math::AverageAndClamp);
NFS_DIAGNOSTIC_CODE(0x00700db0, nfs::math::AverageAndClamp);
NFS_BIND_CODE(0x004b34d0, nfs::math::TrackSampleAndAverage);
NFS_DIAGNOSTIC_CODE(0x004b34d0, nfs::math::TrackSampleAndAverage);
NFS_BIND_CODE(0x007375c0, nfs::math::AdvanceGuardedTimer);
NFS_DIAGNOSTIC_CODE(0x007375c0, nfs::math::AdvanceGuardedTimer);
NFS_BIND_CODE(0x0064c220, nfs::math::AdvanceTableCursor);
NFS_DIAGNOSTIC_CODE(0x0064c220, nfs::math::AdvanceTableCursor);
NFS_BIND_CODE(0x0078a750, nfs::math::RangeOfIndex);
NFS_DIAGNOSTIC_CODE(0x0078a750, nfs::math::RangeOfIndex);
NFS_BIND_CODE(0x0068cc10, nfs::math::RaiseHold);
NFS_DIAGNOSTIC_CODE(0x0068cc10, nfs::math::RaiseHold);
NFS_BIND_CODE(0x006e8ef0, nfs::math::StepToward);
NFS_DIAGNOSTIC_CODE(0x006e8ef0, nfs::math::StepToward);
NFS_BIND_CODE(0x00695870, nfs::math::SmallerOfSameSign);
NFS_DIAGNOSTIC_CODE(0x00695870, nfs::math::SmallerOfSameSign);

NFS_BIND_CODE(0x0046a240, nfs::math::PublishPair<0x4u, 0xcu, 0x30u, 0x38u>);
NFS_DIAGNOSTIC_CODE(0x0046a240, nfs::math::PublishPair<0x4u, 0xcu, 0x30u, 0x38u>);
NFS_BIND_CODE(0x00649b00, nfs::math::PublishPair<0x4u, 0xcu, 0x30u, 0x38u>);
NFS_DIAGNOSTIC_CODE(0x00649b00, nfs::math::PublishPair<0x4u, 0xcu, 0x30u, 0x38u>);
NFS_BIND_CODE(0x0046a200, nfs::math::PublishPair<0x0u, 0x8u, 0x2cu, 0x34u>);
NFS_DIAGNOSTIC_CODE(0x0046a200, nfs::math::PublishPair<0x0u, 0x8u, 0x2cu, 0x34u>);
NFS_BIND_CODE(0x0050dd40, nfs::math::PublishPair<0x0u, 0x8u, 0x2cu, 0x34u>);
NFS_DIAGNOSTIC_CODE(0x0050dd40, nfs::math::PublishPair<0x0u, 0x8u, 0x2cu, 0x34u>);
NFS_BIND_CODE(0x0046a280, nfs::math::PublishPair<0x8u, 0x0u, 0x34u, 0x2cu>);
NFS_DIAGNOSTIC_CODE(0x0046a280, nfs::math::PublishPair<0x8u, 0x0u, 0x34u, 0x2cu>);
NFS_BIND_CODE(0x00649b40, nfs::math::PublishPair<0x8u, 0x0u, 0x34u, 0x2cu>);
NFS_DIAGNOSTIC_CODE(0x00649b40, nfs::math::PublishPair<0x8u, 0x0u, 0x34u, 0x2cu>);
NFS_BIND_CODE(0x0046bf10, nfs::math::PublishPairFrom<0x4u, 0xcu, 0x30u, 0x38u>);
NFS_DIAGNOSTIC_CODE(0x0046bf10, nfs::math::PublishPairFrom<0x4u, 0xcu, 0x30u, 0x38u>);
NFS_BIND_CODE(0x00651510, nfs::math::PublishPairFrom<0x4u, 0xcu, 0x30u, 0x38u>);
NFS_DIAGNOSTIC_CODE(0x00651510, nfs::math::PublishPairFrom<0x4u, 0xcu, 0x30u, 0x38u>);
NFS_BIND_CODE(0x0046bed0, nfs::math::PublishPairFrom<0x0u, 0x8u, 0x2cu, 0x34u>);
NFS_DIAGNOSTIC_CODE(0x0046bed0, nfs::math::PublishPairFrom<0x0u, 0x8u, 0x2cu, 0x34u>);
NFS_BIND_CODE(0x006514d0, nfs::math::PublishPairFrom<0x0u, 0x8u, 0x2cu, 0x34u>);
NFS_DIAGNOSTIC_CODE(0x006514d0, nfs::math::PublishPairFrom<0x0u, 0x8u, 0x2cu, 0x34u>);
NFS_BIND_CODE(0x0046bf50, nfs::math::PublishPairFrom<0x8u, 0x0u, 0x34u, 0x2cu>);
NFS_DIAGNOSTIC_CODE(0x0046bf50, nfs::math::PublishPairFrom<0x8u, 0x0u, 0x34u, 0x2cu>);
NFS_BIND_CODE(0x00651550, nfs::math::PublishPairFrom<0x8u, 0x0u, 0x34u, 0x2cu>);
NFS_DIAGNOSTIC_CODE(0x00651550, nfs::math::PublishPairFrom<0x8u, 0x0u, 0x34u, 0x2cu>);
NFS_BIND_CODE(0x0046dc50, nfs::math::ClearPairWithFlags);
NFS_DIAGNOSTIC_CODE(0x0046dc50, nfs::math::ClearPairWithFlags);
NFS_BIND_CODE(0x0073df50, nfs::math::PublishFlagAsFraction);
NFS_DIAGNOSTIC_CODE(0x0073df50, nfs::math::PublishFlagAsFraction);
NFS_BIND_CODE(0x00568cf0, nfs::math::StoreNonNegativeWhenChanged);
NFS_DIAGNOSTIC_CODE(0x00568cf0, nfs::math::StoreNonNegativeWhenChanged);

NFS_BIND_CODE(0x00651b50, nfs::math::RunSettlingSpring);
NFS_DIAGNOSTIC_CODE(0x00651b50, nfs::math::RunSettlingSpring);
NFS_BIND_CODE(0x004ba510, nfs::math::StoreInterval);
NFS_DIAGNOSTIC_CODE(0x004ba510, nfs::math::StoreInterval);
NFS_BIND_CODE(0x004b0680, nfs::math::StoreInterval);
NFS_DIAGNOSTIC_CODE(0x004b0680, nfs::math::StoreInterval);
NFS_BIND_CODE(0x00690660, nfs::math::ResetRunFields);
NFS_DIAGNOSTIC_CODE(0x00690660, nfs::math::ResetRunFields);
NFS_BIND_CODE(0x006931e0, nfs::math::ResetRateFields);
NFS_DIAGNOSTIC_CODE(0x006931e0, nfs::math::ResetRateFields);

NFS_BIND_CODE(0x00626ec0, nfs::math::FieldBelowKindMark);
NFS_DIAGNOSTIC_CODE(0x00626ec0, nfs::math::FieldBelowKindMark);
NFS_BIND_CODE(0x0066bb30, nfs::math::StateOfBlock);
NFS_DIAGNOSTIC_CODE(0x0066bb30, nfs::math::StateOfBlock);
NFS_BIND_CODE(0x005d8bc0, nfs::math::WithinTolerance);
NFS_DIAGNOSTIC_CODE(0x005d8bc0, nfs::math::WithinTolerance);

NFS_BIND_CODE(0x006970c0, nfs::math::RescaleByNewRate);
NFS_DIAGNOSTIC_CODE(0x006970c0, nfs::math::RescaleByNewRate);
NFS_BIND_CODE(0x0068e570, nfs::math::RateOfBlock);
NFS_DIAGNOSTIC_CODE(0x0068e570, nfs::math::RateOfBlock);
NFS_BIND_CODE(0x0068ed00, nfs::math::SteeringLimit);
NFS_DIAGNOSTIC_CODE(0x0068ed00, nfs::math::SteeringLimit);
NFS_BIND_CODE(0x0068d2c0, nfs::math::BackwardsDragRate);
NFS_DIAGNOSTIC_CODE(0x0068d2c0, nfs::math::BackwardsDragRate);
NFS_BIND_CODE(0x0066bc60, nfs::math::LerpBetweenOwnerEnds);
NFS_DIAGNOSTIC_CODE(0x0066bc60, nfs::math::LerpBetweenOwnerEnds);
NFS_BIND_CODE(0x004a06f0, nfs::math::ReadPackedCount);
NFS_DIAGNOSTIC_CODE(0x004a06f0, nfs::math::ReadPackedCount);
