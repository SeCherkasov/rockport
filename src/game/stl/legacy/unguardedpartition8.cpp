#include "game/containers/key_partition.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::stl {
void* NintherPairs_456880(void* first, void* mid, void* last);;
using NintherPairs_456880Fn = void*(void* first, void* mid, void* last);;
}  // namespace nfs::stl

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// UnguardedPartition8, zAttribSys.obj.

namespace nfs::stl {
// ------------------------------------------------------- the partition
//
// What the partition hands back: the two ends of the run of elements equal to
// the pivot. MSVC returns it through a hidden first argument and writes the
// second word before the first.
//
// These two stand outside the unnamed namespace above on purpose. A type with
// internal linkage in the signature gives the function itself internal
// linkage, and a replacement whose symbol is not in the module is one every
// mechanical check skips without saying so: `make abi` reports it missing and
// `make regs` counts it as passed over. The hook still installs -- it is taken
// by address -- which is what makes the silence expensive.
struct PartitionResult {
    unsigned char* first;   // +0x00
    unsigned char* second;  // +0x04
};

struct Wide {
    unsigned key;    // +0x00
    unsigned value;  // +0x04
};

namespace {

using MedianFn = void* (Wide* first, Wide* mid, Wide* last);

inline void SwapWide(Wide* lhs, Wide* rhs) {
    const Wide held = *lhs;
    *lhs = *rhs;
    *rhs = held;
}

}  // namespace

// 0x00457090. _Unguarded_partition out of MSVC 7.1's <algorithm>, over
// eight-byte pairs keyed on the first word and compared unsigned.
//
// stl/partition.cpp holds ten instantiations of exactly this and the whole
// shape of the algorithm is written out there; this is an eleventh, the one
// stl/sort.cpp already reaches by address from S_458690. It stands here rather
// than beside its ten siblings only because this partition of the work does
// not own that file: it is the same body, and if the two ever have to be told
// apart, this is the copy to delete.
//
// Two things about it are worth repeating on the spot. Every comparison
// appears twice off one pair of operands -- `ja` and then `jb` -- because the
// partition is three-way: less, greater and equal are three answers, and the
// STL spells them with two calls of one predicate. And the second word of each
// pair travels with the first through every swap and is never looked at.
//
// The _Median it calls is 0x00456880, which is ours already; it is still
// reached by address, because the original reached the address and a plugin
// that has taken that address over is the one that must answer.
__attribute__((always_inline)) static inline void UnguardedPartition8_457090(PartitionResult* result, Wide* first,
                                Wide* last) {
    Wide* const mid = first + (last - first) / 2;
    ::nfs::Named<::nfs::stl::NintherPairs_456880Fn>(&::nfs::stl::NintherPairs_456880)(first, mid, last - 1);

    Wide* pfirst = mid;
    Wide* plast = mid + 1;
    while (first < pfirst && (pfirst - 1)->key == pfirst->key) {
        --pfirst;
    }
    while (plast < last && plast->key == pfirst->key) {
        ++plast;
    }

    Wide* gfirst = plast;
    Wide* glast = pfirst;
    for (;;) {
        for (; gfirst < last; ++gfirst) {
            if (pfirst->key < gfirst->key) {
                continue;
            }
            if (gfirst->key < pfirst->key) {
                break;
            }
            SwapWide(plast, gfirst);
            ++plast;
        }
        for (; first < glast; --glast) {
            if ((glast - 1)->key < pfirst->key) {
                continue;
            }
            if (pfirst->key < (glast - 1)->key) {
                break;
            }
            --pfirst;
            SwapWide(pfirst, glast - 1);
        }
        if (glast == first && gfirst == last) {
            reinterpret_cast<containers::PartitionRun*>(result)->last =
                reinterpret_cast<std::uintptr_t>(plast);
            reinterpret_cast<containers::PartitionRun*>(result)->first =
                reinterpret_cast<std::uintptr_t>(pfirst);
            return;
        }
        if (glast == first) {
            if (plast != gfirst) {
                SwapWide(pfirst, plast);
            }
            ++plast;
            SwapWide(pfirst, gfirst);
            ++pfirst;
            ++gfirst;
        } else if (gfirst == last) {
            --glast;
            --pfirst;
            if (glast != pfirst) {
                SwapWide(glast, pfirst);
            }
            --plast;
            SwapWide(pfirst, plast);
        } else {
            --glast;
            SwapWide(gfirst, glast);
            ++gfirst;
        }
    }
}

}  // namespace nfs::stl

namespace nfs::containers {
PartitionRun* KeyPartition::TypeHandlers(PartitionRun* result, unsigned char* first,
                                        unsigned char* last) {
    stl::UnguardedPartition8_457090(reinterpret_cast<stl::PartitionResult*>(result),
        reinterpret_cast<stl::Wide*>(first), reinterpret_cast<stl::Wide*>(last));
    return result;
}
}  // namespace nfs::containers


NFS_BIND_CODE(0x00457090, nfs::containers::KeyPartition::TypeHandlers);
NFS_DIAGNOSTIC_CODE(0x00457090, nfs::containers::KeyPartition::TypeHandlers);
