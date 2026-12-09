#pragma once

#include <cstdint>

namespace nfs::math {

struct GameRandomStateStorage {
    unsigned randomSeed;
    std::uint32_t unk_04;
};
static_assert(sizeof(GameRandomStateStorage) == 8);
static_assert(alignof(GameRandomStateStorage) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern GameRandomStateStorage gameRandomState __asm__("gameRandomState");
#endif

[[gnu::always_inline]] inline unsigned& RandomSeed() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return gameRandomState.randomSeed;
#else
    return *reinterpret_cast<unsigned*>(0x008ec4e0u);
#endif
}

}  // namespace nfs::math
