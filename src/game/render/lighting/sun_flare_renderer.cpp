#if !defined(__x86_64__)
#include "game/render/shaders/xbox360_parameters.h"
#include "platform/render/materials.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/runtime/flow/manager.h"
#include "game/render/original_data/split_record_addresses.h"
#include "game/render/lighting/sun_resources.h"
#include "game/render/lighting/xbox360_environment.h"
#include "game/render/textures/profile_textures.h"
#include "game/render/lighting/sky_lighting_state.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/scene/frame_matrices.h"
#include "game/render/lighting/sun_flare_renderer.h"
#include "game/render/passes/frontend_quad_renderer.h"
#include "game/render/scene/scene_view.h"
#include "game/frontend/widescreen.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void NFS_THISCALL BuildRotatedQuad_6c0160(void* self, void* out,
    const void* record, float span, float across, float down, float opacity);
}
namespace nfs::str { unsigned Hash(const char* text); }
namespace nfs::render {
void* NFS_STDCALL Vec4Transform_7e7d64(void* out, const void* vector,
                                     const void* matrix);

namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object, 0), offset);
}
float Narrow(long double value) {
    float result;
    asm volatile("fstps %0" : "=m"(result) : "t"(value) : "st");
    return result;
}
using ProjectPoint = void NFS_THISCALL(void*, float*, const float*);
using TransformPoint = void* NFS_STDCALL(void*, const void*, const void*);
using RendererAction = void NFS_THISCALL(void*);
using UpdateProbe = void NFS_THISCALL(void*, unsigned, unsigned, unsigned);

// The native caller passes scalar payloads with MOV/PUSH. A float-typed C++
// call loads them through x87, so forward these six physical cells unchanged.
__attribute__((naked, noinline)) void NFS_THISCALL BuildFlareQuad(
        [[maybe_unused]] void* probe, [[maybe_unused]] void* quad,
        [[maybe_unused]] const void* record, [[maybe_unused]] unsigned span,
        [[maybe_unused]] unsigned across, [[maybe_unused]] unsigned down,
        [[maybe_unused]] unsigned opacity) {
    asm volatile("jmp %P0" :: "i"(&::nfs::math::BuildRotatedQuad_6c0160));
}
void* Device() { return Global<void*>(NFS_AT(bss_00982BDC)); }
void* Renderer() { return ShaderRegistry::ReadVolatile(9); }
}  // namespace

struct __attribute__((may_alias)) SunFlareRenderer::RenderArguments {
    SceneView* volatile view;
};

struct __attribute__((may_alias)) SunFlareRenderer::Flare {
    unsigned volatile textureIndex;
    unsigned char unknown04[4];
    float volatile visible;
    float volatile span;
    unsigned char unknown10[0x14];
};

// Preserve the native writable scratch shared by projection, effect callbacks,
// matrix publication and quad construction. Only native-initialized cells are set.
struct alignas(16) SunFlareRenderer::Workspace {
    unsigned char bytes[0x130];
    template<class T> volatile T& Cell(unsigned offset) {
        return At<T>(bytes, offset);
    }
    float* Point() { return reinterpret_cast<float*>(bytes + 0x20); }
    float* Identity() { return reinterpret_cast<float*>(bytes + 0x30); }
    float* Screen() { return reinterpret_cast<float*>(bytes + 0x70); }
    void* Quad() { return bytes + 0x80; }
    void* Transformed() { return bytes + 0x120; }
    volatile float& Span() { return Cell<float>(0x0c); }
    volatile unsigned& Remaining() { return Cell<unsigned>(0x10); }
    volatile float& Down() { return Cell<float>(0x14); }
    volatile float& Across() { return Cell<float>(0x18); }
    void* volatile& Probe() { return Cell<void*>(0x1c); }
};

