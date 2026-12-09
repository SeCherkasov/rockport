#include "game/math/vectors/vector_arithmetic.h"
#include "game/math/vectors/vector_small.h"
#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/math/vectors/spanvector.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/numeric_primitives.h"
#include "core/original_data/shared/objects.h"

#else
#include "game/math/native_transcendentals.h"
#define NFS_THISCALL
#endif

// The small end of the same vector library vecops.cpp holds: copies, negations,
// componentwise sums and products over two and three floats, and the handful of
// swizzles that go with them. Nothing here calls anything and nothing here is
// longer than thirty-four bytes.
//
// Two conventions repeat and are worth stating once.
//
// The first is that a function which writes through a destination pointer
// leaves that pointer in eax, because MSVC's assignment operators return a
// reference to the object they wrote. Where the register that survives to the
// return is plainly the destination it is returned; where what happens to be
// left there is a source pointer it is not, because nothing can be reading it.
//
// The second is that every one of these loads all of its inputs into the x87
// stack before storing any of its outputs. That is not decoration: it is what
// makes the destination allowed to alias a source. The transcriptions keep it
// by reading into locals first.

namespace nfs::math {
#if defined(__i386__)
using Intermediate = float;
#else
using Intermediate = Calculation;
#endif
namespace {

// The argument is a Calculation and not a float on purpose: every caller
// hands over a sum that the original never rounds, and a float parameter is a
// place where it would be. See docs/WORKFLOW.md.
inline Calculation Sqrt(Calculation value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Calculation {
#else
    using Real = Intermediate;
#endif

#if defined(__i386__)
    Calculation result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
#else
    return static_cast<Real>(nfs::SquareRoot(static_cast<Real>(value)));
#endif

#if defined(__x86_64__)
    });
#endif
}

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

float One() {
#if defined(__i386__)
    return ::nfs::shared::FloatOne();
#else
    return 1.0f;
#endif
}
float Zero() {
#if defined(__i386__)
    return ::nfs::shared::FloatZero();
#else
    return 0.0f;
#endif
}
}  // namespace

// Three floats copied and a fourth word carried across untouched. The fourth is
// moved as an integer, so whatever is in it — a colour's alpha, a padding word,
// a signalling NaN — arrives unchanged.
float* Copy3WithWord(float* result, const float* source, unsigned fourth) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const unsigned x = reinterpret_cast<const unsigned*>(source)[0];
    const float y = source[1];
    const float z = source[2];
    reinterpret_cast<unsigned*>(result)[0] = x;
    result[1] = y;
    result[2] = z;
    reinterpret_cast<unsigned*>(result)[3] = fourth;
    return result;

#if defined(__x86_64__)
    });
#endif
}

// The three-wide copy without the fourth word, in its two argument orders.
float* Copy3(float* result, const float* source) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const unsigned x = reinterpret_cast<const unsigned*>(source)[0];
    const float y = source[1];
    const float z = source[2];
    reinterpret_cast<unsigned*>(result)[0] = x;
    result[1] = y;
    result[2] = z;
    return result;

#if defined(__x86_64__)
    });
#endif
}

float* NFS_THISCALL Copy3Into(float* self, const float* source) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    return Copy3(self, source);

#if defined(__x86_64__)
    });
#endif
}

// Two-wide sum and difference into a destination that may be either input.
float* Add2(float* result, const float* left, const float* right) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float y = left[1] + right[1];
    result[0] = left[0] + right[0];
    result[1] = y;
    return result;

#if defined(__x86_64__)
    });
#endif
}

float* Subtract2(float* result, const float* left, const float* right) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float y = left[1] - right[1];
    result[0] = left[0] - right[0];
    result[1] = y;
    return result;

#if defined(__x86_64__)
    });
#endif
}

// The same difference with the object as the left operand.
float* NFS_THISCALL Subtract2From(const float* self, float* result,
                                  const float* right) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float y = self[1] - right[1];
    result[0] = self[0] - right[0];
    result[1] = y;
    return result;

#if defined(__x86_64__)
    });
#endif
}

// |v| over the three floats at a fixed offset into the object. Given back at
// stack width, because the two below multiply the root by a scale without
// putting it down in between, and a float here would be a rounding the
// original does not have.
template <unsigned Offset>
inline Calculation Length3At(void* self) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Calculation {
#else
    using Real = Intermediate;
#endif

    const float x = At<float>(self, Offset);
    const float y = At<float>(self, Offset + 4);
    const float z = At<float>(self, Offset + 8);
    return Sqrt(static_cast<Real>(x) * x + static_cast<Real>(y) * y + static_cast<Real>(z) * z);

#if defined(__x86_64__)
    });
#endif
}

template <unsigned Offset>
Calculation NFS_THISCALL Length3AtOffset(void* self) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Calculation {
#else
    using Real = Intermediate;
#endif

    return Length3At<Offset>(self);

#if defined(__x86_64__)
    });
#endif
}

// |v| over the first two floats of the object.
Calculation NFS_THISCALL Length2Own(void* self) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Calculation {
#else
    using Real = Intermediate;
#endif

    const float x = At<float>(self, 0);
    const float y = At<float>(self, 4);
    return Sqrt(static_cast<Real>(x) * x + static_cast<Real>(y) * y);

#if defined(__x86_64__)
    });
#endif
}

// -v into a destination, and the two swizzles that sit next to it. The names
// say the permutation because nothing else about them is known: which axis is
// up is not settled by three loads and three stores.
float* Negate3Into(float* result, const float* source) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float x = source[0];
    const float y = source[1];
    const float z = source[2];
    result[0] = -x;
    result[1] = -y;
    result[2] = -z;
    return result;

#if defined(__x86_64__)
    });
#endif
}

float* NFS_THISCALL Negate3IntoFromSelf(const float* self, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float x = self[0];
    const float y = self[1];
    const float z = self[2];
    result[0] = -x;
    result[1] = -y;
    result[2] = -z;
    return result;

#if defined(__x86_64__)
    });
#endif
}

// (x, y, z) -> (z, -x, y)
float* SwizzleZNegXY(float* result, const float* source) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const unsigned z = reinterpret_cast<const unsigned*>(source)[2];
    const float x = source[0];
    const float y = source[1];
    reinterpret_cast<unsigned*>(result)[0] = z;
    result[1] = -x;
    result[2] = y;
    return result;

#if defined(__x86_64__)
    });
#endif
}

// (x, y, z) -> (-y, z, x)
float* SwizzleNegYZX(float* result, const float* source) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float x = source[0];
    const float y = source[1];
    const float z = source[2];
    result[0] = -y;
    result[1] = z;
    result[2] = x;
    return result;

#if defined(__x86_64__)
    });
#endif
}

// v *= amount, over three and over two, through a pointer and through the
// object. The multiply is written amount * v because that is the operand order
// the original uses; on x87 it makes no difference and the rule here is to
// write what is there.
float* Scale3InPlace(float* target, float amount) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    target[0] = amount * target[0];
    target[1] = amount * target[1];
    target[2] = amount * target[2];
    return target;

