#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void MedianOfNineBy_67b060(void* first, void* middle, void* last, void* compare);
}  // namespace nfs::stl



// _Unguarded_partition out of MSVC 7.1's <algorithm> once more, over elements
// of twenty-four bytes and with the comparison passed in.
//
// stl/partition.cpp holds the twelve instantiations over four- and eight-byte
// elements and carries the shape of the algorithm in its comment; this is the
// same three-way partition and nothing else, so only what differs is written
// out here. Three things differ, and all three follow from the element being
// too wide to travel in a register:
//
//   * the element count is a division rather than a shift -- the three
//     `imul 0x2AAAAAAB; sar edx,2` sequences at 0x0067DE83 and below turn a
//     byte distance into a count of twenty-four-byte records, the same
//     divisor stl/sortpred681020.cpp reads off its own three;
//   * the predicate takes the two elements by address (`push esi; push eax`
//     around every one of the eight `call ebp` / `call [esp+0xd4]` sites),
//     not by value;
//   * every swap is six words through a temporary on the frame, which is how
//     the original spells `std::iter_swap` on a record this size.
//
// The pivot chooser it reaches, 0x0067B060, is ours already -- it is the
// ninther in stl/medianofnineby.cpp -- so the call is `CodeAt`.
//
// The only caller is the introsort loop at 0x00681020 in
// stl/sortpred681020.cpp, which already spells this signature out: the pair of
// ends comes back through a hidden first argument, cdecl, bare `ret`.

namespace nfs::stl {
namespace {

// What the partition hands back: the two ends of the run equal to the pivot.
// The original writes the first word and then the second (0x0067E3D3 and
// 0x0067E3D7) and leaves the pointer itself in eax for the caller.
struct WidePivot {
    unsigned char* first;   // +0x00
    unsigned char* second;  // +0x04
};

// The comparator: two records by address, the answer in al, the caller cleans
// the stack.
using WideLessFn = unsigned char(const void*, const void*);

// 0x0067B060, the ninther over the same records, with the order given by the
// same callback.
using WideMedianFn = void(void* first, void* mid, void* last, void* compare);

constexpr unsigned kElement = 24;

// std::iter_swap on a twenty-four byte record: the original reads all six
// words of one side into its frame before it writes either side, so the two
// may not be written a word at a time straight across.
void Swap24(unsigned char* lhs, unsigned char* rhs) {
    unsigned* const left = reinterpret_cast<unsigned*>(lhs);
    unsigned* const right = reinterpret_cast<unsigned*>(rhs);
    unsigned held[6];
    held[0] = left[0];
    held[1] = left[1];
    held[2] = left[2];
    held[3] = left[3];
    held[4] = left[4];
    held[5] = left[5];
    left[0] = right[0];
    left[1] = right[1];
    left[2] = right[2];
    left[3] = right[3];
    left[4] = right[4];
    left[5] = right[5];
    right[0] = held[0];
    right[1] = held[1];
    right[2] = held[2];
    right[3] = held[3];
    right[4] = held[4];
    right[5] = held[5];
}

}  // namespace

// 0x0067DE60, 1410 bytes. cdecl of four, bare `ret`; the answer is written
// through the first argument.
void UnguardedPartition24_67de60(WidePivot* result, unsigned char* first,
                                 unsigned char* last, void* pred) {
    WideLessFn* const less = reinterpret_cast<WideLessFn*>(pred);

    const int count =
        static_cast<int>(last - first) / static_cast<int>(kElement);
    unsigned char* const mid =
        first + static_cast<unsigned>(count / 2) * kElement;
    ::nfs::Named<WideMedianFn>(&::nfs::stl::MedianOfNineBy_67b060)(first, mid, last - kElement, pred);

    unsigned char* pfirst = mid;
    unsigned char* plast = mid + kElement;
    while (first < pfirst && less(pfirst - kElement, pfirst) == 0 &&
           less(pfirst, pfirst - kElement) == 0) {
        pfirst -= kElement;
    }
    while (plast < last && less(plast, pfirst) == 0 &&
           less(pfirst, plast) == 0) {
        plast += kElement;
    }

    unsigned char* gfirst = plast;
    unsigned char* glast = pfirst;
    for (;;) {
        for (; gfirst < last; gfirst += kElement) {
            if (less(pfirst, gfirst) != 0) {
                continue;
            }
            if (less(gfirst, pfirst) != 0) {
                break;
            }
            Swap24(plast, gfirst);
            plast += kElement;
        }
        for (; first < glast; glast -= kElement) {
            if (less(glast - kElement, pfirst) != 0) {
                continue;
            }
            if (less(pfirst, glast - kElement) != 0) {
                break;
            }
            pfirst -= kElement;
            Swap24(pfirst, glast - kElement);
        }
        if (glast == first && gfirst == last) {
            result->first = pfirst;
            result->second = plast;
            return;
        }
        if (glast == first) {
            if (plast != gfirst) {
                Swap24(pfirst, plast);
            }
            plast += kElement;
            Swap24(pfirst, gfirst);
            pfirst += kElement;
            gfirst += kElement;
        } else if (gfirst == last) {
            glast -= kElement;
            pfirst -= kElement;
            if (glast != pfirst) {
                Swap24(glast, pfirst);
            }
            plast -= kElement;
            Swap24(pfirst, plast);
        } else {
            glast -= kElement;
            Swap24(gfirst, glast);
            gfirst += kElement;
        }
    }
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0067de60, nfs::stl::UnguardedPartition24_67de60);
NFS_DIAGNOSTIC_CODE(0x0067de60, nfs::stl::UnguardedPartition24_67de60);