void SunFlareRenderer::Project(void* probe, RenderArguments& arguments,
                               Workspace& work) {
    void* const source = ::nfs::render::ReadVolatileSkyLightingState();
    const long double y = At<float>(source, 0x174);
    const unsigned w = At<unsigned>(source, 0x17c);
    const long double z = At<float>(source, 0x178);
    const unsigned x = At<unsigned>(source, 0x170);
    SceneView* const view = arguments.view;
    const void* const matrix = At<void*>(view, 0x40);
    work.Cell<float>(0x24) = Narrow(y);
    work.Cell<unsigned>(0x20) = x;
    work.Cell<float>(0x28) = Narrow(z);
    work.Cell<unsigned>(0x10) = w;
    work.Cell<unsigned>(0x2c) = w;
    ::nfs::CodeAt<ProjectPoint>(0x006be940u)(view, work.Screen(), work.Point());
    ::nfs::Named<TransformPoint>(&Vec4Transform_7e7d64)(
        work.Transformed(), work.Point(), matrix);
    // The widescreen port owns the horizontal extent previously patched in data.
    work.Across() = Narrow(static_cast<long double>(work.Cell<float>(0x70)) /
        Global<int>(NFS_AT(bss_00982BE4)) *
        ::nfs::frontend::widescreen::AutosculptWidth());
    work.Down() = Narrow(static_cast<long double>(work.Cell<float>(0x74)) /
        Global<int>(NFS_AT(bss_00982BE8)) * NFS_OBJ(sharedFloat480));
    if (At<float>(probe, 0x1c) != 0.0f || At<float>(probe, 0x20) != 0.0f) {
        work.Cell<unsigned>(0x18) = At<unsigned>(probe, 0x1c);
        work.Cell<unsigned>(0x14) = At<unsigned>(probe, 0x20);
    }
}

void SunFlareRenderer::Begin(void* probe, Workspace& work) {
    void* const renderer = Renderer();
    for (unsigned k = 0; k != 16; ++k)
        work.Cell<unsigned>(0x30 + k * 4) = k % 5 == 0 ? 0x3f800000u : 0u;
    Global<void*>(NFS_AT(bss_00982C80)) = renderer;
    Slot<RendererAction>(renderer, 4)(renderer);
    void* const declaration = At<void*>(renderer, 0x4c);
    ::nfs::platform::render::SetVertexDeclaration(Device(), declaration);
    void* const effect = At<void*>(renderer, 0x48);
    ::nfs::render::BeginMaterialWithXbox360Parameters(static_cast<::nfs::platform::render::Material*>(effect),reinterpret_cast<unsigned*>(work.bytes + 0x10), 0u);
    FrameMatrices::Publish(work.Identity(), 0);
    const unsigned down = work.Cell<unsigned>(0x14);
    const unsigned across = work.Cell<unsigned>(0x18);
    ::nfs::CodeAt<UpdateProbe>(0x006d0350u)(
        probe, reinterpret_cast<unsigned>(SceneViewRegistry::Data()), across, down);
    ::nfs::platform::render::SetPipelineProperty(Device(), ::nfs::platform::render::gpu::PipelineProperty::DepthTest, 0u);
}

void SunFlareRenderer::SelectSpan(Flare* flares, Workspace& work, bool xbox) {
    work.Cell<unsigned>(0x0c) = 0u;
    for (unsigned k = 0; k != 4; ++k) {
        // ASI10038e53 changes LEA ESI,[sun+38] to [sun+5c]. The first
        // visibility test still reads flare zero, while its indexed texture
        // and span reads now use flare one. Later candidates are unchanged.
        Flare& flare = flares[xbox && k == 0 ? 1 : k];
        if (flares[k].visible > 0.0f && flare.textureIndex == 0 &&
            flare.span > work.Span())
            work.Cell<unsigned>(0x0c) = At<unsigned>(&flare, 0x0c);
    }
}

void SunFlareRenderer::InitializeQuad(Workspace& work) {
    void* const quad = work.Quad();
    constexpr unsigned positions[4][3] = {
        {0, 0, 0}, {0x42800000u, 0, 0},
        {0x42800000u, 0x42800000u, 0}, {0, 0x42800000u, 0}};
    for (unsigned vertex = 0; vertex != 4; ++vertex)
        for (unsigned axis = 0; axis != 3; ++axis)
            At<unsigned>(quad, vertex * 0x10 + axis * 4) = positions[vertex][axis];
    for (unsigned k = 0; k != 4; ++k)
        At<unsigned>(quad, 0x80 + k * 4) = 0x80808080u;
    constexpr unsigned coordinates[8] = {
        0, 0, 0x3f800000u, 0, 0x3f800000u, 0x3f800000u, 0, 0x3f800000u};
    for (unsigned k = 0; k != 8; ++k)
        At<unsigned>(quad, 0x40 + k * 4) = coordinates[k];
    At<unsigned char>(quad, 0x90) = 0u;
}

