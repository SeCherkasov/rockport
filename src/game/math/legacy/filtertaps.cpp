#include "core/hook.h"
#include "game/math/scalar/scalar_math.h"
#include "game/math/geometry/legacy_geometry.h"

namespace nfs::math {
namespace {
template<class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
} // namespace

// 0x008264f7: the five coefficients of a small symmetric filter, laid out from
// two cut-off numbers and a kind.
//
// What the arithmetic is doing is only visible in the constants, so they are
// named here once. 0x008C5DC4 is 0.54 and 0x008C5DC8 is 0.46, and
// `0.54 - 0.46*cos(...)` is the Hamming window; 0x008C5DCC is pi/4, the step
// of that window over the five places. The generator itself is a sinc:
// `sin(index*pi*edge)/(index*pi)` for the plain kinds, and for the fourth kind
// the difference of two of them written as a product,
// `2*cos((hi+lo)*t/2)*sin((hi-lo)*t/2)/t`. The last step divides the whole set
// by twice its sum less the middle term, which is what makes the filter pass
// unity.
//
// The middle term sits at +0x30 and the rest run backwards from it: term i
// lands at +0x30-4i, so the array at +0x20..+0x30 holds them in reverse. The
// window loop then walks that array forwards, so the window index and the sinc
// index run opposite ways. That is what the original does and it is left
// alone; the window is symmetric over its five places anyway.


// 0x008264f7, 532 bytes, cdecl (`leave; ret`), two arguments, and the answer
// advances through the five output coefficients before returning filter+0x34.
//
// Fields read and written: +0x20..+0x30 the five coefficients, +0x34 the lower
// edge, +0x38 the upper edge.
//
// The three branch tests, each read on its own:
//
//   0x0082651A `test ah,0x5` + `jp` over the store. The mask takes C0 and C2,
//              and the jump carries greater, equal and unordered together, so
//              the fall-through is the plain `0.8 < edge` -- a not-a-number
//              edge is left as it stands;
//   0x008266E4 `test ah,0x5` + `jp` over the sign flip. The same reading:
//              plain `total < 0`, and a not-a-number total is not flipped.
//
// Every `fst`/`fstp` of the original, and where its rounding slot is:
//
//   0x0082651F `fstp [esi+0x34]` -- the clamp, storing a constant. Exact;
//   0x00826558 `fstp [ebp-0x8]`  -- kind four's `index*pi`. A pop: both later
//              uses are of the rounded value. `turnSlot`;
//   0x008265BF, 0x008265F5 `fst [ebp-0x8]` -- kinds three and two do the same
//              product but keep it wide: the multiply that follows takes the
//              wide value out of st(0) and only the divide takes the rounded
//              copy. `turnSlot` beside `turnWide`, and they are used apart;
//   0x0082656A, 0x00826587, 0x008265C5, 0x00826601, 0x00826645, 0x0082668A
//              `fstp [esp]` -- every argument of sine and cosine, floats by
//              being arguments. `argumentSlot`;
//   0x00826575 `fstp [ebp-0xc]` -- kind four's half-shape. `shapeSlot`;
//   0x00826598, 0x008265D4, 0x00826610 `fstp [edi]` -- the coefficient;
//   0x00826624 `fstp [ebp-0x8]` -- the running sum starts at nought;
//   0x00826667 `fst  [ebp-0xc]` and 0x0082666A `fstp [edi]` -- kind three
//              stores the windowed coefficient rounded and sums the rounded
//              copy. `keptSlot`;
//   0x0082669E `fst  [edi]`     -- kinds two and four store it rounded but sum
//              the value still on the stack, at full width. The difference
//              between this line and the one above is the whole reason the two
//              branches are written out separately;
//   0x008266A3 `fstp [ebp-0x8]` -- the sum, rounded once per turn of the loop;
//   0x008266C7, 0x008266CF `fstp` -- kind three's added one;
//   0x008266FF `fstp [eax]`    -- each coefficient scaled. The scale itself
//              stays wide across all five.
template<class Real>
static float* FilterTaps(void* filter, int kind) {
    if (kind == 3 || kind == 4) {
        if (0x1.99999ap-1f < At<float>(filter, 0x34)) {
            At<float>(filter, 0x34) = 0x1.99999ap-1f;
        }
    }

    if (kind == 4) {
        At<float>(filter, 0x30) = static_cast<float>(
            static_cast<Real>(At<float>(filter, 0x38)) - At<float>(filter, 0x34));
        for (int index = 1; index <= 4; ++index) {
            volatile float turnSlot = static_cast<float>(
                static_cast<Real>(index) * 0x1.921fb6p+1f);
            const float turn = turnSlot;

            volatile float argumentSlot = static_cast<float>(
                (static_cast<Real>(At<float>(filter, 0x38)) - At<float>(filter, 0x34)) *
                turn * 0.5f);
            volatile float shapeSlot =
                static_cast<float>(static_cast<Real>(Sine_8243c5(argumentSlot)) / turn);
            const float shape = shapeSlot;

            argumentSlot = static_cast<float>(
                (static_cast<Real>(At<float>(filter, 0x38)) + At<float>(filter, 0x34)) *
                turn * 0.5f);
            const Real blended = static_cast<Real>(CosineOfAngle(argumentSlot)) * shape;
            At<float>(filter, 0x30u - 4u * static_cast<unsigned>(index)) =
                static_cast<float>(blended + blended);
        }
    } else if (kind == 3) {
        // `mov eax,[esi+0x34]; mov [esi+0x30],eax` -- a raw word carried
        // across, written here as the float the place is everywhere else.
        At<float>(filter, 0x30) = At<float>(filter, 0x34);
        for (int index = 1; index <= 4; ++index) {
            const Real turnWide =
                static_cast<Real>(index) * 0x1.921fb6p+1f;
            volatile float turnSlot = static_cast<float>(turnWide);
            const float turn = turnSlot;
            volatile float argumentSlot =
                static_cast<float>(turnWide * At<float>(filter, 0x34));
            At<float>(filter, 0x30u - 4u * static_cast<unsigned>(index)) =
                static_cast<float>(static_cast<Real>(Sine_8243c5(argumentSlot)) / turn);
        }
    } else if (kind == 2) {
        At<float>(filter, 0x30) = At<float>(filter, 0x38);
        for (int index = 1; index <= 4; ++index) {
            const Real turnWide =
                static_cast<Real>(index) * 0x1.921fb6p+1f;
            volatile float turnSlot = static_cast<float>(turnWide);
            const float turn = turnSlot;
            volatile float argumentSlot =
                static_cast<float>(turnWide * At<float>(filter, 0x38));
            At<float>(filter, 0x30u - 4u * static_cast<unsigned>(index)) =
                static_cast<float>(static_cast<Real>(Sine_8243c5(argumentSlot)) / turn);
        }
    }

    volatile float sumSlot = 0.0f;
    float total = sumSlot;
    for (int index = 0; index <= 4; ++index) {
        const unsigned place = 0x20u + 4u * static_cast<unsigned>(index);
        if (kind == 2 || kind == 4) {
            volatile float argumentSlot = static_cast<float>(
                static_cast<Real>(index) * 0x1.921fb6p-1f);
            const Real windowed =
                (static_cast<Real>(0x1.147ae2p-1f) -
                 static_cast<Real>(CosineOfAngle(argumentSlot)) * 0x1.d70a3ep-2f) *
                At<float>(filter, place);
            At<float>(filter, place) = static_cast<float>(windowed);
            sumSlot = static_cast<float>(windowed + total);
            total = sumSlot;
        } else if (kind == 3) {
            volatile float argumentSlot = static_cast<float>(
                static_cast<Real>(index) * 0x1.921fb6p-1f);
            const Real windowed =
                -((static_cast<Real>(0x1.147ae2p-1f) -
                   static_cast<Real>(CosineOfAngle(argumentSlot)) * 0x1.d70a3ep-2f) *
                  At<float>(filter, place));
            volatile float keptSlot = static_cast<float>(windowed);
            const float kept = keptSlot;
            At<float>(filter, place) = kept;
            // `idiv` by two at 0x00826661 leaves the remainder in edx, and the
            // sign of the term follows it: even adds, odd takes away.
            if (index % 2 == 0) {
                sumSlot = static_cast<float>(static_cast<Real>(kept) + total);
            } else {
                sumSlot = static_cast<float>(static_cast<Real>(total) - kept);
            }
            total = sumSlot;
        }
    }

    if (kind == 3) {
        At<float>(filter, 0x30) = static_cast<float>(
            static_cast<Real>(At<float>(filter, 0x30)) + 1.0f);
        sumSlot = static_cast<float>(static_cast<Real>(total) + 1.0f);
        total = sumSlot;
    }

    Real span = (static_cast<Real>(total) + total) - At<float>(filter, 0x30);
    if (span < 0.0f) {
        span = span * -1.0f;
    }
    // `fld1` -- the one is the instruction's own, not a word out of the image.
    const Real scale = Real{1} / span;

    for (int index = 0; index < 5; ++index) {
        const unsigned place = 0x20u + 4u * static_cast<unsigned>(index);
        At<float>(filter, place) =
            static_cast<float>(scale * At<float>(filter, place));
    }

    return &At<float>(filter, 0x34);
}

float* BuildFilterTaps(void* filter, int kind) {
    return WithPrecision([&]<class Real> { return FilterTaps<Real>(filter, kind); });
}

}  // namespace nfs::math

NFS_BIND_CODE(0x008264f7, nfs::math::BuildFilterTaps);
NFS_DIAGNOSTIC_CODE(0x008264f7, nfs::math::BuildFilterTaps);
