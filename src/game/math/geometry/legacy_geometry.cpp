#include "game/math/native_exponent.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/native_transcendentals.h"
#include "game/math/legacy/helipoly.h"
#include "game/camera/legacy/tcubic1d.h"
#include "core/field.h"
#include <cmath>
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/trigonometric_series_coefficients.h"

namespace nfs::math {
namespace {
template<class Real>
struct GeometryAlgorithms {
using Calculation = Real;

template <class T> static T& At(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(object) + offset);
}
template <class T> static const T& At(const void* object, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const char*>(object) + offset);
}
template <class T> static Calculation Wide(T value) { return static_cast<Calculation>(value); }
#if defined(__x86_64__)
static Calculation NativeOperand(float value) { return value; }
#else
// Keep float-typed expressions and the existing i686 excess-precision rules.
static float NativeOperand(float value) { return value; }
#endif
static float Narrow(Calculation value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}
static Calculation Absolute(Calculation value) {
#if defined(__x86_64__)
    return __builtin_fabs(value);
#else
    return __builtin_fabsl(value);
#endif
}
static Calculation SquareRoot(Calculation value) { return ::nfs::SquareRoot(value); }
static Calculation ArcTangent(Calculation y, Calculation x) { return ::nfs::ArcTangent(y, x); }

static float ReadBack(const void* self, unsigned offset) {
    return *reinterpret_cast<const volatile float*>(static_cast<const char*>(self) + offset);
}
// PC24 keeps the x87 exponent range. Rescale only finite extreme inputs so
// ordinary game vectors retain the original ordered arithmetic path.
static bool NormalizeExtreme(float* result, const float* source, unsigned count,
                             float scale = 1.0f) {
    if constexpr (sizeof(Real) != sizeof(float)) return false;
    if (!std::isfinite(scale) || scale == 0 || std::fabs(scale) < 0x1p-30f ||
        std::fabs(scale) > 0x1p30f) return false;
    float maximum = 0;
    for (unsigned index = 0; index < count; ++index) {
        if (!std::isfinite(source[index])) return false;
        const float magnitude = std::fabs(source[index]);
        if (magnitude > maximum) maximum = magnitude;
    }
    if (maximum == 0 || (maximum >= 0x1p-60f && maximum <= 0x1p60f)) return false;
    int exponent;
    ::nfs::math::NativeFrexp(maximum, &exponent);
    float sum = 0;
    for (unsigned index = 0; index < count; ++index) {
        const float value = ::nfs::math::NativeLdexp(source[index], -exponent);
        sum += value * value;
    }
    const float scaledLength = static_cast<float>(::nfs::SquareRoot(sum));
    const float length = static_cast<float>(::nfs::math::NativeLdexp(static_cast<double>(scaledLength), exponent)) / scale;
    if (length == 0) return false;
    const float inverse = 1.0f / length;
    // Keep the original binary32 length and reciprocal boundaries, including
    // an overflowing reciprocal for subnormal inputs, then publish in order.
    for (unsigned index = 0; index < (count == 4 ? 3 : count); ++index) {
        result[index] = inverse * source[index];
    }
    return true;
}

static Calculation Sine(Calculation value) { return ::nfs::Sine(value); }
static Calculation Cosine(Calculation value) { return ::nfs::Cosine(value); }
static Calculation Product(float first, float second) { return Wide(first) * second; }
static Calculation FromUnsignedInt(int value) {
    Calculation result = value;
    if (value < 0) result += Calculation{4294967296.0};
    return result;
}
static void MakeTurn(float* matrix, float turns, unsigned cosineFirst,
                     unsigned cosineSecond, unsigned positiveSine,
                     unsigned negativeSine, unsigned firstOne,
                     unsigned secondOne) {
    const Calculation wide =
        static_cast<Calculation>(turns) * (6.2831855f);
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

static const float* Unalias(const float* source, const float* destination,
                            unsigned* scratch) {
    if (source != destination) {
        return source;
    }
    const unsigned* const words = reinterpret_cast<const unsigned*>(source);
    for (int index = 0; index < 9; ++index) {
        scratch[index] = words[index];
    }
    return reinterpret_cast<const float*>(scratch);
}

static bool CrossesRow(float previousAcross, float currentAcross, float across) {
    if (currentAcross <= across) {
        if (across < previousAcross) { return true; }
    }
    if (previousAcross <= across) {
        if (across < currentAcross) { return true; }
    }
    return false;
}

static ::nfs::math::Calculation CrossingLead(float previousLead, float previousAcross,
                                float currentLead, float currentAcross,
                                float across) {
#if defined(__x86_64__)
    // 4601B0 keeps the crossing expression wide until its comparison. In
    // PC24 even a finite product above FLT_MAX must survive an infinite
    // denominator; narrowing it first turns the crossing into inf/inf.
    using Value = ::nfs::math::Calculation;
    auto round = [](Value value) { return ::nfs::math::RoundCalculation<Real>(value); };
    const Value acrossDelta = round(Value(across) - currentAcross);
    const Value leadDelta = round(Value(previousLead) - currentLead);
    const Value along = round(acrossDelta * leadDelta);
    const Value denominator = round(Value(previousAcross) - currentAcross);
    return round(round(along / denominator) + currentLead);
#else
    const Calculation along =
        (across - Wide(currentAcross)) * (previousLead - Wide(currentLead));
    return along / (previousAcross - Wide(currentAcross)) + currentLead;
#endif
}

static bool WalkRing(const void* point, int count, const void* ring,
                     unsigned stride) {
    const float lead = At<float>(point, 0x00);
    const float across = At<float>(point, 0x04);

    bool inside = false;
    unsigned previous = static_cast<unsigned>(count - 1);

    for (int index = 0; index < count; ++index) {
        const unsigned current = static_cast<unsigned>(index);

        const float previousLead = At<float>(ring, previous * stride);
        const float previousAcross = At<float>(ring, previous * stride + 4);
        const float currentLead = At<float>(ring, current * stride);
        const float currentAcross = At<float>(ring, current * stride + 4);

        if (CrossesRow(previousAcross, currentAcross, across)) {
            const auto crossing =
                CrossingLead(previousLead, previousAcross, currentLead,
                             currentAcross, across);
            if (crossing > lead) { inside = !inside; }
        }

        previous = current;
    }

    return inside;
}

static Calculation Lean(const float* axis, const void* row) {
    return (Product(axis[1], At<float>(row, 0x04)) +
            Product(axis[2], At<float>(row, 0x08))) +
           Product(axis[0], At<float>(row, 0x00));
}

static float EdgeCross(const void* point, const void* from, const void* to) {
    const Calculation along =
        (At<float>(to, 0x04) - Wide(At<float>(from, 0x04))) *
        (At<float>(point, 0x00) - Wide(At<float>(from, 0x00)));
    const Calculation across =
        (At<float>(point, 0x04) - Wide(At<float>(from, 0x04))) *
        (At<float>(to, 0x00) - Wide(At<float>(from, 0x00)));
    return Narrow(along - across);
}

static void ClampBetween(float* value, const float* low, const float* high) {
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

static Calculation Term(const void* left, unsigned leftOffset,
                        const void* right, unsigned rightOffset) {
    return At<float>(left, leftOffset) * Wide(At<float>(right, rightOffset));
}

static Calculation FromInt(int value) { return value; }

static int ShiftLeft(int value, int by) {
    return static_cast<int>(static_cast<unsigned>(value) << by);
}

// geom.cpp: original 0x0045f8d0
static void GrowRange2D(float* low, float* high, const float* point, float margin) {
    const float lowX = NativeOperand(point[0]) - margin;
    const float lowY = NativeOperand(point[1]) - margin;
    const float newLowX = NativeOperand(low[0]) < lowX ? NativeOperand(low[0]) : lowX;
    const float newLowY = NativeOperand(low[1]) < lowY ? NativeOperand(low[1]) : lowY;

    const float highX = margin + NativeOperand(point[0]);
    const float highY = margin + NativeOperand(point[1]);
    const float newHighX = NativeOperand(high[0]) > highX ? NativeOperand(high[0]) : highX;
    const float newHighY = NativeOperand(high[1]) > highY ? NativeOperand(high[1]) : highY;

    low[0] = newLowX;
    low[1] = newLowY;
    high[0] = newHighX;
    high[1] = newHighY;
}

// geom.cpp: original 0x0049c800
static void TriangleNormal(const float* first, const float* origin,
                                const float* second, float* result) {
    // Keep the four explicit FSTP32 barriers at 0x0049C80F..0x0049C834.
    // The remaining float locals retain the i686 reference's spill semantics;
    // their products use the selected precision, including the third cross.
    volatile float slotU0 = NativeOperand(first[0]) - NativeOperand(origin[0]);
    volatile float slotU1 = NativeOperand(first[1]) - NativeOperand(origin[1]);
    const float u0 = slotU0;
    const float u1 = slotU1;
    const float u2 = NativeOperand(first[2]) - NativeOperand(origin[2]);
    volatile float slotV0 = NativeOperand(second[0]) - NativeOperand(origin[0]);
    volatile float slotV1 = NativeOperand(second[1]) - NativeOperand(origin[1]);
    const float v0 = slotV0;
    const float v1 = slotV1;
    const float v2 = NativeOperand(second[2]) - NativeOperand(origin[2]);
    result[3] = 0.0f;
    const float r0 = NativeOperand(v1) * u2 - NativeOperand(v2) * u1;
    const float r1 = NativeOperand(v2) * u0 - NativeOperand(v0) * u2;
    const float r2 = NativeOperand(v0) * u1 - NativeOperand(v1) * u0;
    result[0] = r0;
    result[1] = r1;
    result[2] = r2;
}

// geom.cpp: original 0x0045fbd0
static void GrowBoxCorners(float* low, float* high, const float* point) {
    const float x = NativeOperand(point[0]);
    const float y = NativeOperand(point[1]);
    const float z = NativeOperand(point[2]);

    if (x < NativeOperand(low[0])) {
        low[0] = x;
    }
    if (y < NativeOperand(low[1])) {
        __builtin_memcpy(&low[1], &y, sizeof y);
    }
    if (z < NativeOperand(low[2])) {
        __builtin_memcpy(&low[2], &z, sizeof z);
    }

    if (x > NativeOperand(high[0])) {
        high[0] = x;
    }
    if (y > NativeOperand(high[1])) {
        __builtin_memcpy(&high[1], &y, sizeof y);
    }
    if (z > NativeOperand(high[2])) {
        __builtin_memcpy(&high[2], &z, sizeof z);
    }
}

// geom.cpp: original 0x00493670
static void InvertRigidTransform(const void* self, float* result) {
    At<unsigned>(result, 0x00) = At<unsigned>(self, 0x00);
    At<unsigned>(result, 0x04) = At<unsigned>(self, 0x10);
    At<unsigned>(result, 0x08) = At<unsigned>(self, 0x20);
    At<unsigned>(result, 0x10) = At<unsigned>(self, 0x04);
    At<unsigned>(result, 0x14) = At<unsigned>(self, 0x14);
    At<unsigned>(result, 0x18) = At<unsigned>(self, 0x24);
    At<unsigned>(result, 0x20) = At<unsigned>(self, 0x08);
    At<unsigned>(result, 0x24) = At<unsigned>(self, 0x18);
    At<unsigned>(result, 0x28) = At<unsigned>(self, 0x28);

    const float tx = NativeOperand(At<float>(self, 0x30));
    const float ty = NativeOperand(At<float>(self, 0x34));
    const float tz = NativeOperand(At<float>(self, 0x38));
    At<float>(result, 0x30) = -(tx * NativeOperand(At<float>(self, 0x00))) -
                              NativeOperand(At<float>(self, 0x04)) * ty -
                              tz * NativeOperand(At<float>(self, 0x08));
    At<float>(result, 0x34) = -(tx * NativeOperand(At<float>(self, 0x10))) -
                              NativeOperand(At<float>(self, 0x14)) * ty -
                              tz * NativeOperand(At<float>(self, 0x18));
    At<float>(result, 0x38) = -(tx * NativeOperand(At<float>(self, 0x20))) -
                              NativeOperand(At<float>(self, 0x24)) * ty -
                              tz * NativeOperand(At<float>(self, 0x28));
}

// geom.cpp: original 0x00466a60
static void ComposeTransform(void* result, const void* rows, const float* translation) {
    for (unsigned offset = 0; offset < 0x30; offset += 0x10) {
        At<unsigned>(result, offset) = At<unsigned>(rows, offset);
        At<float>(result, offset + 0x4) = NativeOperand(At<float>(rows, offset + 0x4));
        At<float>(result, offset + 0x8) = NativeOperand(At<float>(rows, offset + 0x8));
        At<unsigned>(result, offset + 0xc) = At<unsigned>(rows, offset + 0xc);
    }
    At<unsigned>(result, 0x30) = At<unsigned>(translation, 0x0);
    At<float>(result, 0x34) = NativeOperand(translation[1]);
    At<float>(result, 0x38) = NativeOperand(translation[2]);
    At<unsigned>(result, 0x3c) = 0x3f800000;
}

// geom10.cpp: original 0x006c9440
static bool ClipRayAgainstSlab(float* nearOut, float* farOut, const float* plane,
                        const float* origin, const float* direction) {
    const Calculation offset =
        ((Wide(origin[1]) * NativeOperand(plane[1]) + Wide(origin[2]) * NativeOperand(plane[2])) + Wide(plane[0]) * NativeOperand(origin[0])) +
        NativeOperand(plane[3]);
    const Calculation along =
        (Wide(direction[1]) * NativeOperand(plane[1]) + Wide(direction[2]) * NativeOperand(plane[2])) +
        Wide(plane[0]) * NativeOperand(direction[0]);

    if (along == (0.0f)) {
        // 0x006C948F rejects an unordered pair along with a positive offset.
        if (!(offset <= NativeOperand(origin[3]))) {
            return false;
        }
        At<unsigned>(nearOut, 0) = 0;
        At<unsigned>(farOut, 0) = 0x749dc5ae;
        return true;
    }

    const Calculation inverse = (1.0f) / along;
    const float entering = (NativeOperand(origin[3]) - offset) * inverse;
    const Calculation leaving = inverse * (-NativeOperand(origin[3]) - offset);

    // Separate comparisons at 0x006C94D2/0x006C94ED select the two ends.
    // For an unordered pair both choose the second, unrounded leaving end.
    *nearOut = entering < leaving ? entering : leaving;
    *farOut = entering > leaving ? entering : leaving;
    return true;
}

// geom10.cpp: original 0x00653790
static Calculation InterpolateKeyedValues(const float* table, int count, float key) {
    if (count <= 1) return table[1];

    if (key <= NativeOperand(table[0])) {
        return NativeOperand(table[1]);
    }
    if (key >= NativeOperand(table[(count - 1) * 2])) {
        return NativeOperand(table[(count - 1) * 2 + 1]);
    }

    const int last = count - 1;
    if (last <= 0) {
        return NativeOperand(table[1]);
    }

    int index = 0;
    // 0x006537ED advances past an unordered key rather than stopping there.
    while (!(key >= NativeOperand(table[index * 2]) && key < NativeOperand(table[index * 2 + 2]))) {
        ++index;
        if (index >= last) {
            return NativeOperand(table[1]);
        }
    }

    const Calculation valueSpan = Wide(table[index * 2 + 3]) - NativeOperand(table[index * 2 + 1]);
    const Calculation keySpan = Wide(table[index * 2 + 2]) - NativeOperand(table[index * 2]);

    if (Absolute(keySpan) > (0.000001f)) {
        const Calculation fraction = (Wide(key) - NativeOperand(table[index * 2])) / keySpan;
        return valueSpan * fraction + NativeOperand(table[index * 2 + 1]);
    }
    return valueSpan * (0.5f) + NativeOperand(table[index * 2 + 1]);
}

static Calculation InterpolateKeyedTable(const void* self, float key) {
    const auto& table = *static_cast<const KeyedFloatTableView*>(self);
    return InterpolateKeyedValues(table.values, table.count, key);
}

// geom11.cpp: original 0x00653850
static Calculation InterpolateTrailingKeyValues(const float* table, int count, float key) {
    if (count <= 1) return table[0];

    if (key <= NativeOperand(table[1])) {
        return NativeOperand(table[0]);
    }
    if (key >= NativeOperand(table[(count - 1) * 2 + 1])) {
        return NativeOperand(table[(count - 1) * 2]);
    }

    const int last = count - 1;
    if (last <= 0) {
        return NativeOperand(table[0]);
    }

    // Both tests of the walk are the original's own, and they are not
    // mirror images. `test ah,0x1` with `jne` at 0x006538A9 throws the
    // unordered result out along with "below", so the first is a plain
    // `>=`; `test ah,0x5` with `jnp` at 0x006538B6 keeps it with "above"
    // and "equal", so the second is a plain `<` and not the negation of a
    // `>=`. A NaN key never reaches the second -- the first stops it -- but
    // a NaN in the table does.
    int index = 0;
    while (!(key >= NativeOperand(table[index * 2 + 1]) && key < NativeOperand(table[index * 2 + 3]))) {
        ++index;
        if (index >= last) {
            return NativeOperand(table[0]);
        }
    }

    const Calculation valueSpan = Wide(table[index * 2 + 2]) - NativeOperand(table[index * 2]);
    const Calculation keySpan = Wide(table[index * 2 + 3]) - NativeOperand(table[index * 2 + 1]);

    if (Absolute(keySpan) > (0.000001f)) {
        const Calculation fraction = (Wide(key) - NativeOperand(table[index * 2 + 1])) / keySpan;
        return valueSpan * fraction + NativeOperand(table[index * 2]);
    }
    return valueSpan * (0.5f) + NativeOperand(table[index * 2]);
}

static Calculation InterpolateTrailingKeyTable(const void* self, float key) {
    const auto& table = *static_cast<const KeyedFloatTableView*>(self);
    return InterpolateTrailingKeyValues(table.values, table.count, key);
}

// geom11.cpp: original 0x005ce120
static bool PointInsideQuadXZ(const float* point, const float* first,
                       const float* second, const float* third,
                       const float* fourth) {
    // `fstp DWORD PTR [esp+0xc]` at 0x005CE136 rounds this reach and every
    // use below reloads the slot; naming the variable `float` does not round
    // it, because the difference is already float-typed and stays on the x87
    // stack at full width. The other two reaches are not stored at all.
    // Two of the four reaches are put down as floats -- `fstp DWORD PTR
    // [esp+0xc]` at 0x005CE136 and `[esp+0x10]` at 0x005CE167 -- and both are
    // read back from the slot, so those two are rounded and the other two are
    // not. Naming them `float` is not what rounds them here: each is used
    // twice, and GCC spills both to a float slot of its own accord. The stand
    // does not separate the two readings, so this is read off the original by
    // address rather than proved by it.
    const Calculation secondAcross = Wide(second[0]) - NativeOperand(point[0]);
    const float firstAcross = NativeOperand(first[0]) - NativeOperand(point[0]);

    if (!((NativeOperand(first[2]) - NativeOperand(point[2])) * secondAcross -
              (NativeOperand(second[2]) - NativeOperand(point[2])) * firstAcross <=
          (0.0f))) {
        return false;
    }

    // The same at 0x005CE167.
    const float thirdAcross = NativeOperand(third[0]) - NativeOperand(point[0]);

    if (!((NativeOperand(second[2]) - NativeOperand(point[2])) * thirdAcross -
              (NativeOperand(third[2]) - NativeOperand(point[2])) * secondAcross <=
          (0.0f))) {
        return false;
    }

    const Calculation fourthAcross = Wide(fourth[0]) - NativeOperand(point[0]);

    if (!((NativeOperand(third[2]) - NativeOperand(point[2])) * fourthAcross -
              (NativeOperand(fourth[2]) - NativeOperand(point[2])) * thirdAcross <=
          (0.0f))) {
        return false;
    }

    return (NativeOperand(fourth[2]) - NativeOperand(point[2])) * firstAcross -
               (NativeOperand(first[2]) - NativeOperand(point[2])) * fourthAcross <=
           (0.0f);
}

// geom11.cpp: original 0x006e8f50
static float* ComputeBoxInertia(float* result, float mass, float halfFirst,
                         float halfSecond, float halfThird,
                         const float* scale) {
    const Calculation thirdSide = Wide(halfThird) + halfThird;
    const Calculation secondSide = Wide(halfSecond) + halfSecond;
    const Calculation firstSide = Wide(halfFirst) + halfFirst;

    const float firstSquared = firstSide * firstSide;
    const Calculation secondSquared = secondSide * secondSide;
    const Calculation thirdSquared = thirdSide * thirdSide;

    const float about = (thirdSquared + secondSquared) * (0.083333336f);
    const float across = (thirdSquared + firstSquared) * (0.083333336f);
    const Calculation along =
        (secondSquared + firstSquared) * (0.083333336f);

    // `fstp DWORD PTR [esp+0xc]` at 0x006E8FA7 and `[esp+0x10]` at
    // 0x006E8FBE round these two and the multiplications below reload the
    // slots. Both are float times float, so the type alone does not round
    // them; the third comes from a `Calculation` and does.
    volatile float aboutSlot = about * mass;
    volatile float acrossSlot = across * mass;
    const float scaledAbout = aboutSlot;
    const float scaledAcross = acrossSlot;
    const float scaledAlong = along * mass;

    result[0] = scaledAbout * NativeOperand(scale[0]);
    result[1] = scaledAcross * NativeOperand(scale[1]);
    result[2] = scaledAlong * NativeOperand(scale[2]);
    return result;
}

// geom11.cpp: original 0x0045fc60
static void GrowBoxBySphere(float* low, float* high, const float* centre,
                     float radius) {
    // Five of the six sides are put down in a slot and read back from it;
    // the first low one is not -- the original works it out at 0x0045FC67
    // and keeps it on the x87 stack until the comparison at 0x0045FCA8, so
    // that one alone is compared at full width.
    const float belowFirst = NativeOperand(centre[0]) - radius;
    volatile float belowSecondSlot = NativeOperand(centre[1]) - radius;
    volatile float belowThirdSlot = NativeOperand(centre[2]) - radius;
    volatile float aboveFirstSlot = radius + NativeOperand(centre[0]);
    volatile float aboveSecondSlot = radius + NativeOperand(centre[1]);
    volatile float aboveThirdSlot = radius + NativeOperand(centre[2]);

    const float belowSecond = belowSecondSlot;
    const float belowThird = belowThirdSlot;
    const float aboveFirst = aboveFirstSlot;
    const float aboveSecond = aboveSecondSlot;
    const float aboveThird = aboveThirdSlot;

    // The low tests read `test ah,0x5` with `jp` (0x0045FCAC, 0x0045FCC0,
    // 0x0045FCD4): the unordered result travels with "above" and "equal",
    // so the side does not move. That is a plain `<`, not the negation of a
    // `>=` -- written the other way a corner that has gone to a NaN would
    // win the low side, which is what "loses on the low side" above means.
    if (belowFirst < NativeOperand(low[0])) {
        low[0] = belowFirst;
    }
    if (belowSecond < NativeOperand(low[1])) {
        low[1] = belowSecond;
    }
    if (belowThird < NativeOperand(low[2])) {
        low[2] = belowThird;
    }

    if (aboveFirst > NativeOperand(high[0])) {
        high[0] = aboveFirst;
    }
    if (aboveSecond > NativeOperand(high[1])) {
        high[1] = aboveSecond;
    }
    if (aboveThird > NativeOperand(high[2])) {
        high[2] = aboveThird;
    }
}

// geom12.cpp: original 0x006bdfa0
static void CrossVectorWithRows(void* result, const void* vector, const void* rows) {
    const float first = NativeOperand(At<float>(vector, 0x00));
    const float second = NativeOperand(At<float>(vector, 0x04));
    const float third = NativeOperand(At<float>(vector, 0x08));

    const float topFirst = NativeOperand(At<float>(rows, 0x08)) * second -
                           third * NativeOperand(At<float>(rows, 0x04));
    const float topSecond = third * NativeOperand(At<float>(rows, 0x00)) -
                            NativeOperand(At<float>(rows, 0x08)) * first;
    const float topThird = NativeOperand(At<float>(rows, 0x04)) * first -
                           second * NativeOperand(At<float>(rows, 0x00));

    const float middleFirst = second * NativeOperand(At<float>(rows, 0x18)) -
                              third * NativeOperand(At<float>(rows, 0x14));
    const float middleSecond = third * NativeOperand(At<float>(rows, 0x10)) -
                               first * NativeOperand(At<float>(rows, 0x18));
    const float middleThird = first * NativeOperand(At<float>(rows, 0x14)) -
                              NativeOperand(At<float>(rows, 0x10)) * second;

    const float bottomFirst = NativeOperand(At<float>(rows, 0x28)) * second -
                              NativeOperand(At<float>(rows, 0x24)) * third;
    const float bottomSecond = third * NativeOperand(At<float>(rows, 0x20)) -
                               NativeOperand(At<float>(rows, 0x28)) * first;
    const float bottomThird = NativeOperand(At<float>(rows, 0x24)) * first -
                              second * NativeOperand(At<float>(rows, 0x20));

    At<float>(result, 0x00) = topFirst;
    At<float>(result, 0x04) = topSecond;
    At<float>(result, 0x08) = topThird;
    At<float>(result, 0x10) = middleFirst;
    At<float>(result, 0x14) = middleSecond;
    At<float>(result, 0x18) = middleThird;
    At<float>(result, 0x20) = bottomFirst;
    At<float>(result, 0x24) = bottomSecond;
    At<float>(result, 0x28) = bottomThird;
}

// geom12.cpp: original 0x005c6000
static void CarryFourThroughMatrix(const void* source, const void* matrix,
                            void* destination) {
    const float first = NativeOperand(At<float>(source, 0x00));
    const float second = NativeOperand(At<float>(source, 0x04));
    const float third = NativeOperand(At<float>(source, 0x08));
    const float fourth = NativeOperand(At<float>(source, 0x0c));

    const float along = ((NativeOperand(At<float>(matrix, 0x20)) * third +
                          NativeOperand(At<float>(matrix, 0x10)) * second) +
                         NativeOperand(At<float>(matrix, 0x30)) * fourth) +
                        first * NativeOperand(At<float>(matrix, 0x00));

    if (source != destination) {
        // The unequal path publishes each component before the next is even
        // read, and that is the whole of the difference between the two: with
        // the destination a word or two past the source, the first store lands
        // inside the source and the second component is computed from what the
        // first one left there. `fstp [edx]` at 0x005C608B stands ahead of the
        // `fld [ecx+0x4]; fmul [eax]` that opens the second.
        At<float>(destination, 0x00) = along;
        At<float>(destination, 0x04) =
            ((NativeOperand(At<float>(matrix, 0x04)) * NativeOperand(At<float>(source, 0x00)) +
              NativeOperand(At<float>(matrix, 0x24)) * NativeOperand(At<float>(source, 0x08))) +
             NativeOperand(At<float>(matrix, 0x14)) * NativeOperand(At<float>(source, 0x04))) +
            NativeOperand(At<float>(matrix, 0x34)) * NativeOperand(At<float>(source, 0x0c));
        At<float>(destination, 0x08) =
            ((NativeOperand(At<float>(matrix, 0x08)) * NativeOperand(At<float>(source, 0x00)) +
              NativeOperand(At<float>(matrix, 0x28)) * NativeOperand(At<float>(source, 0x08))) +
             NativeOperand(At<float>(matrix, 0x18)) * NativeOperand(At<float>(source, 0x04))) +
            NativeOperand(At<float>(matrix, 0x38)) * NativeOperand(At<float>(source, 0x0c));
        return;
    }

    const float across = ((NativeOperand(At<float>(matrix, 0x04)) * first +
                           NativeOperand(At<float>(matrix, 0x24)) * third) +
                          NativeOperand(At<float>(matrix, 0x14)) * second) +
                         NativeOperand(At<float>(matrix, 0x34)) * fourth;
    const float through = ((NativeOperand(At<float>(matrix, 0x08)) * first +
                            NativeOperand(At<float>(matrix, 0x28)) * third) +
                           NativeOperand(At<float>(matrix, 0x18)) * second) +
                          NativeOperand(At<float>(matrix, 0x38)) * fourth;

    if (source == destination) {
        At<float>(destination, 0x00) = along;
        At<float>(destination, 0x04) = across;
        At<float>(destination, 0x08) = through;
    }
}

// geom12.cpp: original 0x004600e0
static Calculation bGetPolyArea(const void* points, int count) {
    Calculation total = (0.0f);

    for (int index = 0; index < count; ++index) {
        const int next = (index + 1) % count;
        total += NativeOperand(At<float>(points, index * 8)) * NativeOperand(At<float>(points, next * 8 + 4)) -
                 NativeOperand(At<float>(points, index * 8 + 4)) * NativeOperand(At<float>(points, next * 8));
    }

    return total * (0.5f);
}

// geom13.cpp: original 0x004939d0
static Calculation MatrixDeterminant(const void* matrix) {
    // Every one of these is `Wide` on its first operand, and that is what
    // keeps it wide. Naming the type does not: a product of two floats is a
    // float expression whatever it is assigned to, and when GCC ran out of
    // stack registers here it spilled five of them with `fstps` -- narrowing
    // exactly the five values the original keeps at full width.
    const Calculation pairA =
        Wide(At<float>(matrix, 0x28)) * NativeOperand(At<float>(matrix, 0x3c)) -
        Wide(At<float>(matrix, 0x38)) * NativeOperand(At<float>(matrix, 0x2c));
    const Calculation pairB =
        Wide(At<float>(matrix, 0x34)) * NativeOperand(At<float>(matrix, 0x2c));
    const Calculation pairC =
        Wide(At<float>(matrix, 0x3c)) * NativeOperand(At<float>(matrix, 0x24));
    const Calculation pairD =
        Wide(At<float>(matrix, 0x38)) * NativeOperand(At<float>(matrix, 0x24)) -
        Wide(At<float>(matrix, 0x28)) * NativeOperand(At<float>(matrix, 0x34));
    const Calculation pairE =
        Wide(At<float>(matrix, 0x3c)) * NativeOperand(At<float>(matrix, 0x20));

    // The three the original spills: `fstp [esp+0x4]` at 0x00493A07,
    // `fstp [esp]` at 0x00493A11 and `fstp [esp+0x8]` at 0x00493A22. Naming
    // the type does not round them -- a product of two floats is already a
    // float expression, and at -O3 it simply stays on the stack at full
    // width -- so each gets a slot of its own.
    volatile float slotF = NativeOperand(At<float>(matrix, 0x38)) * NativeOperand(At<float>(matrix, 0x20));
    const float pairF = slotF;
    volatile float slotG = NativeOperand(At<float>(matrix, 0x28)) * NativeOperand(At<float>(matrix, 0x30));
    const float pairG = slotG;
    volatile float slotH = NativeOperand(At<float>(matrix, 0x34)) * NativeOperand(At<float>(matrix, 0x20)) -
                           NativeOperand(At<float>(matrix, 0x30)) * NativeOperand(At<float>(matrix, 0x24));
    const float pairH = slotH;

    const Calculation first =
        (((pairB - pairC) * NativeOperand(At<float>(matrix, 0x18)) +
          pairD * NativeOperand(At<float>(matrix, 0x1c))) +
         pairA * NativeOperand(At<float>(matrix, 0x14))) *
        NativeOperand(At<float>(matrix, 0x00));

    const Calculation second =
        (((Wide(At<float>(matrix, 0x30)) * NativeOperand(At<float>(matrix, 0x2c)) - pairE) *
              NativeOperand(At<float>(matrix, 0x18)) +
          (Wide(pairF) - pairG) * NativeOperand(At<float>(matrix, 0x1c))) +
         pairA * NativeOperand(At<float>(matrix, 0x10))) *
        NativeOperand(At<float>(matrix, 0x04));

    const Calculation third =
        (((pairB - pairE) * NativeOperand(At<float>(matrix, 0x14)) +
          (pairC - pairB) * NativeOperand(At<float>(matrix, 0x10))) +
         Wide(pairH) * NativeOperand(At<float>(matrix, 0x1c))) *
        NativeOperand(At<float>(matrix, 0x08));

    const Calculation fourth =
        (((Wide(pairG) - pairF) * NativeOperand(At<float>(matrix, 0x14)) +
          pairD * NativeOperand(At<float>(matrix, 0x10))) +
         Wide(pairH) * NativeOperand(At<float>(matrix, 0x18))) *
        NativeOperand(At<float>(matrix, 0x0c));

    return ((first - second) + third) - fourth;
}

// geom13.cpp: original 0x007641f0
static void* BoundThreePointsXZ(void* result, const void* first,
                                      const void* second, const void* third) {
    float lowAlong = NativeOperand(At<float>(third, 0x00));
    if (NativeOperand(At<float>(second, 0x00)) < lowAlong) {
        lowAlong = NativeOperand(At<float>(second, 0x00));
    }
    if (NativeOperand(At<float>(first, 0x00)) < lowAlong) { lowAlong = NativeOperand(At<float>(first, 0x00)); }
    At<float>(result, 0x00) = lowAlong;

    float lowThrough = NativeOperand(At<float>(third, 0x08));
    if (NativeOperand(At<float>(second, 0x08)) < lowThrough) {
        lowThrough = NativeOperand(At<float>(second, 0x08));
    }
    if (NativeOperand(At<float>(first, 0x08)) < lowThrough) {
        lowThrough = NativeOperand(At<float>(first, 0x08));
    }
    At<float>(result, 0x04) = lowThrough;

    float highAlong = NativeOperand(At<float>(third, 0x00));
    if (NativeOperand(At<float>(second, 0x00)) > highAlong) {
        highAlong = NativeOperand(At<float>(second, 0x00));
    }
    if (NativeOperand(At<float>(first, 0x00)) > highAlong) {
        highAlong = NativeOperand(At<float>(first, 0x00));
    }
    At<float>(result, 0x08) = highAlong;

    float highThrough = NativeOperand(At<float>(third, 0x08));
    if (NativeOperand(At<float>(second, 0x08)) > highThrough) {
        highThrough = NativeOperand(At<float>(second, 0x08));
    }
    if (NativeOperand(At<float>(first, 0x08)) > highThrough) {
        highThrough = NativeOperand(At<float>(first, 0x08));
    }
    At<float>(result, 0x0c) = highThrough;

    return result;
}

// geom14.cpp: original 0x005c8d40
static Calculation MatrixDeterminantStacked(const void* matrix) {
    const Calculation pairA =
        Wide(At<float>(matrix, 0x28)) * NativeOperand(At<float>(matrix, 0x3c)) -
        Wide(At<float>(matrix, 0x38)) * NativeOperand(At<float>(matrix, 0x2c));
    const Calculation pairB =
        Wide(At<float>(matrix, 0x34)) * NativeOperand(At<float>(matrix, 0x2c));
    const Calculation pairC =
        Wide(At<float>(matrix, 0x3c)) * NativeOperand(At<float>(matrix, 0x24));
    const Calculation pairD =
        Wide(At<float>(matrix, 0x38)) * NativeOperand(At<float>(matrix, 0x24)) -
        Wide(At<float>(matrix, 0x28)) * NativeOperand(At<float>(matrix, 0x34));
    const Calculation pairE =
        Wide(At<float>(matrix, 0x3c)) * NativeOperand(At<float>(matrix, 0x20));

    volatile float slotF = NativeOperand(At<float>(matrix, 0x38)) * NativeOperand(At<float>(matrix, 0x20));
    const float pairF = slotF;
    volatile float slotG = NativeOperand(At<float>(matrix, 0x28)) * NativeOperand(At<float>(matrix, 0x30));
    const float pairG = slotG;
    volatile float slotH = NativeOperand(At<float>(matrix, 0x34)) * NativeOperand(At<float>(matrix, 0x20)) -
                           NativeOperand(At<float>(matrix, 0x30)) * NativeOperand(At<float>(matrix, 0x24));
    const float pairH = slotH;

    const Calculation first =
        (((pairB - pairC) * NativeOperand(At<float>(matrix, 0x18)) +
          pairD * NativeOperand(At<float>(matrix, 0x1c))) +
         pairA * NativeOperand(At<float>(matrix, 0x14))) *
        NativeOperand(At<float>(matrix, 0x00));

    const Calculation second =
        (((Wide(At<float>(matrix, 0x30)) * NativeOperand(At<float>(matrix, 0x2c)) - pairE) *
              NativeOperand(At<float>(matrix, 0x18)) +
          (Wide(pairF) - pairG) * NativeOperand(At<float>(matrix, 0x1c))) +
         pairA * NativeOperand(At<float>(matrix, 0x10))) *
        NativeOperand(At<float>(matrix, 0x04));

    const Calculation third =
        (((pairB - pairE) * NativeOperand(At<float>(matrix, 0x14)) +
          (pairC - pairB) * NativeOperand(At<float>(matrix, 0x10))) +
         Wide(pairH) * NativeOperand(At<float>(matrix, 0x1c))) *
        NativeOperand(At<float>(matrix, 0x08));

    const Calculation fourth =
        (((Wide(pairG) - pairF) * NativeOperand(At<float>(matrix, 0x14)) +
          pairD * NativeOperand(At<float>(matrix, 0x10))) +
         Wide(pairH) * NativeOperand(At<float>(matrix, 0x18))) *
        NativeOperand(At<float>(matrix, 0x0c));

    return ((first - second) + third) - fourth;
}

// geom14.cpp: original 0x007677d0
static bool IntersectSegmentWithPlane(const void* planePoint, const void* segmentEnd,
                               const void* segmentStart, const void* normal,
                               void* crossing, void* parameter) {
    const Calculation startAlong =
        Wide(At<float>(segmentStart, 0x00)) - NativeOperand(At<float>(planePoint, 0x00));
    const Calculation startAcross =
        Wide(At<float>(segmentStart, 0x04)) - NativeOperand(At<float>(planePoint, 0x04));
    const Calculation startThrough =
        Wide(At<float>(segmentStart, 0x08)) - NativeOperand(At<float>(planePoint, 0x08));

    const Calculation runAlong =
        Wide(At<float>(segmentEnd, 0x00)) - NativeOperand(At<float>(planePoint, 0x00));
    const Calculation runAcross =
        Wide(At<float>(segmentEnd, 0x04)) - NativeOperand(At<float>(planePoint, 0x04));
    const Calculation runThrough =
        Wide(At<float>(segmentEnd, 0x08)) - NativeOperand(At<float>(planePoint, 0x08));

    // Narrow, and it stays narrow for the rest of the body: the original puts
    // it away with `fstp [esp+0x10]` at 0x00767813 and both the guard below
    // and the division at 0x0076784E read it back out of that slot.
    const float denominator = Narrow(
        (runAcross * NativeOperand(At<float>(normal, 0x04)) +
         runThrough * NativeOperand(At<float>(normal, 0x08))) +
        runAlong * NativeOperand(At<float>(normal, 0x00)));
    if (denominator == (0.0f)) { return false; }

    // Named narrow all the way down for the same reason the byte unpack is:
    // each of these is stored as four bytes and read back as four bytes, and
    // a plain read of the field lets GCC forward what it just wrote with the
    // excess precision still on it.
    const float found = Narrow(
        ((startAcross * NativeOperand(At<float>(normal, 0x04)) +
          startThrough * NativeOperand(At<float>(normal, 0x08))) +
         startAlong * NativeOperand(At<float>(normal, 0x00))) /
        denominator);
    At<float>(parameter, 0x00) = found;

    const float runOut =
        Narrow(Wide(At<float>(segmentEnd, 0x00)) - NativeOperand(At<float>(planePoint, 0x00)));
    const float acrossOut =
        Narrow(Wide(At<float>(segmentEnd, 0x04)) - NativeOperand(At<float>(planePoint, 0x04)));
    const float throughOut =
        Narrow(Wide(At<float>(segmentEnd, 0x08)) - NativeOperand(At<float>(planePoint, 0x08)));
    At<float>(crossing, 0x00) = runOut;
    At<float>(crossing, 0x04) = acrossOut;
    At<float>(crossing, 0x08) = throughOut;

    At<float>(crossing, 0x00) =
        Wide(found) * runOut + NativeOperand(At<float>(planePoint, 0x00));
    At<float>(crossing, 0x04) =
        Wide(found) * acrossOut + NativeOperand(At<float>(planePoint, 0x04));
    At<float>(crossing, 0x08) =
        Wide(found) * throughOut + NativeOperand(At<float>(planePoint, 0x08));

    if (!(NativeOperand(At<float>(parameter, 0x00)) >= (0.0f))) {
        return false;
    }
    if (!(NativeOperand(At<float>(parameter, 0x00)) <= (1.0f))) {
        return false;
    }
    return true;
}

// geom15.cpp: original 0x0073d1b0
static void* TransposePackedShortsScaled(const void* self,
                                               void* result) {
    auto* const heliPoly = static_cast<const ::nfs::math::HeliPoly*>(self);
    // Three at a time: the original reads all three words of a column into
    // the register stack before it stores any of them, and the destination is
    // allowed to lie over the source. Read and store one by one and the
    // second word of a column would come out of the first word's answer.
    const float leadAlong = heliPoly->field_0 * (0.25f);
    const float leadAcross = heliPoly->field_6 * (0.25f);
    const float leadThrough = heliPoly->field_c * (0.0625f);
    At<float>(result, 0x00) = leadAlong;
    At<float>(result, 0x04) = leadAcross;
    At<float>(result, 0x08) = leadThrough;

    const float middleAlong = heliPoly->field_2 * (0.25f);
    const float middleAcross = heliPoly->field_8 * (0.25f);
    const float middleThrough = heliPoly->field_e * (0.0625f);
    At<float>(result, 0x18) = middleThrough;
    At<float>(result, 0x10) = middleAlong;
    At<float>(result, 0x14) = middleAcross;

    const float restAlong = heliPoly->field_4 * (0.25f);
    const float restAcross = heliPoly->field_a * (0.25f);
    const float restThrough = heliPoly->field_10 * (0.0625f);
    At<float>(result, 0x28) = restThrough;
    At<float>(result, 0x20) = restAlong;
    At<float>(result, 0x24) = restAcross;

    return result;
}

// geom16.cpp: original 0x007627b0
static Calculation SquaredDistanceToSpanXZ(const void* self,
                                                 const void* point) {
    const float startAcross = NativeOperand(At<float>(self, 0x00));
    const float startThrough = NativeOperand(At<float>(self, 0x08));
    const float endAcross = NativeOperand(At<float>(self, 0x10));
    const float endThrough = NativeOperand(At<float>(self, 0x18));
    const Calculation reciprocal = NativeOperand(At<float>(self, 0x1c));

    volatile float spanThroughSlot = endThrough - startThrough;
    const float spanThrough = spanThroughSlot;
    volatile float spanAcrossSlot = endAcross - startAcross;
    const float spanAcross = spanAcrossSlot;

    const float pointAcross = NativeOperand(At<float>(point, 0x00));
    const float pointThrough = NativeOperand(At<float>(point, 0x08));

    volatile float positionSlot = static_cast<float>(
        (((pointAcross - startAcross) * spanAcross +
          (pointThrough - startThrough) * spanThrough) *
         reciprocal) *
        reciprocal);
    const float position = positionSlot;

    if (position < (0.0f)) {
        const Calculation offThrough = Wide(startThrough) - pointThrough;
        const Calculation offAcross = Wide(startAcross) - pointAcross;
        return offAcross * offAcross + offThrough * offThrough;
    }

    if (!(position > (1.0f))) {
        const Calculation alongAcross =
            (Wide(spanAcross) * position + startAcross) - pointAcross;
        volatile float alongThroughSlot =
            (spanThrough * position + startThrough) - pointThrough;
        const float alongThrough = alongThroughSlot;
        return alongAcross * alongAcross + alongThrough * alongThrough;
    }

    const Calculation offThrough = Wide(endThrough) - pointThrough;
    const Calculation offAcross = Wide(endAcross) - pointAcross;
    return offAcross * offAcross + offThrough * offThrough;
}

// geom16.cpp: original 0x00767180
static void BoundPointArray(const void* points, unsigned count, void* lowest,
                     void* highest) {
    if (count == 0) {
        At<int>(highest, 0x00) = 0;
        At<int>(highest, 0x04) = 0;
        At<int>(highest, 0x08) = 0;
        At<int>(lowest, 0x00) = 0;
        At<int>(lowest, 0x04) = 0;
        At<int>(lowest, 0x08) = 0;
        return;
    }

    // Through StoreWord, and not because the bits are awkward: the loop below
    // reads these same six words as floats. Written as a word and read as a
    // float, they are two types at one address, and at -O3 the compiler is
    // free to hold that the float read cannot see the word write -- it dropped
    // all six stores, and every bound came out of the fill left in the block.
    ::nfs::StoreWord<unsigned>(lowest, 0x00, 0x4b18967fu);
    ::nfs::StoreWord<unsigned>(lowest, 0x04, 0x4b18967fu);
    ::nfs::StoreWord<unsigned>(lowest, 0x08, 0x4b18967fu);
    ::nfs::StoreWord<unsigned>(highest, 0x00, 0xcb18967fu);
    ::nfs::StoreWord<unsigned>(highest, 0x04, 0xcb18967fu);
    ::nfs::StoreWord<unsigned>(highest, 0x08, 0xcb18967fu);

    const char* place = reinterpret_cast<const char*>(points);
    for (unsigned left = count; left != 0; --left) {
        for (unsigned part = 0; part < 3; ++part) {
            const float here = NativeOperand(At<float>(place, part * 4));
            float& low = At<float>(lowest, part * 4);
            float& high = At<float>(highest, part * 4);
            low = low < here ? low : here;
            high = high > here ? high : here;
        }
        place += 0x10;
    }
}

// geom17.cpp: original 0x0048d7d0
static void* BlendFourAndNormalize(float amount, const void* first, const void* second,
                           void* result) {
#if defined(__x86_64__)
// PC24 rounds significands while the x87 register keeps its exponent.
using Accumulator = ::nfs::math::Calculation;
auto round = [](Accumulator v) { return RoundCalculation<Real>(v); };
auto read = [](const void* p, unsigned offset) -> Accumulator { return At<float>(p, offset); };
const Accumulator inner =
    round(round(round(round(read(first, 0) * read(second, 0)) + round(read(first, 8) * read(second, 8))) +
                round(read(first, 4) * read(second, 4))) +
          round(read(second, 12) * read(first, 12)));
for (unsigned offset = 0; offset != 16; offset += 4) {
    const Accumulator f = read(first, offset), t = read(second, offset);
    if (inner > 0)
        At<float>(result, offset) = round(round(round(t - f) * amount) + f);
    else {
        const Accumulator sum = offset == 12 ? round(t + f) : round(f + t);
        At<float>(result, offset) = round(f - round(sum * amount));
    }
}
const Accumulator last = read(result, 12), third = read(result, 8);
const Accumulator middle = read(result, 4), lead = read(result, 0);
const Accumulator squared = round(
    round(round(round(third * third) + round(last * last)) + round(lead * lead)) + round(middle * middle));
const Accumulator length = round(::nfs::SquareRoot(squared));
const Accumulator inverse = round(Accumulator(1) / length);
for (unsigned offset = 0; offset != 16; offset += 4)
    At<float>(result, offset) = round(inverse * read(result, offset));
return result;
#else

    const Calculation inner =
        ((NativeOperand(At<float>(first, 0x00)) * Wide(At<float>(second, 0x00)) +
          NativeOperand(At<float>(first, 0x08)) * Wide(At<float>(second, 0x08))) +
         NativeOperand(At<float>(first, 0x04)) * Wide(At<float>(second, 0x04))) +
        NativeOperand(At<float>(second, 0x0c)) * Wide(At<float>(first, 0x0c));

    if (inner > (0.0f)) {
        At<float>(result, 0x00) =
            (NativeOperand(At<float>(second, 0x00)) - Wide(At<float>(first, 0x00))) * amount +
            NativeOperand(At<float>(first, 0x00));
        At<float>(result, 0x04) =
            (NativeOperand(At<float>(second, 0x04)) - Wide(At<float>(first, 0x04))) * amount +
            NativeOperand(At<float>(first, 0x04));
        At<float>(result, 0x08) =
            (NativeOperand(At<float>(second, 0x08)) - Wide(At<float>(first, 0x08))) * amount +
            NativeOperand(At<float>(first, 0x08));
        At<float>(result, 0x0c) =
            (NativeOperand(At<float>(second, 0x0c)) - Wide(At<float>(first, 0x0c))) * amount +
            NativeOperand(At<float>(first, 0x0c));
    } else {
        At<float>(result, 0x00) =
            NativeOperand(At<float>(first, 0x00)) -
            (NativeOperand(At<float>(first, 0x00)) + Wide(At<float>(second, 0x00))) * amount;
        At<float>(result, 0x04) =
            NativeOperand(At<float>(first, 0x04)) -
            (NativeOperand(At<float>(first, 0x04)) + Wide(At<float>(second, 0x04))) * amount;
        At<float>(result, 0x08) =
            NativeOperand(At<float>(first, 0x08)) -
            (NativeOperand(At<float>(first, 0x08)) + Wide(At<float>(second, 0x08))) * amount;
        At<float>(result, 0x0c) =
            NativeOperand(At<float>(first, 0x0c)) -
            (NativeOperand(At<float>(second, 0x0c)) + Wide(At<float>(first, 0x0c))) * amount;
    }

    const float last = NativeOperand(At<float>(result, 0x0c));
    const float third = NativeOperand(At<float>(result, 0x08));
    const float middle = NativeOperand(At<float>(result, 0x04));
    const float lead = NativeOperand(At<float>(result, 0x00));

    const Calculation length =
        SquareRoot(((third * Wide(third) + last * Wide(last)) +
                    lead * Wide(lead)) +
                   middle * Wide(middle));

    const Calculation inverse = (1.0f) / length;

    At<float>(result, 0x00) = inverse * NativeOperand(At<float>(result, 0x00));
    At<float>(result, 0x04) = inverse * NativeOperand(At<float>(result, 0x04));
    At<float>(result, 0x08) = inverse * NativeOperand(At<float>(result, 0x08));
    At<float>(result, 0x0c) = inverse * NativeOperand(At<float>(result, 0x0c));
    return result;

#endif
}

// geom19.cpp: original 0x005c5ee0
static void MultiplyFourByMatrix(const void* source, const void* matrix,
                          void* destination) {
    const float along = ((NativeOperand(At<float>(matrix, 0x20)) *
                              Wide(At<float>(source, 0x08)) +
                          NativeOperand(At<float>(matrix, 0x10)) *
                              Wide(At<float>(source, 0x04))) +
                         NativeOperand(At<float>(matrix, 0x30)) *
                             Wide(At<float>(source, 0x0c))) +
                        NativeOperand(At<float>(source, 0x00)) * Wide(At<float>(matrix, 0x00));

    if (source != destination) {
        At<float>(destination, 0x00) = along;
        At<float>(destination, 0x04) =
            ((NativeOperand(At<float>(matrix, 0x04)) * Wide(At<float>(source, 0x00)) +
              NativeOperand(At<float>(matrix, 0x24)) * Wide(At<float>(source, 0x08))) +
             NativeOperand(At<float>(matrix, 0x14)) * Wide(At<float>(source, 0x04))) +
            NativeOperand(At<float>(matrix, 0x34)) * Wide(At<float>(source, 0x0c));
        At<float>(destination, 0x08) =
            ((NativeOperand(At<float>(matrix, 0x08)) * Wide(At<float>(source, 0x00)) +
              NativeOperand(At<float>(matrix, 0x28)) * Wide(At<float>(source, 0x08))) +
             NativeOperand(At<float>(matrix, 0x18)) * Wide(At<float>(source, 0x04))) +
            NativeOperand(At<float>(matrix, 0x38)) * Wide(At<float>(source, 0x0c));
        At<float>(destination, 0x0c) =
            ((NativeOperand(At<float>(matrix, 0x0c)) * Wide(At<float>(source, 0x00)) +
              NativeOperand(At<float>(matrix, 0x2c)) * Wide(At<float>(source, 0x08))) +
             NativeOperand(At<float>(matrix, 0x1c)) * Wide(At<float>(source, 0x04))) +
            NativeOperand(At<float>(matrix, 0x3c)) * Wide(At<float>(source, 0x0c));
        return;
    }

    const float first = NativeOperand(At<float>(source, 0x00));
    const float second = NativeOperand(At<float>(source, 0x04));
    const float third = NativeOperand(At<float>(source, 0x08));
    const float fourth = NativeOperand(At<float>(source, 0x0c));

    const float across = ((NativeOperand(At<float>(matrix, 0x04)) * Wide(first) +
                           NativeOperand(At<float>(matrix, 0x24)) * Wide(third)) +
                          NativeOperand(At<float>(matrix, 0x14)) * Wide(second)) +
                         NativeOperand(At<float>(matrix, 0x34)) * Wide(fourth);
    const float through = ((NativeOperand(At<float>(matrix, 0x08)) * Wide(first) +
                            NativeOperand(At<float>(matrix, 0x28)) * Wide(third)) +
                           NativeOperand(At<float>(matrix, 0x18)) * Wide(second)) +
                          NativeOperand(At<float>(matrix, 0x38)) * Wide(fourth);
    const float last = ((NativeOperand(At<float>(matrix, 0x0c)) * Wide(first) +
                         NativeOperand(At<float>(matrix, 0x2c)) * Wide(third)) +
                        NativeOperand(At<float>(matrix, 0x1c)) * Wide(second)) +
                       NativeOperand(At<float>(matrix, 0x3c)) * Wide(fourth);

    At<float>(destination, 0x00) = along;
    At<float>(destination, 0x04) = across;
    At<float>(destination, 0x08) = through;
    At<float>(destination, 0x0c) = last;
}

// geom19.cpp: original 0x00492ef0
static void CarryPointsThroughAffine(const void* self, unsigned count,
                                           void* source, void* destination) {
    if (count == 0) { return; }

    const char* read = reinterpret_cast<const char*>(source);
    char* write = reinterpret_cast<char*>(destination);

    if (read == write) {
        do {
            const float along =
                ((NativeOperand(At<float>(read, 0x04)) * Wide(At<float>(self, 0x10)) +
                  NativeOperand(At<float>(self, 0x20)) * Wide(At<float>(read, 0x08))) +
                 NativeOperand(At<float>(self, 0x00)) * Wide(At<float>(read, 0x00))) +
                NativeOperand(At<float>(self, 0x30));
            const float across =
                ((NativeOperand(At<float>(self, 0x24)) * Wide(At<float>(read, 0x08)) +
                  NativeOperand(At<float>(read, 0x04)) * Wide(At<float>(self, 0x14))) +
                 NativeOperand(At<float>(self, 0x04)) * Wide(At<float>(read, 0x00))) +
                NativeOperand(At<float>(self, 0x34));
            const float through =
                ((NativeOperand(At<float>(self, 0x08)) * Wide(At<float>(read, 0x00)) +
                  NativeOperand(At<float>(self, 0x28)) * Wide(At<float>(read, 0x08))) +
                 NativeOperand(At<float>(read, 0x04)) * Wide(At<float>(self, 0x18))) +
                NativeOperand(At<float>(self, 0x38));

            At<float>(write, 0x00) = along;
            At<float>(write, 0x04) = across;
            At<float>(write, 0x08) = through;

            read += 0x0c;
            write += 0x0c;
        } while (--count != 0);
        return;
    }

    do {
        const float along =
            ((NativeOperand(At<float>(read, 0x00)) * Wide(At<float>(self, 0x00)) +
              NativeOperand(At<float>(self, 0x20)) * Wide(At<float>(read, 0x08))) +
             NativeOperand(At<float>(read, 0x04)) * Wide(At<float>(self, 0x10))) +
            NativeOperand(At<float>(self, 0x30));
        const float across =
            ((NativeOperand(At<float>(self, 0x24)) * Wide(At<float>(read, 0x08)) +
              NativeOperand(At<float>(self, 0x14)) * Wide(At<float>(read, 0x04))) +
             NativeOperand(At<float>(read, 0x00)) * Wide(At<float>(self, 0x04))) +
            NativeOperand(At<float>(self, 0x34));
        const float through =
            ((NativeOperand(At<float>(self, 0x08)) * Wide(At<float>(read, 0x00)) +
              NativeOperand(At<float>(read, 0x08)) * Wide(At<float>(self, 0x28))) +
             NativeOperand(At<float>(read, 0x04)) * Wide(At<float>(self, 0x18))) +
            NativeOperand(At<float>(self, 0x38));

        At<float>(write, 0x00) = along;
        At<float>(write, 0x04) = across;
        At<float>(write, 0x08) = through;

        read += 0x0c;
        write += 0x0c;
    } while (--count != 0);
}

// geom19.cpp: original 0x00492dc0
static void CarryStridedPointsThroughAffine(const void* self,
                                                  unsigned count, void* source,
                                                  unsigned sourceStride,
                                                  void* destination,
                                                  unsigned destinationStride) {
    if (count == 0) { return; }

    if (sourceStride == 0) { sourceStride = 0x0c; }
    if (destinationStride == 0) { destinationStride = 0x0c; }

    const char* read = reinterpret_cast<const char*>(source);
    char* write = reinterpret_cast<char*>(destination);

    if (read == write) {
        do {
            const float along =
                ((NativeOperand(At<float>(self, 0x20)) * Wide(At<float>(read, 0x08)) +
                  NativeOperand(At<float>(read, 0x04)) * Wide(At<float>(self, 0x10))) +
                 NativeOperand(At<float>(self, 0x00)) * Wide(At<float>(read, 0x00))) +
                NativeOperand(At<float>(self, 0x30));
            const float across =
                ((NativeOperand(At<float>(read, 0x04)) * Wide(At<float>(self, 0x14)) +
                  NativeOperand(At<float>(self, 0x04)) * Wide(At<float>(read, 0x00))) +
                 NativeOperand(At<float>(self, 0x24)) * Wide(At<float>(read, 0x08))) +
                NativeOperand(At<float>(self, 0x34));
            const float through =
                ((NativeOperand(At<float>(self, 0x28)) * Wide(At<float>(read, 0x08)) +
                  NativeOperand(At<float>(self, 0x18)) * Wide(At<float>(read, 0x04))) +
                 NativeOperand(At<float>(self, 0x08)) * Wide(At<float>(read, 0x00))) +
                NativeOperand(At<float>(self, 0x38));

            At<float>(write, 0x00) = along;
            At<float>(write, 0x04) = across;
            At<float>(write, 0x08) = through;

            read += sourceStride;
            write += destinationStride;
        } while (--count != 0);
        return;
    }

    do {
        const float along =
            ((NativeOperand(At<float>(read, 0x08)) * Wide(At<float>(self, 0x20)) +
              NativeOperand(At<float>(read, 0x04)) * Wide(At<float>(self, 0x10))) +
             NativeOperand(At<float>(read, 0x00)) * Wide(At<float>(self, 0x00))) +
            NativeOperand(At<float>(self, 0x30));
        const float across =
            ((NativeOperand(At<float>(read, 0x08)) * Wide(At<float>(self, 0x24)) +
              NativeOperand(At<float>(read, 0x04)) * Wide(At<float>(self, 0x14))) +
             NativeOperand(At<float>(self, 0x04)) * Wide(At<float>(read, 0x00))) +
            NativeOperand(At<float>(self, 0x34));
        const float through =
            ((NativeOperand(At<float>(self, 0x28)) * Wide(At<float>(read, 0x08)) +
              NativeOperand(At<float>(read, 0x00)) * Wide(At<float>(self, 0x08))) +
             NativeOperand(At<float>(read, 0x04)) * Wide(At<float>(self, 0x18))) +
            NativeOperand(At<float>(self, 0x38));

        At<float>(write, 0x00) = along;
        At<float>(write, 0x04) = across;
        At<float>(write, 0x08) = through;

        read += sourceStride;
        write += destinationStride;
    } while (--count != 0);
}

// geom19.cpp: original 0x005c6d90
static void MultiplyThreeByThree(const void* first, const void* second, void* result) {
    int scratch[9];

    const void* left = first;
    const void* right = second;

    if (first == result) {
        for (unsigned word = 0; word < 9; ++word) {
            scratch[word] = At<int>(first, word * 4);
        }
        left = scratch;
    }

    if (second == result) {
        if (first != second) {
            for (unsigned word = 0; word < 9; ++word) {
                scratch[word] = At<int>(second, word * 4);
            }
        }
        right = scratch;
    }

    At<float>(result, 0x00) =
        (NativeOperand(At<float>(right, 0x00)) * Wide(At<float>(left, 0x00)) +
         NativeOperand(At<float>(left, 0x04)) * Wide(At<float>(right, 0x0c))) +
        NativeOperand(At<float>(left, 0x08)) * Wide(At<float>(right, 0x18));
    At<float>(result, 0x04) =
        (NativeOperand(At<float>(right, 0x1c)) * Wide(At<float>(left, 0x08)) +
         NativeOperand(At<float>(left, 0x00)) * Wide(At<float>(right, 0x04))) +
        NativeOperand(At<float>(right, 0x10)) * Wide(At<float>(left, 0x04));
    At<float>(result, 0x08) =
        (NativeOperand(At<float>(right, 0x20)) * Wide(At<float>(left, 0x08)) +
         NativeOperand(At<float>(left, 0x00)) * Wide(At<float>(right, 0x08))) +
        NativeOperand(At<float>(right, 0x14)) * Wide(At<float>(left, 0x04));

    At<float>(result, 0x0c) =
        (NativeOperand(At<float>(left, 0x10)) * Wide(At<float>(right, 0x0c)) +
         NativeOperand(At<float>(right, 0x00)) * Wide(At<float>(left, 0x0c))) +
        NativeOperand(At<float>(left, 0x14)) * Wide(At<float>(right, 0x18));
    At<float>(result, 0x10) =
        (NativeOperand(At<float>(right, 0x1c)) * Wide(At<float>(left, 0x14)) +
         NativeOperand(At<float>(right, 0x10)) * Wide(At<float>(left, 0x10))) +
        NativeOperand(At<float>(right, 0x04)) * Wide(At<float>(left, 0x0c));
    At<float>(result, 0x14) =
        (NativeOperand(At<float>(right, 0x20)) * Wide(At<float>(left, 0x14)) +
         NativeOperand(At<float>(right, 0x14)) * Wide(At<float>(left, 0x10))) +
        NativeOperand(At<float>(right, 0x08)) * Wide(At<float>(left, 0x0c));

    At<float>(result, 0x18) =
        (NativeOperand(At<float>(right, 0x18)) * Wide(At<float>(left, 0x20)) +
         NativeOperand(At<float>(right, 0x00)) * Wide(At<float>(left, 0x18))) +
        NativeOperand(At<float>(left, 0x1c)) * Wide(At<float>(right, 0x0c));
    At<float>(result, 0x1c) =
        (NativeOperand(At<float>(left, 0x18)) * Wide(At<float>(right, 0x04)) +
         NativeOperand(At<float>(right, 0x1c)) * Wide(At<float>(left, 0x20))) +
        NativeOperand(At<float>(right, 0x10)) * Wide(At<float>(left, 0x1c));
    At<float>(result, 0x20) =
        (NativeOperand(At<float>(left, 0x18)) * Wide(At<float>(right, 0x08)) +
         NativeOperand(At<float>(right, 0x20)) * Wide(At<float>(left, 0x20))) +
        NativeOperand(At<float>(right, 0x14)) * Wide(At<float>(left, 0x1c));
}

// geom2.cpp: original 0x00466520
static void RotatePoint(const float* point, const void* matrix, float* result) {
    const float p0 = NativeOperand(point[0]);
    const float p1 = NativeOperand(point[1]);
    const float p2 = NativeOperand(point[2]);
    result[0] = p2 * NativeOperand(At<float>(matrix, 0x20)) + p1 * NativeOperand(At<float>(matrix, 0x10)) +
                p0 * NativeOperand(At<float>(matrix, 0x00));
    result[1] = p2 * NativeOperand(At<float>(matrix, 0x24)) + p1 * NativeOperand(At<float>(matrix, 0x14)) +
                p0 * NativeOperand(At<float>(matrix, 0x04));
    result[2] = p2 * NativeOperand(At<float>(matrix, 0x28)) + p1 * NativeOperand(At<float>(matrix, 0x18)) +
                p0 * NativeOperand(At<float>(matrix, 0x08));
    At<unsigned>(result, 0xc) = At<unsigned>(point, 0xc);
}

// geom2.cpp: original 0x0045f960
static void MergeRange2D(float* low, float* high, const float* otherLow,
                  const float* otherHigh) {
    const float lowX = NativeOperand(low[0]) < NativeOperand(otherLow[0]) ? NativeOperand(low[0]) : NativeOperand(otherLow[0]);
    const float lowY = NativeOperand(low[1]) < NativeOperand(otherLow[1]) ? NativeOperand(low[1]) : NativeOperand(otherLow[1]);
    const float highX = NativeOperand(high[0]) > NativeOperand(otherHigh[0]) ? NativeOperand(high[0]) : NativeOperand(otherHigh[0]);
    const float highY = NativeOperand(high[1]) > NativeOperand(otherHigh[1]) ? NativeOperand(high[1]) : NativeOperand(otherHigh[1]);
    low[0] = lowX;
    low[1] = lowY;
    high[0] = highX;
    high[1] = highY;
}

// geom2.cpp: original 0x00767e70
static void LerpFourAndThree(const float* firstFrom, const float* firstTo,
                      const float* secondFrom, const float* secondTo,
                      float fraction, float* firstResult,
                      float* secondResult) {
    firstResult[0] = (NativeOperand(firstTo[0]) - NativeOperand(firstFrom[0])) * fraction + NativeOperand(firstFrom[0]);
    firstResult[1] = (NativeOperand(firstTo[1]) - NativeOperand(firstFrom[1])) * fraction + NativeOperand(firstFrom[1]);
    firstResult[2] = (NativeOperand(firstTo[2]) - NativeOperand(firstFrom[2])) * fraction + NativeOperand(firstFrom[2]);
    firstResult[3] = (NativeOperand(firstTo[3]) - NativeOperand(firstFrom[3])) * fraction + NativeOperand(firstFrom[3]);
    secondResult[0] = (NativeOperand(secondTo[0]) - NativeOperand(secondFrom[0])) * fraction + NativeOperand(secondFrom[0]);
    secondResult[1] = (NativeOperand(secondTo[1]) - NativeOperand(secondFrom[1])) * fraction + NativeOperand(secondFrom[1]);
    secondResult[2] = (NativeOperand(secondTo[2]) - NativeOperand(secondFrom[2])) * fraction + NativeOperand(secondFrom[2]);
}

// geom2.cpp: original 0x0045f590
static void NormaliseFourIntoThree(float* result, const float* source) {
    using Accumulator = ::nfs::math::Calculation;
    auto round = [](Accumulator value) { return RoundCalculation<Real>(value); };
    const Accumulator x = source[0], y = source[1], z = source[2], w = source[3];
    const auto xy = round(round(x * x) + round(y * y));
    const auto sum = round(round(xy + round(z * z)) + round(w * w));
    // 0x45f5b5..0x45f5d0 keeps both the length and reciprocal in registers.
    const auto length = round(::nfs::SquareRoot(sum));
    if (length == 0) {
        result[0] = 1;
        result[1] = result[2] = 0;
        return;
    }
    const auto inverse = round(1 / length);
    result[0] = StoreCalculation32(round(inverse * x));
    result[1] = StoreCalculation32(round(y * inverse));
    result[2] = StoreCalculation32(round(z * inverse));
}

// geom2.cpp: original 0x005c63a0
static void FillTransformedPoints(int count, const float* point, const void* matrix,
                           const float* offset, void* result,
                           unsigned stride) {
    char* out = static_cast<char*>(result);
    for (; count != 0; --count, out += stride) {
        *reinterpret_cast<float*>(out + 0x0) =
            NativeOperand(At<float>(matrix, 0x18)) * NativeOperand(point[2]) +
            NativeOperand(point[0]) * NativeOperand(At<float>(matrix, 0x00)) +
            NativeOperand(At<float>(matrix, 0x0c)) * NativeOperand(point[1]) + NativeOperand(offset[0]);
        *reinterpret_cast<float*>(out + 0x4) =
            NativeOperand(At<float>(matrix, 0x1c)) * NativeOperand(point[2]) +
            NativeOperand(point[0]) * NativeOperand(At<float>(matrix, 0x04)) +
            NativeOperand(At<float>(matrix, 0x10)) * NativeOperand(point[1]) + NativeOperand(offset[1]);
        *reinterpret_cast<float*>(out + 0x8) =
            NativeOperand(At<float>(matrix, 0x20)) * NativeOperand(point[2]) +
            NativeOperand(point[0]) * NativeOperand(At<float>(matrix, 0x08)) +
            NativeOperand(At<float>(matrix, 0x14)) * NativeOperand(point[1]) + NativeOperand(offset[2]);
    }
}

// geom22.cpp: original 0x0045e4d0
static Calculation fDeterminant(const void* rows) {
    const Calculation pairA =
        NativeOperand(At<float>(rows, 0x24)) * Wide(At<float>(rows, 0x30));
    const Calculation pairB =
        NativeOperand(At<float>(rows, 0x34)) * Wide(At<float>(rows, 0x2c));
    const Calculation pairC =
        NativeOperand(At<float>(rows, 0x20)) * Wide(At<float>(rows, 0x38));
    const Calculation pairD =
        NativeOperand(At<float>(rows, 0x3c)) * Wide(At<float>(rows, 0x28));

    Calculation total =
        NativeOperand(At<float>(rows, 0x18)) * Wide(At<float>(rows, 0x0c)) * pairA -
        NativeOperand(At<float>(rows, 0x1c)) * Wide(At<float>(rows, 0x08)) * pairA;

    total -= NativeOperand(At<float>(rows, 0x0c)) * Wide(At<float>(rows, 0x30)) *
             NativeOperand(At<float>(rows, 0x28)) * NativeOperand(At<float>(rows, 0x14));

    total += (NativeOperand(At<float>(rows, 0x1c)) * Wide(At<float>(rows, 0x28)) *
                  NativeOperand(At<float>(rows, 0x04)) +
              NativeOperand(At<float>(rows, 0x08)) * Wide(At<float>(rows, 0x2c)) *
                  NativeOperand(At<float>(rows, 0x14))) *
             NativeOperand(At<float>(rows, 0x30));

    total -= NativeOperand(At<float>(rows, 0x18)) * Wide(At<float>(rows, 0x2c)) *
             NativeOperand(At<float>(rows, 0x30)) * NativeOperand(At<float>(rows, 0x04));

    total -= NativeOperand(At<float>(rows, 0x34)) * Wide(At<float>(rows, 0x18)) *
             NativeOperand(At<float>(rows, 0x0c)) * NativeOperand(At<float>(rows, 0x20));

    total += (NativeOperand(At<float>(rows, 0x10)) * Wide(At<float>(rows, 0x0c)) *
                  NativeOperand(At<float>(rows, 0x28)) +
              NativeOperand(At<float>(rows, 0x1c)) * Wide(At<float>(rows, 0x08)) *
                  NativeOperand(At<float>(rows, 0x20))) *
             NativeOperand(At<float>(rows, 0x34));

    total -= NativeOperand(At<float>(rows, 0x34)) * Wide(At<float>(rows, 0x1c)) *
             NativeOperand(At<float>(rows, 0x00)) * NativeOperand(At<float>(rows, 0x28));

    total -= NativeOperand(At<float>(rows, 0x10)) * Wide(At<float>(rows, 0x08)) * pairB;

    total += pairC * NativeOperand(At<float>(rows, 0x0c)) * NativeOperand(At<float>(rows, 0x14));

    total += pairB * NativeOperand(At<float>(rows, 0x18)) * NativeOperand(At<float>(rows, 0x00));

    total -= pairC * NativeOperand(At<float>(rows, 0x1c)) * NativeOperand(At<float>(rows, 0x04));

    total -= NativeOperand(At<float>(rows, 0x24)) * Wide(At<float>(rows, 0x10)) *
             NativeOperand(At<float>(rows, 0x0c)) * NativeOperand(At<float>(rows, 0x38));

    total += (NativeOperand(At<float>(rows, 0x24)) * Wide(At<float>(rows, 0x1c)) *
                  NativeOperand(At<float>(rows, 0x00)) +
              NativeOperand(At<float>(rows, 0x10)) * Wide(At<float>(rows, 0x2c)) *
                  NativeOperand(At<float>(rows, 0x04))) *
             NativeOperand(At<float>(rows, 0x38));

    total -= NativeOperand(At<float>(rows, 0x2c)) * Wide(At<float>(rows, 0x38)) *
             NativeOperand(At<float>(rows, 0x00)) * NativeOperand(At<float>(rows, 0x14));

    total -= NativeOperand(At<float>(rows, 0x08)) * Wide(At<float>(rows, 0x20)) *
             NativeOperand(At<float>(rows, 0x3c)) * NativeOperand(At<float>(rows, 0x14));

    total += (NativeOperand(At<float>(rows, 0x18)) * Wide(At<float>(rows, 0x20)) *
                  NativeOperand(At<float>(rows, 0x04)) +
              NativeOperand(At<float>(rows, 0x24)) * Wide(At<float>(rows, 0x10)) *
                  NativeOperand(At<float>(rows, 0x08))) *
             NativeOperand(At<float>(rows, 0x3c));

    total -= NativeOperand(At<float>(rows, 0x24)) * Wide(At<float>(rows, 0x18)) *
             NativeOperand(At<float>(rows, 0x3c)) * NativeOperand(At<float>(rows, 0x00));

    total -= pairD * NativeOperand(At<float>(rows, 0x10)) * NativeOperand(At<float>(rows, 0x04));

    total += pairD * NativeOperand(At<float>(rows, 0x00)) * NativeOperand(At<float>(rows, 0x14));

    return total;
}

// geom23.cpp: original 0x005dc3e0
static float SmallestPositiveInRow(const void* self, int row) {
    const int count = At<int>(self, 0x4504);
    const char* entries =
        reinterpret_cast<const char*>(self) + 0x90 + row * 0x194;

    Calculation best = NativeOperand(At<float>(entries, 0x00));

    for (int index = 1; index < count; ++index) {
        const float value =
            NativeOperand(At<float>(entries, static_cast<unsigned>(index) * 4));
        if (value > (0.0f) && value < best) { best = value; }
    }

    return best;
}

// geom23.cpp: original 0x005dc530
static float LargestPositiveInRow(const void* self, int row) {
    const int count = At<int>(self, 0x4504);
    const char* entries =
        reinterpret_cast<const char*>(self) + 0x90 + row * 0x194;

    Calculation best = NativeOperand(At<float>(entries, 0x00));

    for (int index = 1; index < count; ++index) {
        const float value =
            NativeOperand(At<float>(entries, static_cast<unsigned>(index) * 4));
        if (value > (0.0f) && value > best) { best = value; }
    }

    return best;
}

// geom27.cpp: original 0x0045e300
static void InvertAffine(void* result, const void* source) {
    const float leadLead = NativeOperand(At<float>(source, 0x00));
    const float leadAcross = NativeOperand(At<float>(source, 0x04));
    const float leadThrough = NativeOperand(At<float>(source, 0x08));
    const float acrossLead = NativeOperand(At<float>(source, 0x10));
    const float acrossAcross = NativeOperand(At<float>(source, 0x14));
    const float acrossThrough = NativeOperand(At<float>(source, 0x18));
    const float throughLead = NativeOperand(At<float>(source, 0x20));
    const float throughAcross = NativeOperand(At<float>(source, 0x24));
    const float throughThrough = NativeOperand(At<float>(source, 0x28));
    const float placeLead = NativeOperand(At<float>(source, 0x30));
    const float placeAcross = NativeOperand(At<float>(source, 0x34));
    const float placeThrough = NativeOperand(At<float>(source, 0x38));

    const Calculation firstCofactor =
        acrossAcross * Wide(throughThrough) - throughAcross * Wide(acrossThrough);
    const float secondCofactor = Narrow(throughThrough * Wide(acrossLead) -
                                        throughLead * Wide(acrossThrough));
    const float thirdCofactor = Narrow(throughAcross * Wide(acrossLead) -
                                       throughLead * Wide(acrossAcross));

    At<int>(result, 0x0c) = 0;

    const Calculation determinant =
        (firstCofactor * leadLead - secondCofactor * Wide(leadAcross)) +
        thirdCofactor * Wide(leadThrough);
    const float reciprocal = Narrow((1.0f) / determinant);

    const float inverseLeadLead = Narrow(firstCofactor * reciprocal);
    At<float>(result, 0x00) = inverseLeadLead;

    const float inverseLeadAcross = Narrow(-(
        (throughThrough * Wide(leadAcross) - throughAcross * Wide(leadThrough)) *
        reciprocal));
    At<float>(result, 0x04) = inverseLeadAcross;

    const float inverseLeadThrough = Narrow(
        (acrossThrough * Wide(leadAcross) - acrossAcross * Wide(leadThrough)) *
        reciprocal);
    At<float>(result, 0x08) = inverseLeadThrough;

    const float inverseAcrossLead = Narrow(-(secondCofactor * Wide(reciprocal)));
    At<float>(result, 0x10) = inverseAcrossLead;

    const float inverseAcrossAcross = Narrow(
        (throughThrough * Wide(leadLead) - throughLead * Wide(leadThrough)) *
        reciprocal);

    At<int>(result, 0x1c) = 0;
    At<int>(result, 0x2c) = 0;
    At<unsigned>(result, 0x3c) = 0x3f800000u;

    At<float>(result, 0x14) = inverseAcrossAcross;

    const float inverseAcrossThrough = Narrow(
        -((acrossThrough * Wide(leadLead) - acrossLead * Wide(leadThrough)) *
          reciprocal));
    At<float>(result, 0x18) = inverseAcrossThrough;

    const float inverseThroughLead = Narrow(thirdCofactor * Wide(reciprocal));
    At<float>(result, 0x20) = inverseThroughLead;

    const float inverseThroughAcross = Narrow(
        -((throughAcross * Wide(leadLead) - throughLead * Wide(leadAcross)) *
          reciprocal));
    At<float>(result, 0x24) = inverseThroughAcross;

    const Calculation inverseThroughThrough =
        (leadLead * Wide(acrossAcross) - acrossLead * Wide(leadAcross)) *
        reciprocal;
    At<float>(result, 0x28) = inverseThroughThrough;

    At<float>(result, 0x30) =
        -((inverseThroughLead * Wide(placeThrough) +
           inverseAcrossLead * Wide(placeAcross)) +
          inverseLeadLead * Wide(placeLead));
    At<float>(result, 0x34) =
        -((inverseThroughAcross * Wide(placeThrough) +
           inverseAcrossAcross * Wide(placeAcross)) +
          inverseLeadAcross * Wide(placeLead));
    At<float>(result, 0x38) =
        -((inverseThroughThrough * placeThrough +
           inverseAcrossThrough * Wide(placeAcross)) +
          inverseLeadThrough * Wide(placeLead));
}

// geom3.cpp: original 0x005cabd0
static void UntranslateAndRotate(const float* point, const void* matrix,
                          float* result) {
    const float p0 = NativeOperand(point[0]);
    const float p1 = NativeOperand(point[1]);
    const float p2 = NativeOperand(point[2]);
    result[0] = NativeOperand(At<float>(matrix, 0x20)) * p2 + NativeOperand(At<float>(matrix, 0x10)) * p1 +
                p0 * NativeOperand(At<float>(matrix, 0x00)) - NativeOperand(At<float>(matrix, 0x30));
    result[1] = NativeOperand(At<float>(matrix, 0x04)) * p0 + NativeOperand(At<float>(matrix, 0x24)) * p2 +
                NativeOperand(At<float>(matrix, 0x14)) * p1 - NativeOperand(At<float>(matrix, 0x34));
    result[2] = NativeOperand(At<float>(matrix, 0x08)) * p0 + NativeOperand(At<float>(matrix, 0x28)) * p2 +
                NativeOperand(At<float>(matrix, 0x18)) * p1 - NativeOperand(At<float>(matrix, 0x38));
    result[3] = NativeOperand(At<float>(matrix, 0x0c)) * p0 + NativeOperand(At<float>(matrix, 0x2c)) * p2 +
                NativeOperand(At<float>(matrix, 0x1c)) * p1 - NativeOperand(At<float>(matrix, 0x3c));
}

// geom3.cpp: original 0x0045f850
static void MergeRangeWithPoint2D(float* low, float* high, const float* point) {
    const float lowX = NativeOperand(low[0]) < NativeOperand(point[0]) ? NativeOperand(low[0]) : NativeOperand(point[0]);
    const float lowY = NativeOperand(low[1]) < NativeOperand(point[1]) ? NativeOperand(low[1]) : NativeOperand(point[1]);
    const float highX = NativeOperand(high[0]) > NativeOperand(point[0]) ? NativeOperand(high[0]) : NativeOperand(point[0]);
    const float highY = NativeOperand(high[1]) > NativeOperand(point[1]) ? NativeOperand(high[1]) : NativeOperand(point[1]);
    low[0] = lowX;
    low[1] = lowY;
    high[0] = highX;
    high[1] = highY;
}

// geom3.cpp: original 0x008251f0
static void ScaleAndAccumulate(int count, float scale, const float* source,
                        float* destination) {
    while ((count & 3) != 0) {
        destination[count - 1] =
            NativeOperand(source[count - 1]) * scale + NativeOperand(destination[count - 1]);
        if (--count == 0) {
            return;
        }
    }
    do {
        const float first = NativeOperand(source[count - 4]) * scale;
        const float second = NativeOperand(source[count - 3]) * scale;
        const float third = NativeOperand(source[count - 2]) * scale;
        const float fourth = NativeOperand(source[count - 1]) * scale;
        const float sumFirst = first + NativeOperand(destination[count - 4]);
        const float sumSecond = second + NativeOperand(destination[count - 3]);
        const float sumThird = third + NativeOperand(destination[count - 2]);
        const float sumFourth = fourth + NativeOperand(destination[count - 1]);
        destination[count - 4] = sumFirst;
        destination[count - 3] = sumSecond;
        destination[count - 1] = sumFourth;
        destination[count - 2] = sumThird;
        count -= 4;
    } while (count > 0);
}

// geom3.cpp: original 0x0045fde0
static int PointInsideGrownBox(const float* low, const float* high,
                        const float* point, float margin) {
    for (unsigned index = 0; index < 3; ++index) {
        if (NativeOperand(low[index]) - margin > NativeOperand(point[index])) {
            return 0;
        }
        if (margin + NativeOperand(high[index]) < NativeOperand(point[index])) {
            return 0;
        }
    }
    return 1;
}

// geom3.cpp: original 0x00762f80
static bool SegmentInsideSphere(const void* self, const float* ends) {
    const float radius = NativeOperand(At<float>(self, 0x2c));
    const float squared = radius * radius;

    for (unsigned end = 0; end < 2; ++end) {
        const float* const point = ends + end * 4;
        const float dx = NativeOperand(point[0]) - NativeOperand(At<float>(self, 0x20));
        const float dy = NativeOperand(point[1]) - NativeOperand(At<float>(self, 0x24));
        const float dz = NativeOperand(point[2]) - NativeOperand(At<float>(self, 0x28));
        if (!(dx * dx + dy * dy + dz * dz < squared)) {
            return false;
        }
    }
    return true;
}

// geom3.cpp: original 0x0045f510
static void NormaliseThreeScaled(float* result, const float* source, float scale) {
    if (NormalizeExtreme(result, source, 3, scale)) return;
    const float length =
        SquareRoot(NativeOperand(source[0]) * NativeOperand(source[0]) + NativeOperand(source[1]) * NativeOperand(source[1]) +
                   NativeOperand(source[2]) * NativeOperand(source[2])) /
        scale;
    if (length == (0.0f)) {
        result[0] = scale;
        At<unsigned>(result, 0x4) = 0;
        At<unsigned>(result, 0x8) = 0;
        return;
    }
    const float inverse = (1.0f) / length;
    result[0] = inverse * NativeOperand(source[0]);
    result[1] = NativeOperand(source[1]) * inverse;
    result[2] = NativeOperand(source[2]) * inverse;
}

// geom3.cpp: original 0x00767640
static void ClosestPointOnLineXZ(const float* point, const float* origin,
                          const float* target, float* result) {
    const float alongX = NativeOperand(target[0]) - NativeOperand(origin[0]);
    const float alongZ = NativeOperand(target[2]) - NativeOperand(origin[2]);
    volatile float slot = alongZ;
    const float alongZRounded = slot;
    const float lengthSquared = alongZ * alongZ + alongX * alongX;

    float fraction;
    if (lengthSquared > (0.000001f)) {
        fraction = ((NativeOperand(point[2]) - NativeOperand(origin[2])) * alongZRounded +
                    (NativeOperand(point[0]) - NativeOperand(origin[0])) * alongX) /
                   lengthSquared;
    } else {
        fraction = (0.0f);
    }

    const float z = alongZRounded * fraction + NativeOperand(origin[2]);
    const float x = alongX * fraction + NativeOperand(origin[0]);
    At<unsigned>(result, 0x4) = 0;
    result[0] = x;
    result[2] = z;
}

// geom3.cpp: original 0x0045faf0
static Calculation LargestOverhang2D(const float* first, const float* second,
                              const float* point) {
    const float x = NativeOperand(point[0]);
    const float y = NativeOperand(point[1]);

    Calculation largest = NativeOperand(first[0]) - Wide(x);
    volatile float slot = NativeOperand(first[1]) - y;
    float candidate = slot;
    if (!(largest > candidate)) {
        largest = candidate;
    }
    slot = x - NativeOperand(second[0]);
    candidate = slot;
    if (!(largest > candidate)) {
        largest = candidate;
    }
    slot = y - NativeOperand(second[1]);
    candidate = slot;
    if (!(largest > candidate)) {
        largest = candidate;
    }
    return largest;
}

// geom4.cpp: original 0x00825310
static void ConvertShortsToFloats(int count, const short* source,
                           float* destination) {
    while ((count & 7) != 0) {
        destination[count - 1] = static_cast<float>(source[count - 1]);
        if (--count == 0) {
            return;
        }
    }
    do {
        const float first = static_cast<float>(source[count - 8]);
        const float second = static_cast<float>(source[count - 7]);
        const float third = static_cast<float>(source[count - 6]);
        const float fourth = static_cast<float>(source[count - 5]);
        const float fifth = static_cast<float>(source[count - 4]);
        const float sixth = static_cast<float>(source[count - 3]);
        const float seventh = static_cast<float>(source[count - 2]);
        const float eighth = static_cast<float>(source[count - 1]);
        destination[count - 8] = first;
        destination[count - 2] = seventh;
        destination[count - 3] = sixth;
        destination[count - 4] = fifth;
        destination[count - 5] = fourth;
        destination[count - 6] = third;
        destination[count - 7] = second;
        destination[count - 1] = eighth;
        count -= 8;
    } while (count > 0);
}

// geom4.cpp: original 0x00766fd0
static bool SphereOverlapsColumn(const float* point, float radius,
                                      const void* body) {
    const float dx = NativeOperand(point[0]) - NativeOperand(At<float>(body, 0x30));
    const float dz = NativeOperand(point[2]) - NativeOperand(At<float>(body, 0x38));
    if (!(radius * radius > dz * dz + dx * dx)) {
        return false;
    }

    const float half = NativeOperand(At<float>(body, 0x14)) * (0.5f);
    if (!(NativeOperand(At<float>(body, 0x34)) - half <= radius + NativeOperand(point[1]))) {
        return false;
    }
    return half + NativeOperand(At<float>(body, 0x34)) > NativeOperand(point[1]) - radius;
}

// geom4.cpp: original 0x00767050
static bool ExtentsOverlapColumn(const float* point, float radius,
                                      float above, float below,
                                      const void* body) {
    const float dx = NativeOperand(point[0]) - NativeOperand(At<float>(body, 0x30));
    const float dz = NativeOperand(point[2]) - NativeOperand(At<float>(body, 0x38));
    if (!(radius * radius > dz * dz + dx * dx)) {
        return false;
    }

    const float half = NativeOperand(At<float>(body, 0x14)) * (0.5f);
    if (!(NativeOperand(At<float>(body, 0x34)) - half <= above + NativeOperand(point[1]))) {
        return false;
    }
    return half + NativeOperand(At<float>(body, 0x34)) > NativeOperand(point[1]) - below;
}

// geom4.cpp: original 0x00699fb0


// geom4.cpp: original 0x006e9390
static void GuardedDifferenceAndInverseSquare(const float* from, const float* to,
                                float* inverse, float* difference) {
    difference[0] = NativeOperand(to[0]) - NativeOperand(from[0]);
    difference[1] = NativeOperand(to[1]) - NativeOperand(from[1]);
    difference[2] = NativeOperand(to[2]) - NativeOperand(from[2]);

    const float dx = NativeOperand(difference[0]);
    const float dy = NativeOperand(difference[1]);
    const float dz = NativeOperand(difference[2]);
    const float sum = dx * dx + dy * dy + dz * dz;

    if (sum == (0.0f)) {
        At<unsigned>(inverse, 0) = 0;
        return;
    }
    *inverse = (1.0f) / sum;
}

// geom4.cpp: original 0x00763f10
static void GuardedPlanarDifferenceAndInverseSquare(const float* from, const float* to,
                                      float* inverse, float* difference) {
    difference[0] = NativeOperand(to[0]) - NativeOperand(from[0]);
    difference[1] = NativeOperand(to[1]) - NativeOperand(from[1]);
    const float dz = NativeOperand(to[2]) - NativeOperand(from[2]);
    At<unsigned>(difference, 0x4) = 0;
    difference[2] = dz;

    // 763F3B/763F3E reload the stored float32 differences before squaring;
    // the squared sum remains at x87 width until the reciprocal store.
    const volatile float* const rounded = difference;
    const float storedZ = NativeOperand(rounded[2]);
    const float dx = NativeOperand(rounded[0]);
    const Calculation sum = static_cast<Calculation>(dx) * dx +
                            static_cast<Calculation>(storedZ) * storedZ;

    if (sum > (0.0f)) {
        *inverse = (1.0f) / sum;
        return;
    }
    At<unsigned>(inverse, 0) = 0;
}

// geom4.cpp: original 0x0073dfe0
static void AccumulateScaledPlanarRows(float* destination, const float* source,
                                float scale) {
    static const unsigned kOffsets[] = {0x00, 0x04, 0x10, 0x14,
                                        0x20, 0x24, 0x30, 0x34};
    for (unsigned index = 0; index < 8; ++index) {
        At<float>(destination, kOffsets[index]) =
            scale * NativeOperand(At<float>(source, kOffsets[index])) +
            NativeOperand(At<float>(destination, kOffsets[index]));
    }
}

// geom4.cpp: original 0x0073b790
static void AdvanceBothPointsAlongDelta(void* self, float step) {
    const auto& pair = *static_cast<const PointPairDelta*>(self);
    float* const first = pair.first;
    float* const second = pair.second;
    const float* const delta = pair.delta;

    first[0] = step * NativeOperand(delta[0]) + NativeOperand(first[0]);
    second[0] = step * NativeOperand(delta[0]) + NativeOperand(second[0]);
    first[1] = step * NativeOperand(delta[1]) + NativeOperand(first[1]);
    second[1] = step * NativeOperand(delta[1]) + NativeOperand(second[1]);
    first[2] = step * NativeOperand(delta[2]) + NativeOperand(first[2]);
    second[2] = step * NativeOperand(delta[2]) + NativeOperand(second[2]);
}

// geom4.cpp: original 0x0045fe60
static int BoxContainsBox(const float* low, const float* high, const float* innerLow,
                   const float* innerHigh) {
    for (unsigned index = 0; index < 3; ++index) {
        if (!(NativeOperand(innerLow[index]) >= NativeOperand(low[index]))) {
            return 0;
        }
        if (!(NativeOperand(innerHigh[index]) <= NativeOperand(high[index]))) {
            return 0;
        }
    }
    return 1;
}

// geom4.cpp: original 0x0045fed0
static int BoxesOverlap(const float* low, const float* high, const float* otherLow,
                 const float* otherHigh) {
    for (unsigned index = 0; index < 3; ++index) {
        if (!(NativeOperand(otherLow[index]) < NativeOperand(high[index]))) {
            return 0;
        }
        if (!(NativeOperand(otherHigh[index]) > NativeOperand(low[index]))) {
            return 0;
        }
    }
    return 1;
}

// geom5.cpp: original 0x00564fb0
static Calculation MapBetweenBounds(float low, float high, float first, float second,
                             float value) {
    if (value > low && value < high) {
        return (Wide(value) - low) / (Wide(high) - low) *
                   (Wide(second) - first) +
               first;
    }
    if (!(value <= low) && value >= high) {
        return second;
    }
    return first;
}

// geom5.cpp: original 0x0046d200
static bool FieldPairWithinTolerance(const void* first, int firstIndex,
                              const void* second, int secondIndex) {
    float leading = NativeOperand(At<float>(first, 0x64 + firstIndex * 4)) -
                    NativeOperand(At<float>(second, 0x64 + secondIndex * 4));
    if (leading < (0.0f)) {
        leading = -leading;
    }
    if (leading > (0.001f)) {
        return false;
    }

    float trailing = NativeOperand(At<float>(first, 0x6c + firstIndex * 4)) -
                     NativeOperand(At<float>(second, 0x6c + secondIndex * 4));
    if (trailing < (0.0f)) {
        trailing = -trailing;
    }
    return !(trailing > (0.001f));
}

// geom5.cpp: original 0x0045f420
static void NormalisePlanarScaled(float* result, const float* source, float scale) {
    if (NormalizeExtreme(result, source, 2, scale)) return;
    // The scaled length is rounded before anything is asked of it: `fstp DWORD
    // PTR [esp+0x8]` at 0x0045f43d parks it, the test at 0x0045f447 reloads it
    // and the divide at 0x0045f461 takes it from the same slot.
    volatile float slot =
        SquareRoot(NativeOperand(source[1]) * NativeOperand(source[1]) + NativeOperand(source[0]) * NativeOperand(source[0])) / scale;
    const float length = slot;

    if (length == (0.0f)) {
        At<unsigned>(result, 0x0) = 0x3f800000;
        At<unsigned>(result, 0x4) = 0;
        return;
    }

    const float inverse = (1.0f) / length;
    result[0] = inverse * NativeOperand(source[0]);
    result[1] = inverse * NativeOperand(source[1]);
}

// geom6.cpp: original 0x00767a20
static float ProjectionFractionOnSegment(const float* point, const void* segment) {
    const float* const start = static_cast<const float*>(segment);
    const float along0 = NativeOperand(start[4]) - NativeOperand(start[0]);
    const float along1 = NativeOperand(start[5]) - NativeOperand(start[1]);
    const float along2 = NativeOperand(start[6]) - NativeOperand(start[2]);

    const float to0 = NativeOperand(point[0]) - NativeOperand(start[0]);
    const float to1 = NativeOperand(point[1]) - NativeOperand(start[1]);
    const float to2 = NativeOperand(point[2]) - NativeOperand(start[2]);

    const float projection = to2 * along2 + to0 * along0 + to1 * along1;
    const float lengthSquared =
        along2 * along2 + along0 * along0 + along1 * along1;
    return projection / lengthSquared;
}

// geom6.cpp: original 0x0045f3c0
static void NormalisePlanar(float* result, const float* source) {
#if defined(__x86_64__)
    // Each square has already quieted its operand before FADDP selects the
    // larger payload. That root then dominates both FMULS output operands.
    unsigned first, second;
    __builtin_memcpy(&first, source, 4);
    __builtin_memcpy(&second, source + 1, 4);
    const bool firstNan = (first & 0x7fffffffu) > 0x7f800000u;
    const bool secondNan = (second & 0x7fffffffu) > 0x7f800000u;
    if (firstNan || secondNan) {
        first |= 0x400000u;
        second |= 0x400000u;
        unsigned selected = firstNan ? first : second;
        if (firstNan && secondNan &&
            ((second & 0x7fffffffu) > (first & 0x7fffffffu) ||
             ((second & 0x7fffffffu) == (first & 0x7fffffffu) && second < first)))
            selected = second;
        __builtin_memcpy(result, &selected, 4);
        __builtin_memcpy(result + 1, &selected, 4);
        return;
    }
    using WideValue = ::nfs::math::Calculation;
    const auto round = [](WideValue value) {
        return ::nfs::math::RoundCalculation<Real>(value);
    };
    const WideValue y = source[1], x = source[0];
    const WideValue squared = round(round(y * y) + round(x * x));
    const float length = ::nfs::math::StoreCalculation32(
        round(::nfs::SquareRoot(squared)));
    if (length == 0) {
        At<unsigned>(result, 0) = 0x3f800000u;
        At<unsigned>(result, 4) = 0;
        return;
    }
    // The FST32 length is the only narrowed intermediate. FDIVS and both
    // products retain the x87 exponent range even when PC selects 24 bits.
    const WideValue inverse = round(WideValue(1) / length);
    result[0] = ::nfs::math::StoreCalculation32(round(inverse * WideValue(source[0])));
    result[1] = ::nfs::math::StoreCalculation32(round(inverse * y));
    return;
#else
    if (NormalizeExtreme(result, source, 2)) return;
    volatile float slot =
        SquareRoot(NativeOperand(source[1]) * NativeOperand(source[1]) + NativeOperand(source[0]) * NativeOperand(source[0]));
    const float length = slot;

    if (length == (0.0f)) {
        At<unsigned>(result, 0x0) = 0x3f800000;
        At<unsigned>(result, 0x4) = 0;
        return;
    }

    // FDIVS at 45F3FD stays wide through both products.
    const Calculation inverse = Calculation(1.0f) / length;
    result[0] = inverse * NativeOperand(source[0]);
    result[1] = inverse * NativeOperand(source[1]);
#endif
}

// geom6.cpp: original 0x0048da30
static float AngleBetweenVectors(const float* first, const float* second) {
    const float cross0 = NativeOperand(second[2]) * NativeOperand(first[1]) - NativeOperand(first[2]) * NativeOperand(second[1]);
    const float cross1 = NativeOperand(first[2]) * NativeOperand(second[0]) - NativeOperand(second[2]) * NativeOperand(first[0]);
    const float cross2 = NativeOperand(first[0]) * NativeOperand(second[1]) - NativeOperand(second[0]) * NativeOperand(first[1]);

    const float length =
        SquareRoot(NativeOperand(cross2) * cross2 + NativeOperand(cross1) * cross1 + NativeOperand(cross0) * cross0);
    const float dot = NativeOperand(first[0]) * NativeOperand(second[0]) + NativeOperand(first[2]) * NativeOperand(second[2]) +
                      NativeOperand(first[1]) * NativeOperand(second[1]);
    return ArcTangent(length, dot);
}

// geom6.cpp: original 0x005c6340
static void RotateThroughSquareMatrix(int count, const float* source,
                               const void* matrix, float* result) {
    int remaining = count;
    do {
        --remaining;
        result[0] = NativeOperand(At<float>(matrix, 0x18)) * NativeOperand(source[2]) +
                    (NativeOperand(At<float>(matrix, 0x0c)) * NativeOperand(source[1]) +
                     NativeOperand(source[0]) * NativeOperand(At<float>(matrix, 0x00)));
        result[1] = NativeOperand(source[2]) * NativeOperand(At<float>(matrix, 0x1c)) +
                    (NativeOperand(At<float>(matrix, 0x10)) * NativeOperand(source[1]) +
                     NativeOperand(source[0]) * NativeOperand(At<float>(matrix, 0x04)));
        result[2] = NativeOperand(At<float>(matrix, 0x20)) * NativeOperand(source[2]) +
                    (NativeOperand(At<float>(matrix, 0x14)) * NativeOperand(source[1]) +
                     NativeOperand(At<float>(matrix, 0x08)) * NativeOperand(source[0]));
    } while (remaining != 0);
}

// geom6.cpp: original 0x0045f760
static int FourComponentsWithinTolerance(const float* first, const float* second,
                                  float tolerance) {
    for (unsigned index = 0; index < 4; ++index) {
        if (Absolute(NativeOperand(first[index]) - NativeOperand(second[index])) > tolerance) {
            return 0;
        }
    }
    return 1;
}

// geom6.cpp: original 0x006c9510
static bool PointInsideSixPlanes(const void* self, const void* sphere) {
    const float radius = NativeOperand(At<float>(sphere, 0x0c));

    const auto* const planes =
        static_cast<const float (*)[4]>(self);
    bool inside = true;
    for (unsigned index = 0; index < 6 && inside; ++index) {
        const auto& plane = planes[index];
        const float distance =
            plane[2] * NativeOperand(At<float>(sphere, 0x08)) +
            plane[0] * NativeOperand(At<float>(sphere, 0x00)) +
            NativeOperand(At<float>(sphere, 0x04)) * plane[1] +
            plane[3] + radius;
        inside = distance >= (0.0f);
    }
    return inside;
}

// geom7.cpp: original 0x005158b0
static bool PointInsideSpannedBox(float x, float y, const float* corner,
                           const float* span) {
    float lowX = NativeOperand(corner[0]);
    float highX = NativeOperand(corner[0]) + NativeOperand(span[0]);
    if (lowX > highX) {
        const float swap = lowX;
        lowX = highX;
        highX = swap;
    }

    float lowY = NativeOperand(corner[1]);
    float highY = NativeOperand(corner[1]) + NativeOperand(span[1]);
    if (lowY > highY) {
        const float swap = lowY;
        lowY = highY;
        highY = swap;
    }

    if (!(x >= lowX)) {
        return false;
    }
    if (!(x <= highX)) {
        return false;
    }
    if (!(y >= lowY)) {
        return false;
    }
    return y <= highY;
}

// geom7.cpp: original 0x005b6980
static void NormaliseSum(float* result, const float* first, const float* second) {
    const float x = NativeOperand(first[0]) + NativeOperand(second[0]);
    const float y = NativeOperand(first[1]) + NativeOperand(second[1]);
    const float z = NativeOperand(first[2]) + NativeOperand(second[2]);
    const float square = z * z + x * x + y * y;

    if (square < (0.00001f)) {
        result[0] = (0.0f);
        result[1] = (0.0f);
        result[2] = (1.0f);
        return;
    }

    const float inverse = (1.0f) / SquareRoot(square);
    result[0] = inverse * x;
    result[1] = inverse * y;
    result[2] = inverse * z;
}

// geom7.cpp: original 0x005c9ce0
static float SquaredDistanceToLine(const float* point, const float* origin,
                            const float* target) {
    const float dx = NativeOperand(target[0]) - NativeOperand(origin[0]);
    const float dy = NativeOperand(target[1]) - NativeOperand(origin[1]);
    const float dz = NativeOperand(target[2]) - NativeOperand(origin[2]);

    const float ex = NativeOperand(point[0]) - NativeOperand(origin[0]);
    const float ey = NativeOperand(point[1]) - NativeOperand(origin[1]);
    const float ez = NativeOperand(point[2]) - NativeOperand(origin[2]);

    const float fraction =
        (ez * dz + ey * dy + ex * dx) / (dz * dz + dy * dy + dx * dx);

    const float u = ex - fraction * dx;
    const float v = ey - fraction * dy;
    const float w = ez - fraction * dz;
    return w * w + v * v + u * u;
}

// geom7.cpp: original 0x0048db70
static void PerpendicularToLargestAxis(const float* source, float* result) {
    const float first = Absolute(NativeOperand(source[0]));
    const float second = Absolute(NativeOperand(source[1]));
    const float third = Absolute(NativeOperand(source[2]));

    if (first > second && first > third) {
        result[0] = NativeOperand(source[2]) + NativeOperand(source[1]);
        result[1] = -NativeOperand(source[0]);
        result[2] = -NativeOperand(source[0]);
        return;
    }
    if (second > first && second > third) {
        result[1] = NativeOperand(source[2]) + NativeOperand(source[0]);
        result[2] = -NativeOperand(source[1]);
        result[0] = -NativeOperand(source[1]);
        return;
    }
    result[2] = NativeOperand(source[1]) + NativeOperand(source[0]);
    result[0] = -NativeOperand(source[2]);
    result[1] = -NativeOperand(source[2]);
}

// geom7.cpp: original 0x006be4c0
static void ScaleSixteenFields(float* values, float scale) {
    for (int index = 0; index < 16; ++index) {
        values[index] = scale * NativeOperand(values[index]);
    }
}

// geom7.cpp: original 0x00493480
static void TransformPointsStrided(const void* matrix, int count,
                                         const void* source, int sourceStride,
                                         void* destination,
                                         int destinationStride) {
    if (count == 0) {
        return;
    }
    if (sourceStride == 0) {
        sourceStride = 0x10;
    }
    if (destinationStride == 0) {
        destinationStride = 0xc;
    }

    const char* from = static_cast<const char*>(source);
    char* to = static_cast<char*>(destination);

    do {
        const float* const s = reinterpret_cast<const float*>(from);
        float* const d = reinterpret_cast<float*>(to);

        d[0] = NativeOperand(At<float>(matrix, 0x10)) * NativeOperand(s[1]) + NativeOperand(At<float>(matrix, 0x20)) * NativeOperand(s[2]) +
               NativeOperand(At<float>(matrix, 0x00)) * NativeOperand(s[0]) + NativeOperand(s[3]) * NativeOperand(At<float>(matrix, 0x30));
        d[1] = NativeOperand(s[2]) * NativeOperand(At<float>(matrix, 0x24)) + NativeOperand(At<float>(matrix, 0x04)) * NativeOperand(s[0]) +
               NativeOperand(At<float>(matrix, 0x14)) * NativeOperand(s[1]) + NativeOperand(At<float>(matrix, 0x34)) * NativeOperand(s[3]);
        d[2] = NativeOperand(At<float>(matrix, 0x18)) * NativeOperand(s[1]) + NativeOperand(At<float>(matrix, 0x38)) * NativeOperand(s[3]) +
               NativeOperand(At<float>(matrix, 0x28)) * NativeOperand(s[2]) + NativeOperand(At<float>(matrix, 0x08)) * NativeOperand(s[0]);

        from += sourceStride;
        to += destinationStride;
    } while (--count != 0);
}

// geom7.cpp: original 0x0045e240


// geom7.cpp: original 0x004931b0
static void TransformFourVectors(const void* matrix, int count,
                                       const float* source,
                                       float* destination) {
    if (count == 0) {
        return;
    }

    if (source == destination) {
        do {
            const float first = NativeOperand(At<float>(matrix, 0x30)) * NativeOperand(source[3]) +
                                NativeOperand(At<float>(matrix, 0x10)) * NativeOperand(source[1]) +
                                NativeOperand(At<float>(matrix, 0x00)) * NativeOperand(source[0]) +
                                NativeOperand(At<float>(matrix, 0x20)) * NativeOperand(source[2]);
            const float second = NativeOperand(At<float>(matrix, 0x34)) * NativeOperand(source[3]) +
                                 NativeOperand(At<float>(matrix, 0x24)) * NativeOperand(source[2]) +
                                 NativeOperand(At<float>(matrix, 0x04)) * NativeOperand(source[0]) +
                                 NativeOperand(source[1]) * NativeOperand(At<float>(matrix, 0x14));
            const float third = NativeOperand(At<float>(matrix, 0x18)) * NativeOperand(source[1]) +
                                NativeOperand(At<float>(matrix, 0x38)) * NativeOperand(source[3]) +
                                NativeOperand(At<float>(matrix, 0x28)) * NativeOperand(source[2]) +
                                NativeOperand(At<float>(matrix, 0x08)) * NativeOperand(source[0]);
            const float fourth = NativeOperand(source[2]) * NativeOperand(At<float>(matrix, 0x2c)) +
                                 NativeOperand(At<float>(matrix, 0x0c)) * NativeOperand(source[0]) +
                                 NativeOperand(At<float>(matrix, 0x1c)) * NativeOperand(source[1]) +
                                 NativeOperand(At<float>(matrix, 0x3c)) * NativeOperand(source[3]);

            destination[0] = first;
            destination[1] = second;
            destination[2] = third;
            destination[3] = fourth;

            source += 4;
            destination += 4;
        } while (--count != 0);
        return;
    }

    do {
        destination[0] = NativeOperand(source[0]) * NativeOperand(At<float>(matrix, 0x00)) +
                         NativeOperand(At<float>(matrix, 0x30)) * NativeOperand(source[3]) +
                         NativeOperand(At<float>(matrix, 0x20)) * NativeOperand(source[2]) +
                         NativeOperand(At<float>(matrix, 0x10)) * NativeOperand(source[1]);
        destination[1] = NativeOperand(At<float>(matrix, 0x04)) * NativeOperand(source[0]) +
                         NativeOperand(At<float>(matrix, 0x34)) * NativeOperand(source[3]) +
                         NativeOperand(At<float>(matrix, 0x24)) * NativeOperand(source[2]) +
                         NativeOperand(source[1]) * NativeOperand(At<float>(matrix, 0x14));
        destination[2] = NativeOperand(At<float>(matrix, 0x18)) * NativeOperand(source[1]) +
                         NativeOperand(source[0]) * NativeOperand(At<float>(matrix, 0x08)) +
                         NativeOperand(At<float>(matrix, 0x38)) * NativeOperand(source[3]) +
                         NativeOperand(At<float>(matrix, 0x28)) * NativeOperand(source[2]);
        destination[3] = NativeOperand(source[3]) * NativeOperand(At<float>(matrix, 0x3c)) +
                         NativeOperand(source[2]) * NativeOperand(At<float>(matrix, 0x2c)) +
                         NativeOperand(At<float>(matrix, 0x0c)) * NativeOperand(source[0]) +
                         NativeOperand(At<float>(matrix, 0x1c)) * NativeOperand(source[1]);

        source += 4;
        destination += 4;
    } while (--count != 0);
}

// geom8.cpp: original 0x0045fd30
static void MergeRangeWithRange(float* low, float* high, const float* otherLow,
                         const float* otherHigh) {
    const float lowX = NativeOperand(otherLow[0]);
    const float lowY = NativeOperand(otherLow[1]);
    const float lowZ = NativeOperand(otherLow[2]);
    const float highX = NativeOperand(otherHigh[0]);
    const float highY = NativeOperand(otherHigh[1]);
    const float highZ = NativeOperand(otherHigh[2]);

    if (lowX < NativeOperand(low[0])) {
        low[0] = lowX;
    }
    if (lowY < NativeOperand(low[1])) {
        low[1] = lowY;
    }
    if (lowZ < NativeOperand(low[2])) {
        low[2] = lowZ;
    }

    if (highX > NativeOperand(high[0])) {
        high[0] = highX;
    }
    if (highY > NativeOperand(high[1])) {
        high[1] = highY;
    }
    if (highZ > NativeOperand(high[2])) {
        high[2] = highZ;
    }
}

// geom8.cpp: original 0x00493330
static void TransformPointsStridedToFour(const void* matrix, int count,
                                               const void* source,
                                               int sourceStride,
                                               void* destination,
                                               int destinationStride) {
    if (count == 0) {
        return;
    }
    if (sourceStride == 0) {
        sourceStride = 0xc;
    }
    if (destinationStride == 0) {
        destinationStride = 0x10;
    }

    const char* from = static_cast<const char*>(source);
    char* to = static_cast<char*>(destination);

    do {
        const float* const s = reinterpret_cast<const float*>(from);
        float* const d = reinterpret_cast<float*>(to);

        d[0] = NativeOperand(At<float>(matrix, 0x10)) * NativeOperand(s[1]) + NativeOperand(At<float>(matrix, 0x00)) * NativeOperand(s[0]) +
               NativeOperand(s[2]) * NativeOperand(At<float>(matrix, 0x20)) + NativeOperand(At<float>(matrix, 0x30));
        d[1] = NativeOperand(At<float>(matrix, 0x04)) * NativeOperand(s[0]) + NativeOperand(At<float>(matrix, 0x24)) * NativeOperand(s[2]) +
               NativeOperand(s[1]) * NativeOperand(At<float>(matrix, 0x14)) + NativeOperand(At<float>(matrix, 0x34));
        d[2] = NativeOperand(At<float>(matrix, 0x08)) * NativeOperand(s[0]) + NativeOperand(At<float>(matrix, 0x28)) * NativeOperand(s[2]) +
               NativeOperand(s[1]) * NativeOperand(At<float>(matrix, 0x18)) + NativeOperand(At<float>(matrix, 0x38));
        d[3] = NativeOperand(At<float>(matrix, 0x0c)) * NativeOperand(s[0]) + NativeOperand(At<float>(matrix, 0x2c)) * NativeOperand(s[2]) +
               NativeOperand(s[1]) * NativeOperand(At<float>(matrix, 0x1c)) + NativeOperand(At<float>(matrix, 0x3c));

        from += sourceStride;
        to += destinationStride;
    } while (--count != 0);
}

// geom8.cpp: original 0x00496c10
static void LerpFourAndNormalise(const float* from, const float* to,
                                       float* result, float fraction) {
    // Which of the six intermediates the original rounds is not a detail: it
    // spells out the whole body. The first two stay wide in x87 registers,
    // the third goes out with `fstp` (0x00496C37) and comes back rounded, and
    // the fourth goes out with `fst` (0x00496C48) -- rounded in memory, still
    // wide on the stack -- so its square is the wide copy times the rounded
    // one. The reciprocal is stored the same way at 0x00496C6E: the first
    // component is scaled by the wide copy and the other three by the rounded
    // one. Written plainly, all six stay wide and the answer drifts by a unit
    // in the last place, which is what the stand caught.
    const Calculation x = (NativeOperand(to[0]) - NativeOperand(from[0])) * fraction + NativeOperand(from[0]);
    const Calculation y = (NativeOperand(to[1]) - NativeOperand(from[1])) * fraction + NativeOperand(from[1]);
    volatile float zSlot = (NativeOperand(to[2]) - NativeOperand(from[2])) * fraction + NativeOperand(from[2]);
    const float z = zSlot;
    const Calculation wide = (NativeOperand(to[3]) - NativeOperand(from[3])) * fraction + NativeOperand(from[3]);
    volatile float wSlot = wide;
    const float w = wSlot;

    const Calculation inverseWide =
        (1.0f) / SquareRoot(wide * w + Wide(z) * z + y * y + x * x);
    volatile float inverseSlot = inverseWide;
    const float inverse = inverseSlot;

    result[0] = inverseWide * x;
    result[1] = inverse * y;
    result[2] = inverse * z;
    result[3] = inverse * w;
}

// geom8.cpp: original 0x004935c0
static void RotateVectorByMatrix(const void* matrix, const float* source,
                                       float* destination) {
    if (source == destination) {
        const float first = NativeOperand(At<float>(matrix, 0x20)) * NativeOperand(source[2]) +
                            NativeOperand(At<float>(matrix, 0x10)) * NativeOperand(source[1]) +
                            NativeOperand(source[0]) * NativeOperand(At<float>(matrix, 0x00));
        const float second = NativeOperand(At<float>(matrix, 0x04)) * NativeOperand(source[0]) +
                             NativeOperand(At<float>(matrix, 0x24)) * NativeOperand(source[2]) +
                             NativeOperand(At<float>(matrix, 0x14)) * NativeOperand(source[1]);
        const float third = NativeOperand(At<float>(matrix, 0x08)) * NativeOperand(source[0]) +
                            NativeOperand(At<float>(matrix, 0x28)) * NativeOperand(source[2]) +
                            NativeOperand(At<float>(matrix, 0x18)) * NativeOperand(source[1]);

        destination[0] = first;
        destination[1] = second;
        destination[2] = third;
        return;
    }

    destination[0] = NativeOperand(At<float>(matrix, 0x20)) * NativeOperand(source[2]) +
                     NativeOperand(At<float>(matrix, 0x10)) * NativeOperand(source[1]) +
                     NativeOperand(source[0]) * NativeOperand(At<float>(matrix, 0x00));
    destination[1] = NativeOperand(At<float>(matrix, 0x04)) * NativeOperand(source[0]) +
                     NativeOperand(At<float>(matrix, 0x24)) * NativeOperand(source[2]) +
                     NativeOperand(At<float>(matrix, 0x14)) * NativeOperand(source[1]);
    destination[2] = NativeOperand(At<float>(matrix, 0x08)) * NativeOperand(source[0]) +
                     NativeOperand(At<float>(matrix, 0x28)) * NativeOperand(source[2]) +
                     NativeOperand(At<float>(matrix, 0x18)) * NativeOperand(source[1]);
}

// geom9.cpp: original 0x005c68e0
static void AccumulateFourthTimesVector(const void* rows, const float* vector,
                                 float* result) {
    for (unsigned row = 0; row < 4; ++row) {
        const unsigned base = row * 0x10;
        result[base / 4 + 0] =
            NativeOperand(At<float>(rows, base + 0x0c)) * NativeOperand(vector[0]) + NativeOperand(At<float>(rows, base));
        result[base / 4 + 1] = NativeOperand(At<float>(rows, base + 0x0c)) * NativeOperand(vector[1]) +
                               NativeOperand(At<float>(rows, base + 0x04));
        result[base / 4 + 2] = NativeOperand(At<float>(rows, base + 0x0c)) * NativeOperand(vector[2]) +
                               NativeOperand(At<float>(rows, base + 0x08));
        result[base / 4 + 3] = NativeOperand(At<float>(rows, base + 0x0c)) * NativeOperand(vector[3]);
    }
}

// geom9.cpp: original 0x00493850
static void TransformPointByMatrix(const void* matrix,
                                         const float* source,
                                         float* destination) {
    const float first = ((NativeOperand(At<float>(matrix, 0x20)) * NativeOperand(source[2]) +
                          NativeOperand(At<float>(matrix, 0x10)) * NativeOperand(source[1])) +
                         NativeOperand(source[0]) * NativeOperand(At<float>(matrix, 0x00))) +
                        NativeOperand(At<float>(matrix, 0x30));

    if (source != destination) {
        destination[0] = first;
        destination[1] = ((NativeOperand(At<float>(matrix, 0x04)) * NativeOperand(source[0]) +
                           NativeOperand(At<float>(matrix, 0x24)) * NativeOperand(source[2])) +
                          NativeOperand(At<float>(matrix, 0x14)) * NativeOperand(source[1])) +
                         NativeOperand(At<float>(matrix, 0x34));
        destination[2] = ((NativeOperand(At<float>(matrix, 0x08)) * NativeOperand(source[0]) +
                           NativeOperand(At<float>(matrix, 0x28)) * NativeOperand(source[2])) +
                          NativeOperand(At<float>(matrix, 0x18)) * NativeOperand(source[1])) +
                         NativeOperand(At<float>(matrix, 0x38));
        return;
    }

    const float second = ((NativeOperand(At<float>(matrix, 0x04)) * NativeOperand(source[0]) +
                           NativeOperand(At<float>(matrix, 0x24)) * NativeOperand(source[2])) +
                          NativeOperand(At<float>(matrix, 0x14)) * NativeOperand(source[1])) +
                         NativeOperand(At<float>(matrix, 0x34));
    const float third = ((NativeOperand(At<float>(matrix, 0x08)) * NativeOperand(source[0]) +
                          NativeOperand(At<float>(matrix, 0x28)) * NativeOperand(source[2])) +
                         NativeOperand(At<float>(matrix, 0x18)) * NativeOperand(source[1])) +
                        NativeOperand(At<float>(matrix, 0x38));

    destination[0] = first;
    destination[1] = second;
    destination[2] = third;
}

// geom9.cpp: original 0x005c69e0
static void TransformPointThroughMatrix(const float* source, const void* matrix,
                                 float* destination) {
    const float first = ((NativeOperand(At<float>(matrix, 0x10)) * NativeOperand(source[1]) +
                          NativeOperand(At<float>(matrix, 0x20)) * NativeOperand(source[2])) +
                         NativeOperand(source[0]) * NativeOperand(At<float>(matrix, 0x00))) +
                        NativeOperand(At<float>(matrix, 0x30));

    if (source != destination) {
        destination[0] = first;
        destination[1] = ((NativeOperand(At<float>(matrix, 0x04)) * NativeOperand(source[0]) +
                           NativeOperand(At<float>(matrix, 0x14)) * NativeOperand(source[1])) +
                          NativeOperand(At<float>(matrix, 0x24)) * NativeOperand(source[2])) +
                         NativeOperand(At<float>(matrix, 0x34));
        destination[2] = ((NativeOperand(At<float>(matrix, 0x08)) * NativeOperand(source[0]) +
                           NativeOperand(At<float>(matrix, 0x18)) * NativeOperand(source[1])) +
                          NativeOperand(At<float>(matrix, 0x28)) * NativeOperand(source[2])) +
                         NativeOperand(At<float>(matrix, 0x38));
        return;
    }

    const float second = ((NativeOperand(At<float>(matrix, 0x04)) * NativeOperand(source[0]) +
                           NativeOperand(At<float>(matrix, 0x14)) * NativeOperand(source[1])) +
                          NativeOperand(At<float>(matrix, 0x24)) * NativeOperand(source[2])) +
                         NativeOperand(At<float>(matrix, 0x34));
    const float third = ((NativeOperand(At<float>(matrix, 0x08)) * NativeOperand(source[0]) +
                          NativeOperand(At<float>(matrix, 0x18)) * NativeOperand(source[1])) +
                         NativeOperand(At<float>(matrix, 0x28)) * NativeOperand(source[2])) +
                        NativeOperand(At<float>(matrix, 0x38));

    destination[0] = first;
    destination[1] = second;
    destination[2] = third;
}

// geom9.cpp: original 0x0045ff40
static Calculation LargestGapEitherSide(const float* upper, const float* lower,
                                 const float* middle) {
    const float first = NativeOperand(middle[0]);
    const float second = NativeOperand(middle[1]);
    const float third = NativeOperand(middle[2]);

    Calculation largest = NativeOperand(upper[0]) - static_cast<Calculation>(first);

    // Every candidate goes down as a float before it is looked at: the same
    // slot `[esp+0x18]` is written by `fstp` and read by `fcom` five times
    // over (0x0045ff6a, 0x0045ff86, 0x0045ffa4, 0x0045ffc0, 0x0045ffdc), and
    // it is the slot, not the extended difference, that replaces the running
    // largest. A named float would keep the extended value at -O3.
    volatile float slot = NativeOperand(upper[1]) - second;
    float candidate = slot;
    if (!(largest > candidate)) {
        largest = candidate;
    }
    slot = NativeOperand(upper[2]) - third;
    candidate = slot;
    if (!(largest > candidate)) {
        largest = candidate;
    }
    slot = first - NativeOperand(lower[0]);
    candidate = slot;
    if (!(largest > candidate)) {
        largest = candidate;
    }
    slot = second - NativeOperand(lower[1]);
    candidate = slot;
    if (!(largest > candidate)) {
        largest = candidate;
    }
    slot = third - NativeOperand(lower[2]);
    candidate = slot;
    if (!(largest > candidate)) {
        largest = candidate;
    }
    return largest;
}

// matops.cpp: original 0x00401710, 0x004019e0
static void MakeIdentity4x4(float* matrix) {
    unsigned* const cell = reinterpret_cast<unsigned*>(matrix);
    const unsigned one = 0x3f800000u;
    cell[0xf] = one;
    cell[0xa] = one;
    cell[0x5] = one;
    cell[0x0] = one;
    cell[0xe] = 0u;
    cell[0xd] = 0u;
    cell[0xc] = 0u;
    cell[0xb] = 0u;
    cell[0x9] = 0u;
    cell[0x8] = 0u;
    cell[0x7] = 0u;
    cell[0x6] = 0u;
    cell[0x4] = 0u;
    cell[0x3] = 0u;
    cell[0x2] = 0u;
    cell[0x1] = 0u;
}

// matops.cpp: original 0x005c72d0
static void AddScaledToEach(int count, const float* source, const float* value,
                     float* result) {
    float ratio = (0.0f);
    float key = NativeOperand(source[3]) - (1.0f);
    if (count <= 0) {
        return;
    }
    do {
        if (NativeOperand(value[3]) == NativeOperand(source[3])) {
            result[0] = NativeOperand(source[0]) + NativeOperand(value[0]);
            result[1] = NativeOperand(source[1]) + NativeOperand(value[1]);
            result[2] = NativeOperand(source[2]) + NativeOperand(value[2]);
        } else {
            if (!(key == NativeOperand(source[3]))) {
                ratio = NativeOperand(source[3]) / NativeOperand(value[3]);
                key = NativeOperand(source[3]);
            }
            result[0] = ratio * NativeOperand(value[0]) + NativeOperand(source[0]);
            result[1] = ratio * NativeOperand(value[1]) + NativeOperand(source[1]);
            result[2] = ratio * NativeOperand(value[2]) + NativeOperand(source[2]);
        }
        reinterpret_cast<unsigned*>(result)[3] =
            reinterpret_cast<const unsigned*>(source)[3];
        source += 4;
        result += 4;
    } while (--count != 0);
}

// matops.cpp: original 0x005cfc00
static bool PointInsideOutline(const float* point, int count, const unsigned* indices,
                        const void* vertices) {
    const char* const base = static_cast<const char*>(vertices);
    const float* p =
        reinterpret_cast<const float*>(base + indices[count - 1] * 16);
    const float* q = reinterpret_cast<const float*>(base + indices[0] * 16);
    if ((NativeOperand(p[2]) - NativeOperand(point[2])) * (NativeOperand(q[0]) - NativeOperand(point[0])) -
            (NativeOperand(q[2]) - NativeOperand(point[2])) * (NativeOperand(p[0]) - NativeOperand(point[0])) >
        (0.0f)) {
        return false;
    }
    for (int left = count - 1; left != 0; --left) {
        p = reinterpret_cast<const float*>(base + indices[0] * 16);
        q = reinterpret_cast<const float*>(base + indices[1] * 16);
        if ((NativeOperand(p[2]) - NativeOperand(point[2])) * (NativeOperand(q[0]) - NativeOperand(point[0])) -
                (NativeOperand(q[2]) - NativeOperand(point[2])) * (NativeOperand(p[0]) - NativeOperand(point[0])) >
            (0.0f)) {
            return false;
        }
        ++indices;
    }
    return true;
}

// matops.cpp: original 0x005ce080
static bool PointInsideTriangle(const float* point, const float* first,
                         const float* second, const float* third) {
    const float toSecond = NativeOperand(second[0]) - NativeOperand(point[0]);
    const float toFirst = NativeOperand(first[0]) - NativeOperand(point[0]);
    // Each of the three turns has to come out at nought or below for the point
    // to be within. The test is written the way the original branches on the
    // stack word rather than as a plain "above nought": `test ah,0x41` with `jp`
    // leaves through the same door for a turn above nought and for one that
    // answers neither way, so a comparison against a not-a-number counts as
    // outside. The neighbouring outline walk branches on `je` in the same spot
    // and means the other thing by it, which is why this is spelled out.
    if (!((NativeOperand(first[2]) - NativeOperand(point[2])) * toSecond - (NativeOperand(second[2]) - NativeOperand(point[2])) * toFirst <=
          (0.0f))) {
        return false;
    }
    const float toThird = NativeOperand(third[0]) - NativeOperand(point[0]);
    if (!((NativeOperand(second[2]) - NativeOperand(point[2])) * toThird - (NativeOperand(third[2]) - NativeOperand(point[2])) * toSecond <=
          (0.0f))) {
        return false;
    }
    if (!((NativeOperand(third[2]) - NativeOperand(point[2])) * toFirst - (NativeOperand(first[2]) - NativeOperand(point[2])) * toThird <=
          (0.0f))) {
        return false;
    }
    return true;
}

// matops.cpp: original 0x00767990
static void ClosestPointOnLine(const float* point, const void* line, float* result) {
    const float dx = NativeOperand(At<float>(line, 0x10)) - NativeOperand(At<float>(line, 0x00));
    const float dy = NativeOperand(At<float>(line, 0x14)) - NativeOperand(At<float>(line, 0x04));
    const float dz = NativeOperand(At<float>(line, 0x18)) - NativeOperand(At<float>(line, 0x08));
    const float px = NativeOperand(point[0]) - NativeOperand(At<float>(line, 0x00));
    const float py = NativeOperand(point[1]) - NativeOperand(At<float>(line, 0x04));
    const float pz = NativeOperand(point[2]) - NativeOperand(At<float>(line, 0x08));
    const float t = ((pz * dz + px * dx) + py * dy) /
                    ((dz * dz + dx * dx) + dy * dy);
    result[0] = dx * t + NativeOperand(At<float>(line, 0x00));
    result[1] = dy * t + NativeOperand(At<float>(line, 0x04));
    result[2] = dz * t + NativeOperand(At<float>(line, 0x08));
}

// geom10.cpp
static void tCubic1D_ClampSecondDerivative(void* self, float limit) {
    auto* const cubic = static_cast<::nfs::camera::tCubic1D*>(self);
    const Calculation inverse = Wide((1.0f)) / cubic->field_24;
    const float doubled = cubic->field_14 + cubic->field_14;

    float leading = ((0.0f) * inverse * cubic->field_10 *
                         (6.0f) +
                     doubled) *
                    inverse * inverse;
    const float leadingSize = Absolute(leading);

    const Calculation trailing =
        (inverse * cubic->field_24 * cubic->field_10 *
             (6.0f) +
         doubled) *
        inverse * inverse;
    const Calculation trailingSize = Absolute(trailing);

    bool held = false;
    if (leadingSize > limit) {
        held = true;
        leading = leadingSize / leading * limit;
    }

    Calculation resolved;
    if (trailingSize > limit) {
        resolved = trailing / trailingSize * limit;
    } else if (!held) {
        return;
    } else {
        resolved = trailing;
    }

    const Calculation extent = cubic->field_24;
    const Calculation squared = extent * extent;
    const Calculation scaled = leading * squared;

    cubic->field_14 = (0.5f) * scaled;
    cubic->field_10 = (squared * resolved - scaled) * (0.16666667f);
}

// geom10.cpp
static void FillSixteenTapOffsets(unsigned width, unsigned height, void* out) {
    const Calculation across =
        (1.0f) / static_cast<Calculation>(width);
    const float down =
        (1.0f) / static_cast<Calculation>(height);

    const float first = (-1.5f) * across;
    const float second = (-0.5f) * across;
    const float third = (0.5f) * across;
    const float fourth = across * (1.5f);

    char* cursor = static_cast<char*>(out);
    for (int row = 0; row < 4; ++row) {
        const float offset =
            (static_cast<Calculation>(row) - (1.5f)) * down;

        At<float>(cursor, 0x00) = first;
        At<float>(cursor, 0x04) = offset;
        At<float>(cursor, 0x10) = second;
        At<float>(cursor, 0x14) = offset;
        At<float>(cursor, 0x20) = third;
        At<float>(cursor, 0x24) = offset;
        At<float>(cursor, 0x30) = fourth;
        At<float>(cursor, 0x34) = offset;

        cursor += 0x40;
    }
}

// geom11.cpp
static void UnpackSignedAndUnsignedQuads(const void* self,
                                               float* result) {
    result[0] = static_cast<int>(At<unsigned short>(self, 0x0)) *
                    (0.000030518044f) -
                (1.0f);
    result[1] = static_cast<int>(At<unsigned short>(self, 0x2)) *
                    (0.000030518044f) -
                (1.0f);
    result[2] = static_cast<int>(At<unsigned short>(self, 0x4)) *
                    (0.000030518044f) -
                (1.0f);
    result[3] = static_cast<int>(At<unsigned short>(self, 0x6)) *
                    (0.000030518044f) -
                (1.0f);

    result[4] = static_cast<int>(At<unsigned short>(self, 0x8)) *
                (0.000030518044f);
    result[5] = static_cast<int>(At<unsigned short>(self, 0xa)) *
                (0.000030518044f);
    result[6] = static_cast<int>(At<unsigned short>(self, 0xc)) *
                (0.000030518044f);
    result[7] = static_cast<int>(At<unsigned short>(self, 0xe)) *
                (0.000030518044f);
}

// geom11.cpp
static void TurnRowsAboutFirstAxis(const void* source, float turns, void* result) {
    const Calculation angle = Wide(turns) * (6.2831855f);
    const Calculation sine = Sine(angle);
    const Calculation cosine = Cosine(angle);

    for (unsigned row = 0; row < 4; ++row) {
        const unsigned base = row * 0x10;
        const float along = NativeOperand(At<float>(source, base + 0x04));

        At<unsigned>(result, base + 0x00) = At<unsigned>(source, base + 0x00);
        At<float>(result, base + 0x04) =
            along * cosine - sine * NativeOperand(At<float>(source, base + 0x08));
        At<float>(result, base + 0x08) =
            cosine * NativeOperand(At<float>(source, base + 0x08)) + along * sine;
        At<unsigned>(result, base + 0x0c) = At<unsigned>(source, base + 0x0c);
    }
}

// geom12.cpp
static void TurnRowsAboutSecondAxis(const void* source, float turns, void* result) {
    const Calculation angle = Wide(turns) * (6.2831855f);
    const Calculation sine = Sine(angle);
    const Calculation cosine = Cosine(angle);

    for (unsigned row = 0; row < 4; ++row) {
        const unsigned base = row * 0x10;
        const float along = NativeOperand(At<float>(source, base + 0x00));

        At<float>(result, base + 0x00) =
            sine * NativeOperand(At<float>(source, base + 0x08)) + along * cosine;
        At<unsigned>(result, base + 0x04) = At<unsigned>(source, base + 0x04);
        At<float>(result, base + 0x08) =
            cosine * NativeOperand(At<float>(source, base + 0x08)) - along * sine;
        At<unsigned>(result, base + 0x0c) = At<unsigned>(source, base + 0x0c);
    }
}

// geom11.cpp
static void TurnRowsAboutThirdAxis(const void* source, float turns, void* result) {
    const Calculation angle = Wide(turns) * (6.2831855f);
    const Calculation sine = Sine(angle);
    const Calculation cosine = Cosine(angle);

    for (unsigned row = 0; row < 4; ++row) {
        const unsigned base = row * 0x10;
        const float across = NativeOperand(At<float>(source, base + 0x00));

        At<float>(result, base + 0x00) =
            across * cosine - sine * NativeOperand(At<float>(source, base + 0x04));
        At<float>(result, base + 0x04) =
            cosine * NativeOperand(At<float>(source, base + 0x04)) + across * sine;
        At<unsigned>(result, base + 0x08) = At<unsigned>(source, base + 0x08);
        At<unsigned>(result, base + 0x0c) = At<unsigned>(source, base + 0x0c);
    }
}

// geom11.cpp
static Calculation SineByPolynomial(float angle) {
    Calculation value = angle;

    while (value > (6.2831855f)) {
        value -= (6.2831855f);
    }
    while (!(value >= (0.0f))) {
        value += (6.2831855f);
    }

    Calculation sign = (1.0f);
    if (value >= (3.1415927f)) {
        value -= (3.1415927f);
        sign = (-1.0f);
    }
    if (value >= (1.5707964f)) {
        value = (3.1415927f) - value;
    }

    const Calculation squared = value * value;
    const Calculation cubed = squared * value;
    const Calculation fifth = cubed * squared;
    const Calculation seventh = fifth * squared;

    Calculation sum = value - cubed * (0.16666657f);
    sum = sum + fifth * (0.0083330255f);
    sum = sum - seventh * (0.00019807414f);
    sum = sum + seventh * squared * (0.000002601887f);

    return sum * sign;
}

// geom3.cpp
static Calculation CosineOfAngle(float angle) {
    Calculation reduced = angle;
    while (reduced > (6.2831855f)) {
        reduced -= (6.2831855f);
    }

    const Calculation x2 = reduced * reduced;
    const Calculation x4 = x2 * x2;
    const Calculation x6 = x4 * x2;
    const Calculation x8 = x4 * x4;
    Calculation series = (1.0f) - x2 * (0.5f);
    series += x4 * (0.041666668f);
    series -= x6 * (0.0013888889f);
    series += x8 * (0.000024801588f);
    series -= x8 * x2 * (2.755732e-7f);
    series += x6 * x6 * trigonometric_series::kCosineTwelfth;
    return series;
}

// geom17.cpp
static void SineAndCosineFromWord(void* sine, void* cosine, unsigned short turn) {
    using Accumulator=::nfs::math::Calculation;
    const auto constant=[](unsigned bits)->Accumulator {
        volatile float stored=__builtin_bit_cast(float,bits);
        return stored;
    };
    const auto round=[](Accumulator value) {
        volatile Accumulator stored=RoundCalculation<Real>(value);
        return stored;
    };
    Accumulator angle=round(Accumulator(turn)*constant(0x38c90fdb));
    int sign=1;
    if(angle>=constant(0x4096cbe4)) angle=round(angle-constant(0x40c90fdb));
    else if(angle>=constant(0x3fc90fdb)) {angle=round(angle-constant(0x40490fdb));sign=-1;}
    const auto squared=round(angle*angle),cubed=round(squared*angle);
    const float fourth=StoreCalculation32(round(squared*squared));
    const auto fifth=round(cubed*squared);
    const float sixth=StoreCalculation32(round(Accumulator(fourth)*squared));
    const auto seventh=round(fifth*squared);
    const float eighth=StoreCalculation32(round(Accumulator(sixth)*squared));
    auto series=round(angle-round(cubed*constant(0x3e2aaaab)));
    series=round(series+round(fifth*constant(0x3c088889)));
    series=round(series-round(seventh*constant(0x39500d01)));
    series=round(series+round(round(seventh*squared)*constant(0x3638ef1d)));
    At<float>(sine,0)=StoreCalculation32(round(series*sign));
    series=round(1-round(constant(0x3f000000)*squared));
    series=round(series+round(Accumulator(fourth)*constant(0x3d2aaaab)));
    series=round(series-round(Accumulator(sixth)*constant(0x3ab60b61)));
    series=round(series+round(Accumulator(eighth)*constant(0x37d00d01)));
    series=round(series-round(round(Accumulator(eighth)*squared)*constant(0x3493f27e)));
    At<float>(cosine,0)=StoreCalculation32(round(series*sign));
}

// geom12.cpp
static Calculation TrapezoidWindow(float value, float centre,
                                        float width, float) {
    // Three slots of the original's own: `fst [esp+0x14]` at 0x0057341D keeps
    // the half-width wide AND rounds it, and the two edges land rounded at
    // 0x00573425 and 0x00573431. Every one of the six comparisons below reads
    // an edge back out of its slot, and both ramps divide by the rounded
    // half-width -- while the upper edge is built from the value the rounding
    // was taken from, not from the rounding.
    const Calculation scaled = Wide(width) * (0.5f);
    volatile float reachSlot = scaled;
    const float reach = reachSlot;
    volatile float upperSlot = centre + scaled;
    volatile float lowerSlot = centre - reach;
    const float upper = upperSlot;
    const float lower = lowerSlot;

    if (value < lower) { return (0.0f); }
    if (value > upper) { return (0.0f); }

    if (value >= lower && (centre - (1.5f)) > value) {
        return (value - lower) / reach;
    }

    if (!(value <= upper)) { return (1.0f); }
    if (!((centre + (1.5f)) < value)) {
        return (1.0f);
    }
    return (upper - value) / reach;
}

// geom32.cpp
static void MultiplyMatrices(void* result, const void* first, const void* second) {
    float cells[16];

    cells[0] =
        ((Product(NativeOperand(At<float>(first, 0x00)), NativeOperand(At<float>(second, 0x00))) +
          Product(NativeOperand(At<float>(second, 0x0c)), NativeOperand(At<float>(first, 0x30)))) +
         Product(NativeOperand(At<float>(second, 0x08)), NativeOperand(At<float>(first, 0x20)))) +
        Product(NativeOperand(At<float>(second, 0x04)), NativeOperand(At<float>(first, 0x10)));
    cells[1] =
        ((Product(NativeOperand(At<float>(first, 0x34)), NativeOperand(At<float>(second, 0x0c))) +
          Product(NativeOperand(At<float>(first, 0x04)), NativeOperand(At<float>(second, 0x00)))) +
         Product(NativeOperand(At<float>(second, 0x04)), NativeOperand(At<float>(first, 0x14)))) +
        Product(NativeOperand(At<float>(first, 0x24)), NativeOperand(At<float>(second, 0x08)));
    cells[2] =
        ((Product(NativeOperand(At<float>(first, 0x28)), NativeOperand(At<float>(second, 0x08))) +
          Product(NativeOperand(At<float>(first, 0x18)), NativeOperand(At<float>(second, 0x04)))) +
         Product(NativeOperand(At<float>(first, 0x08)), NativeOperand(At<float>(second, 0x00)))) +
        Product(NativeOperand(At<float>(second, 0x0c)), NativeOperand(At<float>(first, 0x38)));
    cells[3] =
        ((Product(NativeOperand(At<float>(first, 0x1c)), NativeOperand(At<float>(second, 0x04))) +
          Product(NativeOperand(At<float>(first, 0x3c)), NativeOperand(At<float>(second, 0x0c)))) +
         Product(NativeOperand(At<float>(second, 0x08)), NativeOperand(At<float>(first, 0x2c)))) +
        Product(NativeOperand(At<float>(second, 0x00)), NativeOperand(At<float>(first, 0x0c)));

    cells[4] =
        ((Product(NativeOperand(At<float>(second, 0x18)), NativeOperand(At<float>(first, 0x20))) +
          Product(NativeOperand(At<float>(first, 0x10)), NativeOperand(At<float>(second, 0x14)))) +
         Product(NativeOperand(At<float>(second, 0x1c)), NativeOperand(At<float>(first, 0x30)))) +
        Product(NativeOperand(At<float>(second, 0x10)), NativeOperand(At<float>(first, 0x00)));
    cells[5] =
        ((Product(NativeOperand(At<float>(second, 0x18)), NativeOperand(At<float>(first, 0x24))) +
          Product(NativeOperand(At<float>(second, 0x10)), NativeOperand(At<float>(first, 0x04)))) +
         Product(NativeOperand(At<float>(second, 0x14)), NativeOperand(At<float>(first, 0x14)))) +
        Product(NativeOperand(At<float>(second, 0x1c)), NativeOperand(At<float>(first, 0x34)));
    cells[6] =
        ((Product(NativeOperand(At<float>(second, 0x1c)), NativeOperand(At<float>(first, 0x38))) +
          Product(NativeOperand(At<float>(second, 0x18)), NativeOperand(At<float>(first, 0x28)))) +
         Product(NativeOperand(At<float>(first, 0x18)), NativeOperand(At<float>(second, 0x14)))) +
        Product(NativeOperand(At<float>(second, 0x10)), NativeOperand(At<float>(first, 0x08)));
    cells[7] =
        ((Product(NativeOperand(At<float>(first, 0x3c)), NativeOperand(At<float>(second, 0x1c))) +
          Product(NativeOperand(At<float>(second, 0x18)), NativeOperand(At<float>(first, 0x2c)))) +
         Product(NativeOperand(At<float>(second, 0x10)), NativeOperand(At<float>(first, 0x0c)))) +
        Product(NativeOperand(At<float>(first, 0x1c)), NativeOperand(At<float>(second, 0x14)));

    cells[8] =
        ((Product(NativeOperand(At<float>(second, 0x28)), NativeOperand(At<float>(first, 0x20))) +
          Product(NativeOperand(At<float>(second, 0x24)), NativeOperand(At<float>(first, 0x10)))) +
         Product(NativeOperand(At<float>(second, 0x2c)), NativeOperand(At<float>(first, 0x30)))) +
        Product(NativeOperand(At<float>(second, 0x20)), NativeOperand(At<float>(first, 0x00)));
    cells[9] =
        ((Product(NativeOperand(At<float>(second, 0x28)), NativeOperand(At<float>(first, 0x24))) +
          Product(NativeOperand(At<float>(second, 0x20)), NativeOperand(At<float>(first, 0x04)))) +
         Product(NativeOperand(At<float>(second, 0x24)), NativeOperand(At<float>(first, 0x14)))) +
        Product(NativeOperand(At<float>(second, 0x2c)), NativeOperand(At<float>(first, 0x34)));
    cells[10] =
        ((Product(NativeOperand(At<float>(second, 0x2c)), NativeOperand(At<float>(first, 0x38))) +
          Product(NativeOperand(At<float>(second, 0x28)), NativeOperand(At<float>(first, 0x28)))) +
         Product(NativeOperand(At<float>(first, 0x18)), NativeOperand(At<float>(second, 0x24)))) +
        Product(NativeOperand(At<float>(second, 0x20)), NativeOperand(At<float>(first, 0x08)));
    cells[11] =
        ((Product(NativeOperand(At<float>(first, 0x3c)), NativeOperand(At<float>(second, 0x2c))) +
          Product(NativeOperand(At<float>(second, 0x28)), NativeOperand(At<float>(first, 0x2c)))) +
         Product(NativeOperand(At<float>(second, 0x20)), NativeOperand(At<float>(first, 0x0c)))) +
        Product(NativeOperand(At<float>(first, 0x1c)), NativeOperand(At<float>(second, 0x24)));

    cells[12] =
        ((Product(NativeOperand(At<float>(second, 0x38)), NativeOperand(At<float>(first, 0x20))) +
          Product(NativeOperand(At<float>(second, 0x34)), NativeOperand(At<float>(first, 0x10)))) +
         Product(NativeOperand(At<float>(second, 0x3c)), NativeOperand(At<float>(first, 0x30)))) +
        Product(NativeOperand(At<float>(second, 0x30)), NativeOperand(At<float>(first, 0x00)));
    cells[13] =
        ((Product(NativeOperand(At<float>(second, 0x38)), NativeOperand(At<float>(first, 0x24))) +
          Product(NativeOperand(At<float>(second, 0x30)), NativeOperand(At<float>(first, 0x04)))) +
         Product(NativeOperand(At<float>(second, 0x34)), NativeOperand(At<float>(first, 0x14)))) +
        Product(NativeOperand(At<float>(second, 0x3c)), NativeOperand(At<float>(first, 0x34)));
    cells[14] =
        ((Product(NativeOperand(At<float>(second, 0x3c)), NativeOperand(At<float>(first, 0x38))) +
          Product(NativeOperand(At<float>(second, 0x38)), NativeOperand(At<float>(first, 0x28)))) +
         Product(NativeOperand(At<float>(first, 0x18)), NativeOperand(At<float>(second, 0x34)))) +
        Product(NativeOperand(At<float>(second, 0x30)), NativeOperand(At<float>(first, 0x08)));
    cells[15] =
        ((Product(NativeOperand(At<float>(first, 0x3c)), NativeOperand(At<float>(second, 0x3c))) +
          Product(NativeOperand(At<float>(second, 0x38)), NativeOperand(At<float>(first, 0x2c)))) +
         Product(NativeOperand(At<float>(second, 0x30)), NativeOperand(At<float>(first, 0x0c)))) +
        Product(NativeOperand(At<float>(first, 0x1c)), NativeOperand(At<float>(second, 0x34)));

    for (int index = 0; index < 16; ++index) {
        At<float>(result, static_cast<unsigned>(index) * 4) = NativeOperand(cells[index]);
    }
}

// geom33.cpp
static void MultiplyMatricesForward(const void* first, const void* second,
                             void* result) {
    float scratch[16];

    const bool aliases = result == first || result == second;
    float* const cells =
        aliases ? scratch : reinterpret_cast<float*>(result);

    cells[0] =
        ((Product(NativeOperand(At<float>(first, 0x00)), NativeOperand(At<float>(second, 0x00))) +
          Product(NativeOperand(At<float>(first, 0x0c)), NativeOperand(At<float>(second, 0x30)))) +
         Product(NativeOperand(At<float>(first, 0x08)), NativeOperand(At<float>(second, 0x20)))) +
        Product(NativeOperand(At<float>(second, 0x10)), NativeOperand(At<float>(first, 0x04)));
    cells[1] =
        ((Product(NativeOperand(At<float>(first, 0x00)), NativeOperand(At<float>(second, 0x04))) +
          Product(NativeOperand(At<float>(first, 0x0c)), NativeOperand(At<float>(second, 0x34)))) +
         Product(NativeOperand(At<float>(first, 0x04)), NativeOperand(At<float>(second, 0x14)))) +
        Product(NativeOperand(At<float>(second, 0x24)), NativeOperand(At<float>(first, 0x08)));
    cells[2] =
        ((Product(NativeOperand(At<float>(first, 0x08)), NativeOperand(At<float>(second, 0x28))) +
          Product(NativeOperand(At<float>(first, 0x00)), NativeOperand(At<float>(second, 0x08)))) +
         Product(NativeOperand(At<float>(second, 0x38)), NativeOperand(At<float>(first, 0x0c)))) +
        Product(NativeOperand(At<float>(second, 0x18)), NativeOperand(At<float>(first, 0x04)));
    cells[3] =
        ((Product(NativeOperand(At<float>(first, 0x0c)), NativeOperand(At<float>(second, 0x3c))) +
          Product(NativeOperand(At<float>(second, 0x0c)), NativeOperand(At<float>(first, 0x00)))) +
         Product(NativeOperand(At<float>(first, 0x08)), NativeOperand(At<float>(second, 0x2c)))) +
        Product(NativeOperand(At<float>(second, 0x1c)), NativeOperand(At<float>(first, 0x04)));

    cells[4] =
        ((Product(NativeOperand(At<float>(second, 0x30)), NativeOperand(At<float>(first, 0x1c))) +
          Product(NativeOperand(At<float>(second, 0x20)), NativeOperand(At<float>(first, 0x18)))) +
         Product(NativeOperand(At<float>(second, 0x10)), NativeOperand(At<float>(first, 0x14)))) +
        Product(NativeOperand(At<float>(first, 0x10)), NativeOperand(At<float>(second, 0x00)));
    cells[5] =
        ((Product(NativeOperand(At<float>(second, 0x24)), NativeOperand(At<float>(first, 0x18))) +
          Product(NativeOperand(At<float>(first, 0x1c)), NativeOperand(At<float>(second, 0x34)))) +
         Product(NativeOperand(At<float>(first, 0x14)), NativeOperand(At<float>(second, 0x14)))) +
        Product(NativeOperand(At<float>(first, 0x10)), NativeOperand(At<float>(second, 0x04)));
    cells[6] =
        ((Product(NativeOperand(At<float>(second, 0x28)), NativeOperand(At<float>(first, 0x18))) +
          Product(NativeOperand(At<float>(first, 0x10)), NativeOperand(At<float>(second, 0x08)))) +
         Product(NativeOperand(At<float>(second, 0x38)), NativeOperand(At<float>(first, 0x1c)))) +
        Product(NativeOperand(At<float>(second, 0x18)), NativeOperand(At<float>(first, 0x14)));
    cells[7] =
        ((Product(NativeOperand(At<float>(second, 0x0c)), NativeOperand(At<float>(first, 0x10))) +
          Product(NativeOperand(At<float>(second, 0x2c)), NativeOperand(At<float>(first, 0x18)))) +
         Product(NativeOperand(At<float>(second, 0x3c)), NativeOperand(At<float>(first, 0x1c)))) +
        Product(NativeOperand(At<float>(second, 0x1c)), NativeOperand(At<float>(first, 0x14)));

    cells[8] =
        ((Product(NativeOperand(At<float>(second, 0x30)), NativeOperand(At<float>(first, 0x2c))) +
          Product(NativeOperand(At<float>(second, 0x10)), NativeOperand(At<float>(first, 0x24)))) +
         Product(NativeOperand(At<float>(second, 0x20)), NativeOperand(At<float>(first, 0x28)))) +
        Product(NativeOperand(At<float>(first, 0x20)), NativeOperand(At<float>(second, 0x00)));
    cells[9] =
        ((Product(NativeOperand(At<float>(second, 0x24)), NativeOperand(At<float>(first, 0x28))) +
          Product(NativeOperand(At<float>(first, 0x2c)), NativeOperand(At<float>(second, 0x34)))) +
         Product(NativeOperand(At<float>(first, 0x24)), NativeOperand(At<float>(second, 0x14)))) +
        Product(NativeOperand(At<float>(first, 0x20)), NativeOperand(At<float>(second, 0x04)));
    cells[10] =
        ((Product(NativeOperand(At<float>(second, 0x28)), NativeOperand(At<float>(first, 0x28))) +
          Product(NativeOperand(At<float>(first, 0x20)), NativeOperand(At<float>(second, 0x08)))) +
         Product(NativeOperand(At<float>(second, 0x38)), NativeOperand(At<float>(first, 0x2c)))) +
        Product(NativeOperand(At<float>(second, 0x18)), NativeOperand(At<float>(first, 0x24)));
    cells[11] =
        ((Product(NativeOperand(At<float>(second, 0x0c)), NativeOperand(At<float>(first, 0x20))) +
          Product(NativeOperand(At<float>(second, 0x2c)), NativeOperand(At<float>(first, 0x28)))) +
         Product(NativeOperand(At<float>(second, 0x3c)), NativeOperand(At<float>(first, 0x2c)))) +
        Product(NativeOperand(At<float>(second, 0x1c)), NativeOperand(At<float>(first, 0x24)));

    cells[12] =
        ((Product(NativeOperand(At<float>(second, 0x30)), NativeOperand(At<float>(first, 0x3c))) +
          Product(NativeOperand(At<float>(second, 0x00)), NativeOperand(At<float>(first, 0x30)))) +
         Product(NativeOperand(At<float>(first, 0x38)), NativeOperand(At<float>(second, 0x20)))) +
        Product(NativeOperand(At<float>(first, 0x34)), NativeOperand(At<float>(second, 0x10)));
    cells[13] =
        ((Product(NativeOperand(At<float>(first, 0x34)), NativeOperand(At<float>(second, 0x14))) +
          Product(NativeOperand(At<float>(first, 0x3c)), NativeOperand(At<float>(second, 0x34)))) +
         Product(NativeOperand(At<float>(second, 0x04)), NativeOperand(At<float>(first, 0x30)))) +
        Product(NativeOperand(At<float>(first, 0x38)), NativeOperand(At<float>(second, 0x24)));
    cells[14] =
        ((Product(NativeOperand(At<float>(first, 0x38)), NativeOperand(At<float>(second, 0x28))) +
          Product(NativeOperand(At<float>(second, 0x38)), NativeOperand(At<float>(first, 0x3c)))) +
         Product(NativeOperand(At<float>(first, 0x34)), NativeOperand(At<float>(second, 0x18)))) +
        Product(NativeOperand(At<float>(first, 0x30)), NativeOperand(At<float>(second, 0x08)));
    cells[15] =
        ((Product(NativeOperand(At<float>(first, 0x34)), NativeOperand(At<float>(second, 0x1c))) +
          Product(NativeOperand(At<float>(second, 0x0c)), NativeOperand(At<float>(first, 0x30)))) +
         Product(NativeOperand(At<float>(first, 0x38)), NativeOperand(At<float>(second, 0x2c)))) +
        Product(NativeOperand(At<float>(second, 0x3c)), NativeOperand(At<float>(first, 0x3c)));

    if (aliases) {
        for (int index = 0; index < 16; ++index) {
            At<float>(result, static_cast<unsigned>(index) * 4) = NativeOperand(cells[index]);
        }
    }
}

// matops.cpp
static void UnpackNormalAndTangent(const unsigned short* self,
                                         float* result) {
    const float scale = (0.000030518044f);
    const float one = (1.0f);
    result[0] = Wide(self[0]) * scale - one;
    result[1] = Wide(self[1]) * scale - one;
    result[2] = Wide(self[2]) * scale - one;
    result[3] = Wide(self[3]) * scale;
    result[4] = Wide(self[4]) * scale;
    result[5] = Wide(self[5]) * scale;
}

// matops.cpp
static void UnpackByteIntoSlot(const unsigned char* self, unsigned index,
                                     float* result) {
    const float scale = (0.007843138f);
    const float one = (1.0f);
    result[2] = (0.0f);
    result[1] = (0.0f);
    result[0] = (0.0f);
    if (index == 0) {
        result[0] = Wide(self[0]) * scale - one;
    } else if (index == 1) {
        result[1] = Wide(self[0]) * scale - one;
    } else {
        result[2] = Wide(self[0]) * scale - one;
    }
    result[3] = Wide(self[1]) * scale - one;
}

// matops.cpp
static void UnpackColour(unsigned packed, float* result) {
    const float scale = (0.003921569f);
    result[0] = static_cast<float>((packed >> 24) & 0xffu) * scale;
    result[1] = static_cast<float>((packed >> 16) & 0xffu) * scale;
    result[2] = static_cast<float>((packed >> 8) & 0xffu) * scale;
    result[3] = static_cast<float>(packed & 0xffu) * scale;
}

// geom19.cpp
static void UnpackColourWithOffsets(unsigned packed, const void* shift,
                             const void* scale, const void* secondShift,
                             void* result) {
    const Calculation wideLead =
        FromUnsignedInt(static_cast<int>(packed >> 24)) * (0.003921569f);
    float first = Narrow(wideLead);
    float second = Narrow(
        FromUnsignedInt(static_cast<int>((packed >> 16) & 0xff)) *
        (0.003921569f));
    float third = Narrow(
        FromUnsignedInt(static_cast<int>((packed >> 8) & 0xff)) *
        (0.003921569f));
    float fourth = Narrow(FromUnsignedInt(static_cast<int>(packed & 0xff)) *
                          (0.003921569f));

    At<float>(result, 0x00) = first;
    At<float>(result, 0x04) = second;
    At<float>(result, 0x08) = third;
    At<float>(result, 0x0c) = fourth;

    if (shift != nullptr) {
        first = Narrow(wideLead + NativeOperand(At<float>(shift, 0x00)));
        second = Narrow(Wide(second) + NativeOperand(At<float>(shift, 0x04)));
        third = Narrow(Wide(third) + NativeOperand(At<float>(shift, 0x08)));
        fourth = Narrow(Wide(fourth) + NativeOperand(At<float>(shift, 0x0c)));

        At<float>(result, 0x00) = first;
        At<float>(result, 0x04) = second;
        At<float>(result, 0x08) = third;
        At<float>(result, 0x0c) = fourth;
    }

    if (scale != nullptr) {
        first = Narrow(NativeOperand(At<float>(scale, 0x00)) * Wide(first));
        second = Narrow(NativeOperand(At<float>(scale, 0x04)) * Wide(second));
        third = Narrow(NativeOperand(At<float>(scale, 0x08)) * Wide(third));
        fourth = Narrow(NativeOperand(At<float>(scale, 0x0c)) * Wide(fourth));

        At<float>(result, 0x00) = first;
        At<float>(result, 0x04) = second;
        At<float>(result, 0x08) = third;
        At<float>(result, 0x0c) = fourth;
    }

    if (secondShift != nullptr) {
        first = Narrow(NativeOperand(At<float>(secondShift, 0x00)) + Wide(first));
        second = Narrow(NativeOperand(At<float>(secondShift, 0x04)) + Wide(second));
        third = Narrow(NativeOperand(At<float>(secondShift, 0x08)) + Wide(third));
        fourth = Narrow(NativeOperand(At<float>(secondShift, 0x0c)) + Wide(fourth));

        At<float>(result, 0x00) = first;
        At<float>(result, 0x04) = second;
        At<float>(result, 0x08) = third;
        At<float>(result, 0x0c) = fourth;
    }
}

// geom9.cpp
static void MakeTurnMatrixFromThree(const float* turns, void* matrix) {
    const Calculation first = Wide(turns[0]) * (6.2831855f);
    const Calculation cosineFirst = Cosine(first);
    const Calculation sineFirst = Sine(first);

    const Calculation second = Wide(turns[1]) * (6.2831855f);
    const float cosineSecond = Cosine(second);
    const Calculation sineSecond = Sine(second);

    const Calculation third = Wide(turns[2]) * (6.2831855f);
    const Calculation cosineThird = Cosine(third);
    const float sineThird = Sine(third);

    At<float>(matrix, 0x00) = cosineSecond * cosineThird;

    const Calculation leaningWide = cosineThird * sineSecond;
    const float leaning = leaningWide;
    At<float>(matrix, 0x10) = leaningWide * sineFirst - sineThird * cosineFirst;
    At<float>(matrix, 0x20) = leaning * cosineFirst + sineThird * sineFirst;

    At<float>(matrix, 0x04) = sineThird * cosineSecond;

    const Calculation turningWide = sineThird * sineSecond;
    const float turning = turningWide;
    At<float>(matrix, 0x14) = turningWide * sineFirst + cosineThird * cosineFirst;
    At<float>(matrix, 0x24) = turning * cosineFirst - cosineThird * sineFirst;

    At<float>(matrix, 0x08) = -sineSecond;
    At<float>(matrix, 0x18) = cosineSecond * sineFirst;
    At<float>(matrix, 0x28) = cosineSecond * cosineFirst;
}

// geom4.cpp
static void MakeTurnAboutFirstAxis(float* matrix, float turns) {
    MakeTurn(matrix, turns, 0x14, 0x28, 0x18, 0x24, 0x00, 0x3c);
}

// geom4.cpp
static void MakeTurnAboutSecondAxis(float* matrix, float turns) {
    MakeTurn(matrix, turns, 0x00, 0x28, 0x20, 0x08, 0x14, 0x3c);
}

// geom4.cpp
static void MakeTurnAboutThirdAxis(float* matrix, float turns) {
    MakeTurn(matrix, turns, 0x00, 0x14, 0x04, 0x10, 0x28, 0x3c);
}

// geom7.cpp
static void SpinRowsAboutFirstAxis(const float* source, float turns,
                            float* destination) {
    unsigned scratch[9];
    const float* const m = Unalias(source, destination, scratch);

    const Calculation wide =
        static_cast<Calculation>(turns) * (6.2831855f);
    const Calculation sine = Sine(wide);
    const Calculation cosine = Cosine(wide);

    At<unsigned>(destination, 0x0) = At<unsigned>(m, 0x0);
    At<unsigned>(destination, 0x4) = At<unsigned>(m, 0x4);
    At<unsigned>(destination, 0x8) = At<unsigned>(m, 0x8);

    destination[3] = static_cast<float>(sine * NativeOperand(m[6]) + cosine * NativeOperand(m[3]));
    destination[4] = static_cast<float>(sine * NativeOperand(m[7]) + cosine * NativeOperand(m[4]));
    destination[5] = static_cast<float>(sine * NativeOperand(m[8]) + cosine * NativeOperand(m[5]));

    destination[6] = static_cast<float>(cosine * NativeOperand(m[6]) - sine * NativeOperand(m[3]));
    destination[7] = static_cast<float>(cosine * NativeOperand(m[7]) - sine * NativeOperand(m[4]));
    destination[8] = static_cast<float>(cosine * NativeOperand(m[8]) - sine * NativeOperand(m[5]));
}

// geom7.cpp
static void SpinRowsAboutSecondAxis(const float* source, float turns,
                             float* destination) {
    unsigned scratch[9];
    const float* const m = Unalias(source, destination, scratch);

    const Calculation wide =
        static_cast<Calculation>(turns) * (6.2831855f);
    const Calculation sine = Sine(wide);
    const Calculation cosine = Cosine(wide);

    destination[0] = static_cast<float>(cosine * NativeOperand(m[0]) - sine * NativeOperand(m[6]));
    destination[1] = static_cast<float>(cosine * NativeOperand(m[1]) - sine * NativeOperand(m[7]));
    destination[2] = static_cast<float>(cosine * NativeOperand(m[2]) - sine * NativeOperand(m[8]));

    At<unsigned>(destination, 0xc) = At<unsigned>(m, 0xc);
    At<unsigned>(destination, 0x10) = At<unsigned>(m, 0x10);
    At<unsigned>(destination, 0x14) = At<unsigned>(m, 0x14);

    destination[6] = static_cast<float>(sine * NativeOperand(m[0]) + cosine * NativeOperand(m[6]));
    destination[7] = static_cast<float>(sine * NativeOperand(m[1]) + cosine * NativeOperand(m[7]));
    destination[8] = static_cast<float>(sine * NativeOperand(m[2]) + cosine * NativeOperand(m[8]));
}

// geom7.cpp
static void SpinRowsAboutThirdAxis(const float* source, float turns,
                            float* destination) {
    unsigned scratch[9];
    const float* const m = Unalias(source, destination, scratch);

    const Calculation wide =
        static_cast<Calculation>(turns) * (6.2831855f);
    const Calculation sine = Sine(wide);
    const Calculation cosine = Cosine(wide);

    destination[0] = static_cast<float>(cosine * NativeOperand(m[0]) + sine * NativeOperand(m[3]));
    destination[1] = static_cast<float>(sine * NativeOperand(m[4]) + cosine * NativeOperand(m[1]));
    destination[2] = static_cast<float>(sine * NativeOperand(m[5]) + cosine * NativeOperand(m[2]));

    destination[3] = static_cast<float>(cosine * NativeOperand(m[3]) - sine * NativeOperand(m[0]));
    destination[4] = static_cast<float>(cosine * NativeOperand(m[4]) - sine * NativeOperand(m[1]));
    destination[5] = static_cast<float>(cosine * NativeOperand(m[5]) - sine * NativeOperand(m[2]));

    At<unsigned>(destination, 0x18) = At<unsigned>(m, 0x18);
    At<unsigned>(destination, 0x1c) = At<unsigned>(m, 0x1c);
    At<unsigned>(destination, 0x20) = At<unsigned>(m, 0x20);
}

// geom34.cpp
static bool PointInsideRing(const void* point, int, int count,
                                  const void* ring) {
    return WalkRing(point, count, ring, 8);
}

// geom34.cpp
static bool PointInsideRingOnStack(const void* point, const void* ring, int count) {
    return WalkRing(point, count, ring, 8);
}

// geom34.cpp
static bool PointInsideWideRing(const void* point, const void* ring, int count) {
    return WalkRing(point, count, ring, 0x10);
}

// geom35.cpp
static bool TurnedBoxesOverlap(const void* first, const void* second, void* answer) {
    const void* near = first;
    const void* far = second;

    for (int round = 0; round < 2; ++round) {
        if (round == 1) {
            near = second;
            far = first;
        }

        for (int step = 0; step < 3; ++step) {
            const unsigned which =
                step == 1 ? 2u : (step == 2 ? 1u : 0u);

            const Calculation gapLead =
                NativeOperand(At<float>(near, 0x00)) - Wide(At<float>(far, 0x00));
            const Calculation gapAcross =
                NativeOperand(At<float>(near, 0x04)) - Wide(At<float>(far, 0x04));
            const Calculation gapThrough =
                NativeOperand(At<float>(near, 0x08)) - Wide(At<float>(far, 0x08));

            const void* const row = reinterpret_cast<const char*>(near) +
                                    (which + 1) * 0x10;
            float axis[4];
            axis[0] = NativeOperand(At<float>(row, 0x00));
            axis[1] = NativeOperand(At<float>(row, 0x04));
            axis[2] = NativeOperand(At<float>(row, 0x08));
            axis[3] = NativeOperand(At<float>(row, 0x0c));

            float corner[3];
            corner[0] = NativeOperand(At<float>(far, 0x00));
            corner[1] = NativeOperand(At<float>(far, 0x04));
            corner[2] = NativeOperand(At<float>(far, 0x08));
            const unsigned tail = At<unsigned>(far, 0x0c);

            const Calculation thrown =
                (gapThrough * Wide(axis[2]) + gapLead * Wide(axis[0])) +
                gapAcross * Wide(axis[1]);

            Calculation reach = thrown;
            if (thrown < (0.0f)) {
                reach = -thrown;
            } else {
                axis[0] = -NativeOperand(axis[0]);
                axis[1] = -NativeOperand(axis[1]);
                axis[2] = -NativeOperand(axis[2]);
            }

            reach = reach - NativeOperand(At<float>(near, 0xa0 + which * 4));

            const char* face = reinterpret_cast<const char*>(far) + 0x40;

            const Calculation firstLean = Lean(axis, face);
            const float firstStored = firstLean;
            float depth = reach - Absolute(firstLean);

            if (firstStored > (0.0f)) {
                corner[0] = NativeOperand(corner[0]) - NativeOperand(At<float>(face, 0x00));
                corner[1] = NativeOperand(corner[1]) - NativeOperand(At<float>(face, 0x04));
                corner[2] = NativeOperand(corner[2]) - NativeOperand(At<float>(face, 0x08));
            } else if (firstStored < (0.0f)) {
                corner[0] = NativeOperand(corner[0]) + NativeOperand(At<float>(face, 0x00));
                corner[1] = NativeOperand(corner[1]) + NativeOperand(At<float>(face, 0x04));
                corner[2] = NativeOperand(corner[2]) + NativeOperand(At<float>(face, 0x08));
            }

            for (int leaning = 0; leaning < 2; ++leaning) {
                face += 0x10;

                const Calculation lean = Lean(axis, face);
                depth = Wide(depth) - Absolute(lean);

                if (lean > (0.0f)) {
                    corner[0] = NativeOperand(corner[0]) - NativeOperand(At<float>(face, 0x00));
                    corner[1] = NativeOperand(corner[1]) - NativeOperand(At<float>(face, 0x04));
                    corner[2] = NativeOperand(corner[2]) - NativeOperand(At<float>(face, 0x08));
                } else if (lean < (0.0f)) {
                    corner[0] = NativeOperand(corner[0]) + NativeOperand(At<float>(face, 0x00));
                    corner[1] = NativeOperand(corner[1]) + NativeOperand(At<float>(face, 0x04));
                    corner[2] = NativeOperand(corner[2]) + NativeOperand(At<float>(face, 0x08));
                }
            }

            if (depth > (0.0f)) { return false; }

            if (depth > NativeOperand(At<float>(answer, 0x90))) {
                const bool answerIsNear =
                    static_cast<const void*>(answer) == near;

                At<float>(answer, 0x90) = depth;
                At<float>(answer, 0x70) = NativeOperand(corner[0]);
                At<float>(answer, 0x74) = NativeOperand(corner[1]);
                At<float>(answer, 0x78) = NativeOperand(corner[2]);
                At<unsigned>(answer, 0x7c) = tail;

                if (answerIsNear) {
                    At<float>(answer, 0x80) = NativeOperand(axis[0]);
                    At<float>(answer, 0x84) = NativeOperand(axis[1]);
                    At<float>(answer, 0x88) = NativeOperand(axis[2]);
                } else {
                    At<float>(answer, 0x80) = -NativeOperand(axis[0]);
                    At<float>(answer, 0x84) = -NativeOperand(axis[1]);
                    At<float>(answer, 0x88) = -NativeOperand(axis[2]);
                }
            }
        }
    }

    return true;
}

// geom20.cpp
static float LargestEdgeCrossXY(const void* self, const void* point) {
    const char* corners = reinterpret_cast<const char*>(self);
    Calculation best = (-1.0f);

    const float first = EdgeCross(point, corners + 0x30, corners + 0x40);
    if (!(best > first)) {
        best = first;
        if (best > (0.0f)) { return best; }
    }

    const float second = EdgeCross(point, corners + 0x40, corners + 0x50);
    if (!(best > second)) { best = second; }
    if (best > (0.0f)) { return best; }

    const float third = EdgeCross(point, corners + 0x60, corners + 0x30);
    if (!(best > third)) { best = third; }
    if (best > (0.0f)) { return best; }

    if (At<unsigned char>(self, 0x09) != 4) { return best; }

    const float fourth = EdgeCross(point, corners + 0x50, corners + 0x60);
    if (!(best > fourth)) { best = fourth; }
    return best;
}

// geom27.cpp
static void BlendTurns(const void* first, const void* second, void* result,
                float amount) {
    // `fld ds:0x89096c; fsub [esp+0x40]` at 0x005D2B97 leaves the weight's
    // complement on the register stack and never stores it, and the value needs
    // the width: for a weight of a tenth the difference takes twenty-seven bits
    // and a float holds twenty-four. Naming it `Calculation` is not enough --
    // both sides of the subtraction are floats, so the expression is a float
    // expression, and GCC spilled it with `fstps`. The widening has to be in
    // the operand.
    const Calculation back = Wide((1.0f)) - amount;

    const Calculation leadStep =
        NativeOperand(At<float>(second, 0x00)) - Wide(At<float>(first, 0x00));
    const Calculation acrossStep =
        NativeOperand(At<float>(second, 0x04)) - Wide(At<float>(first, 0x04));
    const Calculation throughStep =
        NativeOperand(At<float>(second, 0x08)) - Wide(At<float>(first, 0x08));
    const Calculation lastStep =
        NativeOperand(At<float>(second, 0x0c)) - Wide(At<float>(first, 0x0c));

    // The four sums and the eight weighted terms all go out through a slot of
    // the frame and come back from it: `fstp [esp]` at 0x005D2BBF and its seven
    // fellows, then the reads at 0x005D2C46 and in both branches below. The
    // four differences above are the exception -- they stay on the register
    // stack from 0x005D2BA5 to the length that consumes them.
    const float leadTogether =
        Narrow(NativeOperand(At<float>(first, 0x00)) + Wide(At<float>(second, 0x00)));
    const float acrossTogether =
        Narrow(NativeOperand(At<float>(first, 0x04)) + Wide(At<float>(second, 0x04)));
    const float throughTogether =
        Narrow(NativeOperand(At<float>(first, 0x08)) + Wide(At<float>(second, 0x08)));
    const float lastTogether =
        Narrow(NativeOperand(At<float>(first, 0x0c)) + Wide(At<float>(second, 0x0c)));

    const float aheadLead = Narrow(amount * Wide(At<float>(second, 0x00)));
    const float aheadAcross = Narrow(amount * Wide(At<float>(second, 0x04)));
    const float aheadThrough = Narrow(amount * Wide(At<float>(second, 0x08)));
    const float aheadLast = Narrow(amount * Wide(At<float>(second, 0x0c)));

    const float backLead = Narrow(back * NativeOperand(At<float>(first, 0x00)));
    const float backAcross = Narrow(back * NativeOperand(At<float>(first, 0x04)));
    const float backThrough = Narrow(back * NativeOperand(At<float>(first, 0x08)));
    const float backLast = Narrow(back * NativeOperand(At<float>(first, 0x0c)));

    const Calculation stepLength =
        ((lastStep * lastStep + throughStep * throughStep) +
         leadStep * leadStep) +
        acrossStep * acrossStep;

    const Calculation togetherLength =
        ((lastTogether * Wide(lastTogether) +
          throughTogether * Wide(throughTogether)) +
         acrossTogether * Wide(acrossTogether)) +
        leadTogether * Wide(leadTogether);

    // The two lengths are compared at 0x005D2C6A with the sum on top and the
    // branch taken under mask 0x1 at 0x005D2C74. That mask holds C0 alone, so
    // "less" and "unordered" share the jump and everything else falls through:
    // the sum branch is the plain `>=`, which in C++ is false for a pair that
    // does not compare, and the difference branch keeps the unordered case.
    //
    // Each of the four is published and then read straight back for the length
    // below, and the read has to be a real one -- see `ReadBack` above.
    if (togetherLength >= stepLength) {
        At<float>(result, 0x00) = backLead + Wide(aheadLead);
        At<float>(result, 0x04) = backAcross + Wide(aheadAcross);
        At<float>(result, 0x08) = backThrough + Wide(aheadThrough);
        At<float>(result, 0x0c) = backLast + Wide(aheadLast);
    } else {
        At<float>(result, 0x00) = aheadLead - Wide(backLead);
        At<float>(result, 0x04) = aheadAcross - Wide(backAcross);
        At<float>(result, 0x08) = aheadThrough - Wide(backThrough);
        At<float>(result, 0x0c) = aheadLast - Wide(backLast);
    }

    const float lead = ReadBack(result, 0x00);
    const float across = ReadBack(result, 0x04);
    const float through = ReadBack(result, 0x08);
    const float last = ReadBack(result, 0x0c);

    const Calculation scale =
        (1.0f) /
        SquareRoot(((lead * Wide(lead) + across * Wide(across)) +
                    through * Wide(through)) +
                   last * Wide(last));

    At<float>(result, 0x00) = scale * ReadBack(result, 0x00);
    At<float>(result, 0x04) = scale * ReadBack(result, 0x04);
    At<float>(result, 0x08) = scale * ReadBack(result, 0x08);
    At<float>(result, 0x0c) = scale * ReadBack(result, 0x0c);
}

// geom23.cpp
static void AxisAngleToRows(void* result, float angle, float axisLead,
                                 float axisAcross, float axisThrough) {
    // The scaled angle goes into a frame slot at 0x0049370D and is read back
    // from it three times: once for the test against nought and twice for the
    // sine and the cosine. Left wide it is a different angle.
    const float turn = Narrow(angle * (0.017453292f));

    if (turn == (0.0f)) {
        At<unsigned>(result, 0x00) = 0x3f800000u;
        At<int>(result, 0x04) = 0;
        At<int>(result, 0x08) = 0;
        At<int>(result, 0x10) = 0;
        At<unsigned>(result, 0x14) = 0x3f800000u;
        At<int>(result, 0x18) = 0;
        At<int>(result, 0x20) = 0;
        At<int>(result, 0x24) = 0;
        At<unsigned>(result, 0x28) = 0x3f800000u;
        return;
    }

    const Calculation sine = Sine(turn);
    const Calculation cosine = Cosine(turn);

    const Calculation inverse =
        (1.0f) /
        SquareRoot((axisLead * Wide(axisLead) + axisAcross * Wide(axisAcross)) +
                   axisThrough * Wide(axisThrough));

    // Of the eleven values below the original keeps four on the register
    // stack -- sine, cosine, lead and restLead, together with rest itself --
    // and puts the other seven into frame slots: 0x00493787, 0x00493791,
    // 0x004937A7, 0x004937B1, 0x004937B9, 0x004937C3 and 0x004937CD. Every one
    // of the seven is then read back as four bytes, several of them three
    // times over, so the rounding reaches every cell of the answer.
    const Calculation lead = axisLead * inverse;
    const float across = Narrow(inverse * axisAcross);
    const float through = Narrow(inverse * axisThrough);

    const Calculation rest = (1.0f) - cosine;
    const Calculation restLead = rest * lead;
    const float restAcross = Narrow(rest * across);
    const float restThrough = Narrow(rest * through);

    const float turnLead = Narrow(sine * lead);
    const float turnAcross = Narrow(sine * across);
    const float turnThrough = Narrow(sine * through);

    At<float>(result, 0x00) = restLead * lead + cosine;
    At<float>(result, 0x04) = across * restLead + turnThrough;
    At<float>(result, 0x08) = restLead * through - turnAcross;

    At<float>(result, 0x10) = restAcross * lead - turnThrough;
    At<float>(result, 0x14) = restAcross * Wide(across) + cosine;
    At<float>(result, 0x18) = restAcross * Wide(through) + turnLead;

    At<float>(result, 0x20) = restThrough * lead + turnAcross;
    At<float>(result, 0x24) = restThrough * Wide(across) - turnLead;
    At<float>(result, 0x28) = restThrough * Wide(through) + cosine;
}

// geom24.cpp
static void AxisAngleToAffine(void* result, float angle, float axisLead,
                                    float axisAcross, float axisThrough) {
    #if defined(__x86_64__)
    // The i686 compiler keeps this decimal operand wide until FSTP32.
    const float turn = Narrow(double(angle) * 0.017453292);
#else
    const float turn = Narrow(angle * (0.017453292f));
#endif

    if (turn == (0.0f)) {
        ::nfs::StoreWord<unsigned>(result, 0x00, 0x3f800000u);
        ::nfs::StoreWord<int>(result, 0x04, 0);
        ::nfs::StoreWord<int>(result, 0x08, 0);
        ::nfs::StoreWord<int>(result, 0x10, 0);
        ::nfs::StoreWord<unsigned>(result, 0x14, 0x3f800000u);
        ::nfs::StoreWord<int>(result, 0x18, 0);
        ::nfs::StoreWord<int>(result, 0x20, 0);
        ::nfs::StoreWord<int>(result, 0x24, 0);
        ::nfs::StoreWord<unsigned>(result, 0x28, 0x3f800000u);
        At<unsigned>(result, 0x3c) = 0x3f800000u;
    } else {
        #if defined(__x86_64__)
        // FSIN/FCOS keep their register replies wide even with PC24 selected.
        const double sine = ::nfs::Sine(turn);
        const double cosine = ::nfs::Cosine(turn);
#else
        const Calculation sine = Sine(turn);
        const Calculation cosine = Cosine(turn);
#endif

        const Calculation inverse =
            (1.0f) /
            SquareRoot(
                (axisLead * Wide(axisLead) + axisAcross * Wide(axisAcross)) +
                axisThrough * Wide(axisThrough));

        const Calculation lead = axisLead * inverse;
        const float across = Narrow(inverse * axisAcross);
        const float through = Narrow(inverse * axisThrough);

        const Calculation rest = (1.0f) - cosine;
        const Calculation restLead = rest * lead;
        const float restAcross = Narrow(rest * across);
        const float restThrough = Narrow(rest * through);

        const float turnLead = Narrow(sine * lead);
        const float turnAcross = Narrow(sine * across);
        const float turnThrough = Narrow(sine * through);

        At<float>(result, 0x00) = restLead * lead + cosine;
        At<float>(result, 0x04) = across * restLead + turnThrough;
        At<float>(result, 0x08) = restLead * through - turnAcross;

        At<float>(result, 0x10) = restAcross * lead - turnThrough;
        At<float>(result, 0x14) = restAcross * Wide(across) + cosine;
        At<float>(result, 0x18) = restAcross * Wide(through) + turnLead;

        At<float>(result, 0x20) = restThrough * lead + turnAcross;
        At<float>(result, 0x24) = restThrough * Wide(across) - turnLead;
        At<float>(result, 0x28) = restThrough * Wide(through) + cosine;

        At<unsigned>(result, 0x3c) = 0x3f800000u;
    }

    At<int>(result, 0x0c) = 0;
    At<int>(result, 0x1c) = 0;
    At<int>(result, 0x2c) = 0;
    At<int>(result, 0x30) = 0;
    At<int>(result, 0x34) = 0;
    At<int>(result, 0x38) = 0;
}

// geom26.cpp
static void TransformVectorArray(const void* self, int count,
                                       const void* source, int sourceStride,
                                       void* destination,
                                       int destinationStride) {
    if (count == 0) { return; }

    if (sourceStride == 0) { sourceStride = 0x10; }
    if (destinationStride == 0) { destinationStride = 0x10; }

    const char* from = reinterpret_cast<const char*>(source);
    char* to = reinterpret_cast<char*>(destination);

    if (reinterpret_cast<const char*>(source) == to) {
        do {
            char* here = to;
            to += destinationStride;

            const float lead = NativeOperand(At<float>(from, 0x00));
            const float across = NativeOperand(At<float>(from, 0x04));
            const float through = NativeOperand(At<float>(from, 0x08));
            const float last = NativeOperand(At<float>(from, 0x0c));

            const float outLead =
                ((Product(through, NativeOperand(At<float>(self, 0x20))) +
                  Product(NativeOperand(At<float>(self, 0x30)), last)) +
                 Product(NativeOperand(At<float>(self, 0x00)), lead)) +
                Product(across, NativeOperand(At<float>(self, 0x10)));

            const float outAcross =
                ((Product(NativeOperand(At<float>(self, 0x04)), lead) +
                  Product(NativeOperand(At<float>(self, 0x14)), across)) +
                 Product(NativeOperand(At<float>(self, 0x34)), last)) +
                Product(through, NativeOperand(At<float>(self, 0x24)));

            const float outThrough =
                ((Product(through, NativeOperand(At<float>(self, 0x28))) +
                  Product(NativeOperand(At<float>(self, 0x08)), lead)) +
                 Product(NativeOperand(At<float>(self, 0x18)), across)) +
                Product(last, NativeOperand(At<float>(self, 0x38)));

            const float outLast =
                ((Product(NativeOperand(At<float>(self, 0x3c)), last) +
                  Product(through, NativeOperand(At<float>(self, 0x2c)))) +
                 Product(NativeOperand(At<float>(self, 0x0c)), lead)) +
                Product(across, NativeOperand(At<float>(self, 0x1c)));

            from += sourceStride;

            At<float>(here, 0x00) = outLead;
            At<float>(here, 0x04) = outAcross;
            At<float>(here, 0x08) = outThrough;
            At<float>(here, 0x0c) = outLast;
        } while (--count != 0);

        return;
    }

    // Publish each component before reading the next source component:
    // 0x0049312C stores X before 0x0049312F reads Y. Partial overlap therefore
    // consumes words changed by earlier stores; staging the input changes it.
    do {
        At<float>(to, 0x00) = ((Term(from, 0x0c, self, 0x30) +
                                Term(from, 0x00, self, 0x00)) +
                               Term(from, 0x04, self, 0x10)) +
                              Term(from, 0x08, self, 0x20);

        At<float>(to, 0x04) = ((Term(from, 0x0c, self, 0x34) +
                                Term(self, 0x24, from, 0x08)) +
                               Term(self, 0x04, from, 0x00)) +
                              Term(self, 0x14, from, 0x04);

        At<float>(to, 0x08) = ((Term(from, 0x04, self, 0x18) +
                                Term(from, 0x0c, self, 0x38)) +
                               Term(from, 0x08, self, 0x28)) +
                              Term(self, 0x08, from, 0x00);

        At<float>(to, 0x0c) = ((Term(self, 0x0c, from, 0x00) +
                                Term(self, 0x2c, from, 0x08)) +
                               Term(self, 0x3c, from, 0x0c)) +
                              Term(from, 0x04, self, 0x1c);

        from += sourceStride;
        to += destinationStride;
    } while (--count != 0);
}

// geom8.cpp
static float* ClampVectorBetween(float* value, const float* low, const float* high) {
    ClampBetween(value, low, high);
    return value;
}

// geom5.cpp
static Calculation RootOfOnePlus(float value) {
    const Calculation first = (0.5f) * Wide(value);
    const Calculation second =
        first * Wide(value) * (-0.25f);
    const Calculation third =
        second * Wide(value) * (-0.5f);
    const Calculation fourth =
        third * Wide(value) * (-0.625f);
    const Calculation fifth =
        fourth * Wide(value) * (-0.7f);
    const Calculation sixth =
        fifth * Wide(value) * (-0.75f);
    const Calculation seventh =
        sixth * Wide(value) * (-0.7857f);

    return seventh + sixth + fifth + fourth + third + second + first +
           (1.0f);
}

// geom6.cpp
static float ShapeAxisIntoRange(int reading, int bend, int low,
                                     int high) {
    const float amount = static_cast<float>(bend) * (0.01f);
    const float centred = (static_cast<float>(reading) - (511.0f)) *
                          (0.0019569471f);

    const float shaped = centred * centred * centred * amount +
                         ((1.0f) - amount) * centred;
    return shaped * static_cast<float>((high - low) / 2) +
           static_cast<float>((low + high) / 2);
}

// geom7.cpp
static void UnpackTwelveBitQuad(const void* self, float* result) {
    const float scale = (0.0004884005f);
    const float one = (1.0f);

    result[0] =
        Calculation(At<unsigned short>(self, 0x0) >> 4) * scale - one;
    result[1] =
        Calculation(At<unsigned short>(self, 0x2) >> 4) * scale - one;
    result[2] =
        Calculation(At<unsigned short>(self, 0x4) >> 4) * scale - one;

    unsigned last = At<unsigned char>(self, 0x0) & 0xf;
    last = (last << 4) + (At<unsigned char>(self, 0x2) & 0xf);
    last = (last << 4) + (At<unsigned char>(self, 0x4) & 0xf);
    result[3] = Calculation(last) * scale - one;
}

// geom7.cpp
static void UnpackSixBitQuad(const void* self, const float* table,
                                   float* result) {
    const float scale = (0.015873017f);

    result[0] = static_cast<float>(At<unsigned char>(self, 0x0) >> 2) *
                    NativeOperand(table[4]) * scale +
                NativeOperand(table[0]);
    result[1] = static_cast<float>(At<unsigned char>(self, 0x1) >> 2) *
                    NativeOperand(table[5]) * scale +
                NativeOperand(table[1]);
    result[2] = static_cast<float>(At<unsigned char>(self, 0x2) >> 2) *
                    NativeOperand(table[6]) * scale +
                NativeOperand(table[2]);

    unsigned last = At<unsigned char>(self, 0x0) & 0x3;
    last = (last << 2) + (At<unsigned char>(self, 0x1) & 0x3);
    last = (last << 2) + (At<unsigned char>(self, 0x2) & 0x3);
    result[3] = static_cast<float>(last) * NativeOperand(table[7]) * scale + NativeOperand(table[3]);
}

// geom14.cpp
static void UnpackBytesToVector(unsigned packed, const void* offset,
                         const void* scale, const void* bias, void* result) {
    const Calculation first =
        FromUnsignedInt(static_cast<int>((packed >> 16) & 0xff)) *
        (0.003921569f);
    At<float>(result, 0x00) = first;

    // The second and the third are put away narrow by an `fst` that keeps
    // nothing -- 0x005C833D and 0x005C835C -- and it is that stored copy the
    // offset step reads back (`fld [esp+0x4]` at 0x005C8369, `fld [esp+0x14]`
    // at 0x005C8373). The first is not stored at all: `fld st(0)` at
    // 0x005C8315 duplicates it and the wide copy stays on the stack through
    // the offset step.
    const Calculation second =
        FromUnsignedInt(static_cast<int>((packed >> 8) & 0xff)) *
        (0.003921569f);
    const float secondStored = Narrow(second);
    At<float>(result, 0x04) = second;

    const Calculation third =
        FromUnsignedInt(static_cast<int>(packed & 0xff)) *
        (0.003921569f);
    const float thirdStored = Narrow(third);
    At<float>(result, 0x08) = third;

    // Each of the three steps below ends in an `fstp` into the answer and the
    // next one begins with an `fld` out of it, so every step but the first
    // works on a value that has been through four bytes. Writing that as a
    // read of `At<float>(result, ...)` is not enough: GCC forwards what it
    // just stored, excess precision and all, and the answer comes out one bit
    // wide of the original's. The rounding has to be named -- hence a narrow
    // local carried from step to step.
    float outFirst = Narrow(first);
    float outSecond = secondStored;
    float outThird = thirdStored;

    if (offset != nullptr) {
        // The first component is the exception: `fld st(0)` at 0x005C8315
        // left the wide copy on the stack, and 0x005C8365 adds to that copy
        // rather than to what was stored.
        outFirst = Narrow(first + NativeOperand(At<float>(offset, 0x00)));
        outSecond = Narrow(Wide(secondStored) + NativeOperand(At<float>(offset, 0x04)));
        outThird = Narrow(Wide(thirdStored) + NativeOperand(At<float>(offset, 0x08)));
        At<float>(result, 0x00) = outFirst;
        At<float>(result, 0x04) = outSecond;
        At<float>(result, 0x08) = outThird;
    }

    if (scale != nullptr) {
        outFirst = Narrow(Wide(At<float>(scale, 0x00)) * outFirst);
        outSecond = Narrow(Wide(At<float>(scale, 0x04)) * outSecond);
        outThird = Narrow(Wide(At<float>(scale, 0x08)) * outThird);
        At<float>(result, 0x00) = outFirst;
        At<float>(result, 0x04) = outSecond;
        At<float>(result, 0x08) = outThird;
    }

    if (bias != nullptr) {
        outFirst = Narrow(Wide(At<float>(bias, 0x00)) + outFirst);
        outSecond = Narrow(Wide(At<float>(bias, 0x04)) + outSecond);
        outThird = Narrow(Wide(At<float>(bias, 0x08)) + outThird);
        At<float>(result, 0x00) = outFirst;
        At<float>(result, 0x04) = outSecond;
        At<float>(result, 0x08) = outThird;
    }
}

// geom6.cpp
static void UnpackBytesThroughBlock(const void* self, const void* block,
                                          float* result) {
    const unsigned char first =
        static_cast<unsigned char>(At<unsigned char>(self, 0x00) >> 1);

    result[0] = static_cast<float>(static_cast<int>(first)) *
                    NativeOperand(At<float>(block, 0x0c)) * (0.007874016f) +
                NativeOperand(At<float>(block, 0x00));
    result[1] = static_cast<float>(
                    static_cast<int>(At<unsigned char>(self, 0x01))) *
                    NativeOperand(At<float>(block, 0x10)) * (0.003921569f) +
                NativeOperand(At<float>(block, 0x04));
    result[2] = static_cast<float>(
                    static_cast<int>(At<unsigned char>(self, 0x02))) *
                    NativeOperand(At<float>(block, 0x14)) * (0.003921569f) +
                NativeOperand(At<float>(block, 0x08));
}

// geom23.cpp
static void ExpandPackedFrameRows(const void* self, void* result) {
    const int shared = ShiftLeft(At<short>(self, 0x04), 8);

    At<float>(result, 0x00) =
        FromInt(ShiftLeft(At<short>(self, 0x08), 13)) * (0.000015258789f);
    At<float>(result, 0x04) =
        FromInt(ShiftLeft(At<short>(self, 0x10), 13)) * (0.000015258789f);
    At<float>(result, 0x08) =
        FromInt(ShiftLeft(shared + At<short>(self, 0x18), 8)) *
        (0.000015258789f);

    At<float>(result, 0x10) =
        FromInt(ShiftLeft(At<short>(self, 0x0a), 13)) * (0.000015258789f);
    At<float>(result, 0x14) =
        FromInt(ShiftLeft(At<short>(self, 0x12), 13)) * (0.000015258789f);
    At<float>(result, 0x18) =
        FromInt(ShiftLeft(shared + At<short>(self, 0x1a), 8)) *
        (0.000015258789f);

    At<float>(result, 0x20) =
        FromInt(ShiftLeft(At<short>(self, 0x0c), 13)) * (0.000015258789f);
    At<float>(result, 0x24) =
        FromInt(ShiftLeft(At<short>(self, 0x14), 13)) * (0.000015258789f);
    At<float>(result, 0x28) =
        FromInt(ShiftLeft(shared + At<short>(self, 0x1c), 8)) *
        (0.000015258789f);

    At<float>(result, 0x30) =
        FromInt(ShiftLeft(At<short>(self, 0x0e), 13)) * (0.000015258789f);
    At<float>(result, 0x34) =
        FromInt(ShiftLeft(At<short>(self, 0x16), 13)) * (0.000015258789f);
    At<float>(result, 0x38) =
        FromInt(ShiftLeft(shared + At<short>(self, 0x1e), 8)) *
        (0.000015258789f);
}

static void ClosestPointOnSegmentXZBody(const float* point, const void* segment,
                             float* result) {
    const float* const origin = static_cast<const float*>(segment);
    const float alongX = NativeOperand(origin[4]) - NativeOperand(origin[0]);
    // The same one-sided round as the function above, here at 0x007675d1.
    const float alongZ = NativeOperand(origin[6]) - NativeOperand(origin[2]);
    volatile float slot = alongZ;
    const float alongZRounded = slot;
    const float lengthSquared = alongZ * alongZ + alongX * alongX;

    float fraction;
    if (lengthSquared > (0.000001f)) {
        fraction = ((NativeOperand(point[2]) - NativeOperand(origin[2])) * alongZRounded +
                    (NativeOperand(point[0]) - NativeOperand(origin[0])) * alongX) /
                   lengthSquared;
    } else {
        fraction = (0.0f);
    }

    const float z = alongZRounded * fraction + NativeOperand(origin[2]);
    const float x = alongX * fraction + NativeOperand(origin[0]);
    At<unsigned>(result, 0x4) = 0;
    result[0] = x;
    result[2] = z;
}

#if defined(__x86_64__)
static void ClosestPointOnSegmentXZ(const float* point, const void* segment, float* result) {
    ClosestPointOnSegmentXZBody(point, segment, result);
}
#endif

};
} // namespace

void GrowRange2D(float* low, float* high, const float* point, float margin) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::GrowRange2D(low, high, point, margin);
    });
}

