#include "game/math/scalar/scalar_operations.h"
#if defined(__x86_64__)
#include "game/math/calculation.h"
#include "game/math/scalar/scalar_selection.h"
#include <bit>
#include <cmath>
#include <emmintrin.h>
namespace nfs::math {
int FloorToInt(float value) {
    return WithPrecision([&]<class Real>() -> int {
        const int rounded = _mm_cvtss_si32(_mm_set_ss(value));
        volatile float remainder = static_cast<float>(Real(value) - rounded);
        const int sign = std::bit_cast<int>(static_cast<float>(remainder)) >> 31;
        return std::bit_cast<int>(unsigned(rounded) + unsigned(sign));
    });
}
int CeilingToInt(float value) {
    return WithPrecision([&]<class Real>() -> int {
        const int rounded = _mm_cvtss_si32(_mm_set_ss(value));
        volatile float remainder = static_cast<float>(Real(rounded) - value);
        const int sign = std::bit_cast<int>(static_cast<float>(remainder)) >> 31;
        return std::bit_cast<int>(unsigned(rounded) - unsigned(sign));
    });
}
float AbsoluteValue(float value) {
    return value < 0.0f ? -value : value;
}
float LargerThrough(const float* left, const float* right) {
    return Larger(*left, *right);
}
float SmallerThrough(const float* left, const float* right) {
    return Smaller(*left, *right);
}
void MakeLineThroughPoints(float* self, float x1, float y1, float x2, float y2) {
    WithPrecision([&]<class Real>() -> void {
        const Real slope = (Real(y2) - y1) / (Real(x2) - x1);
        self[0] = static_cast<float>(slope);
        self[1] = static_cast<float>(y1 - slope * x1);
    });
}
float ExpandByte(const float* table, unsigned char value) {
    return WithPrecision([&]<class Real>() -> float {
        return float(Real(value) * table[3] + table[2]);
    });
}
float ExpandShort(const float* table, unsigned short value) {
    return WithPrecision([&]<class Real>() -> float {
        return float(Real(value) * table[1] + table[0]);
    });
}
float LerpTowards(float from, float to, float amount) {
    return WithPrecision([&]<class Real>() -> float {
        return float((Real(1) - amount) * to + Real(from) * amount);
    });
}
void LerpThroughPointers(float* result, float amount, const float* from, const float* to) {
    WithPrecision([&]<class Real>() -> void {
        *result = float((Real(*to) - *from) * amount + *from);
    });
}
void LerpWithBias(float from, float to, float amount, const float* bias, float* result) {
    WithPrecision([&]<class Real>() -> void {
        *result = float((Real(to) - from) * amount + *bias + from);
    });
}
float CubicHorner(float t, float constant, float linear, float quadratic, float cubic) {
    return WithPrecision([&]<class Real>() -> float {
        return float(((Real(t) * cubic + quadratic) * t + linear) * t + constant);
    });
}
unsigned Length2Bits(float x, float y) {
    return WithPrecision([&]<class Real>() -> unsigned {
        return std::bit_cast<unsigned>(float(std::sqrt(Real(y) * y + Real(x) * x)));
    });
}
unsigned Length3Bits(float x, float y, float z) {
    return WithPrecision([&]<class Real>() -> unsigned {
        return std::bit_cast<unsigned>(float(std::sqrt((Real(z) * z + Real(y) * y) + Real(x) * x)));
    });
}
float ClampToMargins(float centre, float value, float above, float below) {
    return WithPrecision([&]<class Real>() -> float {
        const Real high = Real(centre) + above;
        if (!(value > high)) {
            const Real low = Real(centre) - below;
            if (!(value < low)) return value;
            return float(low);
        }
        return float(high);
    });
}
float ClampToMargin(float centre, float value, float margin) {
    return ClampToMargins(centre, value, margin, margin);
}
float LargerThenCapped(float left, float right, float cap) {
    const float larger = Larger(left, right);
    // The cap comparison is strict-less; unordered retains the selected value.
    return cap < larger ? cap : larger;
}
bool WithinMargin(float centre, float value, float margin) {
    return WithPrecision([&]<class Real>() -> bool {
        return Real(centre) + margin >= value && Real(centre) - margin <= value;
    });
}
int StrictlyWithinMargin(float value, float centre, float margin) {
    return WithPrecision([&]<class Real>() -> int {
        return Real(centre) - margin < value && Real(centre) + margin > value;
    });
}
void ClearIfBetween(float* value, float low, float high) {
    if (*value > low && *value < high) *value = 0.0f;
}
int LargerInt(int left, int right) {
    return left > right ? left : right;
}
int SmallerInt(int left, int right) {
    return left < right ? left : right;
}
int WithinMarginOfDifference(float left, float right, float margin) {
    return WithPrecision([&]<class Real>() -> int {
        return std::fabs(Real(left) - right) <= margin;
    });
}
float ProductWithConstants(float left, float right, float first, float second) {
    return scalar_operations::ProductWithConstants(left, right, first, second);
}
float CountTimesRate(int count, float rate) {
    return scalar_operations::CountTimesRate(count, rate);
}
bool WithinFixedMargin(float centre, float value, float margin) {
    return scalar_operations::WithinFixedMargin(centre, value, margin);
}
float SignedByFlags(unsigned char flags, float value, unsigned positive, unsigned negative, float scale) {
    return scalar_operations::SignedByFlags(flags, value, positive, negative, scale);
}
Calculation NegatedBiasedLerp(float amount, float from, float to, float bias, float scale) {
    return scalar_operations::NegatedBiasedLerp(amount, from, to, bias, scale);
}
Calculation ScaleAndKeepProduct(float source, float argument, float scale, float& kept) {
    return scalar_operations::ScaleAndKeepProduct(source, argument, scale, kept);
}
float ScaledPosition(float value, float origin, float span, float scale) {
    return scalar_operations::ScaledPosition(value, origin, span, scale);
}
float InverseOfLine(float value, float slope, float intercept, float threshold) {
    return scalar_operations::InverseOfLine(value, slope, intercept, threshold);
}
float BlendedRatio(float value, float argument, bool hasArgument, float scale) {
    return scalar_operations::BlendedRatio(value, argument, hasArgument, scale);
}

}

#else
#include "core/original_data/shared/audio_frontend_mixed_scalars.h"
#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/legacy_aspect_ratio.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/float_gap_threshold.h"
#include "core/original_data/shared/unit_conversion_data.h"
#include "game/runtime/frame_timing_storage.h"
#include "game/time/legacy_frame_limit.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/time/published_clock_ticks.h"
#include "core/original_data/location.h"
#include "game/world/roads/road_profile_storage.h"
#include "game/math/original_data/objects.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/original_data/objects.h"
#include "game/message/original_data/objects.h"

// Scalar arithmetic on object fields: the accessors that do one multiply, the
// predicates that compare one field against a constant, the two-point line fit,
// and the pair of minimum and maximum.
//
// The comparisons are the part that has to be read carefully, and there are
// four shapes of them. Written as the x87 leaves them:
//
//   fcom  K / test ah,0x41 / jne  — jne on less, equal or unordered, so the
//                                   fall-through is a strict greater-than
//   fcomp K / test ah,0x05 / jp   — jp on greater, equal or unordered, so the
//                                   fall-through is a strict less-than
//   fcomp b / test ah,0x01 / jne  — jne on less or unordered, fall-through >=
//   fucompp / test ah,0x44 / jnp  — jnp only on equal; not-equal and unordered
//                                   both fall through
//
// Every one of them sends a NaN down the same branch it sends the ordinary
// failure, which is why the conditions below are written as the plain C
// comparison rather than as its negation: `value > 0.0f` is false for a NaN in
// C exactly as the original's jne is taken for one.

