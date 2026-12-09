#include "game/render/shaders/xbox360_parameters.h"
#include "platform/render_gpu.h"
#include "platform/render/materials.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/render/device/render_state.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/shaders/alpha_state.h"
#include "game/render/textures/surface_copy_renderer.h"
#include "game/render/passes/effect_draw_queue.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::math {
void FillSixteenTapOffsets(unsigned width, unsigned height, void* out);
}

namespace nfs::render {

struct __attribute__((may_alias)) SurfaceCopyRenderer::RenderArguments {
    void* volatile surface;
    void* volatile texture;
};

struct SurfaceCopyRenderer::Workspace {
    unsigned unknown00[2];
    unsigned passes;
    float across;
    ::nfs::platform::render::gpu::Viewport viewport;
    unsigned quad[24];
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

const char* SampleOffsetsParameterName() {
    static constexpr char name[] = "g_avSampleOffsets";
    return name;
}

struct CopyTapVector {
    float u;
    float v;
    float z;
    float w;
};
static_assert(sizeof(CopyTapVector) == 0x10);
static_assert(offsetof(CopyTapVector, v) == 4);
constexpr unsigned kCopyTapCount = 16;

CopyTapVector* CopyTapVectors() {
    alignas(16) static constinit CopyTapVector vectors[kCopyTapCount]{};
    return vectors;
}

using ShaderCallback = void NFS_THISCALL(void* shader);
void NotifyShader(void* shader, unsigned slot) {
    auto* callback = At<ShaderCallback*>(At<void*>(shader), slot);
    callback(shader);
}

void* Device() { return Global<void*>(NFS_AT(bss_00982BDC)); }

float Narrow(long double value) {
    float result;
    asm volatile("fstps %0" : "=m"(result) : "t"(value) : "st", "memory");
    return result;
}

long double Inverse(unsigned dimension) {
    long double span = static_cast<int>(dimension);
    if (static_cast<int>(dimension) < 0) span += Global<float>(NFS_AT(sharedUnsigned32WrapFloat));
    return Global<float>(NFS_AT(sharedFloatNegativeHalf)) / span;
}

}  // namespace

void SurfaceCopyRenderer::BuildQuad(Workspace& work, unsigned width, unsigned height) {
    At<float>(&work, 0xc) = Narrow(Inverse(width));
    At<float>(&work, 8) = Narrow(Inverse(height));
    const long double u = At<float>(&work, 0xc);
    const long double v = At<float>(&work, 8);
    const long double right = static_cast<long double>(Global<float>(NFS_AT(sharedUnitAndBaseInterface))) - u;
    const long double bottom = static_cast<long double>(Global<float>(NFS_AT(sharedUnitAndBaseInterface))) - v;
    constexpr unsigned x[4]{0xbf800000, 0x3f800000, 0x3f800000, 0xbf800000};
    constexpr unsigned y[4]{0x3f800000, 0x3f800000, 0xbf800000, 0xbf800000};
    for (unsigned i = 0; i != 4; ++i) {
        const unsigned offset = i * 0x18;
        At<unsigned>(work.quad, offset) = x[i];
        At<unsigned>(work.quad, offset + 4) = y[i];
        At<unsigned>(work.quad, offset + 8) = 0;
        At<unsigned>(work.quad, offset + 12) = 0x3f800000;
        At<float>(work.quad, offset + 16) = Narrow(i == 0 || i == 3 ? -u : right);
        At<float>(work.quad, offset + 20) = Narrow(i < 2 ? -v : bottom);
    }
}

void* SurfaceCopyRenderer::Prepare(void* surface, Workspace& work) {
    ::nfs::platform::render::GetSurfaceInfo(surface, &work.description);
    ::nfs::platform::render::SetRenderTarget(Device(), 0, surface);
    ::nfs::platform::render::SetDepthSurface(Device(), nullptr);
    const unsigned width = work.description.size.width;
    const unsigned height = work.description.size.height;
    void* const shader = ShaderRegistry::ReadVolatile(16);
    BuildQuad(work, width, height);
    ::nfs::math::FillSixteenTapOffsets(width, height, CopyTapVectors());
    return shader;
}

void SurfaceCopyRenderer::Begin(void* shader, Workspace& work) {
    void* const handle = ::nfs::platform::render::FindMaterialParameter(
        static_cast<::nfs::platform::render::Material*>(At<void*>(shader, 0x48)),
        SampleOffsetsParameterName());
    ::nfs::platform::render::MaterialSetVectorArray(static_cast<::nfs::platform::render::Material*>(At<void*>(shader, 0x48)),static_cast<::nfs::platform::render::MaterialParameter*>(handle),
        CopyTapVectors(), kCopyTapCount);
    Global<void*>(NFS_AT(bss_00982C80)) = shader;
    NotifyShader(shader, 4);
    void* const declaration = At<void*>(shader, 0x4c);
    ::nfs::platform::render::SetVertexDeclaration(Device(), declaration);
    ::nfs::render::BeginMaterialWithXbox360Parameters(static_cast<::nfs::platform::render::Material*>(At<void*>(shader, 0x48)),static_cast<unsigned*>(&work.passes), 0);
}

void SurfaceCopyRenderer::Draw(void* shader, Workspace& work) {
    ::nfs::render::AlphaState::SetBlend(0, 5, 6);
    ::nfs::render::AlphaState::Commit();
    ::nfs::render::RenderState::ForgetVertexBuffer();
    ::nfs::platform::render::CommitMaterial(static_cast<::nfs::platform::render::Material*>(At<void*>(shader, 0x48)));
    ::nfs::platform::render::BeginMaterialPass(static_cast<::nfs::platform::render::Material*>(At<void*>(shader, 0x48)), 0);
    ::nfs::platform::render::SubmitVertices(Device(), ::nfs::platform::render::gpu::Primitive::TriangleFan, 4u, work.quad, 0x18);
    ::nfs::platform::render::EndMaterialPass(static_cast<::nfs::platform::render::Material*>(At<void*>(shader, 0x48)));
    NotifyShader(shader, 8);
    ::nfs::platform::render::EndMaterial(static_cast<::nfs::platform::render::Material*>(At<void*>(shader, 0x48)));
}

void SurfaceCopyRenderer::RestoreView(Workspace& work) {
    void* const screen = Global<void*>(NFS_AT(bss_00982A20));
    Global<void*>(NFS_AT(bss_00982C80)) = nullptr;
    EffectDrawQueue::SortAndFlush();
    void* const target = At<void*>(screen, 8);
    ::nfs::platform::render::SetRenderTarget(Device(), 0, target);
    void* const depth = At<void*>(screen, 12);
    ::nfs::platform::render::SetDepthSurface(Device(), depth);
    work.viewport.height = At<unsigned>(screen, 24);
    work.viewport.width = At<unsigned>(screen, 20);
    void* const device = Device();
    work.viewport.x = 0;
    work.viewport.y = 0;
    work.viewport.nearDepth = 0.0f;
    work.viewport.farDepth = 1.0f;
    ::nfs::platform::render::SetViewport(device, work.viewport);
    Global<void*>(NFS_AT(bss_00982C80)) = nullptr;
    Global<void*>(NFS_AT(bss_00982A20)) = screen;
}

void SurfaceCopyRenderer::RenderBorrowed(RenderArguments& arguments) {
    static_assert(sizeof(RenderArguments) == 8);
    static_assert(offsetof(Workspace, passes) == 8);
    static_assert(offsetof(Workspace, viewport) == 0x10);
    static_assert(offsetof(Workspace, quad) == 0x28);
    static_assert(offsetof(Workspace, description) == 0x88);
    static_assert(sizeof(Workspace) == 0xa8);
    Workspace work;
    void* const shader = Prepare(arguments.surface, work);
    Begin(shader, work);
    void* const texture = arguments.texture;
    void* const effect = At<void*>(shader, 0x48);
    void* const handle = At<void*>(At<void*>(shader, 0x44), 0x22c);
    ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(handle), texture);
    Draw(shader, work);
    RestoreView(work);
}

void SurfaceCopyRenderer::Render(void* surface, void* texture) {
    RenderArguments arguments{surface, texture};
    RenderBorrowed(arguments);
}

struct SurfaceCopyRendererEntry {
    static __attribute__((noinline, used)) void Render(void* arguments) {
        SurfaceCopyRenderer::RenderBorrowed(
            *static_cast<SurfaceCopyRenderer::RenderArguments*>(arguments));
    }
};

__attribute__((naked, noinline)) void Copy_6d5900(
        [[maybe_unused]] void* surface, [[maybe_unused]] void* texture) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&SurfaceCopyRendererEntry::Render));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006d5900, nfs::render::Copy_6d5900);
NFS_DIAGNOSTIC_CODE(0x006d5900, nfs::render::Copy_6d5900);
