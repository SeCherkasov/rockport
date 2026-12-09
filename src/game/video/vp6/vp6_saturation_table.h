#pragma once

namespace nfs::video {

// Scalar filters use signed indices around the zero entry.
struct Vp6SaturationTable {
    static constexpr int FirstIndex = -256;
    static constexpr int EndIndex = 512;

    unsigned char entries[EndIndex - FirstIndex];
};
static_assert(sizeof(Vp6SaturationTable) == 0x300);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
alignas(4) extern Vp6SaturationTable vp6SaturationTable;
}
#endif

inline unsigned char* Vp6SaturationCenter() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::vp6SaturationTable.entries - Vp6SaturationTable::FirstIndex;
#else
    return reinterpret_cast<unsigned char*>(0x009c6c00u);
#endif
}

}  // namespace nfs::video