namespace nfs::math {
namespace {

// The argument is a long double and not a float on purpose: every caller
// hands over a sum that the original never rounds, and a float parameter is a
// place where it would be. See docs/WORKFLOW.md.
// Keeps the value on the x87 stack instead of letting it round down to a float
// along the way. The rounding boundary is any float in the middle of a
// computation, and where the original stores an intermediate and carries on
// with what is still on the stack, that boundary is one we do not have.
inline long double Wide(float value) { return value; }

inline long double Sqrt(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

// Round to the nearest integer under the control word the game runs with. The
// original leaves the value on the stack and subtracts the integer back out of
// it; this pops and reloads, which reaches the same number.
inline int RoundToNearest(float value) {
    int result;
    __asm__("fistpl %0" : "=m"(result) : "t"(value) : "st");
    return result;
}

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

}  // namespace

// The floor of a float as an integer, without a rounding-mode change: round to
// nearest, then step back by one whenever what was left over came out negative.
// The test is a shift of the remainder's sign bit, so a remainder of -0.0 steps
// back too — which cannot happen for a value that was already an integer, since
// then the remainder is +0.0.
int FloorToInt(float value) {
    const int rounded = RoundToNearest(value);
    const float remainder = value - static_cast<float>(rounded);
    int bits;
    __builtin_memcpy(&bits, &remainder, sizeof bits);
    return rounded + (bits >> 31);
}

// |x| and the larger and smaller of two, in each of the argument shapes the
// image has them. The absolute value passes a NaN through unchanged, because
// its test sends unordered down the branch that does not negate.
float AbsoluteValue(float value) {
    return value < Constant(NFS_AT_INT(sharedFloatZero)) ? -value : value;
}

float LargerThrough(const float* left, const float* right) {
    return *left > *right ? *left : *right;
}

float SmallerThrough(const float* left, const float* right) {
    return *left < *right ? *left : *right;
}

template <unsigned Left, unsigned Right>
float NFS_THISCALL LargerOfFields(void* self) {
    const float left = At<float>(self, Left);
    const float right = At<float>(self, Right);
    return left > right ? left : right;
}

template <unsigned Left, unsigned Right>
float NFS_THISCALL SmallerOfFields(void* self) {
    const float left = At<float>(self, Left);
    const float right = At<float>(self, Right);
    return left < right ? left : right;
}

// |a - b| over two fields of the object.
template <unsigned Left, unsigned Right>
float NFS_THISCALL AbsoluteDifferenceOfFields(void* self) {
    const float difference = At<float>(self, Left) - At<float>(self, Right);
    return difference < Constant(NFS_AT_INT(sharedFloatZero)) ? -difference : difference;
}

// The predicates. Each is one field against one constant, and each returns the
// width the original returns it in — a full word or just al.
template <unsigned Offset, auto Constant_>
bool NFS_THISCALL FieldGreaterByte(void* self) {
    return At<float>(self, Offset) > Constant(Constant_.Address());
}

template <unsigned Offset, auto Constant_>
int NFS_THISCALL FieldGreaterWord(void* self) {
    return At<float>(self, Offset) > Constant(Constant_.Address());
}

template <unsigned Offset, auto Constant_>
int NFS_THISCALL FieldLessWord(void* self) {
    return At<float>(self, Offset) < Constant(Constant_.Address());
}

template <unsigned Offset, auto Constant_>
int NFS_THISCALL FieldDiffersWord(void* self) {
    return At<float>(self, Offset) != Constant(Constant_.Address());
}

template <unsigned Offset, auto Constant_>
bool NFS_THISCALL FieldDiffersByte(void* self) {
    return At<float>(self, Offset) != Constant(Constant_.Address());
}

template <unsigned Left, unsigned Right>
int NFS_THISCALL FieldAtLeastField(void* self) {
    return At<float>(self, Left) >= At<float>(self, Right);
}

// A field pulled back to a constant whenever it has fallen under a threshold.
// The store is a raw word, so the replacement is exactly the bit pattern the
// original writes and not whatever a float literal would round to.
template <unsigned Offset, auto Threshold, unsigned Replacement>
void NFS_THISCALL ClampFieldUpward(void* self) {
    if (At<float>(self, Offset) < Constant(Threshold.Address())) {
        At<unsigned>(self, Offset) = Replacement;
    }
}

// A field written only when the new value is above zero, in the two shapes the
// image has: into the object, and into a global with a flag raised beside it.
template <unsigned Offset>
void NFS_THISCALL StoreFieldIfPositive(void* self, float value) {
    if (value > Constant(NFS_AT_INT(sharedFloatZero))) {
        unsigned bits;
        __builtin_memcpy(&bits, &value, sizeof bits);
        At<unsigned>(self, Offset) = bits;
    }
}

template <auto Global, unsigned Flag>
void NFS_THISCALL StoreGlobalIfPositive(void* self, float value) {
    if (value > Constant(NFS_AT_INT(sharedFloatZero))) {
        unsigned bits;
        __builtin_memcpy(&bits, &value, sizeof bits);
        *reinterpret_cast<unsigned*>(Global.Address()) = bits;
        At<unsigned char>(self, Flag) = 1;
    }
}

// A field advanced by an increment, but only while a flag byte is clear.
template <unsigned Flag, unsigned Offset>
void NFS_THISCALL AddToFieldUnlessFlagged(void* self, float value) {
    if (At<unsigned char>(self, Flag) == 0) {
        At<float>(self, Offset) = value + At<float>(self, Offset);
    }
}

// One field scaled by a constant into another.
template <unsigned Offset, auto Scale>
void NFS_THISCALL StoreScaledField(void* self, float value) {
    At<float>(self, Offset) = value * Constant(Scale.Address());
}

// The difference and the sum of two arguments, kept in two fields.
template <unsigned Difference, unsigned Sum>
void NFS_THISCALL StoreDifferenceAndSum(void* self, float left, float right) {
    At<float>(self, Difference) = left - right;
    At<float>(self, Sum) = left + right;
}

// The line through two points, as slope and intercept.
// `fst`, not `fstp`: the slope is put down as a float and the full-width copy
// stays on the stack, so the intercept is worked out from the value before it
// was rounded. Kept at stack width for that reason.
void NFS_THISCALL MakeLineThroughPoints(float* self, float x1, float y1,
                                        float x2, float y2) {
    const long double slope = (y2 - Wide(y1)) / (x2 - Wide(x1));
    self[0] = slope;
    self[1] = y1 - slope * x1;
}

// A running sum of three fields, written back to two of them.
template <unsigned First, unsigned Second, unsigned Accumulator, unsigned Copy>
void NFS_THISCALL AccumulateThreeFields(void* self) {
    const float total =
        (At<float>(self, First) + At<float>(self, Second)) +
        At<float>(self, Accumulator);
    At<float>(self, Accumulator) = total;
    At<float>(self, Copy) = total;
}

// A field multiplied by one taken from the argument, kept, and handed back in
// another unit.
//
// `fst`, not `fstp`, again: the product is put down in the field as a float and
// the full-width copy stays on the stack, so what comes back is the unrounded
// product scaled — not the field scaled.
template <unsigned Source, unsigned Argument, unsigned Kept, auto Scale>
long double NFS_THISCALL ScaleFieldByArgument(void* self, void* other) {
    const long double value =
        At<float>(self, Source) * Wide(At<float>(other, Argument));
    At<float>(self, Kept) = value;
    return value * Constant(Scale.Address());
}

// Reciprocal of a field, or zero when the field is not above zero.
template <unsigned Offset>
float NFS_THISCALL ReciprocalOfFieldOrZero(void* self) {
    const float value = At<float>(self, Offset);
    if (value > Constant(NFS_AT_INT(sharedFloatZero))) {
        return Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) / value;
    }
    return Constant(NFS_AT_INT(sharedFloatZero));
}

// A field returned only while an index is in range. The index is not used to
// select anything: the same field comes back whichever of the two it is, and
// the range test is all the index is for.
template <unsigned Offset, unsigned Limit>
float NFS_THISCALL FieldWhileIndexInRange(void* self, unsigned index) {
    if (index < Limit) {
        return At<float>(self, Offset);
    }
    return Constant(NFS_AT_INT(sharedFloatZero));
}

// The same with the index selecting, and the result in turns rather than
// radians.
template <unsigned Base, unsigned Limit, auto Scale>
float NFS_THISCALL ScaledElementWhileIndexInRange(void* self, unsigned index) {
    if (index < Limit) {
        return At<float>(self, Base + index * 4) * Constant(Scale.Address());
    }
    return Constant(NFS_AT_INT(sharedFloatZero));
}

// A field returned only while a word beside it holds a particular value.
template <unsigned Selector, unsigned Wanted, unsigned Offset>
float NFS_THISCALL FieldWhileSelectorIs(void* self) {
    if (At<unsigned>(self, Selector) == Wanted) {
        return At<float>(self, Offset);
    }
    return Constant(NFS_AT_INT(sharedFloatZero));
}

// A product of two fields, or zero when a pointer beside them is null.
template <unsigned Guard, unsigned Left, unsigned Right>
float NFS_THISCALL ProductWhileSet(void* self) {
    if (At<void*>(self, Guard) != nullptr) {
        return At<float>(self, Left) * At<float>(self, Right);
    }
    return Constant(NFS_AT_INT(sharedFloatZero));
}

// A product of three fields and a constant.
template <unsigned First, unsigned Second, unsigned Third, auto Scale>
float NFS_THISCALL ProductOfThreeFields(void* self) {
    return At<float>(self, First) * At<float>(self, Second) *
           At<float>(self, Third) * Constant(Scale.Address());
}

// Where the argument falls between a field and that field plus a span, scaled
// by a global and kept in a third field.
template <unsigned Origin, unsigned Span, unsigned Result, auto Scale>
void NFS_THISCALL StoreScaledPosition(void* self, float value) {
    At<float>(self, Result) = (value - At<float>(self, Origin)) /
                              At<float>(self, Span) * Constant(Scale.Address());
}

// A counter read as an unsigned quantity: the integer load is signed, so the
// two-to-the-thirty-two is added back whenever the sign bit was set.
template <unsigned Offset, auto Scale>
float NFS_THISCALL UnsignedCounterScaled(void* self) {
    const int raw = At<int>(self, Offset);
    if (raw < 0) {
        return (static_cast<float>(raw) + Constant(NFS_AT_INT(sharedUnsigned32WrapFloat))) *
               Constant(Scale.Address());
    }
    return static_cast<float>(raw) * Constant(Scale.Address());
}

// A counter held in a global, scaled the same way but without the sign fixup.
template <auto Counter, auto Scale>
float ScaledGlobalCounter() {
    return static_cast<float>(*reinterpret_cast<const int*>(Counter.Address())) *
           Constant(Scale.Address());
}

// The same counter, chosen between two globals by a flag in the object.
template <unsigned Flag, auto WhenSet, auto WhenClear, auto Scale>
float NFS_THISCALL ScaledGlobalCounterByFlag(void* self) {
    const unsigned counter =
        At<unsigned char>(self, Flag) != 0 ? WhenSet.Address() : WhenClear.Address();
    return static_cast<float>(*reinterpret_cast<const int*>(counter)) *
           Constant(Scale.Address());
}

// The original never touches edx, and its caller at 0x0047B030 reads edx
// after the call; the choice between two names is a cmov through edx here.
NFS_KEEP_EDX_THISCALL_R(0, float, KeepEdx_ScaledGlobalCounterByFlag_46e290, (void*),
                        (ScaledGlobalCounterByFlag<0x78u, NFS_COPY_LOCATION(publishedWallClockTicks), NFS_COPY_LOCATION(publishedWorldClockTicks), NFS_COPY_LOCATION(sharedQuarterMillisecond)>))

// A counter and a word beside it, the word out through a pointer.
template <unsigned Word, unsigned Counter, auto Scale>
float NFS_THISCALL CounterAndWord(void* self, unsigned* result) {
    *result = At<unsigned>(self, Word);
    return static_cast<float>(At<int>(self, Counter)) * Constant(Scale.Address());
}

// An integer field of a pointed-to object handed back as a float, with a
// success flag that is always true.
template <unsigned Pointer, unsigned Offset>
bool NFS_THISCALL ReadIntegerFieldAsFloat(void* self, float* result) {
    *result = static_cast<float>(At<int>(At<void*>(self, Pointer), Offset));
    return true;
}

// The reciprocal of the argument stored into a global.
template <auto Global>
void StoreReciprocalGlobal(float value) {
    *reinterpret_cast<float*>(Global.Address()) = Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) / value;
}

