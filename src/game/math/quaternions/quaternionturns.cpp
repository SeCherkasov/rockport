#include "game/math/scalar/tableangle.h"
#include "game/math/calculation.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/inverse_trigonometry.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/transforms/transform.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// 0x005d0830: a quaternion spread into three angles.
//
// The quaternion is first turned into an affine matrix by 0x005ca910 (ours
// already, as `QuaternionToAffine`), and the angles are read out of that
// matrix the way every such reader does it: the middle angle from one cell,
// the other two from the ratios of four more, and a separate path for the
// place where the ratio has nothing left to say -- the cell at +0x8 reaching
// one, where the first and last angles stop being told apart.
//
// The angles are in turns, not radians. What says so is not the name of
// anything but the two constants: 0x005cb5d0 finishes on `fmul ds:0x890980`,
// and the degenerate path multiplies the arcsine by -0.15915494 at 0x008a34e4,
// which is -1/(2*pi). One of the three comes back negated and one of them is
// nought on the degenerate path; both are transcribed as they stand.

namespace nfs::math {
namespace {

// The width the original keeps on the register stack. A `::nfs::math::Calculation` name
// over an expression built out of floats does not widen it: by type the
// operation is still narrow, and GCC is free to round it when it spills. One
// wide operand per operation is what makes the arithmetic wide, and this is
// how that operand is spelled.
template<class Real> Real Wide(float value) { return value; }

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}


template<class Real> Real SquareRoot(Real value) { return ::nfs::SquareRoot(value); }

}  // namespace

