#include "game/math/quaternions/quaternion_math.h"
#include "game/math/calculation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/native_transcendentals.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::math {
namespace {
// Immutable scalar values come from core/original_data/shared/rdata.cpp.
// Float stores retain the original rounding points; binary64 evaluates
// unrounded intermediates on x64, with no extended-precision fallback.
template<class T> T& At(void* p, unsigned offset) { return *reinterpret_cast<T*>(static_cast<char*>(p)+offset); }
template<class T> const T& At(const void* p, unsigned offset) { return *reinterpret_cast<const T*>(static_cast<const char*>(p)+offset); }
template<class Real> Real Wide(float value) { return value; }
template<class Real> Real Doubled(Real value) { return value+value; }
inline float Narrow(auto value) { volatile float result=static_cast<float>(value); return result; }
template<class Real> Real SquareRoot(Real value) { return ::nfs::SquareRoot(value); }
inline Calculation Cosine(Calculation value) { return ::nfs::Cosine(value); }
inline Calculation Sine(Calculation value) { return ::nfs::Sine(value); }
template<class Real> Real Product(Calculation a, Calculation b) { return a*b; }
inline float Cell(const void* p,int r,int c) { return At<float>(p,r*16+c*4); }
inline float Diagonal(const void* p,int i) { return At<float>(p,i*20); }
}

// From legacy/geom.cpp; original address retained below.
void MultiplyQuaternions(const float* left, const float* right, float* result) {
    return WithPrecision([&]<class Real>() {
#if defined(__x86_64__)
// Preserve PC24's register exponent range until the four F32 stores.
auto round = [](Calculation v) { return RoundCalculation<Real>(v); };
auto product = [&](float a, float b) { return round(Calculation(a) * b); };
result[0] =
    round(round(round(product(left[0], right[3]) - product(right[2], left[1])) + product(right[1], left[2])) +
          product(left[3], right[0]));
result[1] =
    round(round(round(product(left[1], right[3]) + product(right[2], left[0])) - product(left[2], right[0])) +
          product(right[1], left[3]));
result[2] =
    round(round(round(product(right[2], left[3]) + product(left[2], right[3])) - product(right[1], left[0])) +
          product(left[1], right[0]));
result[3] =
    round(product(left[3], right[3]) -
          round(round(product(left[0], right[0]) + product(right[1], left[1])) + product(right[2], left[2])));
#else

        result[0] = Wide<Real>(left[0]) * Wide<Real>(right[3]) - Wide<Real>(right[2]) * Wide<Real>(left[1]) + Wide<Real>(right[1]) * Wide<Real>(left[2]) +
                    Wide<Real>(left[3]) * Wide<Real>(right[0]);
        result[1] = Wide<Real>(left[1]) * Wide<Real>(right[3]) + Wide<Real>(right[2]) * Wide<Real>(left[0]) - Wide<Real>(left[2]) * Wide<Real>(right[0]) +
                    Wide<Real>(right[1]) * Wide<Real>(left[3]);
        result[2] = Wide<Real>(right[2]) * Wide<Real>(left[3]) + Wide<Real>(left[2]) * Wide<Real>(right[3]) - Wide<Real>(right[1]) * Wide<Real>(left[0]) +
                    Wide<Real>(left[1]) * Wide<Real>(right[0]);
        result[3] = Wide<Real>(left[3]) * Wide<Real>(right[3]) -
                    (Wide<Real>(left[0]) * Wide<Real>(right[0]) + Wide<Real>(right[1]) * Wide<Real>(left[1]) + Wide<Real>(right[2]) * Wide<Real>(left[2]));
#endif
        });
}

// From legacy/geom4.cpp; original address retained below.
void NormaliseQuaternionInPlace(float* quaternion) {
    return WithPrecision([&]<class Real>() {
        const Real x = quaternion[0];
        const Real y = quaternion[1];
        const Real z = quaternion[2];
        const Real w = quaternion[3];
        // The original rounds the squared sum, retains the root unrounded,
        // then rounds the reciprocal before its branch and four products.
        const Real length =
            SquareRoot<Real>(Narrow(x * x + y * y + z * z + w * w));
        const float inverse = Narrow(1.0f / length);

        if (inverse > 0.00001f) {
            quaternion[0] = inverse * quaternion[0];
            quaternion[1] = inverse * quaternion[1];
            quaternion[2] = inverse * quaternion[2];
            quaternion[3] = inverse * quaternion[3];
            return;
        }

        quaternion[0] = 0.0f;
        quaternion[1] = 0.0f;
        quaternion[2] = 0.0f;
        At<unsigned>(quaternion, 0xc) = 0x3f800000;
        });
}

// From legacy/geom4.cpp; original address retained below.
void RestoreQuaternionScalar(int negative, float* quaternion) {
    return WithPrecision([&]<class Real>() {
        const Real x = quaternion[0];
        const Real y = quaternion[1];
        const Real z = quaternion[2];
        const Real sum = x * x + y * y + z * z;

        if (sum > 1.0f) {
            const Real length = SquareRoot<Real>(sum);
            At<unsigned>(quaternion, 0xc) = 0;
            const Real inverse = Real(1) / length;
            quaternion[0] = inverse * quaternion[0];
            quaternion[1] = inverse * quaternion[1];
            quaternion[2] = inverse * quaternion[2];
            return;
        }

        const Real scalar = SquareRoot<Real>(Real(1) - sum);
        quaternion[3] = scalar;
        if (negative > 0) {
            quaternion[3] = -scalar;
        }
        });
}

