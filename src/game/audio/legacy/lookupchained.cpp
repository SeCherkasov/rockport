#include "core/field.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/road_network_header_state.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// LookupChained, zWorld2.obj.

namespace nfs::sweep04 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const unsigned char*>(self) + offset);
}

// Repeated identically at both branches of 0x00766130: true exactly when
// `value` already equals `min(limit - 1, max(value, 0))`, which is the
// mechanical condition the original tests with a signed clamp-then-compare
// before trusting an index into the following table. `cmp edx,esi; jl +2;
// mov edx,esi` keeps edx only while it is the smaller: the assignment is on
// the fall-through, so the pair is a minimum and not a maximum.
inline bool ClampMatches(int value, int limit) {
    int const nonneg = value > 0 ? value : 0;
    int bound = limit - 1;
    if (bound > nonneg) {
        bound = nonneg;
    }
    return value == bound;
}

}  // namespace

// 0x00766130. Chained table lookup: self[0x8e] clamped against the 16-bit
// limit at 0x009B3874 indexes a 0x16-byte-stride table at 0x009B38C0 to get
// a second (signed) index, clamped against the limit at 0x009B3880, which
// indexes an 8-byte-stride table at 0x009B38C8 for the final word.
unsigned NFS_THISCALL LookupChained_766130(void* self) {
    int const idx1 = static_cast<int>(At<unsigned short>(self, 0x8eu));
    int const limit1 = static_cast<int>(::nfs::world::PublishedSegmentCountLow());
    if (!ClampMatches(idx1, limit1)) {
        return 0u;
    }
    unsigned char* const table1 = reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments);
    int const idx2 = *reinterpret_cast<short*>(table1 + idx1 * 0x16 + 0x6);
    int const limit2 = static_cast<int>(::nfs::world::PublishedRoadCountLow());
    if (!ClampMatches(idx2, limit2)) {
        return 0u;
    }
    unsigned char* const table2 = reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().roads);
    return *reinterpret_cast<unsigned short*>(table2 + idx2 * 8 + 0x6);
}

}  // namespace nfs::sweep04

NFS_BIND_CODE(0x00766130, nfs::sweep04::LookupChained_766130);
NFS_DIAGNOSTIC_CODE(0x00766130, nfs::sweep04::LookupChained_766130);
