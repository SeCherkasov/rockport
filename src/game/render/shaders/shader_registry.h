#pragma once

#include "game/render/shaders/shader_texture_state.h"

namespace nfs::render {
struct ShaderBase;

// Owns the renderer's shader table and its shared effect pool.
class ShaderRegistry final {
public:
    using Slot = ShaderBase*;
    static constexpr unsigned SlotCount = RenderShaderTextureState::ShaderCount;

    // Expose the cell to render passes that must reload after a callback.
    static Slot* Cell(unsigned index) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return &shader_texture_state::storage.shaders[index];
#else
        return reinterpret_cast<Slot*>(0x0093de78u + index * 4u);
#endif
    }
    static ShaderBase* Read(unsigned index) { return *Cell(index); }
    static ShaderBase* ReadVolatile(unsigned index) { return VolatileCell(index); }

    static void Initialize();
    static void Destroy();
    static void NotifyLostDevice();
    static void ReleaseEffects();
    static void ResetEffects();

private:
    static Slot volatile& VolatileCell(unsigned index) {
        typedef Slot AliasedSlot __attribute__((may_alias));
        return *reinterpret_cast<AliasedSlot volatile*>(Cell(index));
    }
    struct Construction;
    static ShaderBase* CreateShader(unsigned index);
    static void ConstructShader(void* payload);
    static void ReleaseUnbuiltShader(void* payload);
    static void ReleaseInitialEffects();
    static void ReleasePool();
};

}  // namespace nfs::render