#if defined(__x86_64__)
    });
#endif
}

float* NFS_THISCALL Scale3InPlaceOwn(float* self, float amount) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    self[0] = amount * self[0];
    self[1] = amount * self[1];
    self[2] = amount * self[2];
    return self;

#if defined(__x86_64__)
    });
#endif
}

float* NFS_THISCALL Scale2InPlaceOwn(float* self, float amount) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    self[0] = amount * self[0];
    self[1] = amount * self[1];
    return self;

#if defined(__x86_64__)
    });
#endif
}

// The two-wide scale into a separate destination, which the original writes
// through a third argument rather than returning.
void Scale2Into(const float* source, float amount, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    result[0] = amount * source[0];
    result[1] = amount * source[1];

#if defined(__x86_64__)
    });
#endif
}

void Scale2InPlaceByValue(float* target, float amount) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    target[0] = amount * target[0];
    target[1] = amount * target[1];

#if defined(__x86_64__)
    });
#endif
}

// v /= amount over two components: the reciprocal is taken once and multiplied
// in, which is not the same as two divides and is what the original does.
float* NFS_THISCALL Divide2InPlaceOwn(float* self, float amount) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float one = One();
    const float factor = one / amount;
    self[0] = factor * self[0];
    self[1] = factor * self[1];
    return self;

#if defined(__x86_64__)
    });
#endif
}

// v -= w and v += w, in the orders the image has them.
float* Subtract3InPlace(float* target, const float* value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    target[0] = target[0] - value[0];
    target[1] = target[1] - value[1];
    target[2] = target[2] - value[2];
    return target;

#if defined(__x86_64__)
    });
#endif
}

float* NFS_THISCALL Subtract3InPlaceOwn(float* self, const float* value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    return Subtract3InPlace(self, value);

#if defined(__x86_64__)
    });
#endif
}

float* NFS_THISCALL Subtract2InPlaceOwn(float* self, const float* value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float y = value[1];
    self[0] = self[0] - value[0];
    self[1] = self[1] - y;
    return self;

#if defined(__x86_64__)
    });
#endif
}

void NFS_THISCALL Add3InPlaceOwn(float* self, const float* value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    self[0] = value[0] + self[0];
    self[1] = value[1] + self[1];
    self[2] = value[2] + self[2];

#if defined(__x86_64__)
    });
#endif
}

float* NFS_THISCALL Add2InPlaceOwn(float* self, const float* value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float y = value[1];
    self[0] = value[0] + self[0];
    self[1] = y + self[1];
    return self;

#if defined(__x86_64__)
    });
#endif
}

float* NFS_THISCALL Add2ScalarsInPlaceOwn(float* self, float x, float y) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    self[0] = x + self[0];
    self[1] = y + self[1];
    return self;

#if defined(__x86_64__)
    });
#endif
}

// a·b over two components with the object as the right operand.
float NFS_THISCALL Dot2Own(const float* self, const float* value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

    return static_cast<Real>(value[1]) * self[1] + static_cast<Real>(value[0]) * self[0];

#if defined(__x86_64__)
    });
#endif
}

// a·b over three plus the fourth component of the left operand: a plane
// equation evaluated at a point.
float Dot3PlusFourth(const float* plane, const float* point) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

    return static_cast<Real>(plane[2]) * point[2] + static_cast<Real>(plane[1]) * point[1] + static_cast<Real>(plane[0]) * point[0] +
           plane[3];

#if defined(__x86_64__)
    });
#endif
}

// |a-b|² over two of the three components. The squares are summed with the
// second one first, which is the other order from DistanceSquared2 in
// vecops.cpp — a different piece of source, and both are kept as written.
float DistanceSquaredAcross(const float* a, const float* b) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

    const float along = a[0] - b[0];
    const float across = a[2] - b[2];
    return static_cast<Real>(across) * across + static_cast<Real>(along) * along;

#if defined(__x86_64__)
    });
#endif
}

// The same over four loose scalars rather than two pointers.
float DistanceSquared2Scalars(float x1, float y1, float x2, float y2) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

    const float along = x2 - x1;
    const float across = y2 - y1;
    return static_cast<Real>(across) * across + static_cast<Real>(along) * along;

#if defined(__x86_64__)
    });
#endif
}

// One two-wide vector written to two destinations.
float* Copy2Twice(float* first, float* second, const float* source) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float x = source[0];
    const float y = source[1];
    first[0] = x;
    first[1] = y;
    second[0] = x;
    second[1] = y;
    return second;

#if defined(__x86_64__)
    });
#endif
}

// A full turn is one unit: the argument is multiplied by 2π before the sine and
// the cosine are taken, and both come back through pointers.


// Three floats read out of the object into a vector, with a fourth word set to
// one. The first is moved as an integer.
float* NFS_THISCALL ReadTripleWithOne(void* self, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const unsigned x = At<unsigned>(self, 0x20);
    const float y = At<float>(self, 0x24);
    const float z = At<float>(self, 0x28);
    reinterpret_cast<unsigned*>(result)[0] = x;
    result[1] = y;
    result[2] = z;
    reinterpret_cast<unsigned*>(result)[3] = 0x3f800000;
    return result;

#if defined(__x86_64__)
    });
#endif
}

// Write three components to a fixed global.
#if defined(__i386__)
template <auto Base>
void WriteGlobalTriple(const float* source) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    float* const target = reinterpret_cast<float*>(Base.Address());
    const float y = source[1];
    const float z = source[2];
    reinterpret_cast<unsigned*>(target)[0] =
        reinterpret_cast<const unsigned*>(source)[0];
    target[1] = y;
    target[2] = z;

#if defined(__x86_64__)
    });
#endif
}

#endif

// Shared projection scratch at 0x009B3540, with one trailing opaque word.
float* ScreenProjectionPoint() {
#if defined(__i386__)
    return reinterpret_cast<float*>(NFS_AT(bss_009B3540));
#else
    static float point[4]{};
    return point;
#endif
}
void WriteScreenProjectionPoint(const float* source) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    float* const target = ScreenProjectionPoint();
    const float y = source[1], z = source[2];
    reinterpret_cast<unsigned*>(target)[0] = reinterpret_cast<const unsigned*>(source)[0];
    target[1] = y;
    target[2] = z;

#if defined(__x86_64__)
    });
#endif
}

// One float spread over all three components of a vector, read through a
// pointer the object holds.
float* NFS_THISCALL SpreadIndirectField(void* self, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    void* const owner = *reinterpret_cast<void**>(At<char*>(self, 0x18));
    const float value = At<float>(owner, 0x2c);
    result[2] = value;
    result[1] = value;
    result[0] = value;
    return result;

#if defined(__x86_64__)
    });
#endif
}

// A negated float written into an array of floats inside the object.
template <unsigned Base>
void NFS_THISCALL StoreNegatedAt(void* self, unsigned index, float value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    At<float>(self, Base + index * 4) = -value;

#if defined(__x86_64__)
    });
#endif
}

