#include "game/math/geometry/legacy_geometry.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// The seventeenth slice of the band.
//
// The sine-and-cosine pair is the one place in this set where the original
// spells out its own series rather than calling the x87 instruction: a
// sixteen-bit turn scaled to radians, folded into a quarter with a sign, then
// nine terms of the odd series and ten of the even one. The powers are not all
// carried the same way — the fourth, sixth and eighth go through a float on
// the stack and the odd ones do not — so the two are written out with the
// rounding in the places the original puts it.
//
// The affine build here is a fourth copy of the quaternion spread, this one
// scaling each column as it goes and taking a place for the last row.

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

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double SquareRoot(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

inline long double Doubled(long double value) { return value + value; }

inline long double Wide(float value) { return value; }

}  // namespace

// A quaternion spread into a four-by-four whose three columns are scaled by
// the three components of a scale, with a place written into the last row.
// The nine products are all doubled; five of them stay at full stack width and
// four go through a float, which is why they are named apart here.


// The sine and the cosine of a sixteen-bit turn, written to two places.
//
// The turn is scaled to radians and folded down: at or past three quarters of
// a full turn a full turn is taken away, and otherwise at or past a quarter
// turn a half turn is taken away and both answers are negated. What is left
// runs through the two series. The nine-term odd one gives the first answer
// and the ten-term even one the second.


// Two four-vectors blended by an amount and then brought back to unit length.
// When their inner product is not positive the second is blended in negated,
// which is the shorter of the two ways round. The blend is written out in full
// before the length is measured — the four components are read back from the
// answer, not kept on the stack.


// An object filled in from a three-by-three with sixteen-byte rows, a place
// and a scale: the rows are copied straight through and then a second copy of
// each row is written at sixty-four, eighty and ninety-six with that row
// scaled by one component of the scale. The word at a hundred and forty-four
// is set to minus a hundred thousand and the flag at a hundred and forty-eight
// is raised.
void NFS_THISCALL SeedScaledRows(void* self, const void* rows,
                                 const void* place, const void* scale) {
    At<unsigned char>(self, 0x94) = 1;

    At<int>(self, 0x00) = At<int>(place, 0x00);
    At<int>(self, 0x04) = At<int>(place, 0x04);
    At<int>(self, 0x08) = At<int>(place, 0x08);

    ::nfs::StoreWord(self, 0xa0, At<int>(scale, 0x00));
    ::nfs::StoreWord(self, 0xa4, At<int>(scale, 0x04));
    ::nfs::StoreWord(self, 0xa8, At<int>(scale, 0x08));

    ::nfs::StoreWord(self, 0x10, At<int>(rows, 0x00));
    ::nfs::StoreWord(self, 0x14, At<int>(rows, 0x04));
    ::nfs::StoreWord(self, 0x18, At<int>(rows, 0x08));
    ::nfs::StoreWord(self, 0x20, At<int>(rows, 0x10));
    ::nfs::StoreWord(self, 0x24, At<int>(rows, 0x14));
    ::nfs::StoreWord(self, 0x28, At<int>(rows, 0x18));
    ::nfs::StoreWord(self, 0x30, At<int>(rows, 0x20));
    ::nfs::StoreWord(self, 0x34, At<int>(rows, 0x24));
    ::nfs::StoreWord(self, 0x38, At<int>(rows, 0x28));

    At<float>(self, 0x40) = At<float>(self, 0x10) * Wide(At<float>(self, 0xa0));
    At<float>(self, 0x44) = At<float>(self, 0x14) * Wide(At<float>(self, 0xa0));

    At<int>(self, 0x8c) = 0;
    At<int>(self, 0x7c) = 0;
    At<unsigned>(self, 0x90) = 0xc7c35000u;

    At<float>(self, 0x48) = At<float>(self, 0xa0) * Wide(At<float>(self, 0x18));
    At<float>(self, 0x50) = At<float>(self, 0xa4) * Wide(At<float>(self, 0x20));
    At<float>(self, 0x54) = At<float>(self, 0x24) * Wide(At<float>(self, 0xa4));
    At<float>(self, 0x58) = At<float>(self, 0x28) * Wide(At<float>(self, 0xa4));
    At<float>(self, 0x60) = At<float>(self, 0xa8) * Wide(At<float>(self, 0x30));
    At<float>(self, 0x64) = At<float>(self, 0xa8) * Wide(At<float>(self, 0x34));
    At<float>(self, 0x68) = At<float>(self, 0xa8) * Wide(At<float>(self, 0x38));
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0045dc10, nfs::math::SineAndCosineFromWord);
NFS_DIAGNOSTIC_CODE(0x0045dc10, nfs::math::SineAndCosineFromWord);
NFS_BIND_CODE(0x0048d7d0, nfs::math::BlendFourAndNormalize);
NFS_DIAGNOSTIC_CODE(0x0048d7d0, nfs::math::BlendFourAndNormalize);
NFS_BIND_CODE(0x006e7ab0, nfs::math::SeedScaledRows);
NFS_DIAGNOSTIC_CODE(0x006e7ab0, nfs::math::SeedScaledRows);
