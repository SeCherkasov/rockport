#pragma once

namespace nfs::video {

struct alignas(16) Vp6MmxEdgeLimits {
    using Row = unsigned short[4];
    static constexpr unsigned QuantiserCount = 64;

    Row byQuantiser[QuantiserCount];
};
static_assert(sizeof(Vp6MmxEdgeLimits::Row) == 8);
static_assert(sizeof(Vp6MmxEdgeLimits) == 0x200);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern Vp6MmxEdgeLimits vp6MmxEdgeLimits;
}
#endif

inline Vp6MmxEdgeLimits& MmxEdgeLimits() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::vp6MmxEdgeLimits;
#else
    return *reinterpret_cast<Vp6MmxEdgeLimits*>(0x009c64e0u);
#endif
}

}  // namespace nfs::video
