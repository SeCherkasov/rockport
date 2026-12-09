#include "game/math/geometry/legacy_geometry.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// The nineteenth slice of the band.
//
// Three of the five carry points through a matrix, and every one of them
// splits on whether the source and the answer are the same place. In the four
// by four the two halves work out the same sums and differ only in whether
// they go through the stack first; in the two point loops they do not — the
// order in which the three products are added up changes between the halves,
// so the halves round differently and are written out one at a time.
//
// The colour unpack keeps its first channel at full stack width all the way to
// the first offset and rounds the other three on the way past. That asymmetry
// is the original's, not an oversight here.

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

inline long double Wide(float value) { return value; }

// One `fst`/`fstp` of the original into four bytes. The volatile slot is not
// decoration: at -O3 a `static_cast<float>` of an expression GCC already
// considers narrow converts nothing at all, and a `const float` name is not a
// conversion either.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// The unsigned-to-float widening MSVC emits: a signed load and a conditional
// two to the thirty-second. The byte fields it is used on here can never take
// the second half, but the branch is in the original all the same.
inline long double FromUnsignedInt(int value) {
    long double result = value;
    if (value < 0) { result += Constant(NFS_AT_INT(sharedUnsigned32WrapFloat)); }
    return result;
}

}  // namespace

// A four-vector carried through a four-by-four with sixteen-byte rows, all
// four components kept. The first sum is worked out before the branch and is
// the same for both halves; after that the halves part company, and not only
// in where they put the answer.
//
// When the source and the answer are the same place the remaining three sums
// are laid down in the frame and copied across at the end, so every source
// word is read before any of them is written. Otherwise each sum is published
// as it comes -- `fstp [edx]` at 0x005C5F97, `[edx+4]` at 0x005C5FB6,
// `[edx+8]` at 0x005C5FD6 -- and the words for the next sum are read from the
// source afterwards. The difference shows only on an answer that overlaps the
// source without starting at it, and there it is the whole answer: the second
// component onwards is worked out from what the previous store left behind.
// That is why the source is read through `At` here rather than out of the
// four locals above: caching them would make the two halves identical, which
// is exactly the mistake this half exists to avoid.


// A packed colour taken apart into four floats between nought and one, the
// high byte first, then optionally shifted by one vector, scaled by a second
// and shifted again by a third. Any of the three may be left out by passing
// nothing for it.
//
// The first channel is the odd one: `fld st(0)` at 0x005C8401 duplicates it
// and only the copy is stored, so the wide value rides the register stack all
// the way to the first shift at 0x005C8478. The other three are put down with
// `fst` into a frame slot and read back from it, narrow. That asymmetry is the
// original's.
//
// Everything after the first shift, first channel included, works on four
// bytes read back out of memory -- `fmul [eax]`, `fadd [eax]` -- so each of
// the three steps starts from what the previous one rounded. Writing that as a
// re-read of the field does not survive -O3: GCC forwards the value it has
// just stored, excess precision and all, and the step reads a number that was
// never in memory. The narrow locals below are the barrier.


// A run of three-component points carried through the object's affine, twelve
// bytes to a point on both sides. The two halves add their three products up
// in different orders, so they are spelled out apart.


// The same run with a stride given for each side; a stride of nought is taken
// to mean twelve. The two halves again add up in different orders.


// Three by three by three by three, rows twelve bytes apart. Either source may
// be the answer as well; when one is, its nine words are taken aside into a
// scratch first, and when both are, only one copy is made because the two are
// then the same place.


}  // namespace nfs::math

NFS_BIND_CODE(0x005c5ee0, nfs::math::MultiplyFourByMatrix);
NFS_DIAGNOSTIC_CODE(0x005c5ee0, nfs::math::MultiplyFourByMatrix);
NFS_BIND_CODE(0x005c83d0, nfs::math::UnpackColourWithOffsets);
NFS_DIAGNOSTIC_CODE(0x005c83d0, nfs::math::UnpackColourWithOffsets);
NFS_BIND_CODE(0x00492ef0, nfs::math::CarryPointsThroughAffine);
NFS_DIAGNOSTIC_CODE(0x00492ef0, nfs::math::CarryPointsThroughAffine);
NFS_BIND_CODE(0x00492dc0, nfs::math::CarryStridedPointsThroughAffine);
NFS_DIAGNOSTIC_CODE(0x00492dc0, nfs::math::CarryStridedPointsThroughAffine);
NFS_BIND_CODE(0x005c6d90, nfs::math::MultiplyThreeByThree);
NFS_DIAGNOSTIC_CODE(0x005c6d90, nfs::math::MultiplyThreeByThree);
