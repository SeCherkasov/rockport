#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// The twenty-eighth slice of the band.
//
// Whether two segments in the ground plane meet, each given as a start and a
// step. The usual two parameters are worked out once and then tested against
// nought and against the denominator, and which way round those tests go
// depends on the sign of the denominator, so the two signs are written out
// separately rather than dividing.
//
// The denominator is compared against nought while it is still on the stack, at
// full width, and everywhere afterwards through the float it was stored as --
// its own second sign test included. Those two are not always the same number,
// and the original tests them as it finds them.
//
// A denominator of exactly nought — or a comparison that answers neither way —
// means the two are parallel, and then the question becomes whether the two
// spans overlap along one axis. Which axis is chosen by whether the first
// segment's step across is exactly nought: if it is, the spans are compared
// along the lead, otherwise across. Nothing checks that the two are on the same
// line, so two parallel segments far apart but overlapping in that one axis are
// answered yes.

namespace nfs::math {
namespace {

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

}  // namespace

// Whether the segment from the first place along the first step meets the
// segment from the second place along the second step.
bool SegmentsCross(float leadFirst, float acrossFirst, float stepLeadFirst,
                   float stepAcrossFirst, float leadSecond, float acrossSecond,
                   float stepLeadSecond, float stepAcrossSecond) {
    const long double acrossGap = acrossFirst - Wide(acrossSecond);
    const long double leadGap = leadFirst - Wide(leadSecond);

    // Both parameters go out narrow and are read back narrow: `fstp [esp+0x4]`
    // at 0x005C58D1 and `fstp [esp+0x8]` at 0x005C58E3.
    const float firstParameter =
        Narrow(acrossGap * stepLeadSecond - leadGap * stepAcrossSecond);
    const float secondParameter =
        Narrow(acrossGap * stepLeadFirst - leadGap * stepAcrossFirst);

    // The denominator is the one value the original keeps both ways: `fst`
    // (not `fstp`) at 0x005C58F9 narrows it into the frame and leaves the wide
    // copy in st(0). The wide copy answers exactly one question -- the test
    // against nought at 0x005C58FC -- and every test after that reads the
    // narrow one back, the sign test at 0x005C5951 included.
    const long double denominatorWide =
        stepLeadFirst * Wide(stepAcrossSecond) -
        stepAcrossFirst * Wide(stepLeadSecond);
    const float denominator = Narrow(denominatorWide);

    if (denominatorWide > Constant(NFS_AT_INT(sharedFloatZero))) {
        if (!(firstParameter >= Constant(NFS_AT_INT(sharedFloatZero)))) { return false; }
        if (!(firstParameter <= denominator)) { return false; }
        if (!(secondParameter >= Constant(NFS_AT_INT(sharedFloatZero)))) { return false; }
        return secondParameter <= denominator;
    }

    if (denominator < Constant(NFS_AT_INT(sharedFloatZero))) {
        if (!(firstParameter <= Constant(NFS_AT_INT(sharedFloatZero)))) { return false; }
        if (!(firstParameter >= denominator)) { return false; }
        if (!(secondParameter <= Constant(NFS_AT_INT(sharedFloatZero)))) { return false; }
        return secondParameter >= denominator;
    }

    if (stepAcrossFirst == Constant(NFS_AT_INT(sharedFloatZero))) {
        const long double firstEnd = leadFirst + Wide(stepLeadFirst);
        const long double secondEnd = leadSecond + Wide(stepLeadSecond);

        if (leadSecond >= leadFirst) {
            if (firstEnd >= leadSecond) { return true; }
        }
        if (!(secondEnd >= leadFirst)) { return false; }
        return secondEnd <= firstEnd;
    }

    const long double firstEnd = acrossFirst + Wide(stepAcrossFirst);
    const long double secondEnd = acrossSecond + Wide(stepAcrossSecond);

    if (acrossSecond >= acrossFirst) {
        if (firstEnd >= acrossSecond) { return true; }
    }
    if (!(secondEnd >= acrossFirst)) { return false; }
    return secondEnd <= firstEnd;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x005c58b0, nfs::math::SegmentsCross);
NFS_DIAGNOSTIC_CODE(0x005c58b0, nfs::math::SegmentsCross);
