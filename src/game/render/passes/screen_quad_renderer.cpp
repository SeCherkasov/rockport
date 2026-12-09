#include "platform/render/materials.h"
#include "game/render/scene/frame_matrices.h"
#include "game/render/scene/scene_view.h"
#include "game/render/shaders/alpha_state.h"
#include "game/render/passes/screen_quad_renderer.h"
#include "platform/render.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::render {
void* NFS_STDCALL MatrixMultiply_7e7d5e(void* out, const void* first, const void* second);

struct __attribute__((may_alias)) ScreenQuadRenderer::RenderArguments {
    void* volatile texture;
    volatile unsigned reciprocalW;
    volatile unsigned source;
    volatile unsigned destination;
};

struct ScreenQuadRenderer::Workspace {
    unsigned char unknown00[0x18];
    SceneView* record;
    void* product;
    unsigned identity[16];
    unsigned quad[24];
    unsigned savedSecond[16];
    unsigned savedFirst[16];
};

namespace {

template <class T>
volatile T& At(void* base, unsigned offset = 0) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) { return At<T>(reinterpret_cast<void*>(address)); }

void* Device() { return Global<void*>(NFS_AT(bss_00982BDC)); }
void* Effect() { return At<void*>(Global<void*>(NFS_AT(bss_00982C80)), 0x48); }
void SetState(::nfs::platform::render::gpu::PipelineProperty state, unsigned value) {
    ::nfs::platform::render::SetPipelineProperty(Device(), state, value);
}

void MakeIdentity(void* matrix) {
    for (unsigned i = 0; i != 16; ++i)
        At<unsigned>(matrix, i * 4u) = i % 5 == 0 ? 0x3f800000u : 0;
}

}  // namespace

void ScreenQuadRenderer::BuildQuad(Workspace& work) {
    constexpr unsigned one = 0x3f800000u;
    constexpr unsigned minusOne = 0xbf800000u;
    constexpr unsigned positions[4][2] = {
        {minusOne, minusOne}, {minusOne, one}, {one, one}, {one, minusOne}};
    constexpr unsigned coordinates[4][2] = {{0, one}, {0, 0}, {one, 0}, {one, one}};
    for (unsigned vertex = 0; vertex != 4; ++vertex) {
        const unsigned offset = vertex * 0x18u;
        At<unsigned>(work.quad, offset) = positions[vertex][0];
        At<unsigned>(work.quad, offset + 4) = positions[vertex][1];
        At<unsigned>(work.quad, offset + 8) = 0;
        At<unsigned>(work.quad, offset + 16) = coordinates[vertex][0];
        At<unsigned>(work.quad, offset + 20) = coordinates[vertex][1];
    }
    MakeIdentity(work.identity);
}

void* ScreenQuadRenderer::BeginView(void* owner, Workspace& work) {
    const unsigned index = At<unsigned>(owner, 4);
    work.record = ::nfs::Opaque(SceneViewRegistry::Get(index));
    auto* const matrices = static_cast<unsigned*>(work.record->platform);
    work.product = matrices + 32;
    ::nfs::CopyWords(work.savedFirst, matrices, 16);
    ::nfs::CopyWords(work.savedSecond, matrices + 16, 16);
    MakeIdentity(matrices);
    MakeIdentity(matrices + 16);
    MatrixMultiply_7e7d5e(work.product, matrices, matrices + 16);
    const int frame = work.record->index;
    Global<int>(NFS_AT(data_008FAE9C)) = -1;
    FrameMatrices::Publish(work.identity, frame);
    return matrices;
}

void ScreenQuadRenderer::BindTexture(RenderArguments& arguments) {
    for (unsigned sampler = 0; sampler != 4; ++sampler) {
        ::nfs::platform::render::SetSamplerProperty(Device(), sampler, ::nfs::platform::render::gpu::SamplerProperty::AddressU, static_cast<unsigned>(::nfs::platform::render::gpu::AddressMode::Clamp));
        ::nfs::platform::render::SetSamplerProperty(Device(), sampler, ::nfs::platform::render::gpu::SamplerProperty::AddressV, static_cast<unsigned>(::nfs::platform::render::gpu::AddressMode::Clamp));
    }
    void* const shader = Global<void*>(NFS_AT(bss_00982C80));
    void* const effect = At<void*>(shader, 0x48);
    void* const handles = At<void*>(shader, 0x44);
    void* const texture = arguments.texture;
    void* const handle = At<void*>(handles, 0x22c);
    ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(handle), texture);
    const unsigned destination = arguments.destination;
    const unsigned source = arguments.source;
    ::nfs::render::AlphaState::SetBlend(1, source, destination);
    ::nfs::render::AlphaState::SetTest(0, 0);
    ::nfs::render::AlphaState::Commit();
}

