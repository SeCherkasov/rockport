#pragma once

namespace nfs::video {

struct Vp6ScanOrderCatalog {
    static constexpr unsigned BlockSize = 64;
    unsigned words[3 * BlockSize];

    const unsigned* ZigZag() const { return words; }
    const unsigned* Forward() const { return words + BlockSize; }
};
static_assert(sizeof(Vp6ScanOrderCatalog) == 0x300);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern const Vp6ScanOrderCatalog vp6ScanOrderCatalog;
}
#endif

inline const Vp6ScanOrderCatalog& ScanOrderCatalog() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::vp6ScanOrderCatalog;
#else
    return *reinterpret_cast<const Vp6ScanOrderCatalog*>(0x008c44b8u);
#endif
}

}  // namespace nfs::video