// A pair written at an eight-byte stride, the second of the two negated.
template <unsigned Base>
void NFS_THISCALL StorePairNegatedSecond(void* self, unsigned index, float first,
                                         float second) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    At<float>(self, Base + index * 8) = first;
    At<float>(self, Base + index * 8 + 4) = -second;

#if defined(__x86_64__)
    });
#endif
}



// The four-wide forms of everything above. The fourth component is arithmetic
// here, not a carried word: these are quaternions and plane equations, not
// positions with padding.
float* Add4Into(float* result, const float* left, const float* right) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float w = left[3] + right[3];
    const float z = left[2] + right[2];
    const float y = left[1] + right[1];
    result[0] = left[0] + right[0];
    result[1] = y;
    result[2] = z;
    result[3] = w;
    return result;

#if defined(__x86_64__)
    });
#endif
}

float* NFS_THISCALL Add4IntoFromSelf(const float* self, float* result,
                                     const float* right) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    return Add4Into(result, right, self);

#if defined(__x86_64__)
    });
#endif
}

float* NFS_THISCALL Subtract4IntoFromSelf(const float* self, float* result,
                                          const float* right) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float w = self[3] - right[3];
    const float z = self[2] - right[2];
    const float y = self[1] - right[1];
    result[0] = self[0] - right[0];
    result[1] = y;
    result[2] = z;
    result[3] = w;
    return result;

#if defined(__x86_64__)
    });
#endif
}

void NFS_THISCALL Add4InPlaceOwn(float* self, const float* value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    const float y = value[1];
    const float z = value[2];
    const float w = value[3];
    self[0] = value[0] + self[0];
    self[1] = y + self[1];
    self[2] = z + self[2];
    self[3] = w + self[3];

#if defined(__x86_64__)
    });
#endif
}

float* NFS_THISCALL Scale4InPlaceOwn(float* self, float amount) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    self[0] = amount * self[0];
    self[1] = amount * self[1];
    self[2] = amount * self[2];
    self[3] = amount * self[3];
    return self;

#if defined(__x86_64__)
    });
#endif
}

void Scale4Into(const float* source, float amount, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    result[0] = amount * source[0];
    result[1] = amount * source[1];
    result[2] = amount * source[2];
    result[3] = amount * source[3];

#if defined(__x86_64__)
    });
#endif
}

float* Scale4IntoFirst(float* result, const float* source, float amount) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float w = amount * source[3];
    const float z = amount * source[2];
    const float y = amount * source[1];
    result[0] = amount * source[0];
    result[1] = y;
    result[2] = z;
    result[3] = w;
    return result;

#if defined(__x86_64__)
    });
#endif
}

float* NFS_THISCALL Scale4IntoFromSelf(const float* self, float* result,
                                       float amount) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float w = amount * self[3];
    const float z = amount * self[2];
    const float y = amount * self[1];
    result[0] = amount * self[0];
    result[1] = y;
    result[2] = z;
    result[3] = w;
    return result;

#if defined(__x86_64__)
    });
#endif
}

float* Multiply4Into(const float* left, const float* right, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    result[0] = static_cast<Real>(left[0]) * right[0];
    result[1] = static_cast<Real>(left[1]) * right[1];
    result[2] = static_cast<Real>(left[2]) * right[2];
    result[3] = static_cast<Real>(left[3]) * right[3];
    return result;

#if defined(__x86_64__)
    });
#endif
}

float* NFS_THISCALL Copy4Into(float* self, const float* source) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const unsigned x = reinterpret_cast<const unsigned*>(source)[0];
    const unsigned w = reinterpret_cast<const unsigned*>(source)[3];
    const float y = source[1];
    const float z = source[2];
    reinterpret_cast<unsigned*>(self)[0] = x;
    self[1] = y;
    reinterpret_cast<unsigned*>(self)[3] = w;
    self[2] = z;
    return self;

#if defined(__x86_64__)
    });
#endif
}

float LengthSquared4(const float* value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

    return ((static_cast<Real>(value[0]) * value[0] + static_cast<Real>(value[1]) * value[1]) +
            static_cast<Real>(value[2]) * value[2]) +
           static_cast<Real>(value[3]) * value[3];

#if defined(__x86_64__)
    });
#endif
}

// a·b over three divided by the product of the fourth components: a dot product
// on homogeneous coordinates, brought back to the w = 1 plane.
float Dot3OverFourth(const float* left, const float* right) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

    const float dot = static_cast<Real>(left[2]) * right[2] + static_cast<Real>(left[1]) * right[1] +
                      static_cast<Real>(left[0]) * right[0];
    return dot / (static_cast<Real>(left[3]) * right[3]);

#if defined(__x86_64__)
    });
#endif
}

// The three-wide forms with the destination first, which is the argument order
// most of the image uses and the one vecops.cpp does not have.
float* Add3IntoFirst(float* result, const float* left, const float* right) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float x = left[0] + right[0];
    const float y = left[1] + right[1];
    result[2] = left[2] + right[2];
    result[1] = y;
    result[0] = x;
    return result;

#if defined(__x86_64__)
    });
#endif
}

float* Subtract3IntoFirst(float* result, const float* left,
                          const float* right) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

#if defined(__i386__)
    // 0x004021E0 / 0x00469610: Y/Z loads precede the X subtraction.
    // Right Z replaces the true incoming left-pointer argument (E+8) as
    // a raw word, before X is read and before any result component is stored.
    float* reply;
    asm volatile("movl %[left], %%eax\n\t"
                 "flds 4(%%eax)\n\t"
                 "movl %[right], %%ecx\n\t"
                 "flds 8(%%eax)\n\t"
                 "movl 8(%%ecx), %%edx\n\t"
                 "flds 4(%%ecx)\n\t"
                 "movl %%edx, %[left]\n\t"
                 "flds (%%eax)\n\t"
                 "movl %[result], %%eax\n\t"
                 "fsubs (%%ecx)\n\t"
                 "fstps (%%eax)\n\t"
                 "fxch %%st(2)\n\t"
                 "fsub %%st(2), %%st\n\t"
                 "fstps 4(%%eax)\n\t"
                 "fstp %%st(1)\n\t"
                 "fsubs %[left]\n\t"
                 "fstps 8(%%eax)"
                 : [left] "+m"(left), "=&a"(reply)
                 : [right] "m"(right), [result] "m"(result)
                 : "ecx", "edx", "memory", "st", "st(1)", "st(2)",
                   "st(3)");
    return reply;
#else
    const volatile float* a = left;
    const volatile float* b = right;
    const float y1 = a[1], z1 = a[2], z2 = b[2], y2 = b[1];
    const float x1 = a[0];
    volatile float* out = result;
    out[0] = x1 - b[0];
    out[1] = y1 - y2;
    out[2] = z1 - z2;
    return result;
#endif

#if defined(__x86_64__)
    });
#endif
}

float* Multiply3IntoFirst(float* result, const float* left,
                          const float* right) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float x = static_cast<Real>(left[0]) * right[0];
    const float y = static_cast<Real>(left[1]) * right[1];
    result[2] = static_cast<Real>(left[2]) * right[2];
    result[1] = y;
    result[0] = x;
    return result;