// From legacy/geom9.cpp; original address retained below.
void QuaternionFromEulerAngles(const float* angles, float* result) {
    return WithPrecision([&]<class Real>() {
        const Real firstHalf = Wide<Real>(angles[0]) * 0.5f;
        const Real secondHalf = Wide<Real>(angles[1]) * 0.5f;
        const Real thirdHalf = Narrow(angles[2] * 0.5f);

        const Real cosineFirst = Narrow(Cosine(firstHalf));
        const Real cosineSecond = Narrow(Cosine(secondHalf));
        const Real cosineThird = Narrow(Cosine(thirdHalf));
        const Real sineFirst = Narrow(Sine(firstHalf));
        const Calculation sineSecond = Sine(secondHalf);
        const Calculation sineThird = Sine(thirdHalf);

        // `fstp DWORD PTR [esp]` at 0x0048d938 and `fstp DWORD PTR [esp+0xc]` at
        // 0x0048d94f: these two are the pair that is used twice each, and both
        // uses read the slot back. Both operands are already float here, so the
        // product needs the volatile slot to be narrowed at all.
        volatile float bothCosineSlot = cosineThird * cosineFirst;
        volatile float bothSineSlot = sineThird * sineFirst;
        const Real bothCosine = bothCosineSlot;
        const Real bothSine = bothSineSlot;
        const Real crossFirst = cosineFirst * sineThird;
        const Real crossSecond = sineFirst * cosineThird;

        result[0] = cosineSecond * crossSecond - Product<Real>(crossFirst, sineSecond);
        result[1] = Product<Real>(bothCosine, sineSecond) + bothSine * cosineSecond;
        result[2] = crossFirst * cosineSecond - Product<Real>(crossSecond, sineSecond);
        result[3] = Product<Real>(bothSine, sineSecond) + bothCosine * cosineSecond;
        });
}

// From legacy/geom9.cpp; original address retained below.
float* NFS_THISCALL PublishQuaternionProduct(const void* self, float* result,
                                             const float* other) {
    return WithPrecision([&]<class Real>() {
        const Real crossFirst =
            Wide<Real>(Wide<Real>(At<float>(self, 0x04))) * Wide<Real>(other[2]) - Wide<Real>(Wide<Real>(other[1])) * Wide<Real>(At<float>(self, 0x08));
        const Real crossSecond =
            Wide<Real>(Wide<Real>(other[0])) * Wide<Real>(At<float>(self, 0x08)) - Wide<Real>(Wide<Real>(At<float>(self, 0x00))) * Wide<Real>(other[2]);
        // `fstp DWORD PTR [esp+0x8]` at 0x005ad11d puts the third cross term down
        // as a float and 0x005ad15b adds the slot back in; the other two never
        // leave the stack. Both operands are float, so the slot has to be
        // volatile -- a named float would keep the extended value.
        volatile float crossThirdSlot =
            Wide<Real>(other[1]) * Wide<Real>(At<float>(self, 0x00)) - Wide<Real>(At<float>(self, 0x04)) * Wide<Real>(other[0]);
        const Real crossThird = crossThirdSlot;

        const Real first = (Wide<Real>(At<float>(self, 0x0c)) * Wide<Real>(other[0]) +
                             Wide<Real>(other[3]) * Wide<Real>(At<float>(self, 0x00))) +
                            crossFirst;
        const Real second = (Wide<Real>(other[3]) * Wide<Real>(At<float>(self, 0x04)) +
                              Wide<Real>(other[1]) * Wide<Real>(At<float>(self, 0x0c))) +
                             crossSecond;
        const Real third = (Wide<Real>(At<float>(self, 0x0c)) * Wide<Real>(other[2]) +
                             Wide<Real>(other[3]) * Wide<Real>(At<float>(self, 0x08))) +
                            crossThird;

        const Real fourth =
            Wide<Real>(other[3]) * Wide<Real>(At<float>(self, 0x0c)) -
            ((Wide<Real>(other[0]) * Wide<Real>(At<float>(self, 0x00)) + Wide<Real>(other[1]) * Wide<Real>(At<float>(self, 0x04))) +
             Wide<Real>(other[2]) * Wide<Real>(At<float>(self, 0x08)));

        result[0] = first;
        result[1] = second;
        result[2] = third;
        result[3] = fourth;
        return result;
        });
}

// From legacy/geom10.cpp; original address retained below.
void CombineQuaternions(float* result, const float* first,
                        const float* second) {
    return WithPrecision([&]<class Real>() {
        const Real firstScalar = Wide<Real>(first[3]);
        const Real secondScalar = Wide<Real>(second[3]);

        const Real scalar =
            Wide<Real>(secondScalar) * firstScalar -
            ((Wide<Real>(Wide<Real>(first[2])) * Wide<Real>(second[2]) + Wide<Real>(Wide<Real>(second[1])) * Wide<Real>(first[1])) + Wide<Real>(Wide<Real>(first[0])) * Wide<Real>(second[0]));

        const Real crossFirst = Wide<Real>(Wide<Real>(first[1])) * Wide<Real>(second[2]) - Wide<Real>(Wide<Real>(first[2])) * Wide<Real>(second[1]);
        const Real crossSecond = Wide<Real>(Wide<Real>(first[2])) * Wide<Real>(second[0]) - Wide<Real>(Wide<Real>(first[0])) * Wide<Real>(second[2]);

        // Original stores at 0x00463C01, 0x00463C0D and 0x00463C29 round
        // three of the six intermediates to binary32 before their next use.
        volatile float crossThirdSlot = Wide<Real>(second[1]) * Wide<Real>(first[0]) - Wide<Real>(first[1]) * Wide<Real>(second[0]);
        const Real crossThird = crossThirdSlot;

        volatile float leadingSlot = firstScalar * Wide<Real>(second[0]) + crossFirst;
        const Real leading = leadingSlot;
        const Real middle = Wide<Real>(firstScalar) * Wide<Real>(second[1]) + crossSecond;
        volatile float trailingSlot = firstScalar * Wide<Real>(second[2]) + crossThird;
        const Real trailing = trailingSlot;

        // All four components are buffered before the first output store at
        // 0x00463C4E, including when output partially overlaps either input.
        const Real resultFirst = Wide<Real>(secondScalar) * Wide<Real>(first[0]) + leading;
        const Real resultSecond = middle + Wide<Real>(secondScalar) * Wide<Real>(first[1]);
        const Real resultThird = Wide<Real>(secondScalar) * Wide<Real>(first[2]) + trailing;

        result[0] = resultFirst;
        result[1] = resultSecond;
        result[2] = resultThird;
        result[3] = scalar;
        });
}

