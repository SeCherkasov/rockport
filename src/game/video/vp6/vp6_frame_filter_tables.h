#pragma once

#include <cstddef>

namespace nfs::video {

// The legacy frame postfilter uses the copy supplied at decoder startup.
// The scalar and MMX edge filters use the independent, quality-selected table.
struct Vp6FrameFilterTables {
    static constexpr unsigned QuantiserCount = 64;

    int legacyPostFilterStrengths[QuantiserCount];
    const int* selectedEdgeLimits;
};
static_assert(sizeof(int) == 4);
static_assert(offsetof(Vp6FrameFilterTables, selectedEdgeLimits) == 0x100);
static_assert(sizeof(Vp6FrameFilterTables) == 0x104);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
alignas(32) extern Vp6FrameFilterTables vp6FrameFilterTables;
}
#endif

inline Vp6FrameFilterTables& FrameFilterTables() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::vp6FrameFilterTables;
#else
    return *reinterpret_cast<Vp6FrameFilterTables*>(0x009c66e0u);
#endif
}

}  // namespace nfs::video
