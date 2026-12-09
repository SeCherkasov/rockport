#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// 0x0073AE60 -- several colours mixed by weight into one.
//
// Cdecl, four stack arguments, bare `ret`: the colours as four bytes each, the
// weights as that many floats, how many of them there are, and a byte that
// changes what happens to the fourth channel. The answer is the mixed colour
// packed back into a word in eax.
//
// The first three channels are summed: each byte is multiplied by its weight
// and truncated toward zero, and the truncations are added. The fourth is
// summed the same way only when the byte argument is clear; when it is set,
// the largest of the four truncations wins instead. The four sums are then
// clamped to 255 apiece and laid back out in the order they came from --
// channel k of the input into channel k of the output.
//
// Three things in this are the original's and not what a reader would write:
//
//   * a colour is skipped entirely unless its weight is greater than
//     `ds:0x00899DD0`, which is 1/255. `test ah,0x41; jne` on 0x0073AEA3 tests
//     ZF and not parity, so equal and unordered leave through the same door as
//     less: the guard is the plain `weight > 1/255`;
//   * on the maximum path the truncation is cut to its low byte before it is
//     compared (`movzx eax,al` on 0x0073AF16). On the summing path it is not,
//     and the whole int is added. Two hundred and fifty-six times a weight of
//     one therefore beats nothing at all on one path and overflows the sum on
//     the other;
//   * the clamp is signed (`cmp eax,0xFF; jg`), so a sum that came out negative
//     is not clamped to zero -- it is written as its own low byte.
//
// The multiply is `fild` of the zero-extended byte and `fmul DWORD PTR` on the
// weight, and the product goes to `_ftol` from the register stack without ever
// being stored, so it is truncated at eighty bits. Reading the weight is a
// fresh `fmul DWORD PTR [ebp+esi*4]` for each of the three or four channels,
// which is why it is read from the array again below rather than held.
//
// The early answer is zero: with no colours to mix all four sums stay at their
// initial zero, every clamp takes the low byte of that, and the word is zero.

namespace nfs::world {
namespace {

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}


inline int Scaled(unsigned char channel, float weight) {
    return ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(channel) * weight);
}

// `cmp eax,0xFF; jg` and then either 0xFF or the low byte of the value itself.
inline unsigned char ClampToByte(int value) {
    return value > 0xff ? static_cast<unsigned char>(0xff)
                        : static_cast<unsigned char>(value);
}

}  // namespace

unsigned GetBlendColour(const unsigned char* colours,
                                     const float* weights, int count,
                                     unsigned char takeLargest) {
    int second = 0;
    int first = 0;
    int zeroth = 0;
    int third = 0;

    for (int index = 0; index < count; ++index) {
        if (!(weights[index] > Constant(NFS_AT(sharedUnsignedByteNormalizationScale)))) {
            continue;
        }

        second += Scaled(colours[index * 4 + 2], weights[index]);
        first += Scaled(colours[index * 4 + 1], weights[index]);
        zeroth += Scaled(colours[index * 4 + 0], weights[index]);

        if (takeLargest != 0u) {
            const int candidate =
                static_cast<unsigned char>(Scaled(colours[index * 4 + 3],
                                                  weights[index]));
            if (candidate > third) {
                third = candidate;
            }
        } else {
            third += Scaled(colours[index * 4 + 3], weights[index]);
        }
    }

    unsigned char packed[4];
    packed[2] = ClampToByte(second);
    packed[1] = ClampToByte(first);
    packed[0] = ClampToByte(zeroth);
    packed[3] = ClampToByte(third);

    unsigned answer;
    __builtin_memcpy(&answer, packed, sizeof answer);
    return answer;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0073ae60, nfs::world::GetBlendColour);
NFS_DIAGNOSTIC_CODE(0x0073ae60, nfs::world::GetBlendColour);