// From legacy/geom12.cpp; original address retained below.
void QuaternionToRows(const void* quaternion, void* result) {
    return WithPrecision([&]<class Real>() {
        const Real first = At<float>(quaternion, 0x00);
        const Real second = At<float>(quaternion, 0x04);
        const Real third = At<float>(quaternion, 0x08);
        const Real fourth = At<float>(quaternion, 0x0c);

        // Every one of the seven below is parked in a slot because the original
        // parks it -- 0x00767F15 for the doubled third, then 0x00767F1E,
        // 0x00767F27, 0x00767F32, 0x00767F3A, 0x00767F42 and 0x00767F4B for the
        // six products -- and every one of them is read back out of that slot
        // further down. Naming the variable `float` rounds nothing: a product of
        // two floats is already float-typed, so at -O3 it stays on the x87 stack
        // at full width, and an explicit cast is no better -- GCC dropped two of
        // the four in the sibling below and kept two, which is how the one-bit
        // difference in its 0x18 cell was found.
        //
        // The last three are NOT parked: the original holds them in st(0), st(1)
        // and st(2) from 0x00767F4F to the end.
        const Real doubledFirst = Doubled<Real>(first);
        const Real doubledSecond = Doubled<Real>(second);
        volatile float doubledThirdSlot = Doubled<Real>(third);
        const Real doubledThird = doubledThirdSlot;

        volatile float firstFourthSlot = doubledFirst * fourth;
        volatile float secondFourthSlot = doubledSecond * fourth;
        volatile float thirdFourthSlot = doubledThird * fourth;
        volatile float firstFirstSlot = doubledFirst * first;
        volatile float secondFirstSlot = doubledSecond * first;
        volatile float thirdFirstSlot = doubledThird * first;
        const Real firstFourth = firstFourthSlot;
        const Real secondFourth = secondFourthSlot;
        const Real thirdFourth = thirdFourthSlot;
        const Real firstFirst = firstFirstSlot;
        const Real secondFirst = secondFirstSlot;
        const Real thirdFirst = thirdFirstSlot;
        const Real secondSecond = doubledSecond * second;
        const Real thirdSecond = Wide<Real>(doubledThird) * second;
        const Real thirdThird = Wide<Real>(doubledThird) * third;

        At<float>(result, 0x00) =
            (1.0f - secondSecond) - thirdThird;
        At<float>(result, 0x04) = secondFirst + thirdFourth;
        At<float>(result, 0x08) = thirdFirst - secondFourth;
        At<float>(result, 0x0c) = secondFirst - thirdFourth;

        const Real withoutFirst = 1.0f - firstFirst;
        volatile float withoutFirstSlot = withoutFirst;
        const Real withoutFirstStored = withoutFirstSlot;
        At<float>(result, 0x10) = withoutFirst - thirdThird;

        At<float>(result, 0x14) = firstFourth + thirdSecond;
        At<float>(result, 0x18) = thirdFirst + secondFourth;
        At<float>(result, 0x1c) = thirdSecond - firstFourth;
        At<float>(result, 0x20) = withoutFirstStored - secondSecond;
        });
}

// From legacy/geom12.cpp; original address retained below.
void QuaternionToColumns(const void* quaternion, void* result) {
    return WithPrecision([&]<class Real>() {
        const Real first = At<float>(quaternion, 0x00);
        const Real second = At<float>(quaternion, 0x04);
        const Real third = At<float>(quaternion, 0x08);
        const Real fourth = At<float>(quaternion, 0x0c);

        // The four parked ones are 0x005C629F, 0x005C62AA, 0x005C62B6 and
        // 0x005C62C2; the five that stay wide the original keeps on the stack to
        // the end. Naming the type is not enough here and it was measured: GCC
        // honoured two of the four casts and dropped the other two, and the cell
        // at +0x18 -- `thirdFirst - fourthSecond`, both parked in the original --
        // came out one bit apart on the quaternion (0.1, -0.3, 0.7, -0.64031242).
        const Real firstFirst = Doubled<Real>(first * first);
        const Real secondSecond = Doubled<Real>(second * second);
        const Real thirdThird = Doubled<Real>(third * third);
        const Real secondFirst = Doubled<Real>(second * first);
        volatile float thirdFirstSlot = Doubled<Real>(third * first);
        volatile float fourthFirstSlot = Doubled<Real>(fourth * first);
        volatile float thirdSecondSlot = Doubled<Real>(third * second);
        volatile float fourthSecondSlot = Doubled<Real>(fourth * second);
        const Real thirdFirst = thirdFirstSlot;
        const Real fourthFirst = fourthFirstSlot;
        const Real thirdSecond = thirdSecondSlot;
        const Real fourthSecond = fourthSecondSlot;
        const Real fourthThird = Doubled<Real>(fourth * third);

        At<float>(result, 0x00) =
            (1.0f - secondSecond) - thirdThird;
        At<float>(result, 0x04) = secondFirst - fourthThird;
        At<float>(result, 0x08) = fourthSecond + thirdFirst;
        At<float>(result, 0x0c) = fourthThird + secondFirst;

        const Real withoutFirst = 1.0f - firstFirst;
        volatile float withoutFirstSlot = withoutFirst;
        const Real withoutFirstStored = withoutFirstSlot;
        At<float>(result, 0x10) = withoutFirst - thirdThird;

        At<float>(result, 0x14) = thirdSecond - fourthFirst;
        At<float>(result, 0x18) = thirdFirst - fourthSecond;
        At<float>(result, 0x1c) = thirdSecond + fourthFirst;
        At<float>(result, 0x20) = withoutFirstStored - secondSecond;
        });
}