void NFS_MATH_STDCALL TriangleNormal(const float* first, const float* origin, const float* second, float* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::TriangleNormal(first, origin, second, result);
    });
}

void GrowBoxCorners(float* low, float* high, const float* point) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::GrowBoxCorners(low, high, point);
    });
}

void NFS_MATH_THISCALL InvertRigidTransform(const void* self, float* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::InvertRigidTransform(self, result);
    });
}

void ComposeTransform(void* result, const void* rows, const float* translation) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::ComposeTransform(result, rows, translation);
    });
}

bool ClipRayAgainstSlab(float* nearOut, float* farOut, const float* plane, const float* origin, const float* direction) {
    return WithPrecision([&]<class Real>() -> bool {
        return static_cast<bool>(GeometryAlgorithms<Real>::ClipRayAgainstSlab(nearOut, farOut, plane, origin, direction));
    });
}

Calculation InterpolateKeyedValues(const float* table, int count, float key) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return static_cast<Calculation>(GeometryAlgorithms<Real>::InterpolateKeyedValues(table, count, key));
    });
}

Calculation NFS_MATH_THISCALL InterpolateKeyedTable(const void* self, float key) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return static_cast<Calculation>(GeometryAlgorithms<Real>::InterpolateKeyedTable(self, key));
    });
}

