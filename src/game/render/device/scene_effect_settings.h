#pragma once

namespace nfs::render {

struct ParticleEmissionSettings {
    unsigned char enabled;
    unsigned char reserved[3];
    unsigned unk_04;
};
static_assert(sizeof(ParticleEmissionSettings) == 8);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern ParticleEmissionSettings particleEmissionSettings __asm__("particleEmissionSettings");
extern float sceneBlendOverride __asm__("sceneBlendOverride");
#endif

inline unsigned char& ParticleEmissionEnabled() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return particleEmissionSettings.enabled;
#else
    return reinterpret_cast<ParticleEmissionSettings*>(0x008f86ecu)->enabled;
#endif
}

inline float& SceneBlendOverride() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return sceneBlendOverride;
#else
    return *reinterpret_cast<float*>(0x008fae40u);
#endif
}

}  // namespace nfs::render
