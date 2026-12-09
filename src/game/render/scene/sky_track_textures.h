#pragma once

namespace nfs::render {

inline constexpr unsigned skyTrackTextureCount = 3;

struct SkyTrackTextureSlots {
    void* textures[skyTrackTextureCount];
};
static_assert(sizeof(SkyTrackTextureSlots) == 0x0c);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SkyTrackTextureSlots skyTrackTextureSlots __asm__("skyTrackTextureSlots");
#endif

}  // namespace nfs::render