Calculation InterpolateTrailingKeyValues(const float* table, int count, float key) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return static_cast<Calculation>(GeometryAlgorithms<Real>::InterpolateTrailingKeyValues(table, count, key));
    });
}

Calculation NFS_MATH_THISCALL InterpolateTrailingKeyTable(const void* self, float key) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return static_cast<Calculation>(GeometryAlgorithms<Real>::InterpolateTrailingKeyTable(self, key));
    });
}

bool PointInsideQuadXZ(const float* point, const float* first, const float* second, const float* third, const float* fourth) {
    return WithPrecision([&]<class Real>() -> bool {
        return static_cast<bool>(GeometryAlgorithms<Real>::PointInsideQuadXZ(point, first, second, third, fourth));
    });
}

float* ComputeBoxInertia(float* result, float mass, float halfFirst, float halfSecond, float halfThird, const float* scale) {
    return WithPrecision([&]<class Real>() -> float* {
        return static_cast<float*>(GeometryAlgorithms<Real>::ComputeBoxInertia(result, mass, halfFirst, halfSecond, halfThird, scale));
    });
}

void GrowBoxBySphere(float* low, float* high, const float* centre, float radius) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::GrowBoxBySphere(low, high, centre, radius);
    });
}

void CrossVectorWithRows(void* result, const void* vector, const void* rows) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::CrossVectorWithRows(result, vector, rows);
    });
}

