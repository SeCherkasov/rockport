#if !defined(__x86_64__)
#include "game/render/passes/frontend_quad_vertices.h"
#include "platform/render/scene_inputs.h"
#include "platform/render/materials.h"
#include "platform/render/native.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/render/device/render_state.h"
#include "game/render/device/resources.h"
#include "game/render/shaders/alpha_state.h"
#include "game/render/passes/frontend_quad_renderer.h"
#include "game/frontend/widescreen.h"
#include "platform/render.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/render/shaders/shader_types.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
}  // namespace nfs::render
namespace nfs::sweep12 {
void IncrementCounter_c6ed0();
}  // namespace nfs::sweep12

namespace nfs::render {

struct __attribute__((may_alias)) FrontendQuadRenderer::RenderArguments {
    unsigned char* volatile quad;
    void* volatile texture;
    volatile unsigned mode;
};

struct FrontendQuadRenderer::Workspace {
    unsigned char unknown00[0x18];
    int texelDimension;
    unsigned char unknown1c[2];
    volatile unsigned char kinded;
    volatile unsigned char hashed;
    FrontendQuadVertex vertices[4];
    unsigned identity[16];
};

namespace {

template <class T>
volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

template <class T>
volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}

using BindTextureFunction = void(void* texture, unsigned stage);


}  // namespace

void FrontendQuadRenderer::BuildVertices(unsigned char* quad, Workspace& work) {
    FrontendQuadShape shape;
    __builtin_memcpy(&shape, quad, sizeof(shape));
    BuildFrontendQuad(shape, ::nfs::frontend::widescreen::HudScaleX(),
                      NFS_OBJ(rdata_008AF9A0), work.vertices);
}

void FrontendQuadRenderer::AdjustTexture(void* texture, Workspace& work) {
    const QuadTextureSize first{At<short>(texture, 0x44), At<short>(texture, 0x46)};
    auto* const other = Global<unsigned char*>(NFS_AT(bss_00982BC8));
    QuadTextureSize second{};
    if (other) second = {At<short>(other, 0x44), At<short>(other, 0x46)};
    AdjustFrontendTexels(work.vertices, first, other ? &second : nullptr);
}

void FrontendQuadRenderer::ConfigureLayout(Workspace& work) {
    const unsigned char textured = At<unsigned char>(NFS_OBJ(bss_00982C80), 0x40);
    void* device;
    device = NFS_OBJ(bss_00982BDC, .field_00);
    // DrawQuad_6d1260 submits 32-byte vertices: UV0 at +0x10, UV1 at
    // +0x18. Xbox standard.fx consumes both explicit TEXCOORD semantics;
    // the PC fixed-function path packs them into its projective UV element.
    if (::nfs::platform::render::native::ActiveGraphicsProfile(device) == GraphicsProfile::Xbox360) {
        ::nfs::platform::render::SetSurfaceVertexLayout(device,
            ::nfs::platform::render::SurfaceVertexLayout::PositionColourTwoUv2);
        return;
    }
    ::nfs::platform::render::SurfaceVertexLayout format;
    if (textured == 0) {
        ::nfs::platform::render::SetTextureProjection(device, 0, ::nfs::platform::render::TextureProjection::ProjectiveZ);
        format = ::nfs::platform::render::SurfaceVertexLayout::PositionColourUv3;
    } else {
        ::nfs::platform::render::SetTextureProjection(device, 0, ::nfs::platform::render::TextureProjection::Transform);
        format = ::nfs::platform::render::SurfaceVertexLayout::PositionColourUv4;
    }
    device = NFS_OBJ(bss_00982BDC, .field_00);
    ::nfs::platform::render::SetSurfaceVertexLayout(device, format);
    device = NFS_OBJ(bss_00982BDC, .field_00);
    unsigned* const identity = work.identity;
    for (unsigned i = 0; i < 16; ++i) {
        At<unsigned>(identity, i * 4u) = (i % 5 == 0) ? 0x3f800000u : 0u;
    }
    ::nfs::platform::render::SetSceneMatrix(
        device, ::nfs::platform::render::SceneMatrix::Texture, 0, identity);
}