// From legacy/geom14.cpp; original address retained below.
void TurnVectorByQuaternion(const void* quaternion, const void* vector,
                            void* result) {
    return WithPrecision([&]<class Real>() {
        const Real first = At<float>(quaternion, 0x00);
        const Real second = At<float>(quaternion, 0x04);
        const Real third = At<float>(quaternion, 0x08);
        const Real fourth = At<float>(quaternion, 0x0c);

        // Six of the nine products go through a frame slot and the third doubled
        // component with them -- `fstp [esp+0x1c]` at 0x0048DFC9 and the five
        // that follow it down to 0x0048DFFF. The other three stay on the stack of
        // the coprocessor from 0x0048E003 to the end.
        const Real doubledFirst = Doubled<Real>(first);
        const Real doubledSecond = Doubled<Real>(second);
        const Real doubledThird = Narrow(Doubled<Real>(third));

        const Real firstFourth = Narrow(doubledFirst * fourth);
        const Real secondFourth = Narrow(doubledSecond * fourth);
        const Real thirdFourth = Narrow(Wide<Real>(doubledThird) * fourth);
        const Real firstFirst = Narrow(doubledFirst * first);
        const Real secondFirst = Narrow(doubledSecond * first);
        const Real thirdFirst = Narrow(Wide<Real>(doubledThird) * first);
        const Real secondSecond = doubledSecond * second;
        const Real thirdSecond = Wide<Real>(doubledThird) * second;
        const Real thirdThird = Wide<Real>(doubledThird) * third;

        // The vector is read again for every row, and that is not a convenience
        // to undo: the original takes `[eax]`, `[eax+8]` and `[eax+4]` for the
        // first row at 0x0048E022, 0x0048E02C and 0x0048E038, writes `[ecx]` at
        // 0x0048E03D, and only then reads `[eax+4]` again at 0x0048E049. With the
        // answer laid over the vector -- which its callers do -- the second row
        // sees the first row's result, and reading the three components once into
        // locals would hand it the old value instead.
        At<float>(result, 0x00) =
            ((1.0f - (thirdThird + secondSecond)) *
                 At<float>(vector, 0x00) +
             (Wide<Real>(thirdFirst) + secondFourth) * At<float>(vector, 0x08)) +
            (Wide<Real>(secondFirst) - thirdFourth) * At<float>(vector, 0x04);

        At<float>(result, 0x04) =
            ((1.0f - (thirdThird + firstFirst)) *
                 At<float>(vector, 0x04) +
             (Wide<Real>(secondFirst) + thirdFourth) * At<float>(vector, 0x00)) +
            (thirdSecond - firstFourth) * At<float>(vector, 0x08);

        At<float>(result, 0x08) =
            ((1.0f - (secondSecond + firstFirst)) *
                 At<float>(vector, 0x08) +
             (Wide<Real>(thirdFirst) - secondFourth) * At<float>(vector, 0x00)) +
            (thirdSecond + firstFourth) * At<float>(vector, 0x04);
        });
}

// From legacy/geom15.cpp; original address retained below.
void TurnPointByQuaternion(const void* quaternion, const void* vector,
                           void* result) {
    return WithPrecision([&]<class Real>() {
#if defined(__x86_64__)
// Products of subnormal source words keep the register exponent until
// the final store, even when the active significand precision is 24.
auto round = [](Calculation v) { return RoundCalculation<Real>(v); };
auto add = [&](Calculation a, Calculation b) { return round(a + b); };
auto sub = [&](Calculation a, Calculation b) { return round(a - b); };
auto mul = [&](Calculation a, Calculation b) { return round(a * b); };
const Calculation first = At<float>(quaternion, 0), second = At<float>(quaternion, 4);
const Calculation third = At<float>(quaternion, 8), fourth = At<float>(quaternion, 12);
const Calculation doubledFirst = add(first, first), doubledSecond = add(second, second);
const Calculation doubledThird = Narrow(add(third, third));
const Calculation firstFourth = Narrow(mul(doubledFirst, fourth));
const Calculation secondFourth = Narrow(mul(doubledSecond, fourth));
const Calculation thirdFourth = Narrow(mul(doubledThird, fourth));
const Calculation firstFirst = Narrow(mul(doubledFirst, first));
const Calculation secondFirst = Narrow(mul(first, doubledSecond));
const Calculation thirdFirst = Narrow(mul(doubledThird, first));
const Calculation secondSecond = mul(doubledSecond, second);
const Calculation thirdSecond = mul(doubledThird, second);
const Calculation thirdThird = mul(doubledThird, third);
auto carry = [&](Calculation a, unsigned ai, Calculation b, unsigned bi, Calculation c, unsigned ci) {
    return add(add(mul(a, At<float>(vector, ai)), mul(b, At<float>(vector, bi))),
               mul(c, At<float>(vector, ci)));
};
At<float>(result, 0) = carry(sub(1, add(thirdThird, secondSecond)), 0, add(thirdFirst, secondFourth), 8,
                             sub(secondFirst, thirdFourth), 4);
At<float>(result, 4) = carry(sub(1, add(thirdThird, firstFirst)), 4, add(secondFirst, thirdFourth), 0,
                             sub(thirdSecond, firstFourth), 8);
const Calculation last = carry(sub(1, add(secondSecond, firstFirst)), 8, sub(thirdFirst, secondFourth), 0,
                               add(thirdSecond, firstFourth), 4);
At<unsigned>(result, 12) = 0x3f800000u;
At<float>(result, 8) = last;
#else

        const Real first = At<float>(quaternion, 0x00);
        const Real second = At<float>(quaternion, 0x04);
        const Real third = At<float>(quaternion, 0x08);
        const Real fourth = At<float>(quaternion, 0x0c);

        const Real doubledFirst = Doubled<Real>(first);
        const Real doubledSecond = Doubled<Real>(second);
        const Real doubledThird = Narrow(Doubled<Real>(third));

        const Real firstFourth = Narrow(doubledFirst * fourth);
        const Real secondFourth = Narrow(doubledSecond * fourth);
        const Real thirdFourth = Narrow(Wide<Real>(doubledThird) * fourth);
        const Real firstFirst = Narrow(doubledFirst * first);
        const Real secondFirst = Narrow(doubledSecond * first);
        const Real thirdFirst = Narrow(Wide<Real>(doubledThird) * first);
        const Real secondSecond = doubledSecond * second;
        const Real thirdSecond = Wide<Real>(doubledThird) * second;
        const Real thirdThird = Wide<Real>(doubledThird) * third;

        // The source vector is read out of memory again for every component, in
        // the order the original reads it, because the original holds no copy: it
        // has spent its whole frame on the nine products above. A destination
        // laid over the source therefore feeds the second and third components
        // from what the first store left behind.
        At<float>(result, 0x00) =
            ((1.0f - (thirdThird + secondSecond)) *
                 At<float>(vector, 0x00) +
             (thirdFirst + secondFourth) * At<float>(vector, 0x08)) +
            (secondFirst - thirdFourth) * At<float>(vector, 0x04);

        At<float>(result, 0x04) =
            ((1.0f - (thirdThird + firstFirst)) *
                 At<float>(vector, 0x04) +
             (secondFirst + thirdFourth) * At<float>(vector, 0x00)) +
            (thirdSecond - firstFourth) * At<float>(vector, 0x08);

        const Real last =
            ((1.0f - (secondSecond + firstFirst)) *
                 At<float>(vector, 0x08) +
             (thirdFirst - secondFourth) * At<float>(vector, 0x00)) +
            (thirdSecond + firstFourth) * At<float>(vector, 0x04);

        At<unsigned>(result, 0x0c) = 0x3f800000u;
        At<float>(result, 0x08) = last;
#endif
        });
}

