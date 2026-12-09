#if defined(__x86_64__)
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/curves/quickspline.h"
namespace nfs::math { void NFS_MATH_THISCALL QuickSpline_FixupEndpoints(void*); }
namespace nfs::math {
namespace {

// The width the original keeps on the coprocessor stack. A `Calculation` name
// over an expression built out of floats does not widen it: by type the
// operation is still narrow, and GCC is free to round it when it spills. One
// wide operand per operation is what makes the arithmetic wide, and this is
// how that operand is spelled.
inline Calculation Wide(float value) { return value; }

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00649380: `void LaySplineEndPoints(Spline* self)`, thiscall, plain `ret`.
using LayEndsFn = void NFS_MATH_THISCALL(void* self);
constexpr unsigned kLayEnds = 0x00649380u;

}  // namespace

// 0x00658480: `bool AnyReversedCorner(Spline* self)`
//
// thiscall, plain `ret`, answer in al.
//
// The phantom points are laid first if the flag at +0x18 says they are stale,
// and the flag is cleared whether or not anything below finds a corner.
//
// The count at +0x1E is unsigned and three more are examined than there are
// points, so the guard below it -- fewer than three -- can never fire. It is
// written all the same: it is the original's, and a count that ever became
// signed would need it.
bool NFS_MATH_THISCALL QuickSpline_HasKink(void* self) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> bool {
        [[maybe_unused]] auto Wide = [](float value) -> Real { return static_cast<Real>(value); };

        auto* const quickspline = static_cast<::nfs::math::QuickSpline*>(self);
        bool reversed = false;

        if (quickspline->field_18 != 0) {
            ::nfs::math::QuickSpline_FixupEndpoints(self);
            quickspline->field_18 = 0;
        }

        const int span = static_cast<int>(quickspline->field_1e) + 3;
        if (span < 3) {
            return false;
        }

        const float* const points = quickspline->field_20;
        const float zero = 0.0f;
        int index = 2;

        if (span - 2 >= 4) {
            unsigned rounds = (static_cast<unsigned>(span - 6) >> 2) + 1u;
            index = static_cast<int>(rounds) * 4 + 2;

            const float* corner = points;
            do {
                // The edge into the first corner of this group of four.
                float heldX = static_cast<float>(
                    static_cast<Real>(corner[4]) - corner[0]);
                float heldY = static_cast<float>(
                    static_cast<Real>(corner[5]) - corner[1]);
                float heldZ = static_cast<float>(
                    static_cast<Real>(corner[6]) - corner[2]);

                Real wideY = 0.0L;
                for (int step = 1; step <= 3; ++step) {
                    const float* const from = corner + step * 4;
                    const float* const to = from + 4;

                    const Real edgeX =
                        static_cast<Real>(to[0]) - from[0];
                    const float narrowX = static_cast<float>(edgeX);
                    const Real edgeY =
                        static_cast<Real>(to[1]) - from[1];
                    const Real edgeZ =
                        static_cast<Real>(to[2]) - from[2];
                    const float narrowZ = static_cast<float>(edgeZ);

                    const Real turn =
                        (edgeZ * heldZ + Wide(narrowX) * heldX) + edgeY * heldY;
                    if (turn < zero) {
                        reversed = true;
                    }

                    heldX = narrowX;
                    heldY = static_cast<float>(edgeY);
                    heldZ = narrowZ;
                    wideY = edgeY;
                }

                // The fourth corner, whose previous edge keeps its y on the stack.
                {
                    const float* const from = corner + 16;
                    const float* const to = from + 4;

                    const Real edgeX =
                        static_cast<Real>(to[0]) - from[0];
                    const Real edgeY =
                        static_cast<Real>(to[1]) - from[1];
                    const Real edgeZ =
                        static_cast<Real>(to[2]) - from[2];

                    const Real turn =
                        (edgeZ * heldZ + edgeX * heldX) + edgeY * wideY;
                    if (turn < zero) {
                        reversed = true;
                    }
                }

                corner += 16;
            } while (--rounds);
        }

        if (index < span) {
            const float* corner = points + (index - 2) * 4;
            int remaining = span - index;
            do {
                const Real firstX =
                    static_cast<Real>(corner[4]) - corner[0];
                const Real firstY =
                    static_cast<Real>(corner[5]) - corner[1];
                const Real firstZ =
                    static_cast<Real>(corner[6]) - corner[2];
                const Real secondX =
                    static_cast<Real>(corner[8]) - corner[4];
                const Real secondY =
                    static_cast<Real>(corner[9]) - corner[5];
                const Real secondZ =
                    static_cast<Real>(corner[10]) - corner[6];

                const Real turn =
                    (secondZ * firstZ + secondX * firstX) + secondY * firstY;
                if (turn < zero) {
                    reversed = true;
                }

                corner += 4;
            } while (--remaining);
        }

        return reversed;
    });
}

}  // namespace nfs::math
#else
#include "core/hook.h"
#include "core/original.h"
#include "game/math/curves/quickspline.h"
#include "core/original_data/shared/objects.h"

