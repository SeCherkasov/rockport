#include "game/math/response_tuning_storage.h"
#include "game/render/postprocess/colour_grading_renderer.h"
#include "game/render/shaders/shader_texture_state.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/postprocess/colour_grading_tables.h"
#include "game/render/passes/fullscreen_pass_renderer.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

struct __attribute__((may_alias)) ColourGradingRenderer::RenderArguments {
    volatile float blend;
    volatile unsigned char direct;
    unsigned char padding[3];
};

namespace {

template <class T>
volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

void* Surface(unsigned table, int index) {
    return Global<void*>(table + static_cast<unsigned>(index) * 4u);
}

float Narrow(long double value) {
    float result;
    asm volatile("fstps %0" : "=m"(result) : "t"(value) : "st", "memory");
    return result;
}

void Blend(unsigned destination, unsigned high, unsigned low, float blend) {
    const long double difference =
        static_cast<long double>(Global<float>(high)) - Global<float>(low);
    Global<float>(destination) = Narrow(difference * blend + Global<float>(low));
}

// The index may be -1. Preserve the native 32-bit increment before the
// signed remainder, rather than introducing signed-overflow assumptions.
int NextSurface(int index) {
    return static_cast<int>(static_cast<unsigned>(index) + 1u) % 2;
}

void Draw(void* target, void* texture, unsigned pass) {
    FullscreenPassRenderer::Render(target, texture, 0xd, 0, 2, 1, pass);
}

}  // namespace

void ColourGradingRenderer::Render(float blend, unsigned char direct) {
    RenderArguments arguments;
    typedef unsigned BlendWord __attribute__((may_alias));
    *reinterpret_cast<volatile BlendWord*>(&arguments.blend) =
        *reinterpret_cast<volatile BlendWord*>(&blend);
    arguments.direct = direct;
    RenderBorrowed(arguments);
}

void ColourGradingRenderer::RenderBorrowed(RenderArguments& arguments) {
    static_assert(sizeof(RenderArguments) == 8);
    BlendSettings(arguments);
    RefreshTables();
    void* const device = Global<void*>(NFS_AT(bss_00982BDC));
    ::nfs::platform::render::SetPipelineProperty(device, ::nfs::platform::render::gpu::PipelineProperty::ColourMask, 0xf);
    // The device callback precedes the native read of the caller's flag.
    const unsigned char direct = arguments.direct;
    RenderPasses(direct);
}

void ColourGradingRenderer::BlendSettings(RenderArguments& arguments) {
    const bool armed = (Global<unsigned>(NFS_AT(bss_00988560)) & 1u) != 0;
    typedef unsigned BlendWord __attribute__((may_alias));
    Global<unsigned>(NFS_AT(bss_0093E00C)) =
        *reinterpret_cast<volatile BlendWord*>(&arguments.blend);
    Blend(NFS_AT(data_008F94B0), NFS_AT(data_008F94A0), NFS_AT(data_008F9490), arguments.blend);
    Blend(NFS_AT(data_008F94B4), NFS_AT(data_008F94A4), NFS_AT(data_008F9494), arguments.blend);
    Blend(NFS_AT(data_008F94B8), NFS_AT(data_008F94A8), NFS_AT(data_008F9498), arguments.blend);
    Blend(NFS_AT(data_008F94BC), NFS_AT(data_008F94AC), NFS_AT(data_008F949C), arguments.blend);
    Blend(NFS_AT(data_008F94D0), NFS_AT(data_008F948C), NFS_AT(bss_00982C58), arguments.blend);
    if (!armed) {
        Global<unsigned>(NFS_AT(bss_00988560)) |= 1u;
        Global<unsigned>(NFS_AT(bss_0098855C)) = Global<unsigned>(NFS_AT(easingResponsePivot));
    }
}

void ColourGradingRenderer::RefreshTables() {
    // Floating equality deliberately treats NaN as a changed setting.
    const bool unchanged =
        Global<float>(shader_texture_state::ColourWordAddress(0)) == Global<float>(NFS_AT(data_008F94B0)) &&
        Global<float>(shader_texture_state::ColourWordAddress(1)) == Global<float>(NFS_AT(data_008F94B4)) &&
        Global<float>(shader_texture_state::ColourWordAddress(2)) == Global<float>(NFS_AT(data_008F94B8)) &&
        Global<float>(shader_texture_state::ColourWordAddress(3)) == Global<float>(NFS_AT(data_008F94BC)) &&
        Global<float>(NFS_AT(easingResponsePivot)) == Global<float>(NFS_AT(bss_0098855C)) &&
        ColourGradingTables::RampBend() == Global<float>(NFS_AT(bss_00982C5C)) &&
        Global<unsigned>(NFS_AT(bss_00988558)) != 0;
    if (!unchanged) {
        Global<unsigned>(NFS_AT(bss_0098855C)) = Global<unsigned>(NFS_AT(easingResponsePivot));
        ColourGradingTables::Rebuild();
        Global<unsigned>(NFS_AT(bss_00988558)) = 1;
    }
}

void ColourGradingRenderer::RenderPasses(unsigned char direct) {
    const int previous = Global<int>(NFS_AT(bss_00982C60));
    const int next = NextSurface(previous);
    void* const effect = ShaderRegistry::ReadVolatile(13);
    const bool split = Global<void*>(reinterpret_cast<unsigned>(effect) + 0xc) != nullptr;
    const unsigned targets = shader_texture_state::SurfaceAddress();
    const unsigned textures = shader_texture_state::TextureAddress();

    void* const firstTexture = Surface(textures, previous);
    void* const firstTarget = Surface(targets, next);
    Draw(firstTarget, firstTexture, 0);
    if (!split) {
        void* const texture = Surface(textures, next);
        const int current = Global<int>(NFS_AT(bss_00982C60));
        Draw(Surface(targets, current), texture, 1);
        const int latest = Global<int>(NFS_AT(bss_00982C60));
        void* const source = Surface(textures, latest);
        void* const target = direct ? Global<void*>(NFS_AT(bss_00982A28))
                                    : Surface(targets, next);
        Draw(target, source, 2);
    } else {
        void* const texture = Surface(textures, next);
        void* target;
        if (direct) {
            target = Global<void*>(NFS_AT(bss_00982A28));
        } else {
            const int current = Global<int>(NFS_AT(bss_00982C60));
            target = Surface(targets, current);
        }
        Draw(target, texture, 1);
    }
    if (direct) Global<int>(NFS_AT(bss_00982C60)) = -1;
    else if (!split) Global<int>(NFS_AT(bss_00982C60)) = next;
}

struct ColourGradingRendererEntry {
    static __attribute__((noinline, used)) void Render(void* arguments) {
        ColourGradingRenderer::RenderBorrowed(
            *static_cast<ColourGradingRenderer::RenderArguments*>(arguments));
    }
};

__attribute__((naked, noinline)) void BlendGradeAndPresent_6d3850(
        [[maybe_unused]] float blend, [[maybe_unused]] unsigned char direct) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&ColourGradingRendererEntry::Render));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006d3850, nfs::render::BlendGradeAndPresent_6d3850);
NFS_DIAGNOSTIC_CODE(0x006d3850, nfs::render::BlendGradeAndPresent_6d3850);