void ScreenQuadRenderer::Draw(Workspace& work) {
    SetState(::nfs::platform::render::gpu::PipelineProperty::DepthTest, 0);
    SetState(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 0);
    ::nfs::platform::render::CommitMaterial(static_cast<::nfs::platform::render::Material*>(Effect()));
    ::nfs::platform::render::BeginMaterialPass(static_cast<::nfs::platform::render::Material*>(Effect()), 0);
    ::nfs::platform::render::SubmitVertices(Device(), ::nfs::platform::render::gpu::Primitive::TriangleFan, 4u, work.quad, 0x18);
    ::nfs::platform::render::EndMaterialPass(static_cast<::nfs::platform::render::Material*>(Effect()));
    SetState(::nfs::platform::render::gpu::PipelineProperty::DepthWrite, 1);
    SetState(::nfs::platform::render::gpu::PipelineProperty::DepthTest, 1);
    ::nfs::render::AlphaState::SetBlend(0, 5, 6);
}

void ScreenQuadRenderer::RestoreView(void* matrices, Workspace& work) {
    auto* const words = static_cast<unsigned*>(matrices);
    ::nfs::CopyWords(words, work.savedFirst, 16);
    ::nfs::CopyWords(words + 16, work.savedSecond, 16);
    MatrixMultiply_7e7d5e(work.product, words, words + 16);
    const int frame = At<int>(Global<void*>(NFS_AT(bss_00982A20)), 4);
    FrameMatrices::Publish(work.identity, frame);
}

void ScreenQuadRenderer::RenderBorrowed(RenderArguments& arguments) {
    static_assert(sizeof(RenderArguments) == 16);
    static_assert(offsetof(Workspace, record) == 0x18);
    static_assert(offsetof(Workspace, product) == 0x1c);
    static_assert(offsetof(Workspace, identity) == 0x20);
    static_assert(offsetof(Workspace, quad) == 0x60);
    static_assert(offsetof(Workspace, savedSecond) == 0xc0);
    static_assert(offsetof(Workspace, savedFirst) == 0x100);
    static_assert(sizeof(Workspace) == 0x140);
    alignas(16) Workspace work;
    const unsigned reciprocalW = arguments.reciprocalW;
    for (unsigned i = 0; i != 4; ++i) At<unsigned>(work.quad, i * 0x18u + 12) = reciprocalW;
    void* const owner = Global<void*>(NFS_AT(bss_00982A20));
    BuildQuad(work);
    void* const matrices = BeginView(owner, work);
    BindTexture(arguments);
    Draw(work);
    RestoreView(matrices, work);
}

void ScreenQuadRenderer::Render(void* texture, unsigned reciprocalW, unsigned source, unsigned destination) {
    RenderArguments arguments{texture, reciprocalW, source, destination};
    RenderBorrowed(arguments);
}

struct ScreenQuadRendererEntry {
    static __attribute__((noinline, used)) void Render(void* arguments) {
        ScreenQuadRenderer::RenderBorrowed(
            *static_cast<ScreenQuadRenderer::RenderArguments*>(arguments));
    }
};

__attribute__((naked, noinline)) void DrawScreenQuad_6cff40(
        [[maybe_unused]] void* texture, [[maybe_unused]] unsigned reciprocalW,
        [[maybe_unused]] unsigned source, [[maybe_unused]] unsigned destination) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&ScreenQuadRendererEntry::Render));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006cff40, nfs::render::DrawScreenQuad_6cff40);
NFS_DIAGNOSTIC_CODE(0x006cff40, nfs::render::DrawScreenQuad_6cff40);