void CarryFourThroughMatrix(const void* source, const void* matrix, void* destination) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::CarryFourThroughMatrix(source, matrix, destination);
    });
}

Calculation bGetPolyArea(const void* points, int count) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return static_cast<Calculation>(GeometryAlgorithms<Real>::bGetPolyArea(points, count));
    });
}

Calculation NFS_MATH_REGPARM3 MatrixDeterminant(const void* matrix) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return static_cast<Calculation>(GeometryAlgorithms<Real>::MatrixDeterminant(matrix));
    });
}

void* NFS_MATH_THISCALL BoundThreePointsXZ(void* result, const void* first, const void* second, const void* third) {
    return WithPrecision([&]<class Real>() -> void* {
        return static_cast<void*>(GeometryAlgorithms<Real>::BoundThreePointsXZ(result, first, second, third));
    });
}

Calculation MatrixDeterminantStacked(const void* matrix) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return static_cast<Calculation>(GeometryAlgorithms<Real>::MatrixDeterminantStacked(matrix));
    });
}

bool IntersectSegmentWithPlane(const void* planePoint, const void* segmentEnd, const void* segmentStart, const void* normal, void* crossing, void* parameter) {
    return WithPrecision([&]<class Real>() -> bool {
        return static_cast<bool>(GeometryAlgorithms<Real>::IntersectSegmentWithPlane(planePoint, segmentEnd, segmentStart, normal, crossing, parameter));
    });
}

