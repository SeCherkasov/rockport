#if !defined(__x86_64__)
#include "game/render/shaders/xbox360_parameters.h"
#include "platform/render_gpu.h"
#include "platform/render/materials.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/render/device/render_state.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/shaders/alpha_state.h"
#include "game/render/passes/panel_pass_renderer.h"
#include "game/render/passes/effect_draw_queue.h"
#include "platform/render.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
}  // namespace nfs::render

namespace nfs::render {

struct __attribute__((may_alias)) PanelPassRenderer::RenderArguments {
    void* volatile surface;
    int volatile mode;
    const void* volatile textures;
    const unsigned* volatile tints;
    unsigned volatile blend;
    unsigned volatile source;
    unsigned volatile destination;
    unsigned volatile vertexWord;
};

struct PanelPassRenderer::Workspace {
    union SampleCell { unsigned word; float stepV; } sample;
    union WidthCell { unsigned word; float stepU; } width;
    union LayersCell { int entries[4]; ::nfs::platform::render::gpu::Viewport viewport; } layers;
    struct Vertex {
        float x, y, z;
        unsigned word;
        struct Coordinates { float u, v; } coordinates[4];
    } quad[4];
    ::nfs::platform::render::ImageInfo description;
    unsigned descriptionPadding[5];
    float colours[16];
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

inline long double Wide(float value) { return value; }

float Narrow(long double value) {
    float result;
    asm volatile("fstps %0" : "=m"(result) : "t"(value) : "st", "memory");
    return result;
}

// COM slots: the object is the first stack word, the callee pops.
// Slots +0x4 and +0x8 of the shader object: thiscall, no stack words.
using EffectCallback = void NFS_THISCALL(void* self);
// 0x006C6810 (three words), 0x006C67C0 (two), 0x006C83A0 and 0x006E2F50
// (none): cdecl.

// The effect parameter handle of table entry `index` (40-byte entries at
// [shader+0x44], the handle at +0x24).
inline unsigned LayerHandle(void* shader, int index) {
    return At<unsigned>(At<unsigned char*>(shader, 0x44),
                        index * 40 + 0x24);
}

}  // namespace

long PanelPassRenderer::Render(void* surface, int mode, const void* textures,
                               const unsigned* tints, unsigned blend, unsigned source,
                               unsigned destination, unsigned vertexWord) {
    RenderArguments arguments{surface, mode, textures, tints, blend, source,
                              destination, vertexWord};
    return RenderBorrowed(arguments);
}

long PanelPassRenderer::RenderBorrowed(RenderArguments& arguments) {
    static_assert(sizeof(RenderArguments) == 32);
    static_assert(sizeof(Workspace::Vertex) == 0x30);
    static_assert(__builtin_offsetof(RenderArguments, vertexWord) == 28);
    static_assert(__builtin_offsetof(Workspace, quad) == 0x20);
    static_assert(__builtin_offsetof(Workspace, description) == 0xe0);
    static_assert(__builtin_offsetof(Workspace, colours) == 0x100);
    alignas(16) Workspace work;
    PrepareTarget(arguments, work);
    int layers = BuildQuad(arguments, work);
    void* const shader = Begin(arguments, work, layers);
    BindLayers(shader, arguments, work, layers);
    Draw(shader, work);
    return RestoreView(work);
}

void PanelPassRenderer::PrepareTarget(RenderArguments& arguments, Workspace& work) {
    void* const surface = arguments.surface;
    ::nfs::platform::render::GetSurfaceInfo(surface, &work.description);
    void* device = NFS_OBJ(bss_00982BDC, .field_00);
    ::nfs::platform::render::SetRenderTarget(device, 0, surface);
    if (Global<int>(NFS_AT(data_00901808)) > 0) {
        void* const device = NFS_OBJ(bss_00982BDC, .field_00);
        ::nfs::platform::render::SetDepthSurface(device, nullptr);
    }
}

int PanelPassRenderer::BuildQuad(RenderArguments& arguments, Workspace& work) {
    const unsigned vertexWord = arguments.vertexWord;
    auto* const quad = work.quad;
    quad[0].x = -1.0f;
    quad[0].y = 1.0f;
    quad[0].z = 0.0f;
    quad[0].word = vertexWord;
    quad[1].x = 1.0f;
    quad[1].y = 1.0f;
    quad[1].z = 0.0f;
    quad[1].word = vertexWord;
    quad[2].x = 1.0f;
    quad[2].y = -1.0f;
    quad[2].z = 0.0f;
    quad[2].word = vertexWord;
    quad[3].x = -1.0f;
    quad[3].y = -1.0f;
    quad[3].z = 0.0f;
    quad[3].word = vertexWord;
    work.width.stepU = Narrow(
        Wide(Global<const float>(NFS_AT(sharedFloatNegativeHalf))) /
        static_cast<long double>(work.description.size.width));
    const long double vertical =
        Wide(Global<const float>(NFS_AT(sharedFloatNegativeHalf))) /
        static_cast<long double>(work.description.size.height);
    const int mode = arguments.mode;
    work.sample.stepV = Narrow(vertical);
    const float nearU = -work.width.stepU;
    const float nearV = -work.sample.stepV;
    const float farU = Wide(Global<const float>(NFS_AT(sharedUnitAndBaseInterface))) - work.width.stepU;
    const float farV = Wide(Global<const float>(NFS_AT(sharedUnitAndBaseInterface))) - work.sample.stepV;
    work.sample.stepV = farV;
    for (int layer = 0; layer < 4; ++layer) {
        quad[0].coordinates[layer].u = nearU;
        quad[0].coordinates[layer].v = nearV;
        quad[1].coordinates[layer].u = farU;
        quad[1].coordinates[layer].v = nearV;
        quad[2].coordinates[layer].u = farU;
        quad[2].coordinates[layer].v = farV;
        quad[3].coordinates[layer].u = nearU;
        quad[3].coordinates[layer].v = farV;
    }

    return mode;
}

void* PanelPassRenderer::Begin(RenderArguments& arguments, Workspace& work, int& layers) {
    void* shader;
    void* fx;
    const int mode = layers;
    if (mode == 5) {
        shader = ::nfs::Opaque(static_cast<unsigned char*>(nullptr));
        Global<unsigned char*>(NFS_AT(bss_00982C80)) = nullptr;
        Slot<EffectCallback>(shader, 0x4)(shader);
        const unsigned vertex = At<unsigned>(shader, 0x4c);
        void* const device = NFS_OBJ(bss_00982BDC, .field_00);
        ::nfs::platform::render::SetVertexDeclaration(device, reinterpret_cast<void*>(vertex));
        fx = At<void*>(shader, 0x48);
        ::nfs::render::BeginMaterialWithXbox360Parameters(static_cast<::nfs::platform::render::Material*>(fx),static_cast<unsigned*>(&work.sample.word), 0);
        fx = At<void*>(shader, 0x48);
        ::nfs::platform::render::BeginMaterialPass(static_cast<::nfs::platform::render::Material*>(fx), 0);
        arguments.mode = 2;
        layers = arguments.mode;
    } else {
        shader = reinterpret_cast<unsigned char*>(ShaderRegistry::ReadVolatile(11));
        Global<void*>(NFS_AT(bss_00982C80)) = shader;
        Slot<EffectCallback>(shader, 0x4)(shader);
        const unsigned vertex = At<unsigned>(shader, 0x4c);
        void* const device = NFS_OBJ(bss_00982BDC, .field_00);
        ::nfs::platform::render::SetVertexDeclaration(device, reinterpret_cast<void*>(vertex));
        fx = At<void*>(shader, 0x48);
        ::nfs::render::BeginMaterialWithXbox360Parameters(static_cast<::nfs::platform::render::Material*>(fx),static_cast<unsigned*>(&work.sample.word), 0);
        fx = At<void*>(shader, 0x48);
        ::nfs::platform::render::BeginMaterialPass(static_cast<::nfs::platform::render::Material*>(fx), static_cast<unsigned>(mode) - 1u);
    }

    return shader;
}

void PanelPassRenderer::BindLayers(void* shader, RenderArguments& arguments,
                                    Workspace& work, int layers) {
    void* fx;
    unsigned char* const owner = reinterpret_cast<unsigned char*>(ShaderRegistry::ReadVolatile(11));
    fx = At<void*>(owner, 0x48);
    ::nfs::platform::render::MaterialSetInt(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(reinterpret_cast<void*>(At<unsigned>(At<unsigned char*>(owner, 0x44), 0x18c))), 0xf);
    ::nfs::render::AlphaState::SetBlend(arguments.blend, arguments.source, arguments.destination);

    int* const entries = ::nfs::Opaque(work.layers.entries);
    entries[0] = 0x1f;
    entries[1] = 0x20;
    entries[2] = 0x21;
    entries[3] = 0x22;
    float* const colours = ::nfs::Opaque(work.colours);
    int layer = layers;
    if (layers > 0) {
        // Native holds tints and the texture/entry delta across callbacks.
        auto* tint = reinterpret_cast<const unsigned char*>(arguments.tints);
        work.sample.word = reinterpret_cast<unsigned>(arguments.textures) -
                           reinterpret_cast<unsigned>(entries);
        int index = 0;
        int count;
        do {
            fx = At<void*>(shader, 0x48);
            const unsigned textureAddress = reinterpret_cast<unsigned>(entries) +
                work.sample.word + static_cast<unsigned>(index) * 4u;
            void* const texture = Global<void*>(textureAddress);
            ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(reinterpret_cast<void*>(LayerHandle(shader, entries[index]))), texture);
            const unsigned low = At<unsigned>(const_cast<unsigned char*>(tint), 0) & 0xffu;
            work.width.word = low;
            const long double red = static_cast<long double>(low) *
                Global<const float>(NFS_AT(sharedUnsignedByteNormalizationScale));
            const unsigned green = tint[1];
            const unsigned blue = tint[2];
            colours[index * 4] = Narrow(red);
            const unsigned alpha = tint[3];
            work.width.word = green;
            const int current = index;
            ++index;
            tint += 4;
            const long double greenValue = static_cast<long double>(work.width.word);
            work.width.word = blue;
            count = arguments.mode;
            colours[current * 4 + 1] = Narrow(greenValue *
                Global<const float>(NFS_AT(sharedUnsignedByteNormalizationScale)));
            const long double blueValue = static_cast<long double>(work.width.word);
            work.width.word = alpha;
            colours[current * 4 + 2] = Narrow(blueValue *
                Global<const float>(NFS_AT(sharedUnsignedByteNormalizationScale)));
            colours[current * 4 + 3] = Narrow(static_cast<long double>(work.width.word) *
                Global<const float>(NFS_AT(sharedUnsignedByteNormalizationScale)));
        } while (index < count);
        layer = count;
    }