// From legacy/geom15.cpp; original address retained below.
void NFS_THISCALL QuaternionSelfToAffine(const void* self, void* result) {
    return WithPrecision([&]<class Real>() {
        const Real first = At<float>(self, 0x00);
        const Real second = At<float>(self, 0x04);
        const Real third = At<float>(self, 0x08);
        const Real fourth = At<float>(self, 0x0c);

        const Real doubledFirst = Doubled<Real>(first);
        const Real doubledSecond = Doubled<Real>(second);
        const Real doubledThird = Narrow(Doubled<Real>(third));

        const Real firstFirst = Narrow(doubledFirst * first);
        const Real secondFirst = Narrow(doubledSecond * first);
        const Real thirdFirst = Narrow(Wide<Real>(doubledThird) * first);
        const Real secondSecond = Narrow(doubledSecond * second);
        const Real thirdSecond = Narrow(Wide<Real>(doubledThird) * second);
        const Real thirdThird = Narrow(Wide<Real>(doubledThird) * third);
        const Real firstFourth = Narrow(doubledFirst * fourth);
        const Real secondFourth = doubledSecond * fourth;
        const Real thirdFourth = Wide<Real>(doubledThird) * fourth;

        At<int>(result, 0x30) = 0;
        At<int>(result, 0x34) = 0;
        At<int>(result, 0x38) = 0;
        At<int>(result, 0x0c) = 0;
        At<int>(result, 0x1c) = 0;
        At<int>(result, 0x2c) = 0;
        At<unsigned>(result, 0x3c) = 0x3f800000u;

        At<float>(result, 0x00) =
            (1.0f - secondSecond) - thirdThird;
        At<float>(result, 0x10) = secondFirst - thirdFourth;
        At<float>(result, 0x20) = secondFourth + thirdFirst;
        At<float>(result, 0x04) = thirdFourth + secondFirst;

        const Real withoutFirst = Wide<Real>(1.0f) - firstFirst;
        At<float>(result, 0x14) = withoutFirst - thirdThird;
        At<float>(result, 0x24) = thirdSecond - firstFourth;
        At<float>(result, 0x08) = thirdFirst - secondFourth;
        At<float>(result, 0x18) = firstFourth + thirdSecond;
        At<float>(result, 0x28) = withoutFirst - secondSecond;
        });
}

// From legacy/geom16.cpp; original address retained below.
void NFS_THISCALL FEQuaternion_GetMatrix(const void* self, void* result) {
    return WithPrecision([&]<class Real>() {
        const Real first = At<float>(self, 0x00);
        const Real second = At<float>(self, 0x04);
        const Real third = At<float>(self, 0x08);
        const Real fourth = At<float>(self, 0x0c);

        // Seven of the nine products go through a slot at 0x005AFF65..0x005AFFA3
        // and come back rounded; the last two stay on the stack. Naming the type
        // does not round -- a product of two floats is not a conversion, and at
        // -O3 it keeps the width of the register it was made in.
        const Real doubledFirst = Doubled<Real>(first);
        const Real doubledSecond = Doubled<Real>(second);
        volatile float doubledThirdSlot = static_cast<float>(Doubled<Real>(third));
        const Real doubledThird = doubledThirdSlot;

        volatile float firstFirstSlot = static_cast<float>(doubledFirst * first);
        const Real firstFirst = firstFirstSlot;
        volatile float secondFirstSlot = static_cast<float>(doubledSecond * first);
        const Real secondFirst = secondFirstSlot;
        volatile float thirdFirstSlot = doubledThird * first;
        const Real thirdFirst = thirdFirstSlot;
        volatile float secondSecondSlot =
            static_cast<float>(doubledSecond * second);
        const Real secondSecond = secondSecondSlot;
        volatile float thirdSecondSlot = doubledThird * second;
        const Real thirdSecond = thirdSecondSlot;
        volatile float thirdThirdSlot = doubledThird * third;
        const Real thirdThird = thirdThirdSlot;
        volatile float firstFourthSlot = static_cast<float>(doubledFirst * fourth);
        const Real firstFourth = firstFourthSlot;
        const Real secondFourth = doubledSecond * fourth;
        const Real thirdFourth = Wide<Real>(doubledThird) * fourth;

        At<int>(result, 0x30) = 0;
        At<int>(result, 0x34) = 0;
        At<int>(result, 0x38) = 0;
        At<int>(result, 0x0c) = 0;
        At<int>(result, 0x1c) = 0;
        At<int>(result, 0x2c) = 0;

        At<float>(result, 0x00) =
            1.0f - (thirdThird + secondSecond);
        At<unsigned>(result, 0x3c) = 0x3f800000u;

        At<float>(result, 0x10) = secondFirst - thirdFourth;
        At<float>(result, 0x20) = secondFourth + thirdFirst;
        At<float>(result, 0x04) = thirdFourth + secondFirst;
        At<float>(result, 0x14) = 1.0f - (thirdThird + firstFirst);
        At<float>(result, 0x24) = thirdSecond - firstFourth;
        At<float>(result, 0x08) = thirdFirst - secondFourth;
        At<float>(result, 0x18) = firstFourth + thirdSecond;
        At<float>(result, 0x28) = 1.0f - (secondSecond + firstFirst);
        });
}

