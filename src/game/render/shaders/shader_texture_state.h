#pragma once

#include <cstddef>

namespace nfs::render {

struct ShaderBase;

struct RenderShaderTextureState {
    static constexpr unsigned ShaderCount = 31;

    // Legacy -1 selectors read the first cell of the corresponding array.
    void* surfacesWithPredecessor[3];
    unsigned colourWords[4];
    ShaderBase* shaders[ShaderCount];
    void* texturesWithPredecessor[3];
};
static_assert(sizeof(void*) == 4);
static_assert(offsetof(RenderShaderTextureState, surfacesWithPredecessor[1]) == 0x04);
static_assert(offsetof(RenderShaderTextureState, colourWords) == 0x0c);
static_assert(offsetof(RenderShaderTextureState, shaders) == 0x1c);
static_assert(offsetof(RenderShaderTextureState, shaders[9]) == 0x40);
static_assert(offsetof(RenderShaderTextureState, texturesWithPredecessor) == 0x98);
static_assert(offsetof(RenderShaderTextureState, texturesWithPredecessor[1]) == 0x9c);
static_assert(sizeof(RenderShaderTextureState) == 0xa4);

namespace shader_texture_state {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern RenderShaderTextureState storage __asm__("render_shader_texture_state");
#endif

inline RenderShaderTextureState& Get() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return storage;
#else
    return *reinterpret_cast<RenderShaderTextureState*>(0x0093de5cu);
#endif
}

inline unsigned SurfaceAddress(unsigned index = 0) {
    return reinterpret_cast<unsigned>(&Get().surfacesWithPredecessor[1]) + index * 4u;
}

inline unsigned TextureAddress(unsigned index = 0) {
    return reinterpret_cast<unsigned>(&Get().texturesWithPredecessor[1]) + index * 4u;
}

inline void* Surface(unsigned index) {
    return *reinterpret_cast<void* const*>(SurfaceAddress(index));
}

inline void* Texture(unsigned index) {
    return *reinterpret_cast<void* const*>(TextureAddress(index));
}

inline unsigned ColourWordAddress(unsigned index) {
    return reinterpret_cast<unsigned>(&Get().colourWords[index]);
}

}  // namespace shader_texture_state
}  // namespace nfs::render
