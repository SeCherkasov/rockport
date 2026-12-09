#include "game/render/passes/frontend_quad_vertices.h"
#include "game/render/shaders/xbox360_parameters.h"
#include "platform/render/materials.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/render/scene/frame_matrices.h"
#include "game/render/scene/scene_view.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/shaders/alpha_state.h"
#include "game/render/passes/frontend_quad_renderer.h"
#include "game/render/passes/tinted_surface_renderer.h"
#include "platform/render.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/textures/white_texture_name.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::str {
unsigned Hash(const char* text);
}

namespace nfs::render {
void* NFS_THISCALL Reset_6c0a30(void* self);
void* NFS_STDCALL MatrixMultiply_7e7d5e(void* out, const void* first, const void* second);

struct __attribute__((may_alias)) TintedSurfaceRenderer::RenderArguments {
    void* volatile target;
    void* volatile texture;
    volatile unsigned colour;
    volatile unsigned char blend;
    unsigned char padding[3];
    volatile unsigned source;
    volatile unsigned destination;
    volatile unsigned char plain;
    unsigned char tail[3];
};

struct TintedSurfaceRenderer::Workspace {
    unsigned char unknown00[0xc];
    unsigned passes;
    float v;
    float u;
    unsigned green;
    unsigned blue;
    unsigned identity[16];
    unsigned char quad[0x94];
    unsigned char unknownf4[12];
    ::nfs::platform::render::ImageInfo description;
    unsigned descriptionPadding[5];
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

void* Device() { return Global<void*>(NFS_AT(bss_00982BDC)); }
void SetState(::nfs::platform::render::gpu::PipelineProperty state, unsigned value) {
    ::nfs::platform::render::SetPipelineProperty(Device(), state, value);
}

}  // namespace

void* TintedSurfaceRenderer::Begin(RenderArguments& arguments, Workspace& work) {
    void* const target = arguments.target;
    ::nfs::platform::render::GetSurfaceInfo(target, &work.description);
    ::nfs::platform::render::SetRenderTarget(Device(), 0, target);
    ::nfs::platform::render::SetDepthSurface(Device(), nullptr);
    const unsigned char plain = arguments.plain;
    void* shader = ShaderRegistry::ReadVolatile(7);
    if (plain == 0) shader = ShaderRegistry::ReadVolatile(9);
    Global<void*>(NFS_AT(bss_00982C80)) = shader;
    NotifyShader(shader, 4);
    void* const declaration = At<void*>(shader, 0x4c);
    ::nfs::platform::render::SetVertexDeclaration(Device(), declaration);
    ::nfs::render::BeginMaterialWithXbox360Parameters(static_cast<::nfs::platform::render::Material*>(At<void*>(shader, 0x48)),static_cast<unsigned*>(&work.passes), 0);
    return shader;
}

void TintedSurfaceRenderer::ResetMatrices(Workspace& work) {
    auto* const first = static_cast<unsigned*>(SceneViewRegistry::Data()[0].platform);
    for (unsigned i = 0; i != 16; ++i)
        At<unsigned>(work.identity, i * 4u) = i % 5 == 0 ? 0x3f800000u : 0;
    ::nfs::CopyWords(first, work.identity, 16);
    MatrixMultiply_7e7d5e(first + 32, first, first + 16);
    auto* const second = static_cast<unsigned*>(SceneViewRegistry::Data()[0].platform);
    ::nfs::CopyWords(second + 16, work.identity, 16);
    MatrixMultiply_7e7d5e(second + 32, second, second + 16);
    FrameMatrices::Publish(work.identity, 0);
}

void TintedSurfaceRenderer::BuildQuad(RenderArguments& arguments, Workspace& work) {
    Reset_6c0a30(work.quad);
    FrontendQuadShape shape;
    __builtin_memcpy(&shape, work.quad, sizeof(shape));
    SetTintedSurfaceQuad(shape, work.description.size.width, work.description.size.height,
                         arguments.colour);
    __builtin_memcpy(work.quad, &shape, sizeof(shape));
    SetState(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 0);
    SetState(::nfs::platform::render::gpu::PipelineProperty::DepthTest, 0);
}

void TintedSurfaceRenderer::BindTexture(void* shader, RenderArguments& arguments) {
    void* const texture = arguments.texture;
    bool blend;
    if (texture != nullptr) {
        void* const effect = At<void*>(shader, 0x48);
        void* const handle = At<void*>(At<void*>(shader, 0x44), 0x22c);
        ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(handle), texture);
        blend = arguments.plain == 0;
    } else if (arguments.plain == 0) {
        const unsigned hash = ::nfs::str::Hash(
            WhiteTextureName());
        void* const info = ::nfs::CodeAt<void*(unsigned, unsigned, unsigned)>(0x00503400)(hash, 1, 0);
        ::nfs::CodeAt<void(void*, unsigned)>(0x006c6cc0)(info, 0);
        // The white-texture branch falls directly into blending; it does
        // not re-read plain after the lookup/bind callbacks.
        blend = true;
    } else {
        ::nfs::platform::render::SetFragmentTexture(Device(), 0, nullptr);
        blend = arguments.plain == 0;
    }
    if (blend) {
        ::nfs::render::AlphaState::SetTest(0, 1);
        const unsigned destination = arguments.destination;
        const unsigned source = arguments.source;
        const unsigned char enabled = arguments.blend;
        ::nfs::render::AlphaState::SetBlend(enabled, source, destination);
        ::nfs::render::AlphaState::Commit();
    }
}