// From legacy/geom17.cpp; original address retained below.
void ScaledQuaternionToAffine(const void* scale, const void* quaternion,
                              const void* place, void* result) {
    return WithPrecision([&]<class Real>() {
        const Real first = At<float>(quaternion, 0x00);
        const Real second = At<float>(quaternion, 0x04);
        const Real third = At<float>(quaternion, 0x08);
        const Real fourth = At<float>(quaternion, 0x0c);

        const Real firstFirst = Doubled<Real>(Wide<Real>(first) * first);
        const Real secondSecond = Doubled<Real>(Wide<Real>(second) * second);
        const Real thirdThird = Doubled<Real>(Wide<Real>(third) * third);
        const Real secondFirst = Doubled<Real>(Wide<Real>(first) * second);
        const Real thirdFirst = Narrow(Doubled<Real>(Wide<Real>(third) * first));
        const Real fourthFirst = Narrow(Doubled<Real>(Wide<Real>(fourth) * first));
        const Real thirdSecond = Narrow(Doubled<Real>(Wide<Real>(third) * second));
        const Real fourthSecond = Narrow(Doubled<Real>(Wide<Real>(fourth) * second));
        const Real fourthThird = Doubled<Real>(Wide<Real>(fourth) * third);

        At<float>(result, 0x00) =
            (1.0f - (thirdThird + secondSecond)) *
            At<float>(scale, 0x00);
        At<float>(result, 0x04) = (fourthThird + secondFirst) * At<float>(scale, 0x04);
        At<float>(result, 0x08) = (thirdFirst - fourthSecond) * At<float>(scale, 0x08);
        At<int>(result, 0x0c) = 0;

        At<float>(result, 0x10) = (secondFirst - fourthThird) * At<float>(scale, 0x00);
        At<float>(result, 0x14) =
            (1.0f - (thirdThird + firstFirst)) *
            At<float>(scale, 0x04);
        At<float>(result, 0x18) = (thirdSecond + fourthFirst) * At<float>(scale, 0x08);
        At<int>(result, 0x1c) = 0;

        At<float>(result, 0x20) = (fourthSecond + thirdFirst) * At<float>(scale, 0x00);
        At<float>(result, 0x24) = (thirdSecond - fourthFirst) * At<float>(scale, 0x04);
        At<float>(result, 0x28) =
            (1.0f - (secondSecond + firstFirst)) *
            At<float>(scale, 0x08);
        At<int>(result, 0x2c) = 0;

        At<int>(result, 0x30) = At<int>(place, 0x00);
        At<int>(result, 0x34) = At<int>(place, 0x04);
        At<int>(result, 0x38) = At<int>(place, 0x08);
        At<unsigned>(result, 0x3c) = 0x3f800000u;
        });
}

// From legacy/geom18.cpp; original address retained below.
void NFS_THISCALL QuaternionArgsToAffine(void* self, float first, float second,
                                         float third, float fourth,
                                         int placeAlong, int placeAcross,
                                         int placeThrough) {
    return WithPrecision([&]<class Real>() {
        const Real doubledFirst = Doubled<Real>(first);
        const Real doubledSecond = Doubled<Real>(second);
        const Real doubledThird = Narrow(Doubled<Real>(third));

        At<int>(self, 0x0c) = 0;
        At<int>(self, 0x1c) = 0;
        At<int>(self, 0x2c) = 0;
        At<int>(self, 0x30) = placeAlong;
        At<int>(self, 0x34) = placeAcross;
        At<int>(self, 0x38) = placeThrough;
        At<unsigned>(self, 0x3c) = 0x3f800000u;

        // Six of the nine products go into a frame slot and are read back from
        // it -- `fstp` at 0x00494155, 0x0049415F, 0x0049416A, 0x00494174,
        // 0x0049417E and 0x00494189 -- while the last three stay on the register
        // stack at full width. The asymmetry is the original's; without the slot
        // all nine would come out wide, and half the answers move by a bit.
        const Real firstFourth = Narrow(doubledFirst * fourth);
        const Real secondFourth = Narrow(fourth * doubledSecond);
        const Real thirdFourth = Narrow(Wide<Real>(doubledThird) * fourth);
        const Real firstFirst = Narrow(doubledFirst * first);
        const Real secondFirst = Narrow(first * doubledSecond);
        const Real thirdFirst = Narrow(Wide<Real>(doubledThird) * first);
        const Real secondSecond = doubledSecond * second;
        const Real thirdSecond = Wide<Real>(doubledThird) * second;
        const Real thirdThird = Wide<Real>(doubledThird) * third;

        At<float>(self, 0x00) = 1.0f - (thirdThird + secondSecond);
        At<float>(self, 0x10) = secondFirst - thirdFourth;
        At<float>(self, 0x20) = thirdFirst + secondFourth;
        At<float>(self, 0x04) = secondFirst + thirdFourth;
        At<float>(self, 0x14) = 1.0f - (thirdThird + firstFirst);
        At<float>(self, 0x24) = thirdSecond - firstFourth;
        At<float>(self, 0x08) = thirdFirst - secondFourth;
        At<float>(self, 0x18) = thirdSecond + firstFourth;
        At<float>(self, 0x28) = 1.0f - (secondSecond + firstFirst);
        });
}

// From legacy/geom18.cpp; original address retained below.
void NFS_THISCALL ScaledQuaternionArgsToAffine(
    void* self, float scaleAlong, float scaleAcross, float scaleThrough,
    float first, float second, float third, float fourth, int placeAlong,
    int placeAcross, int placeThrough) {
    return WithPrecision([&]<class Real>() {
        const Real doubledFirst = Doubled<Real>(first);
        const Real doubledSecond = Doubled<Real>(second);
        const Real doubledThird = Narrow(Doubled<Real>(third));

        At<int>(self, 0x0c) = 0;
        At<int>(self, 0x1c) = 0;

        // The same six-and-three split as above, with the slots at 0x0049400D,
        // 0x00494016, 0x00494020, 0x0049402B, 0x00494035, 0x0049403F and
        // 0x0049404A.
        const Real firstFourth = Narrow(doubledFirst * fourth);
        const Real secondFourth = Narrow(fourth * doubledSecond);
        const Real thirdFourth = Narrow(Wide<Real>(doubledThird) * fourth);
        const Real firstFirst = Narrow(doubledFirst * first);
        const Real secondFirst = Narrow(first * doubledSecond);
        const Real thirdFirst = Narrow(Wide<Real>(doubledThird) * first);
        const Real secondSecond = doubledSecond * second;
        const Real thirdSecond = Wide<Real>(doubledThird) * second;
        const Real thirdThird = Wide<Real>(doubledThird) * third;

        At<float>(self, 0x00) =
            (1.0f - (thirdThird + secondSecond)) * scaleAlong;
        At<float>(self, 0x10) = (secondFirst - thirdFourth) * scaleAcross;
        At<float>(self, 0x20) = (thirdFirst + secondFourth) * scaleThrough;
        At<float>(self, 0x04) = (secondFirst + thirdFourth) * scaleAlong;
        At<float>(self, 0x14) =
            (1.0f - (thirdThird + firstFirst)) * scaleAcross;
        At<float>(self, 0x24) = (thirdSecond - firstFourth) * scaleThrough;
        At<float>(self, 0x08) = (thirdFirst - secondFourth) * scaleAlong;
        At<float>(self, 0x18) = (thirdSecond + firstFourth) * scaleAcross;
        At<float>(self, 0x28) =
            (1.0f - (secondSecond + firstFirst)) * scaleThrough;

        At<int>(self, 0x2c) = 0;
        At<int>(self, 0x30) = placeAlong;
        At<int>(self, 0x34) = placeAcross;
        At<int>(self, 0x38) = placeThrough;
        At<unsigned>(self, 0x3c) = 0x3f800000u;
        });
}