#if defined(__x86_64__)
    });
#endif
}

float* bScale(float* result, const float* source, float amount) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float x = amount * source[0];
    const float y = amount * source[1];
    result[2] = amount * source[2];
    result[1] = y;
    result[0] = x;
    return result;

#if defined(__x86_64__)
    });
#endif
}

float* Scale3Into(const float* source, float amount, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float z = amount * source[2];
    const float y = amount * source[1];
    result[0] = amount * source[0];
    result[1] = y;
    result[2] = z;
    return result;

#if defined(__x86_64__)
    });
#endif
}

float* NFS_THISCALL Add3IntoFirstFromSelf(const float* self, float* result,
                                          const float* left) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float x = left[0] + self[0];
    const float y = left[1] + self[1];
    result[2] = left[2] + self[2];
    result[1] = y;
    result[0] = x;
    return result;

#if defined(__x86_64__)
    });
#endif
}

float* NFS_THISCALL Scale3IntoFirstFromSelf(const float* self, float* result,
                                            float amount) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float x = amount * self[0];
    const float y = amount * self[1];
    result[2] = amount * self[2];
    result[1] = y;
    result[0] = x;
    return result;

#if defined(__x86_64__)
    });
#endif
}

float* NFS_THISCALL Scale3IntoFromSelf(const float* self, float* result,
                                       float amount) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float z = amount * self[2];
    const float y = amount * self[1];
    result[0] = amount * self[0];
    result[1] = y;
    result[2] = z;
    return result;

#if defined(__x86_64__)
    });
#endif
}

float* NFS_THISCALL Scale2IntoFromSelf(const float* self, float* result,
                                       float amount) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float y = amount * self[1];
    result[0] = amount * self[0];
    result[1] = y;
    return result;

#if defined(__x86_64__)
    });
#endif
}

float* Scale2IntoFirst(float* result, const float* source, float amount) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float y = amount * source[1];
    result[0] = amount * source[0];
    result[1] = y;
    return result;

#if defined(__x86_64__)
    });
#endif
}

// v /= amount, over three, through the object.
float* NFS_THISCALL Divide3InPlaceOwn(float* self, float amount) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float factor = One() / amount;
    self[0] = factor * self[0];
    self[1] = factor * self[1];
    self[2] = factor * self[2];
    return self;

#if defined(__x86_64__)
    });
#endif
}

// The two swizzles again, this time keeping the fourth component.
float* SwizzleNegYZXKeep4(float* result, const float* source) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float x = source[0];
    const float y = source[1];
    const float z = source[2];
    const unsigned w = reinterpret_cast<const unsigned*>(source)[3];
    result[0] = -y;
    reinterpret_cast<unsigned*>(result)[3] = w;
    result[1] = z;
    result[2] = x;
    return result;

#if defined(__x86_64__)
    });
#endif
}

float* SwizzleZNegXYKeep4(float* result, const float* source) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float x = source[0];
    const float y = source[1];
    const unsigned z = reinterpret_cast<const unsigned*>(source)[2];
    const unsigned w = reinterpret_cast<const unsigned*>(source)[3];
    result[1] = -x;
    reinterpret_cast<unsigned*>(result)[0] = z;
    reinterpret_cast<unsigned*>(result)[3] = w;
    result[2] = y;
    return result;

#if defined(__x86_64__)
    });
#endif
}

float* Negate3Keep4Into(float* result, const float* source) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float x = source[0];
    const float y = source[1];
    const float z = source[2];
    const float w = source[3];
    result[0] = -x;
    result[1] = -y;
    result[2] = -z;
    result[3] = w;
    return result;

#if defined(__x86_64__)
    });
#endif
}

// One three-wide vector written to two destinations, as Copy2Twice is for two.
float* Copy3Twice(float* first, float* second, const float* source) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    const float x = source[0];
    const float y = source[1];
    const float z = source[2];
    first[0] = x;
    first[1] = y;
    first[2] = z;
    second[0] = x;
    second[1] = y;
    second[2] = z;
    return second;

#if defined(__x86_64__)
    });
#endif
}

// |a-b| and |a-b|² over three and over two components, in the several argument
// shapes the image has them. The summation orders differ between the copies and
// are kept as written.
float DistanceSquared3(const float* a, const float* b) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

    const float along = a[0] - b[0];
    const float across = a[1] - b[1];
    const float up = a[2] - b[2];
    return (static_cast<Real>(up) * up + static_cast<Real>(across) * across) + static_cast<Real>(along) * along;

#if defined(__x86_64__)
    });
#endif
}

float NFS_THISCALL DistanceSquared3FromSelf(const float* self,
                                            const float* other) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

    const float up = self[2] - other[2];
    const float across = self[1] - other[1];
    const float along = self[0] - other[0];
    return (static_cast<Real>(along) * along + static_cast<Real>(across) * across) + static_cast<Real>(up) * up;

#if defined(__x86_64__)
    });
#endif
}

Calculation Distance2(const float* a, const float* b) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Calculation {
#else
    using Real = Intermediate;
#endif

    const float along = a[0] - b[0];
    const float across = a[1] - b[1];
    return Sqrt(static_cast<Real>(across) * across + static_cast<Real>(along) * along);

#if defined(__x86_64__)
    });
#endif
}

// The midpoint of a pair of three-vectors held one after the other.
template <unsigned Low, unsigned High>
float* NFS_THISCALL MidpointOfPair(void* self, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

#if defined(__i386__)
    const float half = *reinterpret_cast<const float*>(NFS_AT_INT(sharedGeneralHalf));
#else
    const float half = 0.5f;
#endif
    for (unsigned i = 0; i < 3; ++i) {
        result[i] = (static_cast<Real>(At<float>(self, High + i * 4)) +
                     At<float>(self, Low + i * 4)) * half;
    }
    return result;

#if defined(__x86_64__)
    });
#endif
}

// A point and a radius turned into the two corners of a square, in x and z.
float* NFS_THISCALL MakeSquareAround(float* self, const float* centre,
                                     float radius) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
#else
    using Real = Intermediate;
#endif

    self[0] = centre[0] - radius;
    self[1] = centre[2] - radius;
    self[2] = radius + centre[0];
    self[3] = radius + centre[2];
    return self;

#if defined(__x86_64__)
    });
#endif
}

// v /= |v| over two components, returning the length it divided by.
//
// Neither the length nor the reciprocal is ever put down: both stay on the x87
// stack from the root to the two multiplies, and the only rounding is the one
// at each store. Written with floats in between, the second component comes
// out a unit in the last place away.
Calculation NFS_THISCALL Normalize2Own(float* self) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Calculation {
#else
    using Real = Intermediate;
#endif

    #if defined(__x86_64__)
    using StackReal = Real;
#else
    using StackReal = Calculation;
#endif
    const StackReal length = Sqrt(static_cast<Real>(self[0]) * self[0] + static_cast<Real>(self[1]) * self[1]);
    const StackReal factor =
        static_cast<StackReal>(One()) / length;
    self[0] = factor * self[0];
    self[1] = factor * self[1];
    return length;

#if defined(__x86_64__)
    });