void* NFS_MATH_THISCALL TransposePackedShortsScaled(const void* self, void* result) {
    return WithPrecision([&]<class Real>() -> void* {
        return static_cast<void*>(GeometryAlgorithms<Real>::TransposePackedShortsScaled(self, result));
    });
}

Calculation NFS_MATH_THISCALL SquaredDistanceToSpanXZ(const void* self, const void* point) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return static_cast<Calculation>(GeometryAlgorithms<Real>::SquaredDistanceToSpanXZ(self, point));
    });
}

void BoundPointArray(const void* points, unsigned count, void* lowest, void* highest) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::BoundPointArray(points, count, lowest, highest);
    });
}

void* BlendFourAndNormalize(float amount, const void* first, const void* second, void* result) {
    return WithPrecision([&]<class Real>() -> void* {
        return static_cast<void*>(GeometryAlgorithms<Real>::BlendFourAndNormalize(amount, first, second, result));
    });
}

void MultiplyFourByMatrix(const void* source, const void* matrix, void* destination) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::MultiplyFourByMatrix(source, matrix, destination);
    });
}

void NFS_MATH_THISCALL CarryPointsThroughAffine(const void* self, unsigned count, void* source, void* destination) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::CarryPointsThroughAffine(self, count, source, destination);
    });
}