// From legacy/geom22.cpp; original address retained below.
void QuaternionFromRows(void* result, const void* rows) {
    return WithPrecision([&]<class Real>() {
        const Real trace =
            (At<float>(rows, 0x14) + Wide<Real>(At<float>(rows, 0x00))) +
            At<float>(rows, 0x28);

        if (trace > 0.0f) {
            const Real root = SquareRoot<Real>(trace + 1.0f);
            At<float>(result, 0x0c) = 0.5f * root;

            const Real scale = 0.5f / root;
            At<float>(result, 0x00) =
                (At<float>(rows, 0x18) - Wide<Real>(At<float>(rows, 0x24))) * scale;
            At<float>(result, 0x04) =
                (At<float>(rows, 0x20) - Wide<Real>(At<float>(rows, 0x08))) * scale;
            At<float>(result, 0x08) =
                (At<float>(rows, 0x04) - Wide<Real>(At<float>(rows, 0x10))) * scale;
            return;
        }

        int first = 0;
        if (At<float>(rows, 0x14) > At<float>(rows, 0x00)) { first = 1; }
        if (At<float>(rows, 0x28) > Diagonal(rows, first)) { first = 2; }

        const int second = (first + 1) % 3;
        const int third = (second + 1) % 3;

        const Real root =
            SquareRoot<Real>(((Diagonal(rows, first) - Wide<Real>(Diagonal(rows, second))) -
                        Diagonal(rows, third)) +
                       1.0f);

        float parts[4];
        parts[first] = Narrow(0.5f * root);

        Real scale = root;
        if (root != 0.0f) {
            scale = 0.5f / root;
        }

        parts[3] = Narrow(
            (Cell(rows, second, third) - Wide<Real>(Cell(rows, third, second))) * scale);
        parts[second] = Narrow(
            (Cell(rows, second, first) + Wide<Real>(Cell(rows, first, second))) * scale);
        parts[third] = Narrow(
            (Cell(rows, third, first) + Wide<Real>(Cell(rows, first, third))) * scale);

        At<float>(result, 0x04) = parts[1];
        At<float>(result, 0x00) = parts[0];
        At<float>(result, 0x08) = parts[2];
        At<float>(result, 0x0c) = parts[3];
        });
}

// From legacy/geom22.cpp; original address retained below.
void RotateByQuaternion(const void* turn, const void* vector, void* result) {
    return WithPrecision([&]<class Real>() {
        const Real crossLead =
            Narrow(At<float>(vector, 0x08) * Wide<Real>(At<float>(turn, 0x04)) -
                   At<float>(vector, 0x04) * Wide<Real>(At<float>(turn, 0x08)));
        const Real crossAcross =
            Narrow(At<float>(vector, 0x00) * Wide<Real>(At<float>(turn, 0x08)) -
                   At<float>(turn, 0x00) * Wide<Real>(At<float>(vector, 0x08)));
        const Real crossThrough =
            Narrow(At<float>(turn, 0x00) * Wide<Real>(At<float>(vector, 0x04)) -
                   At<float>(vector, 0x00) * Wide<Real>(At<float>(turn, 0x04)));

        const Real last = At<float>(turn, 0x0c);

        const Real blendLead = last * At<float>(vector, 0x00) + crossLead;
        const Real blendAcross =
            Narrow(last * At<float>(vector, 0x04) + crossAcross);
        const Real blendThrough =
            Narrow(last * At<float>(vector, 0x08) + crossThrough);

        const Real backLead =
            Narrow(blendAcross * Wide<Real>(At<float>(turn, 0x08)) -
                   blendThrough * Wide<Real>(At<float>(turn, 0x04)));
        const Real backAcross =
            Narrow(blendThrough * Wide<Real>(At<float>(turn, 0x00)) -
                   blendLead * At<float>(turn, 0x08));
        const Real backThrough =
            Narrow(blendLead * At<float>(turn, 0x04) -
                   blendAcross * Wide<Real>(At<float>(turn, 0x00)));

        const Real inner =
            (At<float>(turn, 0x00) * Wide<Real>(At<float>(vector, 0x00)) +
             At<float>(vector, 0x08) * Wide<Real>(At<float>(turn, 0x08))) +
            At<float>(vector, 0x04) * Wide<Real>(At<float>(turn, 0x04));

        const Real scaledLead = Narrow(inner * At<float>(turn, 0x00));
        const Real scaledAcross = Narrow(inner * At<float>(turn, 0x04));
        const Real scaledThrough = Narrow(inner * At<float>(turn, 0x08));

        const Real again = At<float>(turn, 0x0c);

        const Real carriedLead = blendLead * again + scaledLead;
        const Real carriedAcross = blendAcross * Wide<Real>(again) + scaledAcross;
        const Real carriedThrough =
            Narrow(blendThrough * Wide<Real>(again) + scaledThrough);

        At<float>(result, 0x00) = carriedLead - Wide<Real>(backLead);
        At<float>(result, 0x04) = carriedAcross - Wide<Real>(backAcross);
        At<float>(result, 0x08) = carriedThrough - Wide<Real>(backThrough);
        });
}