// A global read out, cleared, and returned negated.
template <auto Global>
float TakeNegatedGlobal() {
    const float value = *reinterpret_cast<const float*>(Global.Address());
    *reinterpret_cast<unsigned*>(Global.Address()) = 0;
    return -value;
}

// The scale-and-bias pair the byte and short attribute readers share. Both take
// the table first and the packed value second, and both are stdcall.
float NFS_STDCALL ExpandByte(const float* table, unsigned char value) {
    return static_cast<float>(value) * table[3] + table[2];
}

float NFS_STDCALL ExpandShort(const float* table, unsigned short value) {
    return static_cast<float>(value) * table[1] + table[0];
}

// A packed short read out of a record and scaled by a global.
template <unsigned Offset, auto Scale>
float NFS_STDCALL ExpandShortField(void* record) {
    return static_cast<float>(At<unsigned short>(record, Offset)) *
           *reinterpret_cast<const float*>(Scale.Address());
}

// The three-argument interpolations, in the two orders the image has them.
float LerpTowards(float from, float to, float amount) {
    return (Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) - amount) * to + from * amount;
}

void LerpThroughPointers(float* result, float amount, const float* from,
                         const float* to) {
    *result = (*to - *from) * amount + *from;
}

// The five-argument form, which adds a bias read through a pointer.
void LerpWithBias(float from, float to, float amount, const float* bias,
                  float* result) {
    *result = (to - from) * amount + *bias + from;
}

// A cubic in Horner form over four loose coefficients.
float CubicHorner(float t, float constant, float linear, float quadratic,
                  float cubic) {
    return ((t * cubic + quadratic) * t + linear) * t + constant;
}

// |a - b| squared is elsewhere; this is the length of a two-vector given as two
// loose scalars. The result comes back in eax as the bits of the float rather
// than on the x87 stack, which is what the original does — it stores through
// the argument slot and reloads the word.
unsigned Length2Bits(float x, float y) {
    const float length = Sqrt(y * y + x * x);
    unsigned bits;
    __builtin_memcpy(&bits, &length, sizeof bits);
    return bits;
}

// The same for a three-vector, and it folds in the same order the original
// does: the last argument first, so that the rounding of the sum matches.
unsigned Length3Bits(float x, float y, float z) {
    const float length = Sqrt((z * z + y * y) + x * x);
    unsigned bits;
    __builtin_memcpy(&bits, &length, sizeof bits);
    return bits;
}

// The three writers into a table the object points at. All three land on the
// same two words of a record — a count at +0x10 and a base at +0x24 — and write
// one element back from the end of it.
namespace {

inline void StoreScaledAtTail(void* record, float value) {
    const unsigned count = At<unsigned>(record, 0x10);
    float* const base = At<float*>(record, 0x24);
    base[count - 1] = value * At<float>(record, 0x20);
}

}  // namespace

void NFS_THISCALL StoreScaledInOwnTable(void* self, float value) {
    const unsigned count = At<unsigned>(self, 0x10);
    float* const base = At<float*>(self, 0x24);
    base[count - 1] = value * At<float>(self, 0x20);
}

template <unsigned Slot>
void NFS_THISCALL StoreScaledInPointedTable(void* self, float value) {
    StoreScaledAtTail(At<void*>(self, Slot), value);
}

template <unsigned Base>
void NFS_THISCALL StoreScaledInSelectedTable(void* self, unsigned index,
                                             float value) {
    StoreScaledAtTail(At<void*>(self, Base + index * 4), value);
}

// A float written into an array of a foreign object, with a flag raised.
//
// The two writes can land on the SAME word, and the flag write must stay
// second when they do. The only caller is 0x0081F294, which takes the index
// from 0x00823795 -- a linear search over the six-byte map at 0x0090C6CA that
// leaves its counter at 6 when nothing matches (`cmp eax,0x6; jl` at
// 0x008237B3). With Base 0x68 and Flag 0x80 that sixth index addresses
// 0x68 + 6*4 = 0x80, the flag slot itself: the original stores the float there
// (`fstp [eax+ecx*4+0x68]` at 0x0082180D) and overwrites it with 1 on the very
// next instruction, so the float is dead and the flag wins.
//
// Written as two typed accesses that is one address under two types, and
// strict aliasing lets GCC assume they cannot meet and put the flag first --
// which would leave the float bits in the flag on exactly the path where the
// requested index is not mapped. The flag goes through StoreWord for that
// reason: a byte copy of the object representation may alias anything, so the
// float store above it cannot be moved across it.
template <unsigned Base, unsigned Flag>
void StoreIndexedAndFlag(unsigned index, float value, void* target) {
    At<float>(target, Base + index * 4) = value;
    ::nfs::StoreWord(target, Flag, 1u);
}

// A field of the object reduced by a fraction of itself, unless the second
// argument is null.
template <unsigned Pointer, unsigned Source, unsigned Argument, auto Scale>
float ReduceByFraction(void* self, void* other) {
    const float value = At<float>(At<void*>(self, Pointer), Source);
    if (other != nullptr) {
        return value - value * At<float>(other, Argument) * Constant(Scale.Address());
    }
    return value;
}

// A product of an argument, a field two pointers away, and two constants.
template <unsigned Pointer, unsigned Offset, auto Scale>
float ScaleByIndirectField(void* self, float value) {
    return value * At<float>(At<void*>(self, Pointer), Offset) *
           Constant(Scale.Address());
}

// Two arguments and two constants multiplied together.
template <auto First, auto Second>
float ProductWithConstants(float left, float right) {
    return scalar_operations::ProductWithConstants(left, right, Constant(First.Address()), Constant(Second.Address()));
}

// A table element chosen by half the index, in inches converted to metres.
template <unsigned Pointer, unsigned Base, auto Scale>
float NFS_THISCALL HalfIndexedElement(void* self, unsigned index) {
    void* const table = At<void*>(self, Pointer);
    return At<float>(table, Base + (index >> 1) * 4) * Constant(Scale.Address());
}

// A count multiplied by one of two per-unit constants, chosen by a global.
template <auto Selector, auto WhenSet, auto WhenClear>
float CountTimesRate(int count) {
    const unsigned rate =
        *reinterpret_cast<const unsigned*>(Selector.Address()) != 0 ? WhenSet.Address() : WhenClear.Address();
    return scalar_operations::CountTimesRate(count, *reinterpret_cast<const float*>(rate));
}


// The ceiling of a float as an integer, the mirror of FloorToInt above: the
// same round-to-nearest, and a step forward whenever the integer came out
// below the value.
int CeilingToInt(float value) {
    const int rounded = RoundToNearest(value);
    const float remainder = static_cast<float>(rounded) - value;
    int bits;
    __builtin_memcpy(&bits, &remainder, sizeof bits);
    return rounded - (bits >> 31);
}

// |x| as one instruction rather than as a compare and a negation. Only one
// place in the image spells it this way, and the difference matters for a
// signalling NaN, which fabs quiets and the compare form does not.
namespace {
inline float Absolute(float value) {
    float result;
    __asm__("fabs" : "=t"(result) : "0"(value));
    return result;
}
}  // namespace

// The three-argument clamp, and the two-sided one that takes its two margins
// separately. Both return a bound rather than the value when the value is
// outside, and both send a NaN to the upper bound.
float ClampToMargins(float centre, float value, float above, float below) {
    const float high = centre + above;
    if (!(value > high)) {
        const float low = centre - below;
        if (!(value < low)) {
            return value;
        }
        return low;
    }
    return high;
}

float ClampToMargin(float centre, float value, float margin) {
    return ClampToMargins(centre, value, margin, margin);
}

// The smaller of a maximum and a third argument: max(a, b) capped at c.
float LargerThenCapped(float left, float right, float cap) {
    // 0x00402060 and 0x004693C0: both replies are loads of binary32 inputs.
    // Keep the comparisons/status masks and the peak-two x87 stack order.
    float answer;
    asm volatile(
        "flds %[left]\n\t"
        "fcomps %[right]\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne 1f\n\t"
        "flds %[left]\n\t"
        "jmp 2f\n\t"
        "1: flds %[right]\n\t"
        "2: flds %[cap]\n\t"
        "fcomp %%st(1)\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x5, %%ah\n\t"
        "jp 3f\n\t"
        "fstp %%st(0)\n\t"
        "flds %[cap]\n\t"
        "3:"
        : "=t"(answer)
        : [left] "m"(left), [right] "m"(right), [cap] "m"(cap)
        : "eax", "cc", "memory", "st(1)");
    return answer;
}

// The largest of four fields, folded in the order the original folds them.
template <unsigned A, unsigned B, unsigned C, unsigned D>
float NFS_THISCALL LargestOfFourFields(void* self) {
    const float a = At<float>(self, A);
    const float b = At<float>(self, B);
    float best = a > b ? a : b;
    if (!(best > At<float>(self, C))) {
        best = At<float>(self, C);
    }
    if (!(best > At<float>(self, D))) {
        best = At<float>(self, D);
    }
    return best;
}

// 0x007624F0, the sole <4, 0x14, 0x24> instantiation: ECX object, no stack
// arguments, bare RET. The reply is a selected binary32 load without arithmetic.
// Preserve the original scratch word, ordered comparisons and physical A/C/D.
template <unsigned A, unsigned B, unsigned C>
float NFS_THISCALL SmallestOfThreeFields(void* self) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ecx\n\t"
        "fld DWORD PTR [ecx+%c[b]]\n\t"
        "fld DWORD PTR [ecx+%c[a]]\n\t"
        "fst DWORD PTR [esp]\n\t"
        "fcomp st(1)\n\t"
        "fnstsw ax\n\t"
        "test ah,0x5\n\t"
        "jp L_minfields_c_%=\n\t"
        "fstp st(0)\n\t"
        "fld DWORD PTR [esp]\n\t"
        "L_minfields_c_%=:\n\t"
        "mov eax,DWORD PTR [ecx+%c[c]]\n\t"
        "mov DWORD PTR [esp],eax\n\t"
        "fcom DWORD PTR [esp]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x5\n\t"
        "jnp L_minfields_return_%=\n\t"
        "fstp st(0)\n\t"
        "fld DWORD PTR [esp]\n\t"
        "L_minfields_return_%=:\n\t"
        "pop ecx\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        : "+c"(self)
        : [a] "i"(A), [b] "i"(B), [c] "i"(C)
        : "eax", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// Whether a value falls inside a symmetric interval, in the three shapes the