void SunFlareRenderer::DrawFlares(Flare* flares, RenderArguments& arguments,
                                  Workspace& work, bool xbox) {
    void* const current = Renderer();
    void* const effect = At<void*>(current, 0x48);
    void* const handle = At<void*>(At<void*>(current, 0x44), 0x484);
    ::nfs::platform::render::MaterialSetInt(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(handle), 0xf);
    // CurrentGenSunFlare=0: ASI10038e53 starts at the second record;
    // 10038e70 forces texture slot zero and 10038ebb..ed4 removes the loop.
    work.Remaining() = xbox ? 1u : 4u;
    unsigned cursor = reinterpret_cast<unsigned>(flares + (xbox ? 1 : 0));
    do {
        auto* const flare = reinterpret_cast<Flare*>(cursor);
        const unsigned textureIndex = xbox ? 0u : flare->textureIndex;
        void* texture = SunResources::FlareTexture(textureIndex);
        if (xbox) {
            // ASI 0x1003244b..0x10032461 replaces only flare slot zero
            // with SUNCOMBINED. Resolve at draw time so switching profiles
            // retains the published PC records without a track reload.
            texture=ResolveProfileTexture(::nfs::str::Hash("SUNCOMBINED"),texture);
        }
        if (texture != nullptr) {
            SceneView* const view = arguments.view;
            void* const opacitySource = At<void*>(view, 0x68);
            const unsigned down = work.Cell<unsigned>(0x14);
            InitializeQuad(work);
            // ASI10039c57..10039c74 hooks 006d08fa to 1002e6e0:
            // only the quad builder's opacity argument changes to sky+0x160.
            const unsigned opacity = xbox
                ? At<unsigned>(ReadVolatileSkyLightingState(), 0x160)
                : At<unsigned>(opacitySource, 0x290);
            const unsigned across = work.Cell<unsigned>(0x18);
            const unsigned span = work.Cell<unsigned>(0x0c);
            void* const probe = work.Probe();
            BuildFlareQuad(probe, work.Quad(), flare, span, across, down, opacity);
            FrontendQuadRenderer::Render(work.Quad(), texture, 0u);
        }
        const unsigned remaining = work.Remaining();
        cursor += sizeof(Flare);
        work.Remaining() = remaining - 1u;
    } while (work.Remaining() != 0);
}

long SunFlareRenderer::End() {
    void* const current = Renderer();
    Slot<RendererAction>(current, 8)(current);
    void* const effect = At<void*>(current, 0x48);
    ::nfs::platform::render::EndMaterial(static_cast<::nfs::platform::render::Material*>(effect));
    void* const device = Device();
    Global<void*>(NFS_AT(bss_00982C80)) = nullptr;
    return ::nfs::platform::render::SetPipelineProperty(device, ::nfs::platform::render::gpu::PipelineProperty::DepthTest, 1u);
}

long SunFlareRenderer::RenderBorrowed(void* probe, RenderArguments& arguments) {
    static_assert(sizeof(RenderArguments) == 4);
    static_assert(sizeof(Flare) == 0x24);
    static_assert(sizeof(Workspace) == 0x130);
    Workspace work;
    auto* const sun = static_cast<SunRecord* volatile&>(SunResources::CurrentRecordSlot());
    work.Probe() = probe;
    SunResources::SelectCurrent(::nfs::str::Hash(
        reinterpret_cast<const char*>(NFS_AT(sunFlareDemoName))));
    const int state = Global<int>(NFS_AT(publishedGameFlow, 0x20));
    if (state != 6) return state;
    const bool xbox = xbox360_environment::ActiveGraphicsProfile() == GraphicsProfile::Xbox360;
    Project(probe, arguments, work);
    // ASI10038730..10038757 hooks 006df585 to 1002e680, which transforms
    // sky+0x170 by view+0x40 and admits the sun renderer only for Z >= 0.
    // The ordered comparison also rejects NaN, matching COMISS/JB.
    if (xbox && !(At<float>(work.Transformed(), 8) >= 0.0f)) return 0;
    Begin(probe, work);
    auto* const flares = reinterpret_cast<Flare*>(reinterpret_cast<unsigned char*>(sun) + 0x38);
    SelectSpan(flares, work, xbox);
    DrawFlares(flares, arguments, work, xbox);
    return End();
}

void SunFlareRenderer::Render(void* probe, SceneView& view) {
    RenderArguments arguments{&view};
    RenderBorrowed(probe, arguments);
}

struct SunFlareRendererEntry {
    static __attribute__((noinline, used)) long Render(void* probe, void* arguments) {
        return SunFlareRenderer::RenderBorrowed(
            probe, *static_cast<SunFlareRenderer::RenderArguments*>(arguments));
    }
};

__attribute__((naked, noinline)) void NFS_THISCALL RenderSunFlare(
        [[maybe_unused]] void* probe, [[maybe_unused]] void* view) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&SunFlareRendererEntry::Render));
}
}  // namespace nfs::render

NFS_BIND_CODE(0x006d04e0, nfs::render::RenderSunFlare);
NFS_DIAGNOSTIC_CODE(0x006d04e0, nfs::render::RenderSunFlare);

#endif