// Does this spline double back on itself anywhere?
//
// 0x00658480 walks the control points three at a time and dots each pair of
// consecutive edges. A negative dot means the second edge points back along
// the first -- a corner sharper than a right angle -- and one such corner
// anywhere makes the answer true.
//
// It runs over the phantom-extended array: the pointer at +0x20 starts one
// point before the first, and the indices run to two past the last, which is
// exactly the range 0x00649380 fills at both ends. That function is restored
// in this same wave, and is still called by address, because that is how the
// original called it.
//
// -- why this is written four times over ----------------------------------
//
// MSVC unrolled the main loop by four and let the register stack carry values
// between the copies, and the four copies do not round alike. Which components
// cross a four-byte store and which stay at register width differs from copy
// to copy, and the difference is not cosmetic: it is what the sign test sees
// when the dot is very near nought.
//
//   copies one to three  -- the new edge's x and z each cross `fst` before
//                           being multiplied; its y does not. The previous
//                           edge arrives entirely from memory, so all three of
//                           its components are `float`.
//   copy four            -- the new edge is multiplied whole, at register
//                           width, and the previous edge arrives as two words
//                           from memory and its y still on the stack. So the
//                           y term of the last dot in every group of four is
//                           the one product computed from two wide values.
//   the remainder loop   -- both edges are computed and multiplied without
//                           ever touching memory, so all six components are
//                           wide.
//
// Written with one width throughout, the three shapes would agree on almost
// every input and disagree on the ones this function exists to decide. So the
// widths are transcribed: `long double` is a value the original left in st(0),
// `float` is one it stored.
//
// The dot itself is summed in the original's order, `(z*z + x*x) + y*y`, in
// all three shapes.
//
// The comparison is `test ah,0x5` with `jp` past the flag, so the flag is set
// on "less" alone and a dot that is not comparable leaves it as it was --
// which is what C++ `<` does.