void NFS_MATH_THISCALL CarryStridedPointsThroughAffine(const void* self, unsigned count, void* source, unsigned sourceStride, void* destination, unsigned destinationStride) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::CarryStridedPointsThroughAffine(self, count, source, sourceStride, destination, destinationStride);
    });
}

void MultiplyThreeByThree(const void* first, const void* second, void* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::MultiplyThreeByThree(first, second, result);
    });
}

void RotatePoint(const float* point, const void* matrix, float* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::RotatePoint(point, matrix, result);
    });
}

void MergeRange2D(float* low, float* high, const float* otherLow, const float* otherHigh) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::MergeRange2D(low, high, otherLow, otherHigh);
    });
}

void LerpFourAndThree(const float* firstFrom, const float* firstTo, const float* secondFrom, const float* secondTo, float fraction, float* firstResult, float* secondResult) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::LerpFourAndThree(firstFrom, firstTo, secondFrom, secondTo, fraction, firstResult, secondResult);
    });
}

void NormaliseFourIntoThree(float* result, const float* source) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::NormaliseFourIntoThree(result, source);
    });
}

void FillTransformedPoints(int count, const float* point, const void* matrix, const float* offset, void* result, unsigned stride) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::FillTransformedPoints(count, point, matrix, offset, result, stride);
    });
}

