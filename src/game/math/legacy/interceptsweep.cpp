#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// One body out of the band at 0x0041a480: how long two things travelling apart
// take to meet, when they are allowed to meet at arm's length rather than at a
// point.
//
// The shape is worth naming because the arithmetic alone hides it. A helper at
// 0x0041a230 answers a moment: the gap between the two places divided by how
// fast the relative motion closes it (it normalises the gap in place and takes
// the dot product of the relative step with the unit gap). That moment is only
// a guess -- it assumes the motion heads straight at the target -- so the body
// checks it: it walks the first place forward along the relative step by that
// moment, measures how far the target sits from the line so travelled, and
// keeps the moment only when that miss is inside the two allowances added up.
// Nought is the refusal on both counts, and nought is also what the helper
// hands back when it refuses.

namespace nfs::math {
namespace {

// The width the original keeps on the register stack. A `long double` name
// over an expression built out of floats does not widen it: by type the
// operation is still narrow, and GCC is free to round it when it spills. One
// wide operand per operation is what makes the arithmetic wide, and this is
// how that operand is spelled.
inline long double Wide(float value) { return value; }

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

}  // namespace

// 0x0041a480, 337 bytes, cdecl (bare `ret`), six arguments.
//
// The moment at which the first place, carried along the difference of the two
// steps, comes within `firstAllowance + secondAllowance` of the target place.
// Nought when it never does.
//
// Reading of the frame, so that the argument order is not taken on trust:
// esi = [esp+4] first place, ebp = [esp+8] first step, [esp+0xc] first
// allowance, ebx = [esp+0x10] target place, edi = [esp+0x14] second step,
// [esp+0x18] second allowance.
//
// The two branch tests are of different families and are read one by one, the
// way the coprocessor's status word demands:
//
//   * 0x0041A4AF `test ah,0x41` with `jnp` to the nought return. The mask
//     takes C3 and C0, so the branch goes by parity: "less" and "equal" each
//     light one bit and are taken, "greater" and "unordered" light none and
//     two and fall through. That is `moment <= 0` for the return -- and a
//     not-a-number moment goes on into the body, exactly as `!(x <= 0)` does
//     in C++;
//   * 0x0041A5B2 `test ah,0x5` with `jp` to the answer. The mask takes C0 and
//     C2, and the jump carries "greater", "equal" and "unordered" together:
//     the fall-through is the plain `sum < reach`, and a not-a-number miss
//     keeps the moment rather than throwing it away.
//
// Every `fst`/`fstp` of the original, and where its rounding slot is:
//
//   0x0041A4A0 `fst  [esp+0x20]` -- the helper's answer. Not a pop: the
//              comparison right after it is against the wide value, and the
//              rounded copy is what the rest of the body multiplies by and
//              what is handed back. `momentSlot` below, and the comparison is
//              written against `wide` on purpose;
//   0x0041A4E9 `fstp [esp+0x1c]` -- only the third component of the step
//              difference is laid down as a float. The first two stay on the
//              register stack to the end. `acrossSlot`;
//   0x0041A50D `fstp [esp+0x54]` -- the carried place, first component;
//   0x0041A538 `fstp [esp+0x58]` -- second;
//   0x0041A55E `fstp [esp+0x5c]` -- third. `carriedSlot`, once per component;
//   0x0041A592 `fstp [esp]`      -- the sum of squares, as the float argument
//              of the square root. `squaresSlot`.
//
// The fourth slot of each of the two four-wide places is set to one and never
// read: 0x00767990 reads only +0, +4, +8 of the point and +0, +4, +8, +0x10,
// +0x14, +0x18 of the pair. It is written all the same, because it is written.
float ClosingMomentWithinAllowances(const void* place, const void* step,
                                    float firstAllowance, const void* target,
                                    const void* targetStep,
                                    float secondAllowance) {
    // 0x0041a230 is still the game's own: the moment before the miss is
    // checked. Four arguments, cdecl, and the answer is what `fdivr` left on
    // the register stack -- eighty bits, not a float.
    const long double wide =
        ::nfs::CodeAt<long double(const void*, const void*, const void*,
                               const void*)>(0x0041a230u)(place, step, target,
                                                          targetStep);
    volatile float momentSlot = static_cast<float>(wide);
    const float moment = momentSlot;

    if (wide <= Constant(NFS_AT_INT(sharedFloatZero))) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }

    const long double along = Wide(At<float>(step, 0x00)) -
                              At<float>(targetStep, 0x00);
    const long double across = Wide(At<float>(step, 0x04)) -
                               At<float>(targetStep, 0x04);
    volatile float acrossSlot = static_cast<float>(
        Wide(At<float>(step, 0x08)) - At<float>(targetStep, 0x08));
    const float through = acrossSlot;

    // The pair the closest-point call wants: the place itself, then the place
    // carried forward by the relative step over the moment.
    float pair[8];
    pair[0] = At<float>(place, 0x00);
    pair[1] = At<float>(place, 0x04);
    pair[2] = At<float>(place, 0x08);
    pair[3] = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));

    volatile float carriedSlot =
        static_cast<float>(along * moment + At<float>(place, 0x00));
    pair[4] = carriedSlot;
    carriedSlot = static_cast<float>(across * moment + At<float>(place, 0x04));
    pair[5] = carriedSlot;
    carriedSlot =
        static_cast<float>(Wide(through) * moment + At<float>(place, 0x08));
    pair[6] = carriedSlot;

    float point[4];
    point[0] = At<float>(target, 0x00);
    point[1] = At<float>(target, 0x04);
    point[2] = At<float>(target, 0x08);
    point[3] = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));

    // Both of these are ours already, so the call is written `CodeAt`: the
    // original reached the address, and so do we.
    float nearest[4];
    ::nfs::CodeAt<void(const float*, const float*, float*)>(0x00767990u)(point, pair,
                                                                  nearest);

    const long double missAlong = Wide(point[0]) - nearest[0];
    const long double missAcross = Wide(point[1]) - nearest[1];
    const long double missThrough = Wide(point[2]) - nearest[2];
    volatile float squaresSlot = static_cast<float>(
        (missThrough * missThrough + missAcross * missAcross) +
        missAlong * missAlong);
    const float squares = squaresSlot;

    // `fld [esp+4]; fsqrt; ret` -- the answer of the original is what the
    // instruction left, eighty bits wide, and the comparison below is against
    // that width, so the call is declared `long double`.
    //
    // The shared declaration keeps the FSQRT answer wide; only the caller
    // decides where it is rounded. The comparison below consumes it wide.
    const long double reach =
        ::nfs::Named<long double(float)>(&::nfs::math::SquareRootRaw)(squares);

    if (Wide(firstAllowance) + secondAllowance < reach) {
        return Constant(NFS_AT_INT(sharedFloatZero));
    }
    return moment;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0041a480, nfs::math::ClosingMomentWithinAllowances);
NFS_DIAGNOSTIC_CODE(0x0041a480, nfs::math::ClosingMomentWithinAllowances);
