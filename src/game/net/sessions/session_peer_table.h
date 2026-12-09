#pragma once

#include <cstddef>

namespace nfs::net {

// Fixed peer records used by the session packet and reporting paths.
// Several consumers borrow the original byte layout rather than a full peer.
struct alignas(4) SessionPeerRecord {
    std::byte bytes[0x1c];
};
inline constexpr unsigned kSessionPeerCount = 3;
inline constexpr unsigned kSessionPeerStride = sizeof(SessionPeerRecord);
using SessionPeerTable = SessionPeerRecord[kSessionPeerCount];
inline constexpr unsigned kSessionPeerTableSize = sizeof(SessionPeerTable);
static_assert(kSessionPeerStride == 0x1c && kSessionPeerTableSize == 0x54);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SessionPeerTable activeSessionPeerTable;
#endif

__attribute__((always_inline)) inline unsigned SessionPeerTableAddress() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<unsigned>(activeSessionPeerTable);
#else
    return 0x009b4250u;
#endif
}

}  // namespace nfs::net