Calculation fDeterminant(const void* rows) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return static_cast<Calculation>(GeometryAlgorithms<Real>::fDeterminant(rows));
    });
}

float NFS_MATH_THISCALL SmallestPositiveInRow(const void* self, int row) {
    return WithPrecision([&]<class Real>() -> float {
        return static_cast<float>(GeometryAlgorithms<Real>::SmallestPositiveInRow(self, row));
    });
}

float NFS_MATH_THISCALL LargestPositiveInRow(const void* self, int row) {
    return WithPrecision([&]<class Real>() -> float {
        return static_cast<float>(GeometryAlgorithms<Real>::LargestPositiveInRow(self, row));
    });
}

void InvertAffine(void* result, const void* source) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::InvertAffine(result, source);
    });
}

void UntranslateAndRotate(const float* point, const void* matrix, float* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::UntranslateAndRotate(point, matrix, result);
    });
}

void MergeRangeWithPoint2D(float* low, float* high, const float* point) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::MergeRangeWithPoint2D(low, high, point);
    });
}

void ScaleAndAccumulate(int count, float scale, const float* source, float* destination) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::ScaleAndAccumulate(count, scale, source, destination);
    });
}

int PointInsideGrownBox(const float* low, const float* high, const float* point, float margin) {
    return WithPrecision([&]<class Real>() -> int {
        return static_cast<int>(GeometryAlgorithms<Real>::PointInsideGrownBox(low, high, point, margin));
    });
}

