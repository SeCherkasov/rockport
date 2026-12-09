#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::race {

struct WorldIconAsset {
    std::uint32_t unk_00;
    std::uint32_t modelKey;
    std::uint32_t emitterKey;
};
static_assert(sizeof(WorldIconAsset) == 0x0c);
static_assert(offsetof(WorldIconAsset, modelKey) == 0x04);
static_assert(offsetof(WorldIconAsset, emitterKey) == 0x08);

struct WorldIconAssets {
    const unsigned* volatile bountyDivisor;
    std::uint32_t unk_04;
    WorldIconAsset icons[17];
    std::uint32_t unk_D4[3];
};
static_assert(sizeof(WorldIconAssets) == 0xe0);
static_assert(offsetof(WorldIconAssets, bountyDivisor) == 0x00);
static_assert(offsetof(WorldIconAssets, icons) == 0x08);
static_assert(offsetof(WorldIconAssets, unk_D4) == 0xd4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern WorldIconAssets worldIconAssets __asm__("worldIconAssets");
#endif

inline WorldIconAssets& IconAssets() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return worldIconAssets;
#else
    return *reinterpret_cast<WorldIconAssets*>(0x008f5a50u);
#endif
}

}  // namespace nfs::race