void FrontendQuadRenderer::ConfigureStencil(unsigned char* quad, bool hashed, Workspace& work) {
    void* device;
    if (hashed) {
        device = NFS_OBJ(bss_00982BDC, .field_00);
        ::nfs::platform::render::SetPipelineProperty(device, ::nfs::platform::render::gpu::PipelineProperty::StencilEnabled, 1);
        device = NFS_OBJ(bss_00982BDC, .field_00);
        ::nfs::platform::render::SetPipelineProperty(device, ::nfs::platform::render::gpu::PipelineProperty::StencilCompare, static_cast<unsigned>(::nfs::platform::render::gpu::Compare::Always));
        device = NFS_OBJ(bss_00982BDC, .field_00);
        ::nfs::platform::render::SetPipelineProperty(device, ::nfs::platform::render::gpu::PipelineProperty::StencilPass, static_cast<unsigned>(::nfs::platform::render::gpu::StencilOperation::IncrementWrap));
        ::nfs::render::AlphaState::SetTest(1, 0x5f);
        ::nfs::render::AlphaState::Commit();
    }
    if (work.kinded != 0) {
        device = NFS_OBJ(bss_00982BDC, .field_00);
        ::nfs::platform::render::SetPipelineProperty(device, ::nfs::platform::render::gpu::PipelineProperty::StencilEnabled, 1);
        device = NFS_OBJ(bss_00982BDC, .field_00);
        ::nfs::platform::render::SetPipelineProperty(device, ::nfs::platform::render::gpu::PipelineProperty::StencilCompare, static_cast<unsigned>(::nfs::platform::render::gpu::Compare::Less));
        ::nfs::render::AlphaState::SetTest(0, 0x5f);
        if (At<unsigned char>(quad, 0x91) == 0x72) {
            if (::nfs::Opaque(DeviceResources::VolatileCapabilities().supportsBlendConstant)) {
                device = NFS_OBJ(bss_00982BDC, .field_00);
                ::nfs::platform::render::SetPipelineProperty(device, ::nfs::platform::render::gpu::PipelineProperty::BlendColour, 0xffb0b0b0u);
                ::nfs::render::AlphaState::SetBlend(1, 0xe, 0xf);
            } else {
                ::nfs::render::AlphaState::SetBlend(1, 2, 1);
            }
        } else {
            ::nfs::render::AlphaState::SetBlend(1, 5, 2);
        }
        ::nfs::render::AlphaState::Commit();
    }
}

void FrontendQuadRenderer::Draw(Workspace& work) {
    const auto* vertices = work.vertices;
    void* device;
    if (Global<unsigned char>(NFS_AT(data_008F9358)) != 0) {
        void* fx = At<void*>(NFS_OBJ(bss_00982C80), __builtin_offsetof(ShaderBase, material));
        ::nfs::platform::render::CommitMaterial(static_cast<::nfs::platform::render::Material*>(fx));
        fx = At<void*>(NFS_OBJ(bss_00982C80), __builtin_offsetof(ShaderBase, material));
        ::nfs::platform::render::BeginMaterialPass(static_cast<::nfs::platform::render::Material*>(fx), 0);
        device = NFS_OBJ(bss_00982BDC, .field_00);
        ::nfs::platform::render::SubmitVertices(device, ::nfs::platform::render::gpu::Primitive::TriangleFan, 4u, vertices, 0x20);
        fx = At<void*>(NFS_OBJ(bss_00982C80), __builtin_offsetof(ShaderBase, material));
        ::nfs::platform::render::EndMaterialPass(static_cast<::nfs::platform::render::Material*>(fx));
    }
}