// From legacy/geom24.cpp; original address retained below.
void RotateByQuaternionAndOffset(const void* turn, const void* vector,
                                 const void* place, void* result) {
    return WithPrecision([&]<class Real>() {
        const Real crossLead =
            Narrow(At<float>(vector, 0x08) * Wide<Real>(At<float>(turn, 0x04)) -
                   At<float>(vector, 0x04) * Wide<Real>(At<float>(turn, 0x08)));
        const Real crossAcross =
            Narrow(At<float>(vector, 0x00) * Wide<Real>(At<float>(turn, 0x08)) -
                   At<float>(turn, 0x00) * Wide<Real>(At<float>(vector, 0x08)));
        const Real crossThrough =
            Narrow(At<float>(turn, 0x00) * Wide<Real>(At<float>(vector, 0x04)) -
                   At<float>(vector, 0x00) * Wide<Real>(At<float>(turn, 0x04)));

        const Real last = At<float>(turn, 0x0c);

        const Real blendLead = last * At<float>(vector, 0x00) + crossLead;
        const Real blendAcross =
            Narrow(last * At<float>(vector, 0x04) + crossAcross);
        const Real blendThrough =
            Narrow(last * At<float>(vector, 0x08) + crossThrough);

        const Real backLead =
            Narrow(blendAcross * Wide<Real>(At<float>(turn, 0x08)) -
                   blendThrough * Wide<Real>(At<float>(turn, 0x04)));
        const Real backAcross =
            Narrow(blendThrough * Wide<Real>(At<float>(turn, 0x00)) -
                   blendLead * At<float>(turn, 0x08));
        const Real backThrough =
            Narrow(blendLead * At<float>(turn, 0x04) -
                   blendAcross * Wide<Real>(At<float>(turn, 0x00)));

        const Real inner =
            (At<float>(vector, 0x08) * Wide<Real>(At<float>(turn, 0x08)) +
             At<float>(vector, 0x04) * Wide<Real>(At<float>(turn, 0x04))) +
            At<float>(turn, 0x00) * Wide<Real>(At<float>(vector, 0x00));

        const Real scaledLead = Narrow(inner * At<float>(turn, 0x00));
        const Real scaledAcross = Narrow(inner * At<float>(turn, 0x04));
        const Real scaledThrough = Narrow(inner * At<float>(turn, 0x08));

        const Real again = At<float>(turn, 0x0c);

        const Real carriedLead = blendLead * again + scaledLead;
        const Real carriedAcross = blendAcross * Wide<Real>(again) + scaledAcross;
        const Real carriedThrough =
            Narrow(blendThrough * Wide<Real>(again) + scaledThrough);

        const Real turnedLead = carriedLead - Wide<Real>(backLead);
        // The leading component is the only one re-read from its narrowed copy
        // (`fst [esp+0x28]` at 0x005CB1DB); the other two are still on the stack
        // at full width when the place is added to them.
        const Real keptLead = Narrow(turnedLead);
        At<float>(result, 0x00) = turnedLead;

        const Real turnedAcross = carriedAcross - Wide<Real>(backAcross);
        At<float>(result, 0x04) = turnedAcross;

        const Real turnedThrough = carriedThrough - Wide<Real>(backThrough);
        At<float>(result, 0x08) = turnedThrough;

        At<float>(result, 0x00) = keptLead + At<float>(place, 0x00);
        At<float>(result, 0x04) = turnedAcross + At<float>(place, 0x04);
        At<float>(result, 0x08) = turnedThrough + At<float>(place, 0x08);
        });
}

} // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x0048ddf0, nfs::math::MultiplyQuaternions);
NFS_DIAGNOSTIC_CODE(0x0048ddf0, nfs::math::MultiplyQuaternions);
NFS_BIND_CODE(0x005b3a70, nfs::math::NormaliseQuaternionInPlace);
NFS_DIAGNOSTIC_CODE(0x005b3a70, nfs::math::NormaliseQuaternionInPlace);
NFS_BIND_CODE(0x004948c0, nfs::math::RestoreQuaternionScalar);
NFS_DIAGNOSTIC_CODE(0x004948c0, nfs::math::RestoreQuaternionScalar);
NFS_BIND_CODE(0x0048d8e0, nfs::math::QuaternionFromEulerAngles);
NFS_DIAGNOSTIC_CODE(0x0048d8e0, nfs::math::QuaternionFromEulerAngles);
NFS_BIND_CODE(0x005ad0f0, nfs::math::PublishQuaternionProduct);
NFS_DIAGNOSTIC_CODE(0x005ad0f0, nfs::math::PublishQuaternionProduct);
NFS_BIND_CODE(0x00463ba0, nfs::math::CombineQuaternions);
NFS_DIAGNOSTIC_CODE(0x00463ba0, nfs::math::CombineQuaternions);
NFS_BIND_CODE(0x00767f00, nfs::math::QuaternionToRows);
NFS_DIAGNOSTIC_CODE(0x00767f00, nfs::math::QuaternionToRows);
NFS_BIND_CODE(0x005c6270, nfs::math::QuaternionToColumns);
NFS_DIAGNOSTIC_CODE(0x005c6270, nfs::math::QuaternionToColumns);
NFS_BIND_CODE(0x0048dfb0, nfs::math::TurnVectorByQuaternion);
NFS_DIAGNOSTIC_CODE(0x0048dfb0, nfs::math::TurnVectorByQuaternion);
NFS_BIND_CODE(0x0048dec0, nfs::math::TurnPointByQuaternion);
NFS_DIAGNOSTIC_CODE(0x0048dec0, nfs::math::TurnPointByQuaternion);
NFS_BIND_CODE(0x00466af0, nfs::math::QuaternionSelfToAffine);
NFS_DIAGNOSTIC_CODE(0x00466af0, nfs::math::QuaternionSelfToAffine);
NFS_BIND_CODE(0x005aff50, nfs::math::FEQuaternion_GetMatrix);
NFS_DIAGNOSTIC_CODE(0x005aff50, nfs::math::FEQuaternion_GetMatrix);
NFS_BIND_CODE(0x005ca9f0, nfs::math::ScaledQuaternionToAffine);
NFS_DIAGNOSTIC_CODE(0x005ca9f0, nfs::math::ScaledQuaternionToAffine);
NFS_BIND_CODE(0x00494110, nfs::math::QuaternionArgsToAffine);
NFS_DIAGNOSTIC_CODE(0x00494110, nfs::math::QuaternionArgsToAffine);
NFS_BIND_CODE(0x00493ff0, nfs::math::ScaledQuaternionArgsToAffine);
NFS_DIAGNOSTIC_CODE(0x00493ff0, nfs::math::ScaledQuaternionArgsToAffine);
NFS_BIND_CODE(0x0045efa0, nfs::math::QuaternionFromRows);
NFS_DIAGNOSTIC_CODE(0x0045efa0, nfs::math::QuaternionFromRows);
NFS_BIND_CODE(0x005caea0, nfs::math::RotateByQuaternion);
NFS_DIAGNOSTIC_CODE(0x005caea0, nfs::math::RotateByQuaternion);
NFS_BIND_CODE(0x005cb0b0, nfs::math::RotateByQuaternionAndOffset);
NFS_DIAGNOSTIC_CODE(0x005cb0b0, nfs::math::RotateByQuaternionAndOffset);

#endif