// image has it. All three send a NaN to the false side, and each one arrives
// there differently, so none of the three is written as the negation of
// another.
//
// The two non-strict ones read their first flag word with `test ah,1` and
// `jne`: the borrow alone is enough to leave, and an unordered compare sets it
// along with everything else, so the value that is neither above nor below is
// out. Written as the negation — `!(above < value)` — it would be in, which is
// what the two of them did until the bench put a NaN through them. The second
// flag word is `test ah,0x41` with `jp`, which leaves on both even results:
// nothing set, meaning above, and both set, meaning unordered.
bool WithinMargin(float centre, float value, float margin) {
    return (centre + margin) >= value && (centre - margin) <= value;
}

template <auto Margin>
bool WithinFixedMargin(float centre, float value) {
    return scalar_operations::WithinFixedMargin(centre, value, Constant(Margin.Address()));
}

int NFS_STDCALL StrictlyWithinMargin(float value, float centre, float margin) {
    return (centre - margin) < value && (centre + margin) > value;
}

// Whether a value lies inside the interval a pointer pair describes, and its
// negation over a table's two ends.
//
// All three send a value that is neither above nor below to the outside, and
// each arrives there by its own mask, so none is the negation of a strict
// comparison. `test ah,1` with `jne` leaves on the borrow alone, which the
// unordered compare also sets, so that half is a `>=`; `test ah,5` with `jp`
// leaves on nothing set and on both set, which is a plain `<`; `test ah,0x41`
// with `jp` leaves on nothing set and on both, which is a `<=`.
template <unsigned Upper, unsigned Lower>
bool NFS_THISCALL BetweenPointedBounds(void* self, float value) {
    const float upper = *At<const float*>(self, Upper);
    const float lower = *At<const float*>(self, Lower);
    return upper >= value && lower < value;
}

template <unsigned Lower, unsigned Upper>
bool NFS_THISCALL BelowPointedBounds(void* self, float value) {
    const float lower = *At<const float*>(self, Lower);
    const float upper = *At<const float*>(self, Upper);
    return lower < value && upper >= value;
}

// Whether the argument brackets a value the object points at.
template <unsigned Pointer>
bool NFS_THISCALL BracketsPointedValue(void* self, float value) {
    const float target = *At<const float*>(self, Pointer);
    return -value <= target && target <= value;
}

// Whether a key falls outside the ends of a table of pairs.
template <unsigned Table, unsigned Count, unsigned Stride>
int NFS_THISCALL OutsideTableRange(void* self, float key) {
    const float* const table = At<const float*>(self, Table);
    if (key < table[0]) {
        return 1;
    }
    const unsigned count = At<unsigned>(self, Count);
    // `test ah,1` with `je`: the key is out only when the borrow is clear,
    // which an unordered compare never leaves. Written as `!(key < last)` the
    // value that is neither above nor below would be out; here it is in, the
    // same as the original leaves it.
    if (key >= *reinterpret_cast<const float*>(
            reinterpret_cast<const char*>(table) + count * Stride - Stride)) {
        return 1;
    }
    return 0;
}

// The slope of one segment of that table, or zero outside it.
template <unsigned Table, unsigned Count, unsigned Stride>
float NFS_THISCALL SegmentSlope(void* self, int index) {
    if (index < 0 || index > static_cast<int>(At<unsigned>(self, Count)) - 2) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    const char* const base = At<const char*>(self, Table) + index * Stride;
    const float* const pair = reinterpret_cast<const float*>(base);
    return (pair[3] - pair[1]) / (pair[2] - pair[0]);
}

// Whether the gap between two fields exceeds a threshold.
template <unsigned Left, unsigned Right, auto Threshold>
int NFS_THISCALL GapExceeds(void* self) {
    const float gap = At<float>(self, Left) - At<float>(self, Right);
    const float magnitude =
        gap < Constant(NFS_AT_INT(sharedFloatZero)) ? -gap : gap;
    return magnitude > Constant(Threshold.Address());
}

// A field counted down by the argument, with a flag raised the moment it goes
// under zero.
template <unsigned Flag, unsigned Offset>
void NFS_THISCALL CountDownField(void* self, float amount) {
    if (At<unsigned char>(self, Flag) == 0) {
        const float left = At<float>(self, Offset) - amount;
        At<float>(self, Offset) = left;
        if (left < Constant(NFS_AT_INT(sharedFloatZero))) {
            At<unsigned char>(self, Flag) = 1;
        }
    }
}

// The same countdown without the flag: when it runs out, the field and the one
// beside it are cleared.
template <unsigned Offset, unsigned Companion>
void NFS_THISCALL CountDownAndClear(void* self, float amount) {
    const float left = At<float>(self, Offset) - amount;
    ::nfs::StoreWord(self, Offset, left);
    if (left <= Constant(NFS_AT_INT(sharedFloatZero))) {
        At<unsigned>(self, Companion) = 0;
        At<unsigned>(self, Offset) = 0;
    }
}

// A field cleared when it lies strictly inside an interval.
void ClearIfBetween(float* value, float low, float high) {
    if (*value > low && *value < high) {
        *reinterpret_cast<unsigned*>(value) = 0;
    }
}

// A flag byte set from whether the argument differs from zero.
template <unsigned Flag>
void NFS_THISCALL StoreDiffersFromZero(void* self, float value) {
    At<unsigned char>(self, Flag) =
        static_cast<unsigned char>(value != Constant(NFS_AT_INT(sharedFloatZero)));
}

// A field written only when it changes, with a timestamp taken beside it. The
// comparison is the fucompp form, so a NaN counts as a change.
template <unsigned Offset, unsigned Stamp, auto Clock>
void NFS_THISCALL StoreChangedWithStamp(void* self, float value) {
    if (!(value == At<float>(self, Offset))) {
        unsigned bits;
        __builtin_memcpy(&bits, &value, sizeof bits);
        At<unsigned>(self, Offset) = bits;
        At<unsigned>(self, Stamp) = *reinterpret_cast<const unsigned*>(Clock.Address());
    }
}

template <unsigned Pointer, unsigned Offset, unsigned Stamp, auto Clock>
void NFS_THISCALL StoreChangedWithStampIndirect(void* self, float value) {
    void* const target = At<void*>(self, Pointer);
    if (!(value == At<float>(target, Offset))) {
        unsigned bits;
        __builtin_memcpy(&bits, &value, sizeof bits);
        At<unsigned>(target, Offset) = bits;
        At<unsigned>(target, Stamp) = *reinterpret_cast<const unsigned*>(Clock.Address());
    }
}

// A slot filled and counted: the count moves on only when the slot it is about
// to overwrite was still zero.
template <unsigned Count, unsigned Values, unsigned Tags, unsigned Source>
void NFS_THISCALL FillCountedSlot(void* self, unsigned index, float value) {
    const unsigned filled = At<unsigned>(self, Count);
    if (At<float>(self, Values + filled * 4) == Constant(NFS_AT_INT(sharedFloatZero))) {
        At<unsigned>(self, Count) = filled + 1;
    }
    At<float>(self, Values + index * 4) = value;
    At<unsigned>(self, Tags + index * 4) = At<unsigned>(self, Source);
}

// One field of a table, with a correction added to the first element only and
// only while a second argument is positive.
template <unsigned Table, unsigned High, unsigned Low>
float NFS_THISCALL TableElementCorrected(void* self, unsigned index,
                                         int enabled) {
    const float value = At<float>(self, Table + index * 4);
    if (enabled > 0 && index == 0) {
        return value + (At<float>(self, High) - At<float>(self, Low));
    }
    return value;
}

// A ratio of two counters, or zero when the denominator is.
template <unsigned Denominator, unsigned Numerator>
float NFS_THISCALL RatioOfCounters(void* self) {
    const float denominator = static_cast<float>(At<int>(self, Denominator));
    if (denominator != Constant(NFS_AT_INT(sharedFloatZero))) {
        return static_cast<float>(At<int>(self, Numerator)) / denominator;
    }
    return Constant(NFS_AT_INT(sharedFloatZero));
}

// The reciprocal of a field reached through a global, or zero.
template <auto Global, unsigned Offset>
float ReciprocalThroughGlobal() {
    void* const owner = *reinterpret_cast<void**>(Global.Address());
    if (owner == nullptr) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    const float value = At<float>(owner, Offset);
    if (value > Constant(NFS_AT_INT(sharedFloatZero))) {
        return Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) / value;
    }
    return Constant(NFS_AT_INT(sharedFloatZero));
}

// One or zero, by the sign of a field of an object the index selects. The sense
// is inverted: a positive field gives zero.
template <unsigned Base, unsigned Offset>
float NFS_THISCALL ZeroWhenFieldPositive(void* self, unsigned index) {
    void* const chosen = At<void*>(self, Base + index * 4);
    if (At<float>(chosen, Offset) > Constant(NFS_AT_INT(sharedFloatZero))) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    return Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
}

// A field scaled by a constant, or zero when a flag byte beside it is clear.
template <unsigned Flag, unsigned Offset, auto Scale, auto Bias>
float ScaledFieldWhenFlagged(void* self) {
    if (At<unsigned char>(self, Flag) == 0) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    return At<float>(self, Offset) * Constant(Scale.Address()) + Constant(Bias.Address());
}

// A constant returned when a field is negative and zero when it is not, both
// arrived at by multiplying the same constant.
template <unsigned Offset, auto Scale>
float ConstantWhenFieldNegative(void* self) {
    const float chosen = At<float>(self, Offset) < Constant(NFS_AT_INT(sharedFloatZero))
                             ? Constant(NFS_AT_INT(sharedUnitAndBaseInterface))
                             : Constant(NFS_AT_INT(sharedFloatZero));
    return chosen * Constant(Scale.Address());
}

