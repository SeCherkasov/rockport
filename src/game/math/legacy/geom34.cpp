#include "game/math/geometry/legacy_geometry.h"
#include "core/hook.h"
#include "core/original.h"

// The thirty-fourth slice of the band.
//
// Whether a point lies inside a closed ring of two-float corners, counted by
// crossings: a ray is cast along the lead axis and every edge that spans the
// point's row and passes on the far side flips the answer. The ring need not be
// convex and is not required to turn either way; the edge from the last corner
// back to the first is tested first, as the original tests it.
//
// Whether an edge spans the row is decided by four comparisons, and each of the
// four is read off the stack word the original branches on rather than guessed
// from the shape of the test. A corner exactly level with the point counts as
// below, and a comparison that answers neither way leaves the edge alone in all
// four. Getting that wrong would show up as an outline that leaks along one row
// whenever a corner holds a value that is not a number, which is why it is
// spelled out by address.
//
// The crossing itself is worked out entirely on the x87 stack and never stored,
// so it is compared at stack width. The original runs the loop four corners at
// a time and finishes the remainder one at a time; the four are the same test
// but for one of them writing the two halves of the product the other way
// round, which cannot change the answer, so the walk is written as one loop.
//
// The same walk stands twice in the original under two conventions. In one the
// point arrives in eax and the number of corners in ecx with the ring on the
// stack, and nothing is passed in edx, so it stands as a dummy; in the other
// all three arrive on the stack in a different order. A third stands beside
// them that walks corners of sixteen bytes instead of eight and reads the same
// two floats out of each. Instruction for instruction the three bodies are the
// same walk, so all three go through one here with the stride handed over.

namespace nfs::math {
namespace {

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

inline long double Wide(float value) { return value; }

// Whether the edge from one corner to the next spans the point's row. Four
// comparisons decide it, and each one is read off its own stack word rather
// than guessed from the shape of the test.
//
// The two that ask whether a corner is at or below the row stand at 0x00460200
// and 0x00460224 under mask 0x41 with `jp`: "greater" and "unordered" carry the
// same parity, so both leave the edge alone, and only "less" and "equal" go on.
// That is plain `<=`, which in C++ is false for a pair that does not compare.
//
// The two that ask whether the row lies past the other corner stand at
// 0x00460211 under mask 0x5 with `jnp` and at 0x00460231 under the same mask
// with `jp`. Mask 0x5 leaves "greater", "equal" and "unordered" on one parity,
// so only "less" spans the row either way, and that is plain `<`.
//
// Written instead as the negation of `>`, the first pair would answer the other
// way round for a corner holding a value that is not a number, and the stand
// says so without a word: it reports both forms alike. The reason is that the
// only way the two forms part is with one of the two rows unordered, and both
// of those rows are read again by the crossing below, which then comes out
// unordered itself and fails its own test. The row cannot leak through this
// door -- but it is spelled out as the original branches all the same, because
// the argument that saves the other form is about the caller, not about here.
inline bool CrossesRow(float previousAcross, float currentAcross, float across) {
    if (currentAcross <= across) {
        if (across < previousAcross) { return true; }
    }
    if (previousAcross <= across) {
        if (across < currentAcross) { return true; }
    }
    return false;
}

// Where the edge meets the point's row along the lead axis.
inline long double CrossingLead(float previousLead, float previousAcross,
                                float currentLead, float currentAcross,
                                float across) {
    const long double along =
        (across - Wide(currentAcross)) * (previousLead - Wide(currentLead));
    return along / (previousAcross - Wide(currentAcross)) + currentLead;
}

}  // namespace

namespace {

// The walk itself, shared by the three entry points.
inline bool WalkRing(const void* point, int count, const void* ring,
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
            const long double crossing =
                CrossingLead(previousLead, previousAcross, currentLead,
                             currentAcross, across);
            if (crossing > lead) { inside = !inside; }
        }

        previous = current;
    }

    return inside;
}

}  // namespace

// The point against the ring of corners, true when it lies inside. The second
// argument is the dummy of the register convention.


// The same question with everything handed over on the stack.


// The same again over corners of sixteen bytes; the two floats read out of
// each sit at the front and the rest of the corner is passed over.


}  // namespace nfs::math

NFS_BIND_CODE(0x007244f0, nfs::math::PointInsideRing);
NFS_DIAGNOSTIC_CODE(0x007244f0, nfs::math::PointInsideRing);
NFS_BIND_CODE(0x004601b0, nfs::math::PointInsideRingOnStack);
NFS_DIAGNOSTIC_CODE(0x004601b0, nfs::math::PointInsideRingOnStack);
NFS_BIND_CODE(0x00460460, nfs::math::PointInsideWideRing);
NFS_DIAGNOSTIC_CODE(0x00460460, nfs::math::PointInsideWideRing);
