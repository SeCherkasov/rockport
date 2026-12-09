#include "game/math/geometry/legacy_geometry.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// The twenty-seventh slice of the band.
//
// The inverse takes the three-by-three corner of a four-by-four, works out its
// nine cofactors and its determinant, divides through, and then carries the
// place through the inverted corner and negates it. The fourth column is set to
// nought and the far corner to one; the fourth row of the source is never read.
//
// Two of the nine cofactors are kept at stack width all the way to the answer —
// the first one and the last — while the other seven go through a float on the
// way. The place row afterwards reads back the floats that were just written
// for eight of the nine cells, but for the ninth it uses the stack copy, so
// that one term is worked out at a wider precision than its neighbours. That is
// the original's shape and not an oversight of the transcription.
//
// Every value the source is read from is taken before anything is written, so
// the answer may be the source itself.
//
// The blend of two turns is a straight weighted mix followed by bringing the
// result back to unit length. Before mixing it works out how far apart the two
// turns are both ways round — as a sum and as a difference — and takes whichever
// is shorter, so a turn and its negation blend the near way about. The two
// lengths are compared with the sum on top, and a comparison that answers
// neither way takes the difference branch along with the shorter-difference
// case.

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

inline long double Wide(float value) { return value; }

// One `fst`/`fstp` of the original into four bytes. A `const float` name is
// not a narrowing at -O3 when the expression is already made of floats, and a
// cast is not one either; the volatile slot is.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// Read a four-byte field back out of memory, the way the original re-reads the
// answer it has just published: `fld [eax]` at 0x005D2CDD and its three
// fellows. The volatile qualifier is the whole of it. Written as a plain read,
// GCC hands back the value it still holds in the register -- and at -O3 it does
// exactly that even when the value went out through `Narrow`, because the store
// it publishes is `fst`, which narrows the four bytes in memory and leaves the
// wide copy where it was. The blend was out by a bit in every component until
// the read below was made a real one.
inline float ReadBack(const void* self, unsigned offset) {
    return *reinterpret_cast<const volatile float*>(
        reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// The inverse of a four-by-four whose fourth column is nought and whose far
// corner is one. The nine cells of the corner are inverted by cofactors and the
// place is carried through them and negated.


// Two turns of four components mixed by a weight and brought back to unit
// length. Whichever of the pair's sum and difference is the longer decides
// which way round the second turn is taken; the four weighted terms are worked
// out for both ways before the choice is made, because the original works them
// out unconditionally.


}  // namespace nfs::math

NFS_BIND_CODE(0x0045e300, nfs::math::InvertAffine);
NFS_DIAGNOSTIC_CODE(0x0045e300, nfs::math::InvertAffine);
NFS_BIND_CODE(0x005d2b90, nfs::math::BlendTurns);
NFS_DIAGNOSTIC_CODE(0x005d2b90, nfs::math::BlendTurns);