#endif
}

// Three fields of the object each advanced by the same product.
template <unsigned Rate, unsigned First, unsigned Second, unsigned Third>
void NFS_THISCALL AdvanceThreeFields(void* self, float amount) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    At<float>(self, First) = static_cast<Real>(amount) * At<float>(self, Rate) +
                             At<float>(self, First);
    At<float>(self, Second) = static_cast<Real>(amount) * At<float>(self, Rate) +
                              At<float>(self, Second);
    At<float>(self, Third) = static_cast<Real>(amount) * At<float>(self, Rate) +
                             At<float>(self, Third);

#if defined(__x86_64__)
    });
#endif
}

// a + t*b over three and over two components, into a destination given first.




void MultiplyAdd2IntoLast(const float* direction, float amount,
                          const float* base, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    result[0] = static_cast<Real>(amount) * direction[0] + base[0];
    result[1] = static_cast<Real>(amount) * direction[1] + base[1];

#if defined(__x86_64__)
    });
#endif
}

// The two-wide interpolations. The first adds a bias read through a pointer;
// the second is written as a weighted sum rather than as a difference, and the
// two components are summed in opposite orders, which is kept.
void Lerp2WithBias(const float* from, const float* to, float amount,
                   const float* bias, float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    result[0] = ((static_cast<Real>(to[0]) - from[0]) * amount + from[0]) + bias[0];
    result[1] = ((static_cast<Real>(to[1]) - from[1]) * amount + bias[1]) + from[1];

#if defined(__x86_64__)
    });
#endif
}

void Blend2(const float* first, const float* second, float amount,
            float* result) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    const float rest = One() - amount;
    result[0] = static_cast<Real>(amount) * first[0] + static_cast<Real>(rest) * second[0];
    result[1] = static_cast<Real>(rest) * second[1] + static_cast<Real>(amount) * first[1];

#if defined(__x86_64__)
    });
#endif
}

// Two three-wide vectors copied out of one object into two destinations.
template <unsigned First, unsigned Second>
void NFS_THISCALL SplitTwoTriples(void* self, float* left, float* right) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    const unsigned x = At<unsigned>(self, First);
    const float y = At<float>(self, First + 4);
    const float z = At<float>(self, First + 8);
    left[1] = y;
    reinterpret_cast<unsigned*>(left)[0] = x;
    left[2] = z;
    const unsigned x2 = At<unsigned>(self, Second);
    const float y2 = At<float>(self, Second + 4);
    const float z2 = At<float>(self, Second + 8);
    right[1] = y2;
    reinterpret_cast<unsigned*>(right)[0] = x2;
    right[2] = z2;

#if defined(__x86_64__)
    });
#endif
}

// A three-wide vector written into an array of sixteen-byte records the object
// points at.
template <unsigned Pointer, unsigned Stride>
void NFS_THISCALL StoreTripleInRecords(void* self, unsigned index,
                                       const float* value) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    void* const base = At<void*>(self, Pointer);
    const unsigned x = reinterpret_cast<const unsigned*>(value)[0];
    const float y = value[1];
    const float z = value[2];
    At<float>(base, index * Stride + 4) = y;
    At<unsigned>(base, index * Stride) = x;
    At<float>(base, index * Stride + 8) = z;

#if defined(__x86_64__)
    });
#endif
}

// a·b over the three floats at a fixed offset into two objects, the second
// reached through a pointer the first holds.
template <unsigned Pointer, unsigned Offset>
float NFS_THISCALL DotIndirectTriples(void* self) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#else
    using Real = Intermediate;
#endif

    void* const other = *reinterpret_cast<void**>(At<char*>(self, Pointer));
    return static_cast<Real>(At<float>(other, Offset + 8)) * At<float>(self, Offset + 8) +
           static_cast<Real>(At<float>(other, Offset + 4)) * At<float>(self, Offset + 4) +
           static_cast<Real>(At<float>(other, Offset)) * At<float>(self, Offset);

#if defined(__x86_64__)
    });
#endif
}

// |v| at a fixed offset, in another unit.
#if defined(__i386__)
template <unsigned Offset, auto Scale>
Calculation NFS_THISCALL Length3AtOffsetScaled(void* self) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Calculation {
#else
    using Real = Intermediate;
#endif

    return Length3At<Offset>(self) *
           *reinterpret_cast<const float*>(Scale.Address());

#if defined(__x86_64__)
    });
#endif
}

#endif

Calculation NFS_THISCALL Length3At50Scaled(void* self) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Calculation {
#else
    using Real = Intermediate;
#endif

#if defined(__i386__)
    return Length3AtOffsetScaled<0x50u, NFS_COPY_LOCATION(sharedMilesPerHourPerMetrePerSecond)>(self);
#else
    // 0x008967E0 is the stock multiplier, rather than the SI approximation.
    return Length3At<0x50u>(self) * 2.23699f;
#endif

#if defined(__x86_64__)
    });
#endif
}

// The dot product of the object's own triple against an argument, tested for
// sign. A NaN counts as the non-negative side, which is why this is written as
// the negation of a less-than.
template <unsigned Offset>
bool NFS_THISCALL DotAtLeastZero(void* self, const float* other) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> bool {
#else
    using Real = Intermediate;
#endif

    const float dot = static_cast<Real>(At<float>(self, Offset + 8)) * other[2] +
                      static_cast<Real>(At<float>(self, Offset + 4)) * other[1] +
                      static_cast<Real>(At<float>(self, Offset)) * other[0];
    return !(dot < Zero());

#if defined(__x86_64__)
    });
#endif
}

// The two components of a pair put in order, one pair of fields at a time.
void SortTwoPairs(float* values) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#else
    using Real = Intermediate;
#endif

    if (values[0] > values[2]) {
        const float first = values[0];
        const unsigned second = reinterpret_cast<unsigned*>(values)[2];
        values[2] = first;
        reinterpret_cast<unsigned*>(values)[0] = second;
    }
    if (values[1] > values[3]) {
        const float first = values[1];
        const unsigned second = reinterpret_cast<unsigned*>(values)[3];
        values[3] = first;
        reinterpret_cast<unsigned*>(values)[1] = second;
    }

#if defined(__x86_64__)
    });
#endif
}

#if defined(__x86_64__)
template Calculation Length3AtOffset<0x50u>(void*);
template void StoreNegatedAt<0x44u>(void*, unsigned, float);
template void StorePairNegatedSecond<0x98u>(void*, unsigned, float, float);
template float* MidpointOfPair<0u, 0x10u>(void*, float*);
template void AdvanceThreeFields<0u, 0x14u, 0x30u, 0x4cu>(void*, float);
template void SplitTwoTriples<0u, 0xcu>(void*, float*, float*);
template void StoreTripleInRecords<0xcu, 0x10u>(void*, unsigned, const float*);
template float DotIndirectTriples<0x28u, 0x80u>(void*);
template bool DotAtLeastZero<0x20u>(void*, const float*);
#endif
}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x00402320, nfs::math::Copy3WithWord);
NFS_DIAGNOSTIC_CODE(0x00402320, nfs::math::Copy3WithWord);
NFS_BIND_CODE(0x00469530, nfs::math::Copy3WithWord);
NFS_DIAGNOSTIC_CODE(0x00469530, nfs::math::Copy3WithWord);