bool NFS_MATH_THISCALL SegmentInsideSphere(const void* self, const float* ends) {
    return WithPrecision([&]<class Real>() -> bool {
        return static_cast<bool>(GeometryAlgorithms<Real>::SegmentInsideSphere(self, ends));
    });
}

void NormaliseThreeScaled(float* result, const float* source, float scale) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::NormaliseThreeScaled(result, source, scale);
    });
}

void ClosestPointOnLineXZ(const float* point, const float* origin, const float* target, float* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::ClosestPointOnLineXZ(point, origin, target, result);
    });
}

Calculation LargestOverhang2D(const float* first, const float* second, const float* point) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return static_cast<Calculation>(GeometryAlgorithms<Real>::LargestOverhang2D(first, second, point));
    });
}

void ConvertShortsToFloats(int count, const short* source, float* destination) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::ConvertShortsToFloats(count, source, destination);
    });
}

bool NFS_MATH_STDCALL SphereOverlapsColumn(const float* point, float radius, const void* body) {
    return WithPrecision([&]<class Real>() -> bool {
        return static_cast<bool>(GeometryAlgorithms<Real>::SphereOverlapsColumn(point, radius, body));
    });
}

bool NFS_MATH_STDCALL ExtentsOverlapColumn(const float* point, float radius, float above, float below, const void* body) {
    return WithPrecision([&]<class Real>() -> bool {
        return static_cast<bool>(GeometryAlgorithms<Real>::ExtentsOverlapColumn(point, radius, above, below, body));
    });
}

void GuardedDifferenceAndInverseSquare(const float* from, const float* to, float* inverse, float* difference) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::GuardedDifferenceAndInverseSquare(from, to, inverse, difference);
    });
}

void GuardedPlanarDifferenceAndInverseSquare(const float* from, const float* to, float* inverse, float* difference) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::GuardedPlanarDifferenceAndInverseSquare(from, to, inverse, difference);
    });
}

void AccumulateScaledPlanarRows(float* destination, const float* source, float scale) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::AccumulateScaledPlanarRows(destination, source, scale);
    });
}

void NFS_MATH_THISCALL AdvanceBothPointsAlongDelta(void* self, float step) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::AdvanceBothPointsAlongDelta(self, step);
    });
}

int BoxContainsBox(const float* low, const float* high, const float* innerLow, const float* innerHigh) {
    return WithPrecision([&]<class Real>() -> int {
        return static_cast<int>(GeometryAlgorithms<Real>::BoxContainsBox(low, high, innerLow, innerHigh));
    });
}

int BoxesOverlap(const float* low, const float* high, const float* otherLow, const float* otherHigh) {
    return WithPrecision([&]<class Real>() -> int {
        return static_cast<int>(GeometryAlgorithms<Real>::BoxesOverlap(low, high, otherLow, otherHigh));
    });
}

Calculation MapBetweenBounds(float low, float high, float first, float second, float value) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return static_cast<Calculation>(GeometryAlgorithms<Real>::MapBetweenBounds(low, high, first, second, value));
    });
}

bool FieldPairWithinTolerance(const void* first, int firstIndex, const void* second, int secondIndex) {
    return WithPrecision([&]<class Real>() -> bool {
        return static_cast<bool>(GeometryAlgorithms<Real>::FieldPairWithinTolerance(first, firstIndex, second, secondIndex));
    });
}

void NormalisePlanarScaled(float* result, const float* source, float scale) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::NormalisePlanarScaled(result, source, scale);
    });
}

float ProjectionFractionOnSegment(const float* point, const void* segment) {
    return WithPrecision([&]<class Real>() -> float {
        return static_cast<float>(GeometryAlgorithms<Real>::ProjectionFractionOnSegment(point, segment));
    });
}

void NormalisePlanar(float* result, const float* source) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::NormalisePlanar(result, source);
    });
}

float AngleBetweenVectors(const float* first, const float* second) {
    return WithPrecision([&]<class Real>() -> float {
        return static_cast<float>(GeometryAlgorithms<Real>::AngleBetweenVectors(first, second));
    });
}

void RotateThroughSquareMatrix(int count, const float* source, const void* matrix, float* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::RotateThroughSquareMatrix(count, source, matrix, result);
    });
}

int FourComponentsWithinTolerance(const float* first, const float* second, float tolerance) {
    return WithPrecision([&]<class Real>() -> int {
        return static_cast<int>(GeometryAlgorithms<Real>::FourComponentsWithinTolerance(first, second, tolerance));
    });
}

bool NFS_MATH_THISCALL PointInsideSixPlanes(const void* self, const void* sphere) {
    return WithPrecision([&]<class Real>() -> bool {
        return static_cast<bool>(GeometryAlgorithms<Real>::PointInsideSixPlanes(self, sphere));
    });
}

bool PointInsideSpannedBox(float x, float y, const float* corner, const float* span) {
    return WithPrecision([&]<class Real>() -> bool {
        return static_cast<bool>(GeometryAlgorithms<Real>::PointInsideSpannedBox(x, y, corner, span));
    });
}

void NormaliseSum(float* result, const float* first, const float* second) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::NormaliseSum(result, first, second);
    });
}

float SquaredDistanceToLine(const float* point, const float* origin, const float* target) {
    return WithPrecision([&]<class Real>() -> float {
        return static_cast<float>(GeometryAlgorithms<Real>::SquaredDistanceToLine(point, origin, target));
    });
}

void PerpendicularToLargestAxis(const float* source, float* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::PerpendicularToLargestAxis(source, result);
    });
}

void ScaleSixteenFields(float* values, float scale) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::ScaleSixteenFields(values, scale);
    });
}

void NFS_MATH_THISCALL TransformPointsStrided(const void* matrix, int count, const void* source, int sourceStride, void* destination, int destinationStride) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::TransformPointsStrided(matrix, count, source, sourceStride, destination, destinationStride);
    });
}

void PermuteMatrixAxes(float* destination, const float* source) {
    // 45E240 mixes MOV words and FLD/FSTP values and deliberately interleaves
    // reads with writes. This also defines its overlapping-buffer behavior.
    using Word = unsigned __attribute__((may_alias));
    auto* out = reinterpret_cast<volatile Word*>(destination);
    const auto* in = reinterpret_cast<const volatile Word*>(source);
    const auto wide = [&](unsigned i) {
        volatile ::nfs::math::Calculation value = __builtin_bit_cast(float, unsigned(in[i]));
        return value;
    };
    const auto store = [&](unsigned i, ::nfs::math::Calculation value) {
        volatile float rounded = static_cast<float>(value);
        out[i] = __builtin_bit_cast(unsigned, float(rounded));
    };
    const auto negative2 = -wide(2);
    const unsigned raw3 = in[3], raw11 = in[11];
    const auto value0 = wide(0);
    const auto negative1 = -wide(1);
    const unsigned raw10 = in[10];
    const float held1 = static_cast<float>(negative1);
    const auto negative8 = -wide(8);
    const auto value9 = wide(9);
    out[0] = raw10;
    store(1, negative8);
    out[3] = raw11;
    store(2, value9);
    const unsigned raw7 = in[7];
    const auto negative4 = -wide(4);
    const unsigned raw6 = in[6];
    const auto value5 = wide(5);
    out[8] = raw6;
    store(9, negative4);
    out[11] = raw7;
    store(10, value5);
    out[6] = __builtin_bit_cast(unsigned, held1);
    store(4, negative2);
    out[7] = raw3;
    store(5, value0);
    const unsigned raw15 = in[15];
    const auto negative12 = -wide(12);
    const auto value13 = wide(13);
    const unsigned raw14 = in[14];
    out[12] = raw14;
    store(13, negative12);
    out[15] = raw15;
    store(14, value13);
}

void NFS_MATH_THISCALL TransformFourVectors(const void* matrix, int count, const float* source, float* destination) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::TransformFourVectors(matrix, count, source, destination);
    });
}

void MergeRangeWithRange(float* low, float* high, const float* otherLow, const float* otherHigh) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::MergeRangeWithRange(low, high, otherLow, otherHigh);
    });
}

void NFS_MATH_THISCALL TransformPointsStridedToFour(const void* matrix, int count, const void* source, int sourceStride, void* destination, int destinationStride) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::TransformPointsStridedToFour(matrix, count, source, sourceStride, destination, destinationStride);
    });
}

void NFS_MATH_REGPARM3 LerpFourAndNormalise(const float* from, const float* to, float* result, float fraction) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::LerpFourAndNormalise(from, to, result, fraction);
    });
}

void NFS_MATH_THISCALL RotateVectorByMatrix(const void* matrix, const float* source, float* destination) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::RotateVectorByMatrix(matrix, source, destination);
    });
}

void AccumulateFourthTimesVector(const void* rows, const float* vector, float* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::AccumulateFourthTimesVector(rows, vector, result);
    });
}

void NFS_MATH_THISCALL TransformPointByMatrix(const void* matrix, const float* source, float* destination) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::TransformPointByMatrix(matrix, source, destination);
    });
}

void TransformPointThroughMatrix(const float* source, const void* matrix, float* destination) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::TransformPointThroughMatrix(source, matrix, destination);
    });
}

Calculation LargestGapEitherSide(const float* upper, const float* lower, const float* middle) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return static_cast<Calculation>(GeometryAlgorithms<Real>::LargestGapEitherSide(upper, lower, middle));
    });
}

void MakeIdentity4x4(float* matrix) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::MakeIdentity4x4(matrix);
    });
}

void AddScaledToEach(int count, const float* source, const float* value, float* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::AddScaledToEach(count, source, value, result);
    });
}

bool PointInsideOutline(const float* point, int count, const unsigned* indices, const void* vertices) {
    return WithPrecision([&]<class Real>() -> bool {
        return static_cast<bool>(GeometryAlgorithms<Real>::PointInsideOutline(point, count, indices, vertices));
    });
}

bool PointInsideTriangle(const float* point, const float* first, const float* second, const float* third) {
    return WithPrecision([&]<class Real>() -> bool {
        return static_cast<bool>(GeometryAlgorithms<Real>::PointInsideTriangle(point, first, second, third));
    });
}

void ClosestPointOnLine(const float* point, const void* line, float* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::ClosestPointOnLine(point, line, result);
    });
}

void NFS_MATH_THISCALL tCubic1D_ClampSecondDerivative(void* self, float limit) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::tCubic1D_ClampSecondDerivative(self, limit);
    });
}

void FillSixteenTapOffsets(unsigned width, unsigned height, void* out) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::FillSixteenTapOffsets(width, height, out);
    });
}

void NFS_MATH_THISCALL UnpackSignedAndUnsignedQuads(const void* self, float* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::UnpackSignedAndUnsignedQuads(self, result);
    });
}

void TurnRowsAboutFirstAxis(const void* source, float turns, void* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::TurnRowsAboutFirstAxis(source, turns, result);
    });
}

void TurnRowsAboutSecondAxis(const void* source, float turns, void* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::TurnRowsAboutSecondAxis(source, turns, result);
    });
}

void TurnRowsAboutThirdAxis(const void* source, float turns, void* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::TurnRowsAboutThirdAxis(source, turns, result);
    });
}

Calculation SineByPolynomial(float angle) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return static_cast<Calculation>(GeometryAlgorithms<Real>::SineByPolynomial(angle));
    });
}

Calculation CosineOfAngle(float angle) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return static_cast<Calculation>(GeometryAlgorithms<Real>::CosineOfAngle(angle));
    });
}

void SineAndCosineFromWord(void* sine, void* cosine, unsigned short turn) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::SineAndCosineFromWord(sine, cosine, turn);
    });
}

Calculation NFS_MATH_STDCALL TrapezoidWindow(float value, float centre, float width, float unused3) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return static_cast<Calculation>(GeometryAlgorithms<Real>::TrapezoidWindow(value, centre, width, unused3));
    });
}

void MultiplyMatrices(void* result, const void* first, const void* second) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::MultiplyMatrices(result, first, second);
    });
}

void MultiplyMatricesForward(const void* first, const void* second, void* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::MultiplyMatricesForward(first, second, result);
    });
}

void NFS_MATH_THISCALL UnpackNormalAndTangent(const unsigned short* self, float* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::UnpackNormalAndTangent(self, result);
    });
}

void NFS_MATH_THISCALL UnpackByteIntoSlot(const unsigned char* self, unsigned index, float* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::UnpackByteIntoSlot(self, index, result);
    });
}

void UnpackColour(unsigned packed, float* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::UnpackColour(packed, result);
    });
}

void UnpackColourWithOffsets(unsigned packed, const void* shift, const void* scale, const void* secondShift, void* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::UnpackColourWithOffsets(packed, shift, scale, secondShift, result);
    });
}

void MakeTurnMatrixFromThree(const float* turns, void* matrix) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::MakeTurnMatrixFromThree(turns, matrix);
    });
}

void MakeTurnAboutFirstAxis(float* matrix, float turns) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::MakeTurnAboutFirstAxis(matrix, turns);
    });
}

void MakeTurnAboutSecondAxis(float* matrix, float turns) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::MakeTurnAboutSecondAxis(matrix, turns);
    });
}

void MakeTurnAboutThirdAxis(float* matrix, float turns) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::MakeTurnAboutThirdAxis(matrix, turns);
    });
}

void SpinRowsAboutFirstAxis(const float* source, float turns, float* destination) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::SpinRowsAboutFirstAxis(source, turns, destination);
    });
}

void SpinRowsAboutSecondAxis(const float* source, float turns, float* destination) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::SpinRowsAboutSecondAxis(source, turns, destination);
    });
}

void SpinRowsAboutThirdAxis(const float* source, float turns, float* destination) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::SpinRowsAboutThirdAxis(source, turns, destination);
    });
}

bool NFS_MATH_REGPARM3 PointInsideRing(const void* point, int unused1, int count, const void* ring) {
    return WithPrecision([&]<class Real>() -> bool {
        return static_cast<bool>(GeometryAlgorithms<Real>::PointInsideRing(point, unused1, count, ring));
    });
}

bool PointInsideRingOnStack(const void* point, const void* ring, int count) {
    return WithPrecision([&]<class Real>() -> bool {
        return static_cast<bool>(GeometryAlgorithms<Real>::PointInsideRingOnStack(point, ring, count));
    });
}

bool PointInsideWideRing(const void* point, const void* ring, int count) {
    return WithPrecision([&]<class Real>() -> bool {
        return static_cast<bool>(GeometryAlgorithms<Real>::PointInsideWideRing(point, ring, count));
    });
}

bool TurnedBoxesOverlap(const void* first, const void* second, void* answer) {
    return WithPrecision([&]<class Real>() -> bool {
        return static_cast<bool>(GeometryAlgorithms<Real>::TurnedBoxesOverlap(first, second, answer));
    });
}

float NFS_MATH_THISCALL LargestEdgeCrossXY(const void* self, const void* point) {
    return WithPrecision([&]<class Real>() -> float {
        return static_cast<float>(GeometryAlgorithms<Real>::LargestEdgeCrossXY(self, point));
    });
}

void BlendTurns(const void* first, const void* second, void* result, float amount) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::BlendTurns(first, second, result, amount);
    });
}

void NFS_MATH_THISCALL AxisAngleToRows(void* result, float angle, float axisLead, float axisAcross, float axisThrough) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::AxisAngleToRows(result, angle, axisLead, axisAcross, axisThrough);
    });
}

void NFS_MATH_THISCALL AxisAngleToAffine(void* result, float angle, float axisLead, float axisAcross, float axisThrough) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::AxisAngleToAffine(result, angle, axisLead, axisAcross, axisThrough);
    });
}

void NFS_MATH_THISCALL TransformVectorArray(const void* self, int count, const void* source, int sourceStride, void* destination, int destinationStride) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::TransformVectorArray(self, count, source, sourceStride, destination, destinationStride);
    });
}

float* ClampVectorBetween(float* value, const float* low, const float* high) {
    return WithPrecision([&]<class Real>() -> float* {
        return static_cast<float*>(GeometryAlgorithms<Real>::ClampVectorBetween(value, low, high));
    });
}

Calculation RootOfOnePlus(float value) {
    return WithPrecision([&]<class Real>() -> Calculation {
        return static_cast<Calculation>(GeometryAlgorithms<Real>::RootOfOnePlus(value));
    });
}

float NFS_MATH_STDCALL ShapeAxisIntoRange(int reading, int bend, int low, int high) {
    return WithPrecision([&]<class Real>() -> float {
        return static_cast<float>(GeometryAlgorithms<Real>::ShapeAxisIntoRange(reading, bend, low, high));
    });
}

void NFS_MATH_THISCALL UnpackTwelveBitQuad(const void* self, float* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::UnpackTwelveBitQuad(self, result);
    });
}

void NFS_MATH_THISCALL UnpackSixBitQuad(const void* self, const float* table, float* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::UnpackSixBitQuad(self, table, result);
    });
}

void UnpackBytesToVector(unsigned packed, const void* offset, const void* scale, const void* bias, void* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::UnpackBytesToVector(packed, offset, scale, bias, result);
    });
}

void NFS_MATH_THISCALL UnpackBytesThroughBlock(const void* self, const void* block, float* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::UnpackBytesThroughBlock(self, block, result);
    });
}

void NFS_MATH_THISCALL ExpandPackedFrameRows(const void* self, void* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::ExpandPackedFrameRows(self, result);
    });
}

void ClosestPointOnSegmentXZBody(const float* point, const void* segment, float* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::ClosestPointOnSegmentXZBody(point, segment, result);
    });
}

#if defined(__x86_64__)
void ClosestPointOnSegmentXZ(const float* point, const void* segment, float* result) {
    return WithPrecision([&]<class Real>() -> void {
        GeometryAlgorithms<Real>::ClosestPointOnSegmentXZ(point, segment, result);
    });
}
#endif

} // namespace nfs::math
