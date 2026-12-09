#include "game/math/geometry/geometry_kernels.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/field.h"
#include "game/math/vectors/vector_constants.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// FitSphereAndBox, zFoundation.obj.

namespace nfs::math {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Where an original stores its x87 answer to a four-byte slot and reads it
// back, the narrowing to float is part of the answer. GCC is free to keep the
// extended value in st(0), so the round trip through memory is spelt out.
inline float NarrowToFloat(long double value) {
    float narrowed = static_cast<float>(value);
    __asm__("" : "+m"(narrowed));
    return narrowed;
}

// One float addition with its rounding, for the places where the original
// stores the running sum to a slot between two additions.
inline float AddNarrow(float left, float right) {
    return NarrowToFloat(static_cast<long double>(left) + right);
}

// The one instruction, not a call: there is no libm beside the game, and a
// square root spelled any other way in C++ reaches for one.
inline long double SquareRoot(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

// Both bodies address the point array as `index << 4`: sixteen bytes to a
// record, with x, y and z at its head and the fourth word untouched.
inline const float* Point(const unsigned char* points, unsigned index) {
    return reinterpret_cast<const float*>(points + (index << 4));
}

// A float held as the bit pattern the original writes. 0x4E6E6B28 and
// 0xCE6E6B28 are plus and minus a thousand million, and the original puts them
// in place with integer stores before reading the same words as floats.
inline float FromBits(unsigned bits) {
    float value;
    __builtin_memcpy(&value, &bits, sizeof value);
    return value;
}

}  // namespace

// 0x005C9660: `Sphere* FitSphereAndBox(Sphere* sphere, unsigned count,
//                                      const void* points, unsigned unused,
//                                      float* lowest, float* highest)`
//
// cdecl, plain `ret`. The fourth stack slot is never touched: the body reads
// [esp+0x3c], [esp+0x40], [esp+0x44], [esp+0x14 of entry] and [esp+0x18 of
// entry] and nothing at entry+0x10. It is declared here so the ones after it
// land where the original reads them, and named `unused` because that is all
// that can honestly be said about it.
//
// Pass one puts the axis-aligned box into `lowest` and `highest` and remembers,
// for each of the six faces, which point last touched it. The box starts at
// plus and minus a thousand million written as bit patterns; the original
// writes those with integer stores and compares the same words as floats.
//
// The centre is then the average of those six points -- not of the whole array
// -- and the constant it multiplies by, 0x00894210, is a sixth. The original
// keeps each component in a four-byte slot between additions, so every one of
// the eighteen additions rounds; `AddNarrow` is that rounding.
//
// Pass two is the same largest-squared-distance walk as 0x005C92C0, except
// that a ten-millionth (0x008910CC) is added before the square root. That is
// not slack for the arithmetic: it is added to the square, so the radius of a
// single point is about three thousandths rather than nought.
//
// When the count is nought the six remembered indices are all nought and the
// original reads point zero six times; the box stays at its opening values.
// Nothing here guards against that either, because a guard would be a change.
void* FitSphereAndBox_5c9660(void* sphere, unsigned count,
                             const unsigned char* points, unsigned unused,
                             float* lowest, float* highest) {
    return ::nfs::math::geometry::FitSphereAndBox(sphere,count,points,unused,lowest,highest);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x005c9660, nfs::math::FitSphereAndBox_5c9660);
NFS_DIAGNOSTIC_CODE(0x005c9660, nfs::math::FitSphereAndBox_5c9660);