NFS_BIND_CODE(0x004021c0, nfs::math::Copy3);
NFS_DIAGNOSTIC_CODE(0x004021c0, nfs::math::Copy3);
NFS_BIND_CODE(0x00469510, nfs::math::Copy3);
NFS_DIAGNOSTIC_CODE(0x00469510, nfs::math::Copy3);
NFS_BIND_CODE(0x004022c0, nfs::math::Copy3Into);
NFS_DIAGNOSTIC_CODE(0x004022c0, nfs::math::Copy3Into);
NFS_BIND_CODE(0x00444f30, nfs::math::Copy3Into);
NFS_DIAGNOSTIC_CODE(0x00444f30, nfs::math::Copy3Into);
NFS_BIND_CODE(0x00469580, nfs::math::Copy3Into);
NFS_DIAGNOSTIC_CODE(0x00469580, nfs::math::Copy3Into);

NFS_BIND_CODE(0x004aa800, nfs::math::Add2);
NFS_DIAGNOSTIC_CODE(0x004aa800, nfs::math::Add2);
NFS_BIND_CODE(0x004aa820, nfs::math::Subtract2);
NFS_DIAGNOSTIC_CODE(0x004aa820, nfs::math::Subtract2);
NFS_BIND_CODE(0x00402170, nfs::math::Subtract2From);
NFS_DIAGNOSTIC_CODE(0x00402170, nfs::math::Subtract2From);
NFS_BIND_CODE(0x005acf80, nfs::math::Subtract2From);
NFS_DIAGNOSTIC_CODE(0x005acf80, nfs::math::Subtract2From);

NFS_BIND_CODE(0x004ab890, nfs::math::Length3AtOffset<0x50u>);
NFS_DIAGNOSTIC_CODE(0x004ab890, nfs::math::Length3AtOffset<0x50u>);
NFS_BIND_CODE(0x005b39d0, nfs::math::Length2Own);
NFS_DIAGNOSTIC_CODE(0x005b39d0, nfs::math::Length2Own);

NFS_BIND_CODE(0x00466820, nfs::math::Negate3Into);
NFS_DIAGNOSTIC_CODE(0x00466820, nfs::math::Negate3Into);
NFS_BIND_CODE(0x006bc790, nfs::math::Negate3IntoFromSelf);
NFS_DIAGNOSTIC_CODE(0x006bc790, nfs::math::Negate3IntoFromSelf);
NFS_BIND_CODE(0x00402380, nfs::math::SwizzleZNegXY);
NFS_DIAGNOSTIC_CODE(0x00402380, nfs::math::SwizzleZNegXY);
NFS_BIND_CODE(0x005d9390, nfs::math::SwizzleZNegXY);
NFS_DIAGNOSTIC_CODE(0x005d9390, nfs::math::SwizzleZNegXY);
NFS_BIND_CODE(0x00402360, nfs::math::SwizzleNegYZX);
NFS_DIAGNOSTIC_CODE(0x00402360, nfs::math::SwizzleNegYZX);
NFS_BIND_CODE(0x00721760, nfs::math::SwizzleNegYZX);
NFS_DIAGNOSTIC_CODE(0x00721760, nfs::math::SwizzleNegYZX);

NFS_BIND_CODE(0x00401bb0, nfs::math::Scale3InPlace);
NFS_DIAGNOSTIC_CODE(0x00401bb0, nfs::math::Scale3InPlace);
NFS_BIND_CODE(0x0046fc60, nfs::math::Scale3InPlace);
NFS_DIAGNOSTIC_CODE(0x0046fc60, nfs::math::Scale3InPlace);
NFS_BIND_CODE(0x004022e0, nfs::math::Scale3InPlaceOwn);
NFS_DIAGNOSTIC_CODE(0x004022e0, nfs::math::Scale3InPlaceOwn);
NFS_BIND_CODE(0x005ad090, nfs::math::Scale3InPlaceOwn);
NFS_DIAGNOSTIC_CODE(0x005ad090, nfs::math::Scale3InPlaceOwn);
NFS_BIND_CODE(0x00486b00, nfs::math::Scale3InPlaceOwn);
NFS_DIAGNOSTIC_CODE(0x00486b00, nfs::math::Scale3InPlaceOwn);
NFS_BIND_CODE(0x00444f00, nfs::math::Scale2InPlaceOwn);
NFS_DIAGNOSTIC_CODE(0x00444f00, nfs::math::Scale2InPlaceOwn);
NFS_BIND_CODE(0x005acfc0, nfs::math::Scale2InPlaceOwn);
NFS_DIAGNOSTIC_CODE(0x005acfc0, nfs::math::Scale2InPlaceOwn);
NFS_BIND_CODE(0x0068a510, nfs::math::Scale2InPlaceOwn);
NFS_DIAGNOSTIC_CODE(0x0068a510, nfs::math::Scale2InPlaceOwn);
NFS_BIND_CODE(0x00762280, nfs::math::Scale2Into);
NFS_DIAGNOSTIC_CODE(0x00762280, nfs::math::Scale2Into);
NFS_BIND_CODE(0x00762260, nfs::math::Scale2InPlaceByValue);
NFS_DIAGNOSTIC_CODE(0x00762260, nfs::math::Scale2InPlaceByValue);
NFS_BIND_CODE(0x0050d530, nfs::math::Divide2InPlaceOwn);
NFS_DIAGNOSTIC_CODE(0x0050d530, nfs::math::Divide2InPlaceOwn);

NFS_BIND_CODE(0x005c5bd0, nfs::math::Subtract3InPlace);
NFS_DIAGNOSTIC_CODE(0x005c5bd0, nfs::math::Subtract3InPlace);
NFS_BIND_CODE(0x00486b20, nfs::math::Subtract3InPlaceOwn);
NFS_DIAGNOSTIC_CODE(0x00486b20, nfs::math::Subtract3InPlaceOwn);
NFS_BIND_CODE(0x0050d510, nfs::math::Subtract2InPlaceOwn);
NFS_DIAGNOSTIC_CODE(0x0050d510, nfs::math::Subtract2InPlaceOwn);
NFS_BIND_CODE(0x00466730, nfs::math::Add3InPlaceOwn);
NFS_DIAGNOSTIC_CODE(0x00466730, nfs::math::Add3InPlaceOwn);
NFS_BIND_CODE(0x004aa8e0, nfs::math::Add2InPlaceOwn);
NFS_DIAGNOSTIC_CODE(0x004aa8e0, nfs::math::Add2InPlaceOwn);
NFS_BIND_CODE(0x005acfa0, nfs::math::Add2ScalarsInPlaceOwn);
NFS_DIAGNOSTIC_CODE(0x005acfa0, nfs::math::Add2ScalarsInPlaceOwn);

