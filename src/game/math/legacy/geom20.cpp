#include "game/math/geometry/legacy_geometry.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// The twentieth slice of the band.
//
// The edge walk keeps the largest of a quad's four edge crossings and stops as
// soon as one comes out positive. Its running value starts at minus one, which
// is why the first edge is tested the other way round from the three that
// follow: the original loads the constant a second time and compares that copy,
// where the later edges compare the value already on the stack.
//
// The last comparison in that function has no branch after it. The original
// works out whether the answer is positive and then returns without looking, so
// nothing here can observe it and it is left out.
//
// The four corners spread around a centre keep the first component of both the
// sum and the difference at full stack width all the way through; the other
// three go through a float on the way. Each output's fourth component is
// written through a spill slot as a raw dword, and for the last of the four
// that store lands between the first and the second component.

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

// One `fst`/`fstp` of the original into four bytes. A `const float` name is
// not a narrowing at -O3 when the expression is already made of floats, and a
// cast is not one either; the volatile slot is.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// One edge of the quad crossed with the way from its start to the point. The
// two products are taken at full stack width and only their difference is
// rounded, which is where the original spills it.
inline float EdgeCross(const void* point, const void* from, const void* to) {
    const long double along =
        (At<float>(to, 0x04) - Wide(At<float>(from, 0x04))) *
        (At<float>(point, 0x00) - Wide(At<float>(from, 0x00)));
    const long double across =
        (At<float>(point, 0x04) - Wide(At<float>(from, 0x04))) *
        (At<float>(to, 0x00) - Wide(At<float>(from, 0x00)));
    return Narrow(along - across);
}

}  // namespace

// The largest of a quad's four edge crossings against a point in the ground
// plane, the walk stopping as soon as one of them comes out positive. The
// corners live at forty-eight, sixty-four, eighty and ninety-six, each a pair
// of floats, and the edges are walked in that order except for the third, which
// runs from the last corner back to the first. The fourth edge is only looked
// at when the byte at nine says four, so a three-cornered shape stops early.


// Four corners spread around a centre from two four-component vectors: their
// difference taken away, their sum taken away, their sum added and their
// difference added, in that order. The third component of the sum is added the
// other way round from the rest, which changes nothing but is what is there.
void SpreadFourCorners(const void* centre, const void* first,
                       const void* second, void* lessDifference, void* lessSum,
                       void* plusSum, void* plusDifference) {
    const long double leadDifference =
        At<float>(first, 0x00) - Wide(At<float>(second, 0x00));
    const float acrossDifference =
        Narrow(At<float>(first, 0x04) - Wide(At<float>(second, 0x04)));
    const float throughDifference =
        Narrow(At<float>(first, 0x08) - Wide(At<float>(second, 0x08)));
    const float lastDifference =
        Narrow(At<float>(first, 0x0c) - Wide(At<float>(second, 0x0c)));

    const long double leadSum =
        At<float>(first, 0x00) + Wide(At<float>(second, 0x00));
    const float acrossSum =
        Narrow(At<float>(first, 0x04) + Wide(At<float>(second, 0x04)));
    const float throughSum =
        Narrow(At<float>(second, 0x08) + Wide(At<float>(first, 0x08)));
    const float lastSum =
        Narrow(At<float>(first, 0x0c) + Wide(At<float>(second, 0x0c)));

    // Each block reads all four components of the centre before it stores any
    // of its own, and only then publishes them -- the fourth first, except in
    // the last block, where the first goes out ahead of it. A destination laid
    // over the centre therefore keeps feeding on the centre it came in with.
    {
        const long double lead = At<float>(centre, 0x00) - leadDifference;
        const long double across =
            At<float>(centre, 0x04) - Wide(acrossDifference);
        const long double through =
            At<float>(centre, 0x08) - Wide(throughDifference);
        const float last = Narrow(At<float>(centre, 0x0c) - Wide(lastDifference));
        At<float>(lessDifference, 0x0c) = last;
        At<float>(lessDifference, 0x00) = lead;
        At<float>(lessDifference, 0x04) = across;
        At<float>(lessDifference, 0x08) = through;
    }

    {
        const long double lead = At<float>(centre, 0x00) - leadSum;
        const long double across = At<float>(centre, 0x04) - Wide(acrossSum);
        const long double through = At<float>(centre, 0x08) - Wide(throughSum);
        const float last = Narrow(At<float>(centre, 0x0c) - Wide(lastSum));
        At<float>(lessSum, 0x0c) = last;
        At<float>(lessSum, 0x00) = lead;
        At<float>(lessSum, 0x04) = across;
        At<float>(lessSum, 0x08) = through;
    }

    {
        const long double lead = leadSum + At<float>(centre, 0x00);
        const long double across = acrossSum + Wide(At<float>(centre, 0x04));
        const long double through = throughSum + Wide(At<float>(centre, 0x08));
        const float last = Narrow(lastSum + Wide(At<float>(centre, 0x0c)));
        At<float>(plusSum, 0x0c) = last;
        At<float>(plusSum, 0x00) = lead;
        At<float>(plusSum, 0x04) = across;
        At<float>(plusSum, 0x08) = through;
    }

    {
        const long double lead = leadDifference + At<float>(centre, 0x00);
        const long double across =
            acrossDifference + Wide(At<float>(centre, 0x04));
        const long double through =
            throughDifference + Wide(At<float>(centre, 0x08));
        const float last =
            Narrow(lastDifference + Wide(At<float>(centre, 0x0c)));
        At<float>(plusDifference, 0x00) = lead;
        At<float>(plusDifference, 0x0c) = last;
        At<float>(plusDifference, 0x04) = across;
        At<float>(plusDifference, 0x08) = through;
    }
}

// Two counter blocks seeded from a record reached through two pointers. A mode
// word picks one of five factors, and a mode of seven or more leaves everything
// alone. Only the first block's total is scaled by that factor — the second
// takes its count as it stands. Each block also gets a step in thousandths, and
// a step that is not above nought is replaced by a hundredth written as its bit
// pattern, which is what the original stores.


}  // namespace nfs::math

NFS_BIND_CODE(0x00722540, nfs::math::LargestEdgeCrossXY);
NFS_DIAGNOSTIC_CODE(0x00722540, nfs::math::LargestEdgeCrossXY);
NFS_BIND_CODE(0x004fe220, nfs::math::SpreadFourCorners);
NFS_DIAGNOSTIC_CODE(0x004fe220, nfs::math::SpreadFourCorners);