// 0x005d0830, 345 bytes, cdecl (bare `ret`), two arguments, no answer: eax
// carries nothing across the return and the body has no callers in the image
// to read one.
//
// Table angle and arcsine use the same native-width scalar API on this target.
//
// The five branch tests, read one by one -- the mask and the jump together
// decide where a not-a-number goes, and the two masks here go opposite ways:
//
//   0x005D0859 `test ah,0x5` + `jp`  -- the jump carries greater, equal and
//              unordered; the fall-through is the plain `cell < -1`;
//   0x005D0874 `test ah,0x41` + `jne` -- the jump carries less, equal and
//              unordered; the fall-through is the plain `cell > 1`. So a
//              not-a-number cell passes both tests untouched, which is what
//              `if (x < -1) ... else if (x > 1) ...` does in C++;
//   0x005D08A0 and 0x005D08B1 `test ah,0x5` + `jp` -- both plain `< 0`;
//   0x005D08CC `test ah,0x5` + `jp` -- plain `< 0` again, for the sign flip;
//   0x005D08DC `test ah,0x41` + `jne` to the degenerate path: the jump carries
//              less, equal and unordered, so the ordinary path is entered only
//              on a plain `magnitude > 0.001`, and a not-a-number magnitude
//              goes to the degenerate path. Written `if (magnitude > eps)`.
//
// Every `fst`/`fstp` of the original, and where its rounding slot is:
//
//   0x005D0891 `fstp [esp]`      -- the leftover length. `restSlot`;
//   0x005D08BB `fstp [esp]`      -- the same value negated. Reloaded as a
//              float and negated, so exact; no slot needed;
//   0x005D08EE `fst  [esp+0x14]` -- the reciprocal. Not a pop: the very next
//              multiply is against the wide value and every later one against
//              the rounded copy. `inverseSlot`, and the two are used apart;
//   0x005D08F6, 0x005D0902, 0x005D092F, 0x005D093B `fstp` of the four
//              products into the argument slots of 0x005cb5d0 -- floats by
//              being arguments. `productSlot`;
//   0x005D0917, 0x005D0921, 0x005D0946, 0x005D0966, 0x005D0981 `fstp` into
//              the answer -- narrowing stores into a `float` field, which the
//              assignment itself performs;
//   0x005D095A `fstp [esp]`      -- the negated cell as an argument.
void QuaternionToTurns(const void* quaternion, void* result) {
    return ::nfs::math::WithPrecision([&]<class Real>() {
        float affine[16];
        ::nfs::math::QuaternionToAffine(quaternion, affine);

        // 0x005D084C carries the cell across as a raw word, so the starting value
        // of the clamp is the bits of the field and not a number that has been
        // through the coprocessor.
        float middle = affine[2];
        if (affine[2] < -1.0f) {
            middle = -1.0f;
        } else if (affine[2] > 1.0f) {
            middle = 1.0f;
        }

        volatile float restSlot = static_cast<float>(
            SquareRoot<Real>(1.0f - Wide<Real>(middle) * middle));
        float rest = restSlot;

        if (affine[0] < 0.0f &&
            affine[10] < 0.0f) {
            rest = -rest;
        }

        float magnitude = rest;
        if (rest < 0.0f) {
            magnitude = -magnitude;
        }

        if (magnitude > 0.001f) {
            const Real inverse = Wide<Real>(1.0f) / rest;
            volatile float inverseSlot = static_cast<float>(inverse);
            const float rounded = inverseSlot;

            // The first of the pair is multiplied out at full width -- `fst` left
            // the wide value in st(0) and `fmul [esp+0x40]` took it -- and the
            // second uses the rounded copy. One variable cannot say that.
            volatile float productSlot = static_cast<float>(inverse * affine[10]);
            const float second = productSlot;
            productSlot = static_cast<float>(Wide<Real>(rounded) * affine[6]);
            const float first = productSlot;

            At<float>(result, 0x00) = static_cast<float>(
                ::nfs::math::TableAngleScrubbed(first, second));
            At<float>(result, 0x04) = static_cast<float>(
                -::nfs::math::TableAngleScrubbed(middle, rest));

            productSlot = static_cast<float>(Wide<Real>(rounded) * affine[0]);
            const float alongSecond = productSlot;
            productSlot = static_cast<float>(Wide<Real>(rounded) * affine[1]);
            const float alongFirst = productSlot;
            At<float>(result, 0x08) = static_cast<float>(
                ::nfs::math::TableAngleScrubbed(alongFirst,
                                                               alongSecond));
            return;
        }

        // The degenerate path. The second argument of the ratio is carried over as
        // a raw word at 0x005D094E, the first is the cell negated in place.
        At<float>(result, 0x00) = static_cast<float>(
            ::nfs::math::TableAngleScrubbed(-affine[9], affine[5]));
        // `mov DWORD PTR [esi+0x8],0x0` at 0x005D097A. Written as the float it is
        // read as everywhere else: the bits are the same and the place keeps one
        // kind, which is what strict aliasing asks of it.
        At<float>(result, 0x08) = 0.0f;
        At<float>(result, 0x04) = static_cast<float>(::nfs::math::ArcSine(middle) *
                                                     -0.15915494f);
        });
}