NFS_BIND_CODE(0x005acfe0, nfs::math::Dot2Own);
NFS_DIAGNOSTIC_CODE(0x005acfe0, nfs::math::Dot2Own);
NFS_BIND_CODE(0x006bcaa0, nfs::math::Dot3PlusFourth);
NFS_DIAGNOSTIC_CODE(0x006bcaa0, nfs::math::Dot3PlusFourth);
NFS_BIND_CODE(0x00766760, nfs::math::DistanceSquaredAcross);
NFS_DIAGNOSTIC_CODE(0x00766760, nfs::math::DistanceSquaredAcross);
NFS_BIND_CODE(0x005c5a70, nfs::math::DistanceSquared2Scalars);
NFS_DIAGNOSTIC_CODE(0x005c5a70, nfs::math::DistanceSquared2Scalars);

NFS_BIND_CODE(0x0045f830, nfs::math::Copy2Twice);
NFS_DIAGNOSTIC_CODE(0x0045f830, nfs::math::Copy2Twice);
NFS_BIND_CODE(0x005c5ec0, nfs::math::SineCosineOfTurns);
NFS_DIAGNOSTIC_CODE(0x005c5ec0, nfs::math::SineCosineOfTurns);
NFS_BIND_CODE(0x006bee80, nfs::math::ReadTripleWithOne);
NFS_DIAGNOSTIC_CODE(0x006bee80, nfs::math::ReadTripleWithOne);

NFS_BIND_CODE(0x0073d040, nfs::math::WriteScreenProjectionPoint);
NFS_DIAGNOSTIC_CODE(0x0073d040, nfs::math::WriteScreenProjectionPoint);
NFS_BIND_CODE(0x006b64f0, nfs::math::SpreadIndirectField);
NFS_DIAGNOSTIC_CODE(0x006b64f0, nfs::math::SpreadIndirectField);

NFS_BIND_CODE(0x0068c4c0, nfs::math::StoreNegatedAt<0x44u>);
NFS_DIAGNOSTIC_CODE(0x0068c4c0, nfs::math::StoreNegatedAt<0x44u>);
NFS_BIND_CODE(0x00693ea0, nfs::math::StorePairNegatedSecond<0x98u>);
NFS_DIAGNOSTIC_CODE(0x00693ea0, nfs::math::StorePairNegatedSecond<0x98u>);

NFS_BIND_CODE(0x004aa850, nfs::math::Add2);
NFS_DIAGNOSTIC_CODE(0x004aa850, nfs::math::Add2);
NFS_BIND_CODE(0x004d1d70, nfs::math::Subtract2);
NFS_DIAGNOSTIC_CODE(0x004d1d70, nfs::math::Subtract2);
NFS_BIND_CODE(0x004668e0, nfs::math::Subtract3InPlaceOwn);
NFS_DIAGNOSTIC_CODE(0x004668e0, nfs::math::Subtract3InPlaceOwn);
NFS_BIND_CODE(0x0046ff50, nfs::math::Negate3Into);
NFS_DIAGNOSTIC_CODE(0x0046ff50, nfs::math::Negate3Into);
NFS_BIND_CODE(0x00470050, nfs::math::Negate3IntoFromSelf);
NFS_DIAGNOSTIC_CODE(0x00470050, nfs::math::Negate3IntoFromSelf);

NFS_BIND_CODE(0x006bc890, nfs::math::Add4IntoFromSelf);
NFS_DIAGNOSTIC_CODE(0x006bc890, nfs::math::Add4IntoFromSelf);
NFS_BIND_CODE(0x006bc8c0, nfs::math::Subtract4IntoFromSelf);
NFS_DIAGNOSTIC_CODE(0x006bc8c0, nfs::math::Subtract4IntoFromSelf);
NFS_BIND_CODE(0x00732240, nfs::math::Add4InPlaceOwn);
NFS_DIAGNOSTIC_CODE(0x00732240, nfs::math::Add4InPlaceOwn);
NFS_BIND_CODE(0x004669b0, nfs::math::Scale4InPlaceOwn);
NFS_DIAGNOSTIC_CODE(0x004669b0, nfs::math::Scale4InPlaceOwn);
NFS_BIND_CODE(0x00401410, nfs::math::Scale4Into);
NFS_DIAGNOSTIC_CODE(0x00401410, nfs::math::Scale4Into);
NFS_BIND_CODE(0x004fa5e0, nfs::math::Scale4Into);
NFS_DIAGNOSTIC_CODE(0x004fa5e0, nfs::math::Scale4Into);
NFS_BIND_CODE(0x0056fa60, nfs::math::Scale4IntoFirst);
NFS_DIAGNOSTIC_CODE(0x0056fa60, nfs::math::Scale4IntoFirst);
NFS_BIND_CODE(0x006bc8f0, nfs::math::Scale4IntoFromSelf);
NFS_DIAGNOSTIC_CODE(0x006bc8f0, nfs::math::Scale4IntoFromSelf);
NFS_BIND_CODE(0x005c5ac0, nfs::math::Multiply4Into);
NFS_DIAGNOSTIC_CODE(0x005c5ac0, nfs::math::Multiply4Into);
NFS_BIND_CODE(0x00444fa0, nfs::math::Copy4Into);
NFS_DIAGNOSTIC_CODE(0x00444fa0, nfs::math::Copy4Into);
NFS_BIND_CODE(0x00466980, nfs::math::Copy4Into);
NFS_DIAGNOSTIC_CODE(0x00466980, nfs::math::Copy4Into);
NFS_BIND_CODE(0x00401a50, nfs::math::LengthSquared4);
NFS_DIAGNOSTIC_CODE(0x00401a50, nfs::math::LengthSquared4);
NFS_BIND_CODE(0x005ad2d0, nfs::math::LengthSquared4);
NFS_DIAGNOSTIC_CODE(0x005ad2d0, nfs::math::LengthSquared4);
NFS_BIND_CODE(0x004015d0, nfs::math::LengthSquared4);
NFS_DIAGNOSTIC_CODE(0x004015d0, nfs::math::LengthSquared4);
NFS_BIND_CODE(0x005c5e40, nfs::math::Dot3OverFourth);
NFS_DIAGNOSTIC_CODE(0x005c5e40, nfs::math::Dot3OverFourth);

