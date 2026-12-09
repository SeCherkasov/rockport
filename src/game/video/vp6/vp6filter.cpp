#include "core/hook.h"
#include "core/original.h"
#include "game/video/vp6/vp6_filter_coefficient_catalog.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
void Filter_7fd78e(const unsigned char* source, unsigned short* destination, unsigned pitch, unsigned step, unsigned rows, unsigned columns, const int* taps);
void Filter_7fd952(const unsigned char* source, unsigned short* destination, unsigned pitch, const int* vertical, const int* horizontal);
void Filter_7fd98f(const unsigned char* source, unsigned short* destination, unsigned pitch, unsigned step, unsigned rows, unsigned columns, const int* taps);
}  // namespace nfs::video



// 0x007FDAE8 -- the entry that picks one of the four-tap filters in
// video/vp6.cpp by the distance between two positions in the same frame.
//
// The two positions come in as pointers; what the body wants from them is the
// smaller of the two and the gap. A gap of one means they sit side by side in
// a row, a gap of one pitch means one above the other, and a gap of one pitch
// either side of that means diagonal -- and those four are the only gaps that
// do anything at all. Anything else returns having done nothing, which is what
// the original does too.
//
// The last argument chooses between two tables of filter taps, and the choice
// is visible in their stride: 0x0090A2F8 steps sixteen bytes, which is four
// taps, and 0x0090A378 steps eight, which is two. The four-tap table goes with
// 0x007FD78E and 0x007FD952, the two-tap one with 0x007FD98F and 0x007FDAB0 --
// exactly the split video/vp6.cpp already describes for those bodies.
//
// Which of the two tap indices is the horizontal one is not guessed here: the
// side-by-side case uses the first, the one-above-the-other case uses the
// second, and the diagonal cases hand both over in that order. The first lands
// on the pass 0x007FD952 runs with a step of one, which is the pass along a
// row.
//
// The diagonal cases differ by one byte and by nothing else. Where the gap is
// a pitch less one, the two positions run down-and-left, so the corner that
// encloses them is one byte before the smaller; where it is a pitch more, they
// run down-and-right and the smaller is the corner already.

namespace nfs::video {
namespace {

// 0x007FD78E and 0x007FD98F -- both take the same seven.
using LineFilterFn = void(const unsigned char*, unsigned short*, unsigned,
                          unsigned, unsigned, unsigned, const int*);

// 0x007FD952 and 0x007FDAB0 -- both passes over one block, two sets of taps.
using BlockFilterFn = void(const unsigned char*, unsigned short*, unsigned,
                           const int*, const int*);

const int* FourTaps(unsigned index) {
    return FilterCoefficientCatalog().FourTapPhases() + index * 4u;
}

const int* TwoTaps(unsigned index) {
    return FilterCoefficientCatalog().TwoTapPhases() + index * 2u;
}

}  // namespace

// 0x007FDAE8. cdecl, seven stack arguments, bare `ret`.
void FilterBetween_7fdae8(const unsigned char* first,
                          const unsigned char* second,
                          unsigned short* destination, unsigned pitch,
                          unsigned firstTaps, unsigned secondTaps,
                          int fourTap) {
    const unsigned char* base = first;
    int gap = static_cast<int>(second - first);
    if (gap < 0) {
        base = second;
        gap = static_cast<int>(first - second);
    }

    const int span = static_cast<int>(pitch);

    if (gap == 1) {
        if (fourTap != 0) {
            ::nfs::Named<LineFilterFn>(&::nfs::video::Filter_7fd78e)(
                base, destination, pitch, 1u, 8u, 8u, FourTaps(firstTaps));
        } else {
            ::nfs::Named<LineFilterFn>(&::nfs::video::Filter_7fd98f)(
                base, destination, pitch, 1u, 8u, 8u, TwoTaps(firstTaps));
        }
        return;
    }

    if (gap == span) {
        if (fourTap != 0) {
            ::nfs::Named<LineFilterFn>(&::nfs::video::Filter_7fd78e)(
                base, destination, pitch, pitch, 8u, 8u,
                FourTaps(secondTaps));
        } else {
            ::nfs::Named<LineFilterFn>(&::nfs::video::Filter_7fd98f)(
                base, destination, pitch, pitch, 8u, 8u,
                TwoTaps(secondTaps));
        }
        return;
    }

    if (gap == span - 1) {
        if (fourTap != 0) {
            ::nfs::Named<BlockFilterFn>(&::nfs::video::Filter_7fd952)(
                base - 1, destination, pitch, FourTaps(firstTaps),
                FourTaps(secondTaps));
        } else {
            ::nfs::CodeAt<BlockFilterFn>(0x007fdab0u)(
                base - 1, destination, pitch, TwoTaps(firstTaps),
                TwoTaps(secondTaps));
        }
        return;
    }

    if (gap == span + 1) {
        if (fourTap != 0) {
            ::nfs::Named<BlockFilterFn>(&::nfs::video::Filter_7fd952)(
                base, destination, pitch, FourTaps(firstTaps),
                FourTaps(secondTaps));
        } else {
            ::nfs::CodeAt<BlockFilterFn>(0x007fdab0u)(
                base, destination, pitch, TwoTaps(firstTaps),
                TwoTaps(secondTaps));
        }
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fdae8, nfs::video::FilterBetween_7fdae8);
NFS_DIAGNOSTIC_CODE(0x007fdae8, nfs::video::FilterBetween_7fdae8);
