#pragma once

#include <cstddef>

namespace nfs::render {

struct FrameArenaLimitStorage {
    unsigned end;
    unsigned reserved;
};
static_assert(sizeof(unsigned) == 4);
static_assert(sizeof(FrameArenaLimitStorage) == 8);
static_assert(offsetof(FrameArenaLimitStorage, end) == 0);
static_assert(offsetof(FrameArenaLimitStorage, reserved) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern unsigned frameArenaCursor __asm__("frameArenaCursor");
extern FrameArenaLimitStorage frameArenaLimit __asm__("frameArenaLimit");
extern unsigned frameArenaOverflowFlag __asm__("frameArenaOverflowFlag");
extern unsigned frameArenaOverflowBytes __asm__("frameArenaOverflowBytes");
#endif

// Inlined allocators keep their existing access width, qualifier and order.
inline unsigned FrameArenaCursorAddress() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<unsigned>(&frameArenaCursor);
#else
    return 0x00915f84u;
#endif
}

inline unsigned FrameArenaLimitAddress() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<unsigned>(&frameArenaLimit.end);
#else
    return 0x00915f88u;
#endif
}

inline unsigned FrameArenaOverflowFlagAddress() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<unsigned>(&frameArenaOverflowFlag);
#else
    return 0x00915f94u;
#endif
}

inline unsigned FrameArenaOverflowBytesAddress() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<unsigned>(&frameArenaOverflowBytes);
#else
    return 0x00915f98u;
#endif
}

}  // namespace nfs::render