// A field of a pointed-to object, or a fallback when it is negative, or zero
// when there is no object at all.
template <unsigned Pointer, unsigned Offset, unsigned Own, auto Fallback>
float NFS_THISCALL ProductOrFallback(void* self) {
    void* const other = At<void*>(self, Pointer);
    if (other == nullptr) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    // `test ah,1` with `jne` again: the borrow alone sends the call to the
    // fallback, and the unordered compare sets it, so the field that is
    // neither above nor below zero takes the fallback too.
    if (!(At<float>(other, Offset) >= Constant(NFS_AT_INT(sharedFloatZero)))) {
        return *reinterpret_cast<const float*>(Fallback.Address());
    }
    return At<float>(self, Own) * At<float>(other, Offset);
}

// Both fields of a pointed-to object positive.
template <unsigned Pointer, unsigned First, unsigned Second>
int NFS_THISCALL BothFieldsPositive(void* self) {
    void* const other = At<void*>(self, Pointer);
    return At<float>(other, First) > Constant(NFS_AT_INT(sharedFloatZero)) &&
           At<float>(other, Second) > Constant(NFS_AT_INT(sharedFloatZero));
}

// Whether a field, optionally scaled, has fallen to zero or below.
template <unsigned Flag, unsigned Mask, unsigned Offset, auto Scale>
int NFS_THISCALL FieldExhausted(void* self, float amount) {
    // Nothing is put down between the subtraction and the compare, so the
    // remainder stays at stack width. `test ah,0x41` with `jp` leaves on
    // nothing set and on both set, which is above and unordered — so the
    // answer is `<=`, and the value that is neither has not run out.
    long double left = At<float>(self, Offset) - Wide(amount);
    if ((At<unsigned char>(self, Flag) & Mask) == 0) {
        left = left * Constant(Scale.Address());
    }
    return left <= Constant(NFS_AT_INT(sharedFloatZero));
}

// A ratio against a slope, with a fallback when the slope is too small to
// divide by. The threshold is a thousandth.
template <unsigned Slope, unsigned Intercept, auto Threshold>
float NFS_THISCALL InverseOfLine(void* self, float value) {
    // `test ah,0x41` with `jp` jumps to the division on nothing set and on
    // both set — above, and unordered. A slope that is neither above nor below
    // the threshold is divided by, not stepped around, so the test is written
    // as the negation of `<=` and not as `>`.
    if (!(Absolute(At<float>(self, Slope)) <= Constant(Threshold.Address()))) {
        return (value - At<float>(self, Intercept)) / At<float>(self, Slope);
    }
    return At<float>(self, Intercept);
}

// The two sign-and-scale selectors: a flag word picks between a scaled copy of
// the argument, its negation, and zero.
template <unsigned Positive, unsigned Negative, auto Scale>
float NFS_STDCALL SignedByFlags(unsigned char flags, float value) {
    if ((flags & Positive) != 0) {
        return value * Constant(Scale.Address());
    }
    if ((flags & Negative) != 0) {
        return -value;
    }
    return Constant(NFS_AT_INT(sharedFloatZero));
}


// Two packed shorts of the object read out and summed in the same unit.
template <unsigned First, unsigned Second, auto Scale>
float NFS_THISCALL SumOfTwoShorts(void* self) {
    const float first = static_cast<float>(At<unsigned short>(self, First));
    const float second = static_cast<float>(At<unsigned short>(self, Second));
    const float scale = *reinterpret_cast<const float*>(Scale.Address());
    return first * scale + second * scale;
}

// A field advanced by a weighted step: the old value keeps one weight and the
// argument gets another, and the argument is also kept as it arrived.
template <unsigned Value, unsigned Raw, auto Keep, auto Gain>
void NFS_THISCALL BlendIntoField(void* self, float value) {
    unsigned bits;
    __builtin_memcpy(&bits, &value, sizeof bits);
    const float kept = At<float>(self, Value) * Constant(Keep.Address());
    At<unsigned>(self, Raw) = bits;
    At<float>(self, Value) = kept + value * Constant(Gain.Address());
}

// A weighted interpolation between two arguments, biased by a third and
// returned negated.
template <auto Bias, auto Scale>
long double NFS_STDCALL NegatedBiasedLerp(float amount, float from, float to) {
    return scalar_operations::NegatedBiasedLerp(amount, from, to, Constant(Bias.Address()), Constant(Scale.Address()));
}

// The product of a pair of table entries and two constants, plus a third entry
// in another unit. The index is one when the flag is clear.
template <unsigned Pointer, unsigned First, unsigned Second, unsigned Third,
          auto FirstScale, auto SecondScale, auto ThirdScale>
float CombineTableEntries(void* self, unsigned char flag) {
    void* const table = At<void*>(self, Pointer);
    const unsigned index = flag == 0 ? 1u : 0u;
    return At<float>(table, First + index * 4) * Constant(FirstScale.Address()) *
               At<float>(table, Second + index * 4) * Constant(SecondScale.Address()) +
           At<float>(table, Third + index * 4) * Constant(ThirdScale.Address());
}

// A field of a pointed-to object with a fraction of a second object's field
// folded in, and a constant added at the end.
template <unsigned Pointer, unsigned Source, unsigned Argument, auto Scale>
float BlendedRatio(void* self, void* other) {
    float value = At<float>(At<void*>(self, Pointer), Source);
    if (other != nullptr) {
        value = value * (At<float>(other, Argument) * Constant(Scale.Address()) +
                         Constant(NFS_AT_INT(sharedUnitAndBaseInterface)));
    }
    return value + Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
}

// The three fields a spawn point needs, set from two arguments and the clock.
template <unsigned Flag, unsigned Field, unsigned Pointer, unsigned High,
          unsigned Low, unsigned Kept>
void NFS_THISCALL SetFromRangeOfPointed(void* self, unsigned char flag,
                                        float amount, unsigned kept) {
    At<unsigned char>(self, Flag) = flag;
    void* const source = At<void*>(self, Pointer);
    const float low = At<float>(source, Low);
    At<unsigned>(self, Kept) = kept;
    At<float>(self, Field) = (At<float>(source, High) - low) * amount + low;
}

// 0x00402040 and 0x00402050. The signed integer pair of the float minimum and
// maximum above: two words off the frame, `cmp`, and a conditional move
// written by MSVC as a jump over one `mov`. Signed, so `jg` and `jl`.
int LargerInt(int left, int right) { return left > right ? left : right; }

int SmallerInt(int left, int right) { return left < right ? left : right; }

// 0x004020D0. Whether two values sit within a margin of one another, with the
// bound inclusive. One difference, taken wide and left wide through `fabs`,
// against the third argument: the mask is 0x41 with `jp`, so greater and
// unordered both answer no, which is what `<=` does with a NaN in C as well.
int WithinMarginOfDifference(float left, float right, float margin) {
    const long double gap = static_cast<long double>(left) - right;
    return __builtin_fabsl(gap) <= margin ? 1 : 0;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x004e1020, nfs::math::FloorToInt);
NFS_DIAGNOSTIC_CODE(0x004e1020, nfs::math::FloorToInt);

NFS_BIND_CODE(0x00401d10, nfs::math::AbsoluteValue);
NFS_DIAGNOSTIC_CODE(0x00401d10, nfs::math::AbsoluteValue);
NFS_BIND_CODE(0x004692f0, nfs::math::AbsoluteValue);
NFS_DIAGNOSTIC_CODE(0x004692f0, nfs::math::AbsoluteValue);
NFS_BIND_CODE(0x00402040, nfs::math::LargerInt);
NFS_DIAGNOSTIC_CODE(0x00402040, nfs::math::LargerInt);
NFS_BIND_CODE(0x0040e0e0, nfs::math::LargerInt);
NFS_DIAGNOSTIC_CODE(0x0040e0e0, nfs::math::LargerInt);  // близнец, make twins
NFS_BIND_CODE(0x00402050, nfs::math::SmallerInt);
NFS_DIAGNOSTIC_CODE(0x00402050, nfs::math::SmallerInt);
NFS_BIND_CODE(0x0040e0f0, nfs::math::SmallerInt);
NFS_DIAGNOSTIC_CODE(0x0040e0f0, nfs::math::SmallerInt);  // близнец, make twins
NFS_BIND_CODE(0x004012b0, nfs::math::AbsoluteValue);
NFS_DIAGNOSTIC_CODE(0x004012b0, nfs::math::AbsoluteValue);
NFS_BIND_CODE(0x004020d0, nfs::math::WithinMarginOfDifference);
NFS_DIAGNOSTIC_CODE(0x004020d0, nfs::math::WithinMarginOfDifference);
NFS_BIND_CODE(0x00762be0, nfs::math::LargerThrough);
NFS_DIAGNOSTIC_CODE(0x00762be0, nfs::math::LargerThrough);
NFS_BIND_CODE(0x00762bc0, nfs::math::SmallerThrough);
NFS_DIAGNOSTIC_CODE(0x00762bc0, nfs::math::SmallerThrough);
NFS_BIND_CODE(0x00762750, nfs::math::LargerOfFields<0x4u, 0x14u>);
NFS_DIAGNOSTIC_CODE(0x00762750, nfs::math::LargerOfFields<0x4u, 0x14u>);
NFS_BIND_CODE(0x00762770, nfs::math::SmallerOfFields<0x4u, 0x14u>);
NFS_DIAGNOSTIC_CODE(0x00762770, nfs::math::SmallerOfFields<0x4u, 0x14u>);
NFS_BIND_CODE(0x00762950, nfs::math::AbsoluteDifferenceOfFields<0x4u, 0x14u>);
NFS_DIAGNOSTIC_CODE(0x00762950, nfs::math::AbsoluteDifferenceOfFields<0x4u, 0x14u>);