// 0x005d0a70, 354 bytes, cdecl (bare `ret`), two arguments, no answer. The
// same reader as QuaternionToTurns above, entered one step later: the affine
// matrix arrives ready instead of being built out of a quaternion, and every
// cell it reaches is the same cell by the same index -- [2] for the middle
// angle, [0] and [10] for the sign, [6] and [10] for the first ratio, [0] and
// [1] for the last, [9] and [5] for the degenerate path. CarRenderConn::
// BuildRenderMatrix (0x00739250) is the one caller in the image.
//
// The five branch tests stand at 0x005D0A8B, 0x005D0AA6, 0x005D0AD1 with
// 0x005D0AE1, 0x005D0B00 and 0x005D0B0F, and read exactly as their twins do
// thirty bytes earlier in the image: `test ah,0x5` with `jp` is the plain
// `< `, `test ah,0x41` with `jne` is the plain `> `, so a not-a-number cell
// survives the clamp untouched and a not-a-number magnitude takes the
// degenerate path.
//
// Every `fst`/`fstp` of the original and the slot it rounds into:
//   0x005D0AC3 `fstp [esp+0x4]`  -- the leftover length. `restSlot`;
//   0x005D0AEC `fstp [esp+0x4]`  -- the same value negated, reloaded as a
//              float and negated, so exact; no slot needed;
//   0x005D0B1F `fst  [esp+0xc]`  -- the reciprocal, and not a pop: the very
//              next multiply at 0x005D0B23 takes the wide value still in
//              st(0) and every later one takes the rounded copy;
//   0x005D0B26, 0x005D0B36, 0x005D0B64, 0x005D0B74 `fstp` of the four
//              products into the argument slots of 0x005cb5d0;
//   0x005D0B51, 0x005D0B5B, 0x005D0B82, 0x005D0BAF, 0x005D0BCA `fstp` into
//              the answer, which the assignment to a `float` performs itself.
void MatrixToTurns(const void* affine, void* result) {
    return ::nfs::math::WithPrecision([&]<class Real>() {
        const float* const cell = static_cast<const float*>(affine);

        // 0x005D0A78 carries the cell across as a raw word, so the starting value
        // of the clamp is the bits of the field rather than a number that has
        // been through the coprocessor.
        float middle = cell[2];
        if (cell[2] < -1.0f) {
            middle = -1.0f;
        } else if (cell[2] > 1.0f) {
            middle = 1.0f;
        }

        volatile float restSlot = static_cast<float>(
            SquareRoot<Real>(1.0f - Wide<Real>(middle) * middle));
        float rest = restSlot;

        if (cell[0] < 0.0f && cell[10] < 0.0f) {
            rest = -rest;
        }

        float magnitude = rest;
        if (rest < 0.0f) {
            magnitude = -magnitude;
        }

        if (magnitude > 0.001f) {
            const Real inverse = Wide<Real>(1.0f) / rest;
            volatile float inverseSlot = static_cast<float>(inverse);
            const float rounded = inverseSlot;

            volatile float productSlot = static_cast<float>(inverse * cell[10]);
            const float second = productSlot;
            productSlot = static_cast<float>(Wide<Real>(rounded) * cell[6]);
            const float first = productSlot;

            At<float>(result, 0x00) = static_cast<float>(
                ::nfs::math::TableAngleScrubbed(first, second));
            At<float>(result, 0x04) = static_cast<float>(
                -::nfs::math::TableAngleScrubbed(middle, rest));

            productSlot = static_cast<float>(Wide<Real>(rounded) * cell[0]);
            const float alongSecond = productSlot;
            productSlot = static_cast<float>(Wide<Real>(rounded) * cell[1]);
            const float alongFirst = productSlot;
            At<float>(result, 0x08) = static_cast<float>(
                ::nfs::math::TableAngleScrubbed(alongFirst,
                                                               alongSecond));
            return;
        }

        // The degenerate path. The second argument of the ratio is carried over
        // as a raw word at 0x005D0B91, the first is the cell negated in place.
        At<float>(result, 0x00) = static_cast<float>(
            ::nfs::math::TableAngleScrubbed(-cell[9], cell[5]));
        // `mov DWORD PTR [esi+0x8],0x0` at 0x005D0BC3, written as the float it is
        // read as everywhere else.
        At<float>(result, 0x08) = 0.0f;
        At<float>(result, 0x04) = static_cast<float>(::nfs::math::ArcSine(middle) *
                                                     -0.15915494f);
        });
}

}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x005d0830, nfs::math::QuaternionToTurns);
NFS_DIAGNOSTIC_CODE(0x005d0830, nfs::math::QuaternionToTurns);
NFS_BIND_CODE(0x005d0a70, nfs::math::MatrixToTurns);
NFS_DIAGNOSTIC_CODE(0x005d0a70, nfs::math::MatrixToTurns);

#endif