    // 0x006D3F82..0x006D3FD0: clear the unused layers of kind 0xB.
    if (At<int>(shader, 0x4) == 0xb && layer < 4) {
        do {
            fx = At<void*>(shader, 0x48);
            ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(reinterpret_cast<void*>(LayerHandle(shader, entries[layer]))), nullptr);
            colours[layer * 4] = 0.0f;
            colours[layer * 4 + 1] = 0.0f;
            colours[layer * 4 + 2] = 0.0f;
            colours[layer * 4 + 3] = 0.0f;
            ++layer;
        } while (layer < 4);
    }
}

void PanelPassRenderer::Draw(void* shader, Workspace& work) {
    void* fx;
    ::nfs::render::AlphaState::SetTest(0, 0);
    ::nfs::render::AlphaState::Commit();
    if (At<int>(shader, 0x4) == 0xb) {
        fx = At<void*>(shader, 0x48);
        ::nfs::platform::render::MaterialSetVectorArray(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(reinterpret_cast<void*>(At<unsigned>(At<unsigned char*>(shader, 0x44), 0x59c))), work.colours, 4);
    }
    unsigned char* const current = Global<unsigned char*>(NFS_AT(bss_00982C80));
    ::nfs::render::RenderState::ForgetVertexBuffer();
    fx = At<void*>(current, 0x48);
    ::nfs::platform::render::CommitMaterial(static_cast<::nfs::platform::render::Material*>(fx));
    void* const device = NFS_OBJ(bss_00982BDC, .field_00);
    ::nfs::platform::render::SubmitVertices(device, ::nfs::platform::render::gpu::Primitive::TriangleFan, 4u, work.quad, 0x30);
    fx = At<void*>(shader, 0x48);
    ::nfs::platform::render::EndMaterialPass(static_cast<::nfs::platform::render::Material*>(fx));
    Slot<EffectCallback>(shader, 0x8)(shader);
    fx = At<void*>(shader, 0x48);
    ::nfs::platform::render::EndMaterial(static_cast<::nfs::platform::render::Material*>(fx));
}

