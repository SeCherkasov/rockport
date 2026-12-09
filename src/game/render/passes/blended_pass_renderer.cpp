#include "game/render/shaders/xbox360_parameters.h"
#include "platform/render_gpu.h"
#include "platform/render/materials.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/render/device/render_state.h"
#include "game/render/textures/postprocess_targets.h"
#include "game/render/shaders/shader_texture_state.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/passes/blended_pass_renderer.h"
#include "game/render/postprocess/xbox360_renderer.h"
#include "game/render/passes/effect_draw_queue.h"
#include "platform/render.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL PublishBlendedShaderParameters_6d4ef0(void* self, void* frame);
}  // namespace nfs::attrib
namespace nfs::render {

struct __attribute__((may_alias)) BlendedPassRenderer::RenderArguments {
    unsigned char volatile direct;
    unsigned char padding[3];
};

struct BlendedPassRenderer::Workspace {
    // BeginMaterial receives this cell; native reuses it for the vertical step.
    union SampleCell { unsigned passes; float stepV; } sample;
    float stepU;
    ::nfs::platform::render::gpu::Viewport viewport;
    struct Vertex { float x, y, z, w, u, v; } quad[4];
    ::nfs::platform::render::ImageInfo description;
    unsigned descriptionPadding[5];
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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using EffectCallback = void NFS_THISCALL(void* self);

void* Device() {
    return NFS_OBJ(bss_00982BDC, .field_00);
}

void SetTarget(void* surface) {
    void* const device = Device();
    ::nfs::platform::render::SetRenderTarget(device, 0, surface);
}

void SetTexture(void* effect, unsigned handleOffset,
                unsigned texture) {
    void* const fx = At<void*>(effect, 0x48);
    ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(reinterpret_cast<void*>(At<unsigned>(At<void*>(effect, 0x44), handleOffset))), reinterpret_cast<void*>(texture));
}

void DrawPass(void* effect, unsigned pass,
              const void* quad) {
    void* fx = At<void*>(effect, 0x48);
    ::nfs::platform::render::CommitMaterial(static_cast<::nfs::platform::render::Material*>(fx));
    fx = At<void*>(effect, 0x48);
    ::nfs::platform::render::BeginMaterialPass(static_cast<::nfs::platform::render::Material*>(fx), pass);
    void* const device = Device();
    ::nfs::platform::render::SubmitVertices(device, ::nfs::platform::render::gpu::Primitive::TriangleFan, 4u, quad, 0x18);
    fx = At<void*>(effect, 0x48);
    ::nfs::platform::render::EndMaterialPass(static_cast<::nfs::platform::render::Material*>(fx));
}

float Narrow(long double value) {
    float result;
    asm volatile("fstps %0" : "=m"(result) : "t"(value) : "st", "memory");
    return result;
}

int NextSurface(int index) {
    return static_cast<int>(static_cast<unsigned>(index) + 1u) % 2;
}

}  // namespace

void BlendedPassRenderer::Render(void* parameters, unsigned char direct) {
    RenderArguments arguments{direct, {}};
    RenderBorrowed(parameters, arguments);
}

void BlendedPassRenderer::RenderBorrowed(void* parameters, RenderArguments& arguments) {
    if(xbox360::RenderBlendedTreatment(Device(),parameters,arguments.direct)) return;
    static_assert(sizeof(RenderArguments) == 4);
    static_assert(sizeof(Workspace::Vertex) == 0x18);
    static_assert(__builtin_offsetof(Workspace, quad) == 0x20);
    static_assert(__builtin_offsetof(Workspace, description) == 0x80);
    const unsigned char direct = arguments.direct;
    unsigned char* const effect = reinterpret_cast<unsigned char*>(ShaderRegistry::ReadVolatile(16));
    const bool twoPass = At<int>(effect, 0x28) == 1;
    alignas(16) Workspace work;
    Begin(effect, direct, twoPass, work);
    SetTexture(
        effect, 0x22c,
        Global<unsigned>(shader_texture_state::TextureAddress() + Global<int>(NFS_AT(bss_00982C60)) * 4));
    SetTexture(effect, 0x2a4, reinterpret_cast<unsigned>(PostprocessTargets::ReadReducedTexture(0)));
    void* device = Device();
    ::nfs::platform::render::SetPipelineProperty(device, ::nfs::platform::render::gpu::PipelineProperty::DepthTest, 0);
    ::nfs::attrib::PublishBlendedShaderParameters_6d4ef0(parameters, effect);

    BuildQuad(work);
    DrawPass(effect, 0, work.quad);
    const int flipped = NextSurface(Global<int>(NFS_AT(bss_00982C60)));
    Global<int>(NFS_AT(bss_00982C60)) = flipped;
    if (twoPass) RenderSecondPass(effect, arguments, work, flipped);
    Finish(effect, work);
}

