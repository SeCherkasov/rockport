#include "game/render/shaders/xbox360_parameters.h"
#include "platform/render/materials.h"
#include "game/render/passes/frontend_quad_renderer.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/passes/overlay_quad_renderer.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::render {

struct __attribute__((may_alias)) OverlayQuadRenderer::RenderArguments {
    unsigned char* volatile quad;
    void* volatile owner;
    volatile unsigned holder;
    volatile unsigned mode;
};

namespace {

template <class T>
volatile T& At(void* base, unsigned offset = 0) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) { return At<T>(reinterpret_cast<void*>(address)); }

using ShaderCallback = void NFS_THISCALL(void* shader);
void NotifyShader(void* shader, unsigned slot) {
    auto* callback = At<ShaderCallback*>(At<void*>(shader), slot);
    callback(shader);
}

}  // namespace

long OverlayQuadRenderer::Begin(void* shader, unsigned* passes) {
    Global<void*>(NFS_AT(bss_00982C80)) = shader;
    NotifyShader(shader, 4);
    void* const declaration = At<void*>(shader, 0x4c);
    void* const device = Global<void*>(NFS_AT(bss_00982BDC));
    ::nfs::platform::render::SetVertexDeclaration(device, declaration);
    return ::nfs::render::BeginMaterialWithXbox360Parameters(static_cast<::nfs::platform::render::Material*>(At<void*>(shader, 0x48)),static_cast<unsigned*>(passes), 0);
}

long OverlayQuadRenderer::End(void* shader) {
    NotifyShader(shader, 8);
    return ::nfs::platform::render::EndMaterial(static_cast<::nfs::platform::render::Material*>(At<void*>(shader, 0x48)));
}

void OverlayQuadRenderer::BindTexture() {
    void* const shader = Global<void*>(NFS_AT(bss_00982C80));
    void* const effect = At<void*>(shader, 0x48);
    void* const holder = Global<void*>(NFS_AT(bss_00982BC8));
    void* const texture = At<void*>(At<void*>(holder), 0x18);
    void* const handle = At<void*>(At<void*>(shader, 0x44), 0x4ac);
    ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(handle), texture);
}

long OverlayQuadRenderer::RenderBorrowed(RenderArguments& arguments) {
    static_assert(sizeof(RenderArguments) == 16);
    static_assert(offsetof(RenderArguments, holder) == 8);
    void* const previous = Global<void*>(NFS_AT(bss_00982C80));
    Global<unsigned>(NFS_AT(bss_00982BC8)) = arguments.holder;
    if (previous != nullptr) End(previous);
    // BeginMaterial writes into the caller's third physical argument cell.
    auto* const passes = const_cast<unsigned*>(&arguments.holder);
    Begin(ShaderRegistry::ReadVolatile(10), passes);
    BindTexture();
    const unsigned mode = arguments.mode;
    void* const owner = arguments.owner;
    At<unsigned char>(owner, 0x56) = 1;
    ::nfs::render::FrontendQuadRenderer::Render(arguments.quad, owner, mode);
    long result = End(ShaderRegistry::ReadVolatile(10));
    Global<void*>(NFS_AT(bss_00982C80)) = nullptr;
    if (previous != nullptr) result = Begin(previous, passes);
    Global<void*>(NFS_AT(bss_00982BC8)) = nullptr;
    return result;
}

long OverlayQuadRenderer::Render(unsigned char* quad, void* owner, void* textureHolder, unsigned mode) {
    RenderArguments arguments{quad, owner, reinterpret_cast<unsigned>(textureHolder), mode};
    return RenderBorrowed(arguments);
}

struct OverlayQuadRendererEntry {
    static __attribute__((noinline, used)) long Render(void* arguments) {
        return OverlayQuadRenderer::RenderBorrowed(
            *static_cast<OverlayQuadRenderer::RenderArguments*>(arguments));
    }
};

__attribute__((naked, noinline)) long DrawWithOverlay_6d1930(
        [[maybe_unused]] void* quad, [[maybe_unused]] void* owner,
        [[maybe_unused]] void* holder, [[maybe_unused]] int mode) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&OverlayQuadRendererEntry::Render));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006d1930, nfs::render::DrawWithOverlay_6d1930);
NFS_DIAGNOSTIC_CODE(0x006d1930, nfs::render::DrawWithOverlay_6d1930);