long PanelPassRenderer::RestoreView(Workspace& work) {
    unsigned char* const view = Global<unsigned char*>(NFS_AT(bss_00982A20));
    Global<unsigned char*>(NFS_AT(bss_00982C80)) = nullptr;
    ::nfs::render::EffectDrawQueue::SortAndFlush();
    void* device = NFS_OBJ(bss_00982BDC, .field_00);
    ::nfs::platform::render::SetRenderTarget(device, 0, At<void*>(view, 0x8));
    device = NFS_OBJ(bss_00982BDC, .field_00);
    ::nfs::platform::render::SetDepthSurface(device, reinterpret_cast<void*>(At<unsigned>(view, 0xc)));
    auto& viewport = work.layers.viewport;
    viewport.width = At<unsigned>(view, 0x14);
    viewport.height = At<unsigned>(view, 0x18);
    viewport.x = 0;
    viewport.y = 0;
    viewport.nearDepth = 0.0f;
    viewport.farDepth = 1.0f;
    device = NFS_OBJ(bss_00982BDC, .field_00);
    const long answer =
        ::nfs::platform::render::SetViewport(device, viewport);
    Global<unsigned char*>(NFS_AT(bss_00982A20)) = view;
    Global<unsigned char*>(NFS_AT(bss_00982C80)) = nullptr;
    return answer;
}

struct PanelPassRendererEntries {
    __attribute__((used, noinline)) static long Render(void* arguments) {
        return PanelPassRenderer::RenderBorrowed(
            *static_cast<PanelPassRenderer::RenderArguments*>(arguments));
    }
};

__attribute__((naked, noinline)) long Draw_6d3b80(
    [[maybe_unused]] void* surface, [[maybe_unused]] int mode,
    [[maybe_unused]] void** textures, [[maybe_unused]] const unsigned* tints,
    [[maybe_unused]] unsigned blend, [[maybe_unused]] unsigned source,
    [[maybe_unused]] unsigned destination, [[maybe_unused]] unsigned word) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&PanelPassRendererEntries::Render));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006d3b80, nfs::render::Draw_6d3b80);
NFS_DIAGNOSTIC_CODE(0x006d3b80, nfs::render::Draw_6d3b80);
#endif
