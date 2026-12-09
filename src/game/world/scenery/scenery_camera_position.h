#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::world {

struct SceneryCameraPosition {
    float x;
    float y;
    float z;
    std::uint8_t unk_0C[4];
};
static_assert(sizeof(SceneryCameraPosition) == 16);
static_assert(offsetof(SceneryCameraPosition, y) == 4);
static_assert(offsetof(SceneryCameraPosition, z) == 8);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SceneryCameraPosition sceneryCameraPosition __asm__("sceneryCameraPosition");
#endif

inline SceneryCameraPosition& PublishedSceneryCameraPosition() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<SceneryCameraPosition*>(0x009a3b40u);
#else
    return sceneryCameraPosition;
#endif
}

}  // namespace nfs::world
