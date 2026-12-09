#include "game/render/lighting/shadow_pass_renderer.h"
#include "game/render/lighting/shadow_depth_renderer.h"
#include "game/render/lighting/shadow_render_tuning.h"
#include "game/render/scene/scene_view.h"
#include "game/render/portsettings.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

struct __attribute__((may_alias)) ShadowPassRenderer::RenderArguments {
    void* volatile view;
    void* volatile culling;
};

namespace {

template <class T>
volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

float Narrow(long double value) {
    float result;
    asm volatile("fstps %0" : "=m"(result) : "t"(value) : "st", "memory");
    return result;
}

long SetState(::nfs::platform::render::gpu::PipelineProperty state, unsigned value) {
    return ::nfs::platform::render::SetPipelineProperty(Global<void*>(NFS_AT(bss_00982BDC)), state, value);
}

}  // namespace

void ShadowPassRenderer::ApplyBias() {
    const long double bias = Global<int>(NFS_AT(data_00901AC0));
    const long double scaledBias = bias * portsettings::ShadowBiasScale();
    const float narrowed = Narrow(scaledBias * Global<float>(NFS_AT(rdata_008B004C)));
    SetState(::nfs::platform::render::gpu::PipelineProperty::DepthBias, __builtin_bit_cast(unsigned, narrowed));
    const long double slope = __builtin_bit_cast(float, Global<unsigned>(NFS_AT(data_00901ABC)));
    const float scaledSlope = Narrow(slope * portsettings::ShadowBiasScale());
    SetState(::nfs::platform::render::gpu::PipelineProperty::SlopeBias, __builtin_bit_cast(unsigned, scaledSlope));
}

long ShadowPassRenderer::RestoreStates() {
    SetState(::nfs::platform::render::gpu::PipelineProperty::DepthBias, 0);
    SetState(::nfs::platform::render::gpu::PipelineProperty::SlopeBias, 0);
    return SetState(::nfs::platform::render::gpu::PipelineProperty::DepthTest, 1);
}

long ShadowPassRenderer::RenderBorrowed(RenderArguments& arguments) {
    static_assert(sizeof(RenderArguments) == 8);
    ApplyBias();
    if (shadow_tuning::DepthPassEnabled()) {
        void* const culling = arguments.culling;
        void* const view = arguments.view;
        ShadowDepthRenderer::Render(*static_cast<SceneView*>(view), culling, 0, 1);
    }
    return RestoreStates();
}

long ShadowPassRenderer::Render(void* view, void* culling) {
    RenderArguments arguments{view, culling};
    return RenderBorrowed(arguments);
}

struct ShadowPassRendererEntry {
    static __attribute__((noinline, used)) long Render(void* arguments) {
        return ShadowPassRenderer::RenderBorrowed(
            *static_cast<ShadowPassRenderer::RenderArguments*>(arguments));
    }
};

__attribute__((naked, noinline)) long WithDepthBias_6e54e0(
        [[maybe_unused]] void* view, [[maybe_unused]] void* culling) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&ShadowPassRendererEntry::Render));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006e54e0, nfs::render::WithDepthBias_6e54e0);
NFS_DIAGNOSTIC_CODE(0x006e54e0, nfs::render::WithDepthBias_6e54e0);
