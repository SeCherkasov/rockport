#pragma once

namespace nfs::frontend {

// The latch is compared by identity. Its clients use an erased target
// pointer; the latch/release entries only touch its flags byte at +2.
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern void* latchedWorldIcon __asm__("latchedWorldIcon");
#endif
static_assert(sizeof(void*) == 4);

[[gnu::always_inline]] inline void*& LatchedWorldIconSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return latchedWorldIcon;
#else
    return *reinterpret_cast<void**>(0x0091ca4cu);
#endif
}

}  // namespace nfs::frontend