void BlendedPassRenderer::Begin(void* effect, unsigned char direct, bool twoPass,
                                Workspace& work) {
    void* target;
    if (direct == 0 || twoPass) {
        target = Global<void*>(
            shader_texture_state::SurfaceAddress() + NextSurface(Global<int>(NFS_AT(bss_00982C60))) * 4);
    } else {
        target = NFS_OBJ(bss_00982A28);
    }
    ::nfs::platform::render::GetSurfaceInfo(target, &work.description);
    SetTarget(target);
    void* device = Device();
    ::nfs::platform::render::SetDepthSurface(device, nullptr);
    ::nfs::StoreWordAt<void*>(NFS_AT_INT(bss_00982C80), effect);
    Slot<EffectCallback>(effect, 0x4)(effect);
    device = Device();
    ::nfs::platform::render::SetVertexDeclaration(device, reinterpret_cast<void*>(At<unsigned>(effect, 0x4c)));
    void* fx = At<void*>(effect, 0x48);
    ::nfs::render::BeginMaterialWithXbox360Parameters(static_cast<::nfs::platform::render::Material*>(fx),static_cast<unsigned*>(&work.sample.passes), 0);
}

void BlendedPassRenderer::BuildQuad(Workspace& work) {
    auto* const quad = work.quad;
    quad[0].x = -1.0f;
    quad[0].y = 1.0f;
    quad[0].z = 0.0f;
    quad[0].w = 1.0f;
    quad[1].x = 1.0f;
    quad[1].y = 1.0f;
    quad[1].z = 0.0f;
    quad[1].w = 1.0f;
    quad[2].x = 1.0f;
    quad[2].y = -1.0f;
    quad[2].z = 0.0f;
    quad[2].w = 1.0f;
    quad[3].x = -1.0f;
    quad[3].y = -1.0f;
    quad[3].z = 0.0f;
    quad[3].w = 1.0f;
    work.stepU = Narrow(NFS_OBJ(sharedFloatNegativeHalf) /
                           static_cast<long double>(work.description.size.width));
    const long double vertical = NFS_OBJ(sharedFloatNegativeHalf) /
        static_cast<long double>(work.description.size.height);
    ::nfs::render::RenderState::ForgetVertexBuffer();
    work.sample.stepV = Narrow(vertical);
    const float u = work.stepU;
    const float v = work.sample.stepV;
    const float one = NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    quad[0].u = -u;
    quad[0].v = -v;
    quad[1].u = one - u;
    quad[1].v = -v;
    quad[2].u = one - u;
    quad[2].v = one - v;
    quad[3].u = -u;
    quad[3].v = one - v;
}

void BlendedPassRenderer::RenderSecondPass(void* effect, RenderArguments& arguments,
                                       Workspace& work, int flipped) {
    if (arguments.direct != 0) {
        SetTarget(NFS_OBJ(bss_00982A28));
    } else {
        SetTarget(
            Global<void*>(shader_texture_state::SurfaceAddress() + NextSurface(flipped) * 4));
    }
    SetTexture(
        effect, 0x22c,
        Global<unsigned>(shader_texture_state::TextureAddress() + Global<int>(NFS_AT(bss_00982C60)) * 4));
    DrawPass(effect, 1, work.quad);
    Global<int>(NFS_AT(bss_00982C60)) = NextSurface(Global<int>(NFS_AT(bss_00982C60)));
}

void BlendedPassRenderer::Finish(void* effect, Workspace& work) {
    Slot<EffectCallback>(effect, 0x8)(effect);
    void* const fx = At<void*>(effect, 0x48);
    ::nfs::platform::render::EndMaterial(static_cast<::nfs::platform::render::Material*>(fx));

    unsigned char* const view = Global<unsigned char*>(NFS_AT(bss_00982A20));
    Global<unsigned>(NFS_AT(bss_00982C80)) = 0;
    ::nfs::render::EffectDrawQueue::SortAndFlush();
    SetTarget(At<void*>(view, 0x8));
    void* device = Device();
    ::nfs::platform::render::SetDepthSurface(device, reinterpret_cast<void*>(At<unsigned>(view, 0xc)));
    auto& viewport = work.viewport;
    viewport.x = 0;
    viewport.y = 0;
    viewport.width = At<unsigned>(view, 0x14);
    viewport.height = At<unsigned>(view, 0x18);
    viewport.nearDepth = 0.0f;
    viewport.farDepth = 1.0f;
    device = Device();
    ::nfs::platform::render::SetViewport(device, viewport);
    Global<unsigned>(NFS_AT(bss_00982C80)) = 0;
    Global<unsigned char*>(NFS_AT(bss_00982A20)) = view;
}

struct BlendedPassRendererEntries {
    __attribute__((used, noinline)) static void Render(void* self, void* arguments) {
        BlendedPassRenderer::RenderBorrowed(self,
            *static_cast<BlendedPassRenderer::RenderArguments*>(arguments));
    }
};

__attribute__((naked, noinline)) void NFS_THISCALL DrawBlendedPass_6d53d0(
    [[maybe_unused]] void* self, [[maybe_unused]] unsigned char direct) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&BlendedPassRendererEntries::Render));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006d53d0, nfs::render::DrawBlendedPass_6d53d0);
NFS_DIAGNOSTIC_CODE(0x006d53d0, nfs::render::DrawBlendedPass_6d53d0);