void FrontendQuadRenderer::RenderBorrowed(RenderArguments& arguments) {
    static_assert(sizeof(RenderArguments) == 12);
    static_assert(__builtin_offsetof(Workspace, kinded) == 0x1e);
    static_assert(__builtin_offsetof(Workspace, hashed) == 0x1f);
    static_assert(__builtin_offsetof(Workspace, vertices) == 0x20);
    static_assert(__builtin_offsetof(Workspace, identity) == 0xa0);
    static_assert(sizeof(Workspace) == 0xe0);
    alignas(16) Workspace work;
    const unsigned stencilEnabled = NFS_OBJ(bss_00982C04);
    void* const texture = arguments.texture;
    unsigned char* const quad = arguments.quad;
    bool hashed = false;
    work.hashed = 0;
    work.kinded = 0;
    if (stencilEnabled != 0) {
        if (texture != nullptr) {
            const unsigned hash = At<unsigned>(texture, 0x24);
            hashed = hash == 0x40cdc515u || hash == 0x1149c7dau;
            if (hashed) work.hashed = 1;
        }
        const unsigned char kind = At<unsigned char>(quad, 0x91);
        if (kind == 0x72 || kind == 0x73) work.kinded = 1;
    }
    BuildVertices(quad, work);
    const unsigned mode = arguments.mode;
    if (texture != nullptr) {
        if (mode != 0x61) AdjustTexture(texture, work);
        ::nfs::CodeAt<BindTextureFunction>(0x006c6cc0u)(texture, 0);
    }
    const unsigned bound = NFS_OBJ(bss_00982BC4);
    if (bound != 0) {
        unsigned char* const current = Global<unsigned char*>(NFS_AT(bss_00982C80));
        void* const fx = At<void*>(current, __builtin_offsetof(ShaderBase, material));
        ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(reinterpret_cast<void*>(At<unsigned>(At<void*>(current, 0x44), 0x2a4))), reinterpret_cast<void*>(bound));
        hashed = work.hashed != 0;
    }
    if (mode == 0x61 || ::nfs::platform::render::native::ActiveGraphicsProfile(
            NFS_OBJ(bss_00982BDC, .field_00)) == GraphicsProfile::Xbox360)
        ConfigureLayout(work);
    ::nfs::render::RenderState::ForgetVertexBuffer();
    ConfigureStencil(quad, hashed, work);
    Draw(work);
    if (hashed || work.kinded != 0) {
        void* const device = NFS_OBJ(bss_00982BDC, .field_00);
        ::nfs::platform::render::SetPipelineProperty(device, ::nfs::platform::render::gpu::PipelineProperty::StencilEnabled, 0);
    }
    ::nfs::sweep12::IncrementCounter_c6ed0();
    if (mode == 0x61) {
        void* const device = NFS_OBJ(bss_00982BDC, .field_00);
        ::nfs::platform::render::SetTextureProjection(device, 0, ::nfs::platform::render::TextureProjection::Transform2D);
    }
}

void FrontendQuadRenderer::Render(void* quad, void* texture, unsigned mode) {
    RenderArguments arguments{static_cast<unsigned char*>(quad), texture, mode};
    RenderBorrowed(arguments);
}

struct FrontendQuadRendererEntry {
    static __attribute__((noinline, used)) void Render(void* arguments) {
        FrontendQuadRenderer::RenderBorrowed(
            *static_cast<FrontendQuadRenderer::RenderArguments*>(arguments));
    }
};

__attribute__((naked, noinline)) void DrawQuad_6d1260(
        [[maybe_unused]] unsigned char* quad, [[maybe_unused]] void* texture,
        [[maybe_unused]] unsigned mode) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&FrontendQuadRendererEntry::Render));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006d1260, nfs::render::DrawQuad_6d1260);
NFS_DIAGNOSTIC_CODE(0x006d1260, nfs::render::DrawQuad_6d1260);

#endif