NFS_BIND_CODE(0x006a05a0, nfs::math::FieldGreaterByte<0x3cu, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x006a05a0, nfs::math::FieldGreaterByte<0x3cu, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x006a1270, nfs::math::FieldGreaterByte<0x24u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x006a1270, nfs::math::FieldGreaterByte<0x24u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x006a2cb0, nfs::math::FieldGreaterByte<0x1cu, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x006a2cb0, nfs::math::FieldGreaterByte<0x1cu, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x00668fb0, nfs::math::FieldGreaterWord<0x00u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x00668fb0, nfs::math::FieldGreaterWord<0x00u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x00468190, nfs::math::FieldLessWord<0x78u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x00468190, nfs::math::FieldLessWord<0x78u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_BIND_CODE(0x0068dd70, nfs::math::FieldLessWord<0x110u, NFS_COPY_LOCATION(sharedUnitAndBaseInterface)>);
NFS_DIAGNOSTIC_CODE(0x0068dd70, nfs::math::FieldLessWord<0x110u, NFS_COPY_LOCATION(sharedUnitAndBaseInterface)>);
NFS_BIND_CODE(0x0073dbc0, nfs::math::FieldDiffersWord<0x4u, NFS_COPY_LOCATION(sharedFloatZero)>);
NFS_DIAGNOSTIC_CODE(0x0073dbc0, nfs::math::FieldDiffersWord<0x4u, NFS_COPY_LOCATION(sharedFloatZero)>);


NFS_BIND_CODE(0x006ea290, nfs::math::FieldAtLeastField<0xcu, 0x10u>);
NFS_DIAGNOSTIC_CODE(0x006ea290, nfs::math::FieldAtLeastField<0xcu, 0x10u>);

NFS_BIND_CODE(0x00469ea0, nfs::math::ClampFieldUpward<0x2b8u, NFS_COPY_LOCATION(sharedUnitAndBaseInterface), 0xbf800000u>);
NFS_DIAGNOSTIC_CODE(0x00469ea0, nfs::math::ClampFieldUpward<0x2b8u, NFS_COPY_LOCATION(sharedUnitAndBaseInterface), 0xbf800000u>);
NFS_BIND_CODE(0x00469fa0, nfs::math::ClampFieldUpward<0x2b4u, NFS_COPY_LOCATION(earlySharedFloatTwo), 0xbf800000u>);
NFS_DIAGNOSTIC_CODE(0x00469fa0, nfs::math::ClampFieldUpward<0x2b4u, NFS_COPY_LOCATION(earlySharedFloatTwo), 0xbf800000u>);

NFS_BIND_CODE(0x006e8ad0, nfs::math::StoreFieldIfPositive<0x20u>);
NFS_DIAGNOSTIC_CODE(0x006e8ad0, nfs::math::StoreFieldIfPositive<0x20u>);
NFS_BIND_CODE(0x00481200, nfs::math::StoreGlobalIfPositive<NFS_COPY_LOCATION(cameraDriveBlendTime), 0x70u>);
NFS_DIAGNOSTIC_CODE(0x00481200, nfs::math::StoreGlobalIfPositive<NFS_COPY_LOCATION(cameraDriveBlendTime), 0x70u>);

NFS_BIND_CODE(0x0068dca0, nfs::math::AddToFieldUnlessFlagged<0x134u, 0xe0u>);
NFS_DIAGNOSTIC_CODE(0x0068dca0, nfs::math::AddToFieldUnlessFlagged<0x134u, 0xe0u>);
NFS_BIND_CODE(0x0068dcc0, nfs::math::AddToFieldUnlessFlagged<0x134u, 0xe4u>);
NFS_DIAGNOSTIC_CODE(0x0068dcc0, nfs::math::AddToFieldUnlessFlagged<0x134u, 0xe4u>);
NFS_BIND_CODE(0x0068fdf0, nfs::math::AddToFieldUnlessFlagged<0x10cu, 0xe0u>);
NFS_DIAGNOSTIC_CODE(0x0068fdf0, nfs::math::AddToFieldUnlessFlagged<0x10cu, 0xe0u>);

NFS_BIND_CODE(0x00469e80, nfs::math::StoreScaledField<0x2b8u, NFS_COPY_LOCATION(legacyFourThreeAspectRatio)>);
NFS_DIAGNOSTIC_CODE(0x00469e80, nfs::math::StoreScaledField<0x2b8u, NFS_COPY_LOCATION(legacyFourThreeAspectRatio)>);

NFS_BIND_CODE(0x0041b700, nfs::math::StoreDifferenceAndSum<0x8u, 0x20u>);
NFS_DIAGNOSTIC_CODE(0x0041b700, nfs::math::StoreDifferenceAndSum<0x8u, 0x20u>);
NFS_BIND_CODE(0x006a56e0, nfs::math::StoreDifferenceAndSum<0x8u, 0x20u>);
NFS_DIAGNOSTIC_CODE(0x006a56e0, nfs::math::StoreDifferenceAndSum<0x8u, 0x20u>);
NFS_BIND_CODE(0x00653ef0, nfs::math::MakeLineThroughPoints);
NFS_DIAGNOSTIC_CODE(0x00653ef0, nfs::math::MakeLineThroughPoints);
NFS_BIND_CODE(0x00573e70, nfs::math::AccumulateThreeFields<0x100u, 0xe0u, 0xd8u, 0xf8u>);
NFS_DIAGNOSTIC_CODE(0x00573e70, nfs::math::AccumulateThreeFields<0x100u, 0xe0u, 0xd8u, 0xf8u>);
NFS_BIND_CODE(0x0068fce0, nfs::math::ScaleFieldByArgument<0xf8u, 0x8cu, 0xf0u, NFS_COPY_LOCATION(sharedTurnsPerDegree)>);
NFS_DIAGNOSTIC_CODE(0x0068fce0, nfs::math::ScaleFieldByArgument<0xf8u, 0x8cu, 0xf0u, NFS_COPY_LOCATION(sharedTurnsPerDegree)>);
NFS_BIND_CODE(0x006e8a90, nfs::math::ReciprocalOfFieldOrZero<0x1cu>);
NFS_DIAGNOSTIC_CODE(0x006e8a90, nfs::math::ReciprocalOfFieldOrZero<0x1cu>);

NFS_BIND_CODE(0x006ae430, nfs::math::FieldWhileIndexInRange<0xa0u, 2u>);
NFS_DIAGNOSTIC_CODE(0x006ae430, nfs::math::FieldWhileIndexInRange<0xa0u, 2u>);
NFS_BIND_CODE(0x006a96d0, nfs::math::ScaledElementWhileIndexInRange<0xd4u, 2u, NFS_COPY_LOCATION(sharedTurnsPerRadian)>);
NFS_DIAGNOSTIC_CODE(0x006a96d0, nfs::math::ScaledElementWhileIndexInRange<0xd4u, 2u, NFS_COPY_LOCATION(sharedTurnsPerRadian)>);
NFS_BIND_CODE(0x006ac3e0, nfs::math::ScaledElementWhileIndexInRange<0xbcu, 2u, NFS_COPY_LOCATION(sharedTurnsPerRadian)>);
NFS_DIAGNOSTIC_CODE(0x006ac3e0, nfs::math::ScaledElementWhileIndexInRange<0xbcu, 2u, NFS_COPY_LOCATION(sharedTurnsPerRadian)>);
NFS_BIND_CODE(0x005dc180, nfs::math::FieldWhileSelectorIs<0x1964u, 2u, 0x449cu>);
NFS_DIAGNOSTIC_CODE(0x005dc180, nfs::math::FieldWhileSelectorIs<0x1964u, 2u, 0x449cu>);
NFS_BIND_CODE(0x006275f0, nfs::math::ProductWhileSet<0xcu, 0x14u, 0x10u>);
NFS_DIAGNOSTIC_CODE(0x006275f0, nfs::math::ProductWhileSet<0xcu, 0x14u, 0x10u>);
NFS_BIND_CODE(0x00627640, nfs::math::ProductWhileSet<0xcu, 0x2cu, 0x10u>);
NFS_DIAGNOSTIC_CODE(0x00627640, nfs::math::ProductWhileSet<0xcu, 0x2cu, 0x10u>);
NFS_BIND_CODE(0x00650e60, nfs::math::ProductOfThreeFields<0x18u, 0x14u, 0x10u, NFS_COPY_LOCATION(earlySharedFloatEight)>);
NFS_DIAGNOSTIC_CODE(0x00650e60, nfs::math::ProductOfThreeFields<0x18u, 0x14u, 0x10u, NFS_COPY_LOCATION(earlySharedFloatEight)>);
NFS_BIND_CODE(0x00651160, nfs::math::StoreScaledPosition<0x0u, 0x24u, 0xcu, NFS_COPY_LOCATION(data_008F816C)>);
NFS_DIAGNOSTIC_CODE(0x00651160, nfs::math::StoreScaledPosition<0x0u, 0x24u, 0xcu, NFS_COPY_LOCATION(data_008F816C)>);

NFS_BIND_CODE(0x0078e700, nfs::math::UnsignedCounterScaled<0x28u, NFS_COPY_LOCATION(earlySharedFloat0p001)>);
NFS_DIAGNOSTIC_CODE(0x0078e700, nfs::math::UnsignedCounterScaled<0x28u, NFS_COPY_LOCATION(earlySharedFloat0p001)>);
NFS_BIND_CODE(0x0078e770, nfs::math::UnsignedCounterScaled<0x20u, NFS_COPY_LOCATION(earlySharedFloat0p001)>);
NFS_DIAGNOSTIC_CODE(0x0078e770, nfs::math::UnsignedCounterScaled<0x20u, NFS_COPY_LOCATION(earlySharedFloat0p001)>);
NFS_BIND_CODE(0x0046e290, nfs::math::KeepEdx_ScaledGlobalCounterByFlag_46e290);
NFS_DIAGNOSTIC_CODE(0x0046e290, nfs::math::KeepEdx_ScaledGlobalCounterByFlag_46e290);
NFS_BIND_CODE(0x00735160, nfs::math::CounterAndWord<0x1260u, 0x1258u, NFS_COPY_LOCATION(sharedQuarterMillisecond)>);
NFS_DIAGNOSTIC_CODE(0x00735160, nfs::math::CounterAndWord<0x1260u, 0x1258u, NFS_COPY_LOCATION(sharedQuarterMillisecond)>);
NFS_BIND_CODE(0x004998a0, nfs::math::ReadIntegerFieldAsFloat<0xcu, 0xcu>);
NFS_DIAGNOSTIC_CODE(0x004998a0, nfs::math::ReadIntegerFieldAsFloat<0xcu, 0xcu>);
NFS_BIND_CODE(0x00653fc0, nfs::math::StoreReciprocalGlobal<NFS_COPY_LOCATION(legacyFrameLimiterInterval)>);
NFS_DIAGNOSTIC_CODE(0x00653fc0, nfs::math::StoreReciprocalGlobal<NFS_COPY_LOCATION(legacyFrameLimiterInterval)>);
NFS_BIND_CODE(0x0064cfa0, nfs::math::TakeNegatedGlobal<NFS_COPY_LOCATION(bss_00925F38)>);
NFS_DIAGNOSTIC_CODE(0x0064cfa0, nfs::math::TakeNegatedGlobal<NFS_COPY_LOCATION(bss_00925F38)>);

NFS_BIND_CODE(0x00494f80, nfs::math::ExpandByte);
NFS_DIAGNOSTIC_CODE(0x00494f80, nfs::math::ExpandByte);
NFS_BIND_CODE(0x00494f60, nfs::math::ExpandShort);
NFS_DIAGNOSTIC_CODE(0x00494f60, nfs::math::ExpandShort);
NFS_BIND_CODE(0x00765710, nfs::math::ExpandShortField<0x4u, NFS_COPY_LOCATION(roadSegmentLengthScale)>);
NFS_DIAGNOSTIC_CODE(0x00765710, nfs::math::ExpandShortField<0x4u, NFS_COPY_LOCATION(roadSegmentLengthScale)>);

NFS_BIND_CODE(0x006e8f30, nfs::math::LerpTowards);
NFS_DIAGNOSTIC_CODE(0x006e8f30, nfs::math::LerpTowards);
NFS_BIND_CODE(0x00768ec0, nfs::math::LerpThroughPointers);
NFS_DIAGNOSTIC_CODE(0x00768ec0, nfs::math::LerpThroughPointers);
NFS_BIND_CODE(0x005aeb40, nfs::math::LerpWithBias);
NFS_DIAGNOSTIC_CODE(0x005aeb40, nfs::math::LerpWithBias);
NFS_BIND_CODE(0x00762360, nfs::math::CubicHorner);
NFS_DIAGNOSTIC_CODE(0x00762360, nfs::math::CubicHorner);
NFS_BIND_CODE(0x005ccfd0, nfs::math::Length2Bits);
NFS_DIAGNOSTIC_CODE(0x005ccfd0, nfs::math::Length2Bits);

NFS_BIND_CODE(0x00486230, nfs::math::StoreScaledInOwnTable);
NFS_DIAGNOSTIC_CODE(0x00486230, nfs::math::StoreScaledInOwnTable);
NFS_BIND_CODE(0x00486430, nfs::math::StoreScaledInPointedTable<0x34u>);
NFS_DIAGNOSTIC_CODE(0x00486430, nfs::math::StoreScaledInPointedTable<0x34u>);
NFS_BIND_CODE(0x00486450, nfs::math::StoreScaledInSelectedTable<0x34u>);
NFS_DIAGNOSTIC_CODE(0x00486450, nfs::math::StoreScaledInSelectedTable<0x34u>);
NFS_BIND_CODE(0x00821801, nfs::math::StoreIndexedAndFlag<0x68u, 0x80u>);
NFS_DIAGNOSTIC_CODE(0x00821801, nfs::math::StoreIndexedAndFlag<0x68u, 0x80u>);

NFS_BIND_CODE(0x0066bc40, nfs::math::ReduceByFraction<0x8u, 0x10u, 0x14u, NFS_COPY_LOCATION(sharedFloatQuarter)>);
NFS_DIAGNOSTIC_CODE(0x0066bc40, nfs::math::ReduceByFraction<0x8u, 0x10u, 0x14u, NFS_COPY_LOCATION(sharedFloatQuarter)>);
NFS_BIND_CODE(0x0066bae0, nfs::math::ScaleByIndirectField<0x8u, 0x68u, NFS_COPY_LOCATION(sharedFloat2000)>);
NFS_DIAGNOSTIC_CODE(0x0066bae0, nfs::math::ScaleByIndirectField<0x8u, 0x68u, NFS_COPY_LOCATION(sharedFloat2000)>);
NFS_BIND_CODE(0x00689cd0, nfs::math::ProductWithConstants<NFS_COPY_LOCATION(sharedNewtonMetresToFootPounds), NFS_COPY_LOCATION(sharedFloat0p00019040366)>);
NFS_DIAGNOSTIC_CODE(0x00689cd0, nfs::math::ProductWithConstants<NFS_COPY_LOCATION(sharedNewtonMetresToFootPounds), NFS_COPY_LOCATION(sharedFloat0p00019040366)>);
NFS_BIND_CODE(0x0068d320, nfs::math::HalfIndexedElement<0x2cu, 0x18u, NFS_COPY_LOCATION(sharedInchesToMetres)>);
NFS_DIAGNOSTIC_CODE(0x0068d320, nfs::math::HalfIndexedElement<0x2cu, 0x18u, NFS_COPY_LOCATION(sharedInchesToMetres)>);
NFS_BIND_CODE(0x00657c20, nfs::math::CountTimesRate<NFS_COPY_LOCATION(videoTimingMode), NFS_COPY_LOCATION(sharedFloatOneSixtieth), NFS_COPY_LOCATION(sharedFloat0p02)>);
NFS_DIAGNOSTIC_CODE(0x00657c20, nfs::math::CountTimesRate<NFS_COPY_LOCATION(videoTimingMode), NFS_COPY_LOCATION(sharedFloatOneSixtieth), NFS_COPY_LOCATION(sharedFloat0p02)>);

NFS_BIND_CODE(0x004e0ff0, nfs::math::CeilingToInt);
NFS_DIAGNOSTIC_CODE(0x004e0ff0, nfs::math::CeilingToInt);

NFS_BIND_CODE(0x004b7ac0, nfs::math::ClampToMargins);
NFS_DIAGNOSTIC_CODE(0x004b7ac0, nfs::math::ClampToMargins);
NFS_BIND_CODE(0x004b7b00, nfs::math::ClampToMargin);
NFS_DIAGNOSTIC_CODE(0x004b7b00, nfs::math::ClampToMargin);
NFS_BIND_CODE(0x00402060, nfs::math::LargerThenCapped);
NFS_DIAGNOSTIC_CODE(0x00402060, nfs::math::LargerThenCapped);
NFS_BIND_CODE(0x004693c0, nfs::math::LargerThenCapped);
NFS_DIAGNOSTIC_CODE(0x004693c0, nfs::math::LargerThenCapped);
NFS_BIND_CODE(0x007630c0, nfs::math::LargestOfFourFields<0x3cu, 0x2cu, 0x14u, 0xcu>);
NFS_DIAGNOSTIC_CODE(0x007630c0, nfs::math::LargestOfFourFields<0x3cu, 0x2cu, 0x14u, 0xcu>);
NFS_BIND_CODE(0x007624f0, nfs::math::SmallestOfThreeFields<0x4u, 0x14u, 0x24u>);
NFS_DIAGNOSTIC_CODE(0x007624f0, nfs::math::SmallestOfThreeFields<0x4u, 0x14u, 0x24u>);

NFS_BIND_CODE(0x005b10f0, nfs::math::WithinMargin);
NFS_DIAGNOSTIC_CODE(0x005b10f0, nfs::math::WithinMargin);
NFS_BIND_CODE(0x0056fc80, nfs::math::WithinFixedMargin<NFS_COPY_LOCATION(rdata_0089F704)>);
NFS_DIAGNOSTIC_CODE(0x0056fc80, nfs::math::WithinFixedMargin<NFS_COPY_LOCATION(rdata_0089F704)>);
NFS_BIND_CODE(0x0078e790, nfs::math::StrictlyWithinMargin);
NFS_DIAGNOSTIC_CODE(0x0078e790, nfs::math::StrictlyWithinMargin);
NFS_BIND_CODE(0x00626ff0, nfs::math::BetweenPointedBounds<0xcu, 0x8u>);
NFS_DIAGNOSTIC_CODE(0x00626ff0, nfs::math::BetweenPointedBounds<0xcu, 0x8u>);
NFS_BIND_CODE(0x00627020, nfs::math::BelowPointedBounds<0xcu, 0x8u>);
NFS_DIAGNOSTIC_CODE(0x00627020, nfs::math::BelowPointedBounds<0xcu, 0x8u>);
NFS_BIND_CODE(0x00627090, nfs::math::BracketsPointedValue<0xcu>);
NFS_DIAGNOSTIC_CODE(0x00627090, nfs::math::BracketsPointedValue<0xcu>);
NFS_BIND_CODE(0x0064bd10, nfs::math::OutsideTableRange<0x0u, 0x4u, 0x8u>);
NFS_DIAGNOSTIC_CODE(0x0064bd10, nfs::math::OutsideTableRange<0x0u, 0x4u, 0x8u>);
NFS_BIND_CODE(0x0064bd40, nfs::math::SegmentSlope<0x0u, 0x4u, 0x8u>);
NFS_DIAGNOSTIC_CODE(0x0064bd40, nfs::math::SegmentSlope<0x0u, 0x4u, 0x8u>);
NFS_BIND_CODE(0x00620030, nfs::math::GapExceeds<0x18u, 0x14u, NFS_COPY_LOCATION(sharedFloatGapThreshold)>);
NFS_DIAGNOSTIC_CODE(0x00620030, nfs::math::GapExceeds<0x18u, 0x14u, NFS_COPY_LOCATION(sharedFloatGapThreshold)>);

NFS_BIND_CODE(0x0068c2a0, nfs::math::CountDownField<0xdcu, 0xe8u>);
NFS_DIAGNOSTIC_CODE(0x0068c2a0, nfs::math::CountDownField<0xdcu, 0xe8u>);
NFS_BIND_CODE(0x00668fe0, nfs::math::CountDownAndClear<0x0u, 0x4u>);
NFS_DIAGNOSTIC_CODE(0x00668fe0, nfs::math::CountDownAndClear<0x0u, 0x4u>);
NFS_BIND_CODE(0x00627250, nfs::math::ClearIfBetween);
NFS_DIAGNOSTIC_CODE(0x00627250, nfs::math::ClearIfBetween);
NFS_BIND_CODE(0x004ad460, nfs::math::StoreDiffersFromZero<0x68u>);
NFS_DIAGNOSTIC_CODE(0x004ad460, nfs::math::StoreDiffersFromZero<0x68u>);
NFS_BIND_CODE(0x0073dd40, nfs::math::StoreChangedWithStamp<0xcu, 0x4u, NFS_COPY_LOCATION(data_008F8308)>);
NFS_DIAGNOSTIC_CODE(0x0073dd40, nfs::math::StoreChangedWithStamp<0xcu, 0x4u, NFS_COPY_LOCATION(data_008F8308)>);
NFS_BIND_CODE(0x0073dfb0, nfs::math::StoreChangedWithStampIndirect<0x1d0u, 0xcu, 0x4u, NFS_COPY_LOCATION(data_008F8308)>);
NFS_DIAGNOSTIC_CODE(0x0073dfb0, nfs::math::StoreChangedWithStampIndirect<0x1d0u, 0xcu, 0x4u, NFS_COPY_LOCATION(data_008F8308)>);
NFS_BIND_CODE(0x005dc790, nfs::math::FillCountedSlot<0x74u, 0x78u, 0xb8u, 0x10u>);
NFS_DIAGNOSTIC_CODE(0x005dc790, nfs::math::FillCountedSlot<0x74u, 0x78u, 0xb8u, 0x10u>);
NFS_BIND_CODE(0x005dc720, nfs::math::TableElementCorrected<0x443cu, 0x448cu, 0x4488u>);
NFS_DIAGNOSTIC_CODE(0x005dc720, nfs::math::TableElementCorrected<0x443cu, 0x448cu, 0x4488u>);

NFS_BIND_CODE(0x0056e7c0, nfs::math::RatioOfCounters<0xa04u, 0xa08u>);
NFS_DIAGNOSTIC_CODE(0x0056e7c0, nfs::math::RatioOfCounters<0xa04u, 0xa08u>);
NFS_BIND_CODE(0x006e8d30, nfs::math::ReciprocalThroughGlobal<NFS_COPY_LOCATION(bss_009885E0), 0x1cu>);
NFS_DIAGNOSTIC_CODE(0x006e8d30, nfs::math::ReciprocalThroughGlobal<NFS_COPY_LOCATION(bss_009885E0), 0x1cu>);
NFS_BIND_CODE(0x0068a540, nfs::math::ReciprocalOfFieldOrZero<0xd0u>);
NFS_DIAGNOSTIC_CODE(0x0068a540, nfs::math::ReciprocalOfFieldOrZero<0xd0u>);
NFS_BIND_CODE(0x006ab0d0, nfs::math::ZeroWhenFieldPositive<0xb0u, 0xccu>);
NFS_DIAGNOSTIC_CODE(0x006ab0d0, nfs::math::ZeroWhenFieldPositive<0xb0u, 0xccu>);
NFS_BIND_CODE(0x006ad320, nfs::math::ZeroWhenFieldPositive<0xa8u, 0xccu>);
NFS_DIAGNOSTIC_CODE(0x006ad320, nfs::math::ZeroWhenFieldPositive<0xa8u, 0xccu>);
NFS_BIND_CODE(0x0046eb70, nfs::math::ScaledFieldWhenFlagged<0x89u, 0x8cu, NFS_COPY_LOCATION(sharedFloatQuarter), NFS_COPY_LOCATION(cameraCurveHalfRecord)>);
NFS_DIAGNOSTIC_CODE(0x0046eb70, nfs::math::ScaledFieldWhenFlagged<0x89u, 0x8cu, NFS_COPY_LOCATION(sharedFloatQuarter), NFS_COPY_LOCATION(cameraCurveHalfRecord)>);
NFS_BIND_CODE(0x0046ebb0, nfs::math::ConstantWhenFieldNegative<0x38u, NFS_COPY_LOCATION(rdata_00894820)>);
NFS_DIAGNOSTIC_CODE(0x0046ebb0, nfs::math::ConstantWhenFieldNegative<0x38u, NFS_COPY_LOCATION(rdata_00894820)>);
NFS_BIND_CODE(0x00627610, nfs::math::ProductOrFallback<0xcu, 0xcu, 0x10u, NFS_COPY_LOCATION(sequencerNoStepDuration)>);
NFS_DIAGNOSTIC_CODE(0x00627610, nfs::math::ProductOrFallback<0xcu, 0xcu, 0x10u, NFS_COPY_LOCATION(sequencerNoStepDuration)>);
NFS_BIND_CODE(0x006a0430, nfs::math::BothFieldsPositive<0xd0u, 0x10u, 0x4u>);
NFS_DIAGNOSTIC_CODE(0x006a0430, nfs::math::BothFieldsPositive<0xd0u, 0x10u, 0x4u>);
NFS_BIND_CODE(0x005de480, nfs::math::FieldExhausted<0x9u, 0x1u, 0xcu, NFS_COPY_LOCATION(earlySharedFloatNegativeOne)>);
NFS_DIAGNOSTIC_CODE(0x005de480, nfs::math::FieldExhausted<0x9u, 0x1u, 0xcu, NFS_COPY_LOCATION(earlySharedFloatNegativeOne)>);
NFS_BIND_CODE(0x00653f30, nfs::math::InverseOfLine<0x0u, 0x4u, NFS_COPY_LOCATION(earlySharedFloat0p001)>);
NFS_DIAGNOSTIC_CODE(0x00653f30, nfs::math::InverseOfLine<0x0u, 0x4u, NFS_COPY_LOCATION(earlySharedFloat0p001)>);

NFS_BIND_CODE(0x00572300, nfs::math::SignedByFlags<0x1u, 0x2u, NFS_COPY_LOCATION(sharedFloatNegativeHalf)>);
NFS_DIAGNOSTIC_CODE(0x00572300, nfs::math::SignedByFlags<0x1u, 0x2u, NFS_COPY_LOCATION(sharedFloatNegativeHalf)>);
NFS_BIND_CODE(0x00572330, nfs::math::SignedByFlags<0x4u, 0x8u, NFS_COPY_LOCATION(sharedFloatNegativeHalf)>);
NFS_DIAGNOSTIC_CODE(0x00572330, nfs::math::SignedByFlags<0x4u, 0x8u, NFS_COPY_LOCATION(sharedFloatNegativeHalf)>);

NFS_BIND_CODE(0x00764e60, nfs::math::SumOfTwoShorts<0x10u, 0xeu, NFS_COPY_LOCATION(sharedWritableQuarter)>);
NFS_DIAGNOSTIC_CODE(0x00764e60, nfs::math::SumOfTwoShorts<0x10u, 0xeu, NFS_COPY_LOCATION(sharedWritableQuarter)>);
NFS_BIND_CODE(0x004b3510, nfs::math::BlendIntoField<0x128u, 0x124u, NFS_COPY_LOCATION(sharedFloat0p95), NFS_COPY_LOCATION(earlySharedFloat0p05)>);
NFS_DIAGNOSTIC_CODE(0x004b3510, nfs::math::BlendIntoField<0x128u, 0x124u, NFS_COPY_LOCATION(sharedFloat0p95), NFS_COPY_LOCATION(earlySharedFloat0p05)>);
NFS_BIND_CODE(0x00568ec0, nfs::math::NegatedBiasedLerp<NFS_COPY_LOCATION(sharedFloatNegative20), NFS_COPY_LOCATION(sharedFloat0p025)>);
NFS_DIAGNOSTIC_CODE(0x00568ec0, nfs::math::NegatedBiasedLerp<NFS_COPY_LOCATION(sharedFloatNegative20), NFS_COPY_LOCATION(sharedFloat0p025)>);
NFS_BIND_CODE(0x0066bee0, nfs::math::CombineTableEntries<0x8u, 0x28u, 0x40u, 0x30u, NFS_COPY_LOCATION(earlySharedFloat0p01), NFS_COPY_LOCATION(sharedNumeric0p002), NFS_COPY_LOCATION(sharedInchesToMetres)>);
NFS_DIAGNOSTIC_CODE(0x0066bee0, nfs::math::CombineTableEntries<0x8u, 0x28u, 0x40u, 0x30u, NFS_COPY_LOCATION(earlySharedFloat0p01), NFS_COPY_LOCATION(sharedNumeric0p002), NFS_COPY_LOCATION(sharedInchesToMetres)>);
NFS_BIND_CODE(0x0066bc10, nfs::math::BlendedRatio<0x8u, 0x4u, 0x14u, NFS_COPY_LOCATION(sharedFloatQuarter)>);
NFS_DIAGNOSTIC_CODE(0x0066bc10, nfs::math::BlendedRatio<0x8u, 0x4u, 0x14u, NFS_COPY_LOCATION(sharedFloatQuarter)>);
NFS_BIND_CODE(0x006a12d0, nfs::math::SetFromRangeOfPointed<0xe0u, 0xe4u, 0x80u, 0x58u, 0x5cu, 0xe8u>);
NFS_DIAGNOSTIC_CODE(0x006a12d0, nfs::math::SetFromRangeOfPointed<0xe0u, 0xe4u, 0x80u, 0x58u, 0x5cu, 0xe8u>);
NFS_BIND_CODE(0x005ccff0, nfs::math::Length3Bits);
NFS_DIAGNOSTIC_CODE(0x005ccff0, nfs::math::Length3Bits);

#endif