namespace nfs::math {
namespace {

// The width the original keeps on the coprocessor stack. A `long double` name
// over an expression built out of floats does not widen it: by type the
// operation is still narrow, and GCC is free to round it when it spills. One
// wide operand per operation is what makes the arithmetic wide, and this is
// how that operand is spelled.
inline long double Wide(float value) { return value; }

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00649380: `void LaySplineEndPoints(Spline* self)`, thiscall, plain `ret`.
using LayEndsFn = void NFS_THISCALL(void* self);
constexpr unsigned kLayEnds = 0x00649380u;

}  // namespace

// 0x00658480: `bool AnyReversedCorner(Spline* self)`
//
// thiscall, plain `ret`, answer in al.
//
// The phantom points are laid first if the flag at +0x18 says they are stale,
// and the flag is cleared whether or not anything below finds a corner.
//
// The count at +0x1E is unsigned and three more are examined than there are
// points, so the guard below it -- fewer than three -- can never fire. It is
// written all the same: it is the original's, and a count that ever became
// signed would need it.
bool NFS_THISCALL QuickSpline_HasKink(void* self) {
    auto* const quickspline = static_cast<::nfs::math::QuickSpline*>(self);
    bool reversed = false;

    if (quickspline->field_18 != 0) {
        ::nfs::CodeAt<LayEndsFn>(kLayEnds)(self);
        quickspline->field_18 = 0;
    }

    const int span = static_cast<int>(quickspline->field_1e) + 3;
    if (span < 3) {
        return false;
    }

    const float* const points = quickspline->field_20;
    const float zero = NFS_OBJ(sharedFloatZero);
    int index = 2;

    if (span - 2 >= 4) {
        unsigned rounds = (static_cast<unsigned>(span - 6) >> 2) + 1u;
        index = static_cast<int>(rounds) * 4 + 2;

        const float* corner = points;
        do {
            // The edge into the first corner of this group of four.
            float heldX = static_cast<float>(
                static_cast<long double>(corner[4]) - corner[0]);
            float heldY = static_cast<float>(
                static_cast<long double>(corner[5]) - corner[1]);
            float heldZ = static_cast<float>(
                static_cast<long double>(corner[6]) - corner[2]);

            long double wideY = 0.0L;
            for (int step = 1; step <= 3; ++step) {
                const float* const from = corner + step * 4;
                const float* const to = from + 4;

                const long double edgeX =
                    static_cast<long double>(to[0]) - from[0];
                const float narrowX = static_cast<float>(edgeX);
                const long double edgeY =
                    static_cast<long double>(to[1]) - from[1];
                const long double edgeZ =
                    static_cast<long double>(to[2]) - from[2];
                const float narrowZ = static_cast<float>(edgeZ);

                const long double turn =
                    (edgeZ * heldZ + Wide(narrowX) * heldX) + edgeY * heldY;
                if (turn < zero) {
                    reversed = true;
                }

                heldX = narrowX;
                heldY = static_cast<float>(edgeY);
                heldZ = narrowZ;
                wideY = edgeY;
            }

            // The fourth corner, whose previous edge keeps its y on the stack.
            {
                const float* const from = corner + 16;
                const float* const to = from + 4;

                const long double edgeX =
                    static_cast<long double>(to[0]) - from[0];
                const long double edgeY =
                    static_cast<long double>(to[1]) - from[1];
                const long double edgeZ =
                    static_cast<long double>(to[2]) - from[2];

                const long double turn =
                    (edgeZ * heldZ + edgeX * heldX) + edgeY * wideY;
                if (turn < zero) {
                    reversed = true;
                }
            }

            corner += 16;
        } while (--rounds);
    }

    if (index < span) {
        const float* corner = points + (index - 2) * 4;
        int remaining = span - index;
        do {
            const long double firstX =
                static_cast<long double>(corner[4]) - corner[0];
            const long double firstY =
                static_cast<long double>(corner[5]) - corner[1];
            const long double firstZ =
                static_cast<long double>(corner[6]) - corner[2];
            const long double secondX =
                static_cast<long double>(corner[8]) - corner[4];
            const long double secondY =
                static_cast<long double>(corner[9]) - corner[5];
            const long double secondZ =
                static_cast<long double>(corner[10]) - corner[6];

            const long double turn =
                (secondZ * firstZ + secondX * firstX) + secondY * firstY;
            if (turn < zero) {
                reversed = true;
            }

            corner += 4;
        } while (--remaining);
    }

    return reversed;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00658480, nfs::math::QuickSpline_HasKink);
NFS_DIAGNOSTIC_CODE(0x00658480, nfs::math::QuickSpline_HasKink);

#endif
