#pragma once

namespace nfs::video {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern const unsigned short* madBitstreamCursor;
}
#endif

// The next 16-bit word to refill the MAD shift register.
inline const unsigned short*& MadBitstreamCursor() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::madBitstreamCursor;
#else
    return *reinterpret_cast<const unsigned short**>(0x009c1840u);
#endif
}

}  // namespace nfs::video
