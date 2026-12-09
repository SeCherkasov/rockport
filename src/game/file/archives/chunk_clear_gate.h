#pragma once

#include <cstdint>

namespace nfs::file {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern std::uint32_t chunkClearMask __asm__("chunkClearMask");
#endif

inline std::uint32_t& ChunkClearMask() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return chunkClearMask;
#else
    return (*reinterpret_cast<std::uint32_t*>(0x008F7DD4u));
#endif
}

// NIS changes only the low byte of the mask read by the archive loader.
inline volatile unsigned char& ChunkClearMaskLowByte() {
    return *reinterpret_cast<volatile unsigned char*>(&ChunkClearMask());
}

}  // namespace nfs::file