NFS_BIND_CODE(0x0046ff20, nfs::math::Add3IntoFirst);
NFS_DIAGNOSTIC_CODE(0x0046ff20, nfs::math::Add3IntoFirst);
NFS_BIND_CODE(0x004021e0, nfs::math::Subtract3IntoFirst);
NFS_DIAGNOSTIC_CODE(0x004021e0, nfs::math::Subtract3IntoFirst);
NFS_BIND_CODE(0x00469610, nfs::math::Subtract3IntoFirst);
NFS_DIAGNOSTIC_CODE(0x00469610, nfs::math::Subtract3IntoFirst);
NFS_BIND_CODE(0x0046ffb0, nfs::math::Multiply3IntoFirst);
NFS_DIAGNOSTIC_CODE(0x0046ffb0, nfs::math::Multiply3IntoFirst);
NFS_BIND_CODE(0x00402270, nfs::math::bScale);
NFS_DIAGNOSTIC_CODE(0x00402270, nfs::math::bScale);
NFS_BIND_CODE(0x0046ff80, nfs::math::bScale);
NFS_DIAGNOSTIC_CODE(0x0046ff80, nfs::math::bScale);
NFS_BIND_CODE(0x00469650, nfs::math::bScale);
NFS_DIAGNOSTIC_CODE(0x00469650, nfs::math::bScale);
NFS_BIND_CODE(0x006bc840, nfs::math::Scale3Into);
NFS_DIAGNOSTIC_CODE(0x006bc840, nfs::math::Scale3Into);
NFS_BIND_CODE(0x00470020, nfs::math::Add3IntoFirstFromSelf);
NFS_DIAGNOSTIC_CODE(0x00470020, nfs::math::Add3IntoFirstFromSelf);
NFS_BIND_CODE(0x00470080, nfs::math::Scale3IntoFirstFromSelf);
NFS_DIAGNOSTIC_CODE(0x00470080, nfs::math::Scale3IntoFirstFromSelf);
NFS_BIND_CODE(0x006bc810, nfs::math::Scale3IntoFromSelf);
NFS_DIAGNOSTIC_CODE(0x006bc810, nfs::math::Scale3IntoFromSelf);
NFS_BIND_CODE(0x0050d4e0, nfs::math::Scale2IntoFromSelf);
NFS_DIAGNOSTIC_CODE(0x0050d4e0, nfs::math::Scale2IntoFromSelf);
NFS_BIND_CODE(0x004aa880, nfs::math::Scale2IntoFirst);
NFS_DIAGNOSTIC_CODE(0x004aa880, nfs::math::Scale2IntoFirst);
NFS_BIND_CODE(0x004668b0, nfs::math::Divide3InPlaceOwn);
NFS_DIAGNOSTIC_CODE(0x004668b0, nfs::math::Divide3InPlaceOwn);

NFS_BIND_CODE(0x0045c9a0, nfs::math::SwizzleNegYZXKeep4);
NFS_DIAGNOSTIC_CODE(0x0045c9a0, nfs::math::SwizzleNegYZXKeep4);
NFS_BIND_CODE(0x0045c9d0, nfs::math::SwizzleZNegXYKeep4);
NFS_DIAGNOSTIC_CODE(0x0045c9d0, nfs::math::SwizzleZNegXYKeep4);
NFS_BIND_CODE(0x0045f0e0, nfs::math::Negate3Keep4Into);
NFS_DIAGNOSTIC_CODE(0x0045f0e0, nfs::math::Negate3Keep4Into);
NFS_BIND_CODE(0x0045fba0, nfs::math::Copy3Twice);
NFS_DIAGNOSTIC_CODE(0x0045fba0, nfs::math::Copy3Twice);

NFS_BIND_CODE(0x006e7a40, nfs::math::DistanceSquared3);
NFS_DIAGNOSTIC_CODE(0x006e7a40, nfs::math::DistanceSquared3);
NFS_BIND_CODE(0x00734bc0, nfs::math::DistanceSquared3FromSelf);
NFS_DIAGNOSTIC_CODE(0x00734bc0, nfs::math::DistanceSquared3FromSelf);
NFS_BIND_CODE(0x00402120, nfs::math::Distance2);
NFS_DIAGNOSTIC_CODE(0x00402120, nfs::math::Distance2);
NFS_BIND_CODE(0x0050d490, nfs::math::Distance2);
NFS_DIAGNOSTIC_CODE(0x0050d490, nfs::math::Distance2);

NFS_BIND_CODE(0x007628e0, nfs::math::MidpointOfPair<0x0u, 0x10u>);
NFS_DIAGNOSTIC_CODE(0x007628e0, nfs::math::MidpointOfPair<0x0u, 0x10u>);
NFS_BIND_CODE(0x007642d0, nfs::math::MakeSquareAround);
NFS_DIAGNOSTIC_CODE(0x007642d0, nfs::math::MakeSquareAround);
NFS_BIND_CODE(0x005b39f0, nfs::math::Normalize2Own);
NFS_DIAGNOSTIC_CODE(0x005b39f0, nfs::math::Normalize2Own);
NFS_BIND_CODE(0x004b04b0, nfs::math::AdvanceThreeFields<0x0u, 0x14u, 0x30u, 0x4cu>);
NFS_DIAGNOSTIC_CODE(0x004b04b0, nfs::math::AdvanceThreeFields<0x0u, 0x14u, 0x30u, 0x4cu>);

NFS_BIND_CODE(0x0045f640, nfs::math::MultiplyAdd3IntoFirst);
NFS_DIAGNOSTIC_CODE(0x0045f640, nfs::math::MultiplyAdd3IntoFirst);
NFS_BIND_CODE(0x0045f610, nfs::math::MultiplyAdd2IntoFirst);
NFS_DIAGNOSTIC_CODE(0x0045f610, nfs::math::MultiplyAdd2IntoFirst);
NFS_BIND_CODE(0x007622d0, nfs::math::MultiplyAdd2IntoLast);
NFS_DIAGNOSTIC_CODE(0x007622d0, nfs::math::MultiplyAdd2IntoLast);
NFS_BIND_CODE(0x005aeb60, nfs::math::Lerp2WithBias);
NFS_DIAGNOSTIC_CODE(0x005aeb60, nfs::math::Lerp2WithBias);
NFS_BIND_CODE(0x00762200, nfs::math::Blend2);
NFS_DIAGNOSTIC_CODE(0x00762200, nfs::math::Blend2);

NFS_BIND_CODE(0x00722b70, nfs::math::SplitTwoTriples<0x0u, 0xcu>);
NFS_DIAGNOSTIC_CODE(0x00722b70, nfs::math::SplitTwoTriples<0x0u, 0xcu>);
NFS_BIND_CODE(0x0064ca40, nfs::math::StoreTripleInRecords<0xcu, 0x10u>);
NFS_DIAGNOSTIC_CODE(0x0064ca40, nfs::math::StoreTripleInRecords<0xcu, 0x10u>);
NFS_BIND_CODE(0x00697150, nfs::math::DotIndirectTriples<0x28u, 0x80u>);
NFS_DIAGNOSTIC_CODE(0x00697150, nfs::math::DotIndirectTriples<0x28u, 0x80u>);
NFS_BIND_CODE(0x004ab8c0, nfs::math::Length3At50Scaled);
NFS_DIAGNOSTIC_CODE(0x004ab8c0, nfs::math::Length3At50Scaled);
NFS_BIND_CODE(0x00766960, nfs::math::DotAtLeastZero<0x20u>);
NFS_DIAGNOSTIC_CODE(0x00766960, nfs::math::DotAtLeastZero<0x20u>);
NFS_BIND_CODE(0x00515870, nfs::math::SortTwoPairs);
NFS_DIAGNOSTIC_CODE(0x00515870, nfs::math::SortTwoPairs);

#endif
