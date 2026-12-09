#pragma once

namespace nfs::str::bytes {

using CarriageReturnLineFeed = char[8];
extern const CarriageReturnLineFeed carriageReturnLineFeed
    __asm__("carriageReturnLineFeed");

inline const char* CRLF() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const char*>(0x008AF2D8u);
#else
    return carriageReturnLineFeed;
#endif
}

}  // namespace nfs::str::bytes