void TintedSurfaceRenderer::Finish(void* shader, Workspace& work) {
    ::nfs::render::FrontendQuadRenderer::Render(work.quad, nullptr, 0);
    NotifyShader(shader, 8);
    ::nfs::platform::render::EndMaterial(static_cast<::nfs::platform::render::Material*>(At<void*>(shader, 0x48)));
    Global<unsigned>(NFS_AT(bss_00982C80)) = 0;
    SetState(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 1);
    SetState(::nfs::platform::render::gpu::PipelineProperty::DepthTest, 1);
}

void TintedSurfaceRenderer::RenderBorrowed(RenderArguments& arguments) {
    static_assert(sizeof(RenderArguments) == 28);
    static_assert(offsetof(RenderArguments, plain) == 24);
    static_assert(offsetof(Workspace, passes) == 0xc);
    static_assert(offsetof(Workspace, identity) == 0x20);
    static_assert(offsetof(Workspace, quad) == 0x60);
    static_assert(offsetof(Workspace, description) == 0x100);
    static_assert(sizeof(Workspace) == 0x120);
    alignas(16) Workspace work;
    void* const shader = Begin(arguments, work);
    ResetMatrices(work);
    BuildQuad(arguments, work);
    BindTexture(shader, arguments);
    Finish(shader, work);
}

void TintedSurfaceRenderer::Render(void* target, void* texture, unsigned colour,
        unsigned char blend, unsigned source, unsigned destination, unsigned char plain) {
    RenderArguments arguments{target, texture, colour, blend, {}, source, destination, plain, {}};
    RenderBorrowed(arguments);
}

struct TintedSurfaceRendererEntry {
    static __attribute__((noinline, used)) void Render(void* arguments) {
        TintedSurfaceRenderer::RenderBorrowed(
            *static_cast<TintedSurfaceRenderer::RenderArguments*>(arguments));
    }
};

__attribute__((naked, noinline)) void DrawTintedSurface_6d4100(
        [[maybe_unused]] void* target, [[maybe_unused]] unsigned texture,
        [[maybe_unused]] unsigned colour, [[maybe_unused]] unsigned char blend,
        [[maybe_unused]] unsigned source, [[maybe_unused]] unsigned destination,
        [[maybe_unused]] unsigned char plain) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&TintedSurfaceRendererEntry::Render));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006d4100, nfs::render::DrawTintedSurface_6d4100);
NFS_DIAGNOSTIC_CODE(0x006d4100, nfs::render::DrawTintedSurface_6d4100);
