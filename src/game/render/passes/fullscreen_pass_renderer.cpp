#if !defined(__x86_64__)
#include "game/render/shaders/xbox360_parameters.h"
#include "platform/render_gpu.h"
#include "platform/render/materials.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/render/device/render_state.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/scene/frame_matrices.h"
#include "game/render/shaders/alpha_state.h"
#include "game/render/passes/fullscreen_pass_renderer.h"
#include "game/render/passes/effect_draw_queue.h"
#include "game/render/scene/scene_view.h"
#include "game/render/textures/postprocess_targets.h"
#include "platform/render.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

void* NFS_STDCALL MatrixMultiply_7e7d5e(void* out, const void* first,
                                      const void* second);

struct __attribute__((may_alias)) FullscreenPassRenderer::RenderArguments {
    void* volatile target;
    void* volatile texture;
    unsigned volatile mode;
    unsigned volatile blend;
    unsigned volatile source;
    unsigned volatile destination;
    unsigned volatile pass;
};

struct __attribute__((may_alias)) FullscreenPassRenderer::TapArguments {
    void* volatile target;
    void* volatile texture;
    int volatile count;
    const FullscreenTap* volatile taps;
    int volatile mode;
};

struct __attribute__((may_alias)) FullscreenPassRenderer::FourTapArguments {
    void* volatile target;
    void* volatile texture;
    int volatile count;
    const unsigned* volatile vectorWords;
    const float* volatile rectangle;
};

namespace {

template <class T>
volatile T& Field(const void* base, unsigned offset = 0) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        const_cast<unsigned char*>(static_cast<const unsigned char*>(base)) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    return Field<T>(reinterpret_cast<void*>(address));
}

struct TapLevelCurve {
    float fadingBias;
    float fadingScale;
    float steadyBias;
    float steadyScale;
};
static_assert(sizeof(TapLevelCurve) == 16);

const volatile TapLevelCurve& TapLevelParameters() {
    static constinit const volatile TapLevelCurve parameters{0.3f, 0.2f, 0.35f, 0.5f};
    return parameters;
}

const float* TapLevelVector() {
    static constexpr float vector[4]{0.5f, 0.5f, 0.5f, 0.5f};
    return vector;
}

// Both fans share this prefix. Texture coordinates remain individual float
// sinks; arithmetic which feeds several vertices stays extended until then.
struct __attribute__((may_alias)) Vertex {
    float volatile x, y, z;
    unsigned volatile colour;
    float volatile u, v;
};
struct __attribute__((may_alias)) TapVertex {
    float volatile x, y, z;
    unsigned volatile colour;
    float volatile uv[8];
};
static_assert(sizeof(Vertex) == 0x18);
static_assert(sizeof(TapVertex) == 0x30);

union SampleCell { unsigned passes; float stepV; };
union ParameterViewport {
    unsigned vector[4];
    ::nfs::platform::render::gpu::Viewport viewport;
};
union TapSlotsViewport {
    unsigned slots[4];
    ::nfs::platform::render::gpu::Viewport viewport;
};

float Narrow(long double value) {
    float result;
    asm volatile("fstps %0" : "=m"(result) : "t"(value) : "st", "memory");
    return result;
}

long double Wide(float value) { return static_cast<long double>(value); }
long double One() { return Wide(Global<float>(NFS_AT(sharedUnitAndBaseInterface))); }

void* Device() { return Global<void*>(NFS_AT(bss_00982BDC)); }
void* Effect(void* owner) { return Field<void*>(owner, 0x48); }
void* Handle(void* owner, unsigned offset) {
    void* const handles = Field<void*>(owner, 0x44);
    return Field<void*>(handles, offset);
}

using EffectCallback = void NFS_THISCALL(void* self);
void Callback(void* owner, unsigned offset) {
    void* const table = Field<void*>(owner);
    ::nfs::CodeAt<EffectCallback>(Field<unsigned>(table, offset))(owner);
}

void BindTarget(void* target) {
    void* const device = Device();
    ::nfs::platform::render::SetRenderTarget(device, 0, target);
    ::nfs::platform::render::SetDepthSurface(Device(), nullptr);
}

void BeginEffect(void* owner, unsigned* passes) {
    Callback(owner, 4);
    void* const declaration = Field<void*>(owner, 0x4c);
    ::nfs::platform::render::SetVertexDeclaration(Device(), declaration);
    ::nfs::render::BeginMaterialWithXbox360Parameters(static_cast<::nfs::platform::render::Material*>(Effect(owner)),static_cast<unsigned*>(passes), 0);
}

void EndEffect(void* owner) {
    ::nfs::platform::render::EndMaterialPass(static_cast<::nfs::platform::render::Material*>(Effect(owner)));
    Callback(owner, 8);
    ::nfs::platform::render::EndMaterial(static_cast<::nfs::platform::render::Material*>(Effect(owner)));
}

void SetTexture(void* owner, unsigned offset, void* texture) {
    void* const effect = Effect(owner);
    void* const handle = Handle(owner, offset);
    ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(handle), texture);
}

void SetFloatWords(void* owner, unsigned offset, unsigned bits) {
    void* const effect = Effect(owner);
    void* const handle = Handle(owner, offset);
    ::nfs::platform::render::MaterialSetFloatWords(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(handle), bits);
}

void SetVector(void* owner, unsigned offset, const void* vector) {
    void* const effect = Effect(owner);
    void* const handle = Handle(owner, offset);
    ::nfs::platform::render::MaterialSetVector(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(handle), vector);
}

void SetVectors(void* owner, const unsigned* vectors) {
    void* const effect = Effect(owner);
    void* const handle = Handle(owner, 0x59c);
    ::nfs::platform::render::MaterialSetVectorArray(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(handle), vectors, 4);
}

void SetSampleCount(void* owner, unsigned samples) {
    void* const effect = Effect(owner);
    void* const handle = Handle(owner, 0x18c);
    ::nfs::platform::render::MaterialSetInt(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(handle), samples);
}

template <class V>
void PlaceCorners(V* quad, unsigned colour) {
    quad[0].x = -1.0f; quad[0].y = 1.0f; quad[0].z = 0.0f; quad[0].colour = colour;
    quad[1].x = 1.0f; quad[1].y = 1.0f; quad[1].z = 0.0f; quad[1].colour = colour;
    quad[2].x = 1.0f; quad[2].y = -1.0f; quad[2].z = 0.0f; quad[2].colour = colour;
    quad[3].x = -1.0f; quad[3].y = -1.0f; quad[3].z = 0.0f; quad[3].colour = colour;
}

void Identity(void* matrix) {
    for (unsigned i = 0; i < 16; ++i)
        Field<unsigned>(matrix, i * 4) = i % 5 == 0 ? 0x3f800000u : 0;
}

// The held view is captured before the queue callback and survives all device
// calls. The two native endings publish the final global cells in opposite order.
long RestoreView(::nfs::platform::render::gpu::Viewport& viewport, bool clearBeforePublish) {
    void* const view = Global<void*>(NFS_AT(bss_00982A20));
    Global<unsigned>(NFS_AT(bss_00982C80)) = 0;
    EffectDrawQueue::SortAndFlush();
    void* const target = Field<void*>(view, 8);
    ::nfs::platform::render::SetRenderTarget(Device(), 0, target);
    void* const depth = Field<void*>(view, 0xc);
    ::nfs::platform::render::SetDepthSurface(Device(), depth);
    const unsigned width = Field<unsigned>(view, 0x14);
    const unsigned height = Field<unsigned>(view, 0x18);
    viewport.width = width;
    viewport.height = height;
    viewport.x = 0;
    viewport.y = 0;
    viewport.nearDepth = 0.0f;
    viewport.farDepth = 1.0f;
    const long result = ::nfs::platform::render::SetViewport(Device(), viewport);
    if (clearBeforePublish) Global<unsigned>(NFS_AT(bss_00982C80)) = 0;
    Global<void*>(NFS_AT(bss_00982A20)) = view;
    if (!clearBeforePublish) Global<unsigned>(NFS_AT(bss_00982C80)) = 0;
    return result;
}

void CommitCurrentEffect() {
    void* const current = Global<void*>(NFS_AT(bss_00982C80));
    ::nfs::platform::render::CommitMaterial(static_cast<::nfs::platform::render::Material*>(Effect(current)));
}

}  // namespace

// These are prefixes of the native stack workspaces, not resource layouts.
// Every callback-visible output cell keeps its original overlap with later
// parameters: sample/stepV, vector/viewport, and slot numbers/viewport.
struct FullscreenPassRenderer::Workspace {
    unsigned char unknown00[0x10];
    SampleCell sample;
    float stepU;
    ParameterViewport parameters;
    unsigned identity[16];
    Vertex quad[4];
};
struct FullscreenPassRenderer::TapWorkspace {
    unsigned char unknown00[0x10];
    SampleCell sample;
    float stepUOrTexelUOrLevel;
    float texelV;
    TapSlotsViewport slots;
    TapVertex quad[4];
    ::nfs::platform::render::ImageInfo targetDescription;
    unsigned targetDescriptionPadding[5];
    ::nfs::platform::render::ImageInfo textureDescription;
    unsigned textureDescriptionPadding[5];
    unsigned vectors[16];
};
struct FullscreenPassRenderer::FourTapWorkspace {
    unsigned char unknown00[0x10];
    TapSlotsViewport slots;
    TapVertex quad[4];
    unsigned passes;
    unsigned vectors[16];
    ::nfs::platform::render::ImageInfo targetDescription;
    unsigned targetDescriptionPadding[5];
};

long FullscreenPassRenderer::Render(void* target, void* texture, unsigned mode,
        unsigned blend, unsigned source, unsigned destination, unsigned pass) {
    RenderArguments arguments{target, texture, mode, blend, source, destination, pass};
    return RenderBorrowed(arguments);
}

long FullscreenPassRenderer::RenderBorrowed(RenderArguments& arguments) {
    static_assert(sizeof(RenderArguments) == 28);
    static_assert(__builtin_offsetof(Workspace, sample) == 0x10);
    static_assert(__builtin_offsetof(Workspace, parameters) == 0x18);
    static_assert(__builtin_offsetof(Workspace, identity) == 0x30);
    static_assert(__builtin_offsetof(Workspace, quad) == 0x70);
    alignas(16) Workspace work;
    void* const target = arguments.target;
    if (target != nullptr) BindTarget(target);

    const long double width = Global<int>(NFS_AT(bss_00982BE4));
    const long double horizontal = Wide(Global<float>(NFS_AT(sharedFloatNegativeHalf))) / width;
    const unsigned mode = arguments.mode;
    void* const effect = ShaderRegistry::ReadVolatile(mode);
    PlaceCorners(work.quad, 0xff7f7f7fu);
    Global<void*>(NFS_AT(bss_00982C80)) = effect;
    Field<float>(&work.stepU) = Narrow(horizontal);
    const long double height = Global<int>(NFS_AT(bss_00982BE8));
    Field<float>(&work.sample) = Narrow(Wide(Global<float>(NFS_AT(sharedFloatNegativeHalf))) / height);
    BuildQuad(work);
    BeginEffect(effect, &work.sample.passes);
    SetTexture(effect, 0x2a4, arguments.texture);
    ConfigureParameters(effect, mode, work);

    const unsigned destination = arguments.destination;
    const unsigned source = arguments.source;
    const unsigned blend = arguments.blend;
    ::nfs::render::AlphaState::SetBlend(blend, source, destination);
    ::nfs::render::AlphaState::SetTest(0, 0);
    ::nfs::render::AlphaState::Commit();
    const unsigned pass = arguments.pass;
    ::nfs::render::RenderState::ForgetVertexBuffer();
    ::nfs::platform::render::BeginMaterialPass(static_cast<::nfs::platform::render::Material*>(Effect(effect)), pass);
    CommitCurrentEffect();
    ::nfs::platform::render::SubmitVertices(Device(), ::nfs::platform::render::gpu::Primitive::TriangleFan, 4u, work.quad, sizeof(Vertex));
    EndEffect(effect);
    return RestoreView(work.parameters.viewport, true);
}

void FullscreenPassRenderer::BuildQuad(Workspace& work) {
    const long double nearU = -Wide(Field<float>(&work.stepU));
    work.quad[0].u = Narrow(nearU);
    const long double nearV = -Wide(Field<float>(&work.sample));
    work.quad[0].v = Narrow(nearV);
    const long double farU = One() - Wide(Field<float>(&work.stepU));
    work.quad[1].u = Narrow(farU);
    work.quad[1].v = Narrow(nearV);
    work.quad[2].u = Narrow(farU);
    const long double farV = One() - Wide(Field<float>(&work.sample));
    work.quad[2].v = Narrow(farV);
    work.quad[3].u = Narrow(nearU);
    work.quad[3].v = Narrow(farV);
}

void FullscreenPassRenderer::ConfigureParameters(void* effect, unsigned mode,
        Workspace& work) {
    if (mode == 0xd) {
        SetTexture(effect, 0x72c, Global<void*>(NFS_AT(bss_0098298C)));
        SetTexture(effect, 0xa9c, PostprocessTargets::ColourRamp());
        const long double scale = Wide(Global<float>(NFS_AT(data_008F94D0)));
        const long double x = scale * Wide(Global<float>(NFS_AT(data_008F94C0)));
        const unsigned level = Global<unsigned>(NFS_AT(bss_0093E00C));
        const unsigned w = Global<unsigned>(NFS_AT(data_008F94EC));
        void* const handles = Field<void*>(effect, 0x44);
        Field<float>(work.parameters.vector) = Narrow(x);
        const long double yInput = Wide(Global<float>(NFS_AT(data_008F94C4)));
        Field<unsigned>(work.parameters.vector, 12) = w;
        const long double y = yInput * Wide(Global<float>(NFS_AT(data_008F94D0)));
        void* const fx = Effect(effect);
        Field<float>(work.parameters.vector, 4) = Narrow(y);
        const long double z = Wide(Global<float>(NFS_AT(data_008F94C8))) *
            Wide(Global<float>(NFS_AT(data_008F94D0)));
        Field<float>(work.parameters.vector, 8) = Narrow(z);
        void* const levelHandle = Field<void*>(handles, 0x4d4);
        ::nfs::platform::render::MaterialSetFloatWords(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(levelHandle), level);
        void* const fixedHandle = Handle(effect, 0xb3c);
        ::nfs::platform::render::MaterialSetFloatWords(static_cast<::nfs::platform::render::Material*>(Effect(effect)),static_cast<::nfs::platform::render::MaterialParameter*>(fixedHandle), 0x3ecccccdu);
        SetVector(effect, 0xf24, work.parameters.vector);
    } else if (mode == 0) {
        auto* const current = Global<SceneView*>(NFS_AT(bss_00982A20));
        Identity(work.identity);
        const unsigned index = static_cast<unsigned>(current->index);
        auto* const view = SceneViewRegistry::Get(index);
        auto* const matrices = static_cast<unsigned char*>(view->platform);
        Identity(matrices);
        Identity(matrices + 0x40);
        MatrixMultiply_7e7d5e(matrices + 0x80, matrices, matrices + 0x40);
        const unsigned uploadIndex = static_cast<unsigned>(view->index);
        Global<unsigned>(NFS_AT(data_008FAE9C)) = 0xffffffffu;
        FrameMatrices::Publish(work.identity, uploadIndex);
    }
}

long FullscreenPassRenderer::RenderTaps(void* target, void* texture, int count,
        const FullscreenTap* taps, int mode) {
    TapArguments arguments{target, texture, count, taps, mode};
    return RenderTapsBorrowed(arguments);
}

long FullscreenPassRenderer::RenderTapsBorrowed(TapArguments& arguments) {
    static_assert(sizeof(TapArguments) == 20);
    static_assert(__builtin_offsetof(TapWorkspace, slots) == 0x1c);
    static_assert(__builtin_offsetof(TapWorkspace, quad) == 0x34);
    static_assert(__builtin_offsetof(TapWorkspace, targetDescription) == 0xf4);
    static_assert(__builtin_offsetof(TapWorkspace, textureDescription) == 0x114);
    static_assert(__builtin_offsetof(TapWorkspace, vectors) == 0x134);
    alignas(16) TapWorkspace work;
    void* const target = arguments.target;
    ::nfs::platform::render::GetSurfaceInfo(target, &work.targetDescription);
    BindTarget(target);
    const unsigned samples = Global<unsigned char>(NFS_AT(bss_00982C51)) != 0 ? 8u : 15u;
    SetSampleCount(ShaderRegistry::ReadVolatile(11), samples);

    const long double width = work.targetDescription.size.width;
    PlaceCorners(work.quad, 0xffffffffu);
    const long double horizontal = Wide(Global<float>(NFS_AT(sharedFloatNegativeHalf))) / width;
    Field<float>(&work.stepUOrTexelUOrLevel) = Narrow(horizontal);
    const long double height = work.targetDescription.size.height;
    const long double vertical = Wide(Global<float>(NFS_AT(sharedFloatNegativeHalf))) / height;
    const int mode = arguments.mode;
    Field<float>(&work.sample) = Narrow(vertical);
    BuildTapQuad(work);
    void* effect;
    const int heldCount = BeginTapPass(arguments, work, mode, effect);
    ConfigureTaps(arguments, work, effect, heldCount);
    ConfigureTapLevel(effect, work);

    ::nfs::render::AlphaState::SetBlend(0, 5, 6);
    ::nfs::render::AlphaState::Commit();
    // Native captures the current owner before clearing this independent cell.
    void* const current = Global<void*>(NFS_AT(bss_00982C80));
    ::nfs::render::RenderState::ForgetVertexBuffer();
    ::nfs::platform::render::CommitMaterial(static_cast<::nfs::platform::render::Material*>(Effect(current)));
    ::nfs::platform::render::SubmitVertices(Device(), ::nfs::platform::render::gpu::Primitive::TriangleFan, 4u, work.quad, sizeof(TapVertex));
    EndEffect(effect);
    return RestoreView(work.slots.viewport, false);
}

void FullscreenPassRenderer::BuildTapQuad(TapWorkspace& work) {
    const long double nearU = -Wide(Field<float>(&work.stepUOrTexelUOrLevel));
    work.quad[0].uv[0] = Narrow(nearU);
    const long double nearV = -Wide(Field<float>(&work.sample));
    work.quad[0].uv[1] = Narrow(nearV);
    const long double farU = One() - Wide(Field<float>(&work.stepUOrTexelUOrLevel));
    work.quad[1].uv[0] = Narrow(farU);
    work.quad[1].uv[1] = Narrow(nearV);
    work.quad[2].uv[0] = Narrow(farU);
    const long double farV = One() - Wide(Field<float>(&work.sample));
    Field<float>(&work.sample) = Narrow(farV);
    work.quad[2].uv[1] = Narrow(farV);
    work.quad[3].uv[0] = Narrow(nearU);
    work.quad[3].uv[1] = Narrow(farV);
    for (unsigned pair = 1; pair < 4; ++pair) {
        work.quad[0].uv[pair * 2] = Narrow(nearU);
        work.quad[0].uv[pair * 2 + 1] = Narrow(nearV);
        work.quad[1].uv[pair * 2] = Narrow(farU);
        work.quad[1].uv[pair * 2 + 1] = Narrow(nearV);
        work.quad[2].uv[pair * 2] = Narrow(farU);
        work.quad[2].uv[pair * 2 + 1] = Narrow(farV);
        work.quad[3].uv[pair * 2] = Narrow(nearU);
        work.quad[3].uv[pair * 2 + 1] = Narrow(farV);
    }
}

int FullscreenPassRenderer::BeginTapPass(TapArguments& arguments,
        TapWorkspace& work, int mode, void*& effect) {
    effect = ShaderRegistry::ReadVolatile(mode == 1 ? 12u : 11u);
    Global<void*>(NFS_AT(bss_00982C80)) = effect;
    BeginEffect(effect, &work.sample.passes);
    if (mode != 1 && mode != 2 && mode != 3) {
        // 0x6d302e: default mode holds this count across BeginPass.
        const int count = arguments.count;
        ::nfs::platform::render::BeginMaterialPass(static_cast<::nfs::platform::render::Material*>(Effect(effect)), static_cast<unsigned>(count) - 1u);
        return count;
    }
    const unsigned pass = mode == 1 ? 0u : mode == 2 ? 4u : 5u;
    ::nfs::platform::render::BeginMaterialPass(static_cast<::nfs::platform::render::Material*>(Effect(effect)), pass);
    // 0x6d2f62/2fb8/2ffe: special modes capture it after BeginPass.
    return arguments.count;
}

void FullscreenPassRenderer::ConfigureTaps(TapArguments& arguments,
        TapWorkspace& work, void* effect, int heldCount) {
    void* const texture = arguments.texture;
    ::nfs::platform::render::GetTextureInfo(texture, 0, &work.textureDescription);
    const long double width = work.textureDescription.size.width;
    Field<float>(&work.stepUOrTexelUOrLevel) = Narrow(One() / width);
    const long double height = work.textureDescription.size.height;
    const long double vertical = One() / height;
    for (unsigned tap = 0; tap < 4; ++tap)
        Field<unsigned>(work.slots.slots, tap * 4) = 0x1fu + tap;
    Field<float>(&work.texelV) = Narrow(vertical);

    if (heldCount > 0) {
        const FullscreenTap* offset = arguments.taps;
        int tap = 0;
        do {
            void* const fx = Effect(effect);
            void* const freshTexture = arguments.texture;
            const unsigned slot = Field<unsigned>(work.slots.slots, static_cast<unsigned>(tap) * 4u);
            void* const handle = Handle(effect, slot * 0x28u + 0x24u);
            ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(handle), freshTexture);
            const long double du = Wide(Field<float>(&work.stepUOrTexelUOrLevel)) *
                Wide(Field<float>(offset, 4));
            const unsigned weight = Field<unsigned>(offset);
            Field<unsigned>(work.vectors, static_cast<unsigned>(tap) * 16u + 4) = weight;
            heldCount = arguments.count;
            Field<unsigned>(work.vectors, static_cast<unsigned>(tap) * 16u) = weight;
            Field<unsigned>(work.vectors, static_cast<unsigned>(tap) * 16u + 8) = weight;
            work.quad[0].uv[tap * 2] = Narrow(du + Wide(work.quad[0].uv[tap * 2]));
            Field<unsigned>(work.vectors, static_cast<unsigned>(tap) * 16u + 12) = weight;
            const long double dv = Wide(Field<float>(&work.texelV)) * Wide(Field<float>(offset, 8));
            work.quad[0].uv[tap * 2 + 1] = Narrow(dv + Wide(work.quad[0].uv[tap * 2 + 1]));
            work.quad[1].uv[tap * 2] = Narrow(du + Wide(work.quad[1].uv[tap * 2]));
            work.quad[1].uv[tap * 2 + 1] = Narrow(dv + Wide(work.quad[1].uv[tap * 2 + 1]));
            work.quad[2].uv[tap * 2] = Narrow(du + Wide(work.quad[2].uv[tap * 2]));
            work.quad[2].uv[tap * 2 + 1] = Narrow(dv + Wide(work.quad[2].uv[tap * 2 + 1]));
            work.quad[3].uv[tap * 2] = Narrow(du + Wide(work.quad[3].uv[tap * 2]));
            work.quad[3].uv[tap * 2 + 1] = Narrow(dv + Wide(work.quad[3].uv[tap * 2 + 1]));
            ++offset;
            ++tap;
        } while (tap < heldCount);
    }

    // Native starts this loop at the last reloaded count, not the loop cursor.
    for (int tap = heldCount; tap < 4; ++tap) {
        const unsigned slot = Field<unsigned>(work.slots.slots, static_cast<unsigned>(tap) * 4u);
        SetTexture(effect, slot * 0x28u + 0x24u, nullptr);
        for (unsigned component = 0; component < 4; ++component)
            Field<unsigned>(work.vectors, static_cast<unsigned>(tap) * 16u + component * 4u) = 0;
    }
    SetVectors(effect, work.vectors);
}

void FullscreenPassRenderer::ConfigureTapLevel(void* effect, TapWorkspace& work) {
    if (Field<unsigned>(effect, 4) != 0xc) return;
    SetVector(effect, 0x9fc, TapLevelVector());
    const volatile auto& curve = TapLevelParameters();
    void* const state = Global<void*>(NFS_AT(bss_00919650, 0x64));
    bool upperClamp = true;
    if (Field<unsigned>(state, 0x30) != 0) {
        const long double one = One();
        void* const source = Global<void*>(NFS_AT(bss_00919650, 0x68));
        const long double remaining = one - Wide(Field<float>(state, 0x140));
        const long double scale = Wide(curve.fadingScale) *
            Wide(Field<float>(source, 0x290)) + Wide(curve.fadingBias);
        const long double level = remaining * scale;
        Field<float>(&work.stepUOrTexelUOrLevel) = Narrow(level);
        if (level < Wide(Global<float>(NFS_AT(sharedFloatZero)))) {
            Field<unsigned>(&work.stepUOrTexelUOrLevel) = 0;
            upperClamp = false;
        }
    } else {
        const long double scale = Wide(curve.steadyScale);
        void* const source = Global<void*>(NFS_AT(bss_00919650, 0x68));
        const long double level = scale *
            Wide(Field<float>(source, 0x290)) + Wide(curve.steadyBias);
        Field<float>(&work.stepUOrTexelUOrLevel) = Narrow(level);
    }
    if (upperClamp && Wide(Field<float>(&work.stepUOrTexelUOrLevel)) > One())
        Field<unsigned>(&work.stepUOrTexelUOrLevel) = 0x3f800000u;
    SetFloatWords(effect, 0xa24, Field<unsigned>(&work.stepUOrTexelUOrLevel));
}

long FullscreenPassRenderer::RenderFourTaps(void* target, void* texture, int count,
        const unsigned* vectorWords, const float* rectangle) {
    FourTapArguments arguments{target, texture, count, vectorWords, rectangle};
    return RenderFourTapsBorrowed(arguments);
}

long FullscreenPassRenderer::RenderFourTapsBorrowed(FourTapArguments& arguments) {
    static_assert(sizeof(FourTapArguments) == 20);
    static_assert(__builtin_offsetof(FourTapWorkspace, slots) == 0x10);
    static_assert(__builtin_offsetof(FourTapWorkspace, quad) == 0x28);
    static_assert(__builtin_offsetof(FourTapWorkspace, passes) == 0xe8);
    static_assert(__builtin_offsetof(FourTapWorkspace, vectors) == 0xec);
    static_assert(__builtin_offsetof(FourTapWorkspace, targetDescription) == 0x12c);
    alignas(16) FourTapWorkspace work;
    void* const target = arguments.target;
    ::nfs::platform::render::GetSurfaceInfo(target, &work.targetDescription);
    BindTarget(target);
    void* const effect = BuildFourTapQuad(arguments, work);
    BeginEffect(effect, &work.passes);
    // 0x6d2aa2: this setting uses a freshly read owner, not the held owner.
    SetSampleCount(ShaderRegistry::ReadVolatile(11), 15);
    ConfigureFourTaps(arguments, work, effect);
    ::nfs::render::AlphaState::SetBlend(0, 5, 6);
    ::nfs::render::AlphaState::SetTest(0, 0);
    ::nfs::render::AlphaState::Commit();
    constexpr auto layout = ::nfs::platform::render::SurfaceVertexLayout::PositionColourFourUv2;
    void* const device = Device();
    ::nfs::render::RenderState::ForgetVertexBuffer();
    ::nfs::platform::render::SetSurfaceVertexLayout(device, layout);
    CommitCurrentEffect();
    const unsigned pass = static_cast<unsigned>(arguments.count) - 1u;
    ::nfs::platform::render::BeginMaterialPass(static_cast<::nfs::platform::render::Material*>(Effect(effect)), pass);
    ::nfs::platform::render::SubmitVertices(Device(), ::nfs::platform::render::gpu::Primitive::TriangleFan, 4u, work.quad, sizeof(TapVertex));
    EndEffect(effect);
    return RestoreView(work.slots.viewport, false);
}

void* FullscreenPassRenderer::BuildFourTapQuad(FourTapArguments& arguments,
        FourTapWorkspace& work) {
    const float* const rectangle = arguments.rectangle;
    const long double firstU = Wide(Field<float>(rectangle)) * Wide(Global<float>(NFS_AT(sharedFloatZero)));
    PlaceCorners(work.quad, 0xffffffffu);
    work.quad[0].uv[0] = Narrow(firstU);
    const long double firstV = Wide(Field<float>(rectangle, 4)) * Wide(Global<float>(NFS_AT(sharedFloatZero)));
    work.quad[0].uv[1] = Narrow(firstV);
    const long double farFirstU = One() - Wide(Field<float>(rectangle, 8)) * Wide(Global<float>(NFS_AT(sharedFloatZero)));
    work.quad[1].uv[0] = Narrow(farFirstU);
    work.quad[1].uv[1] = Narrow(firstV);
    work.quad[2].uv[0] = Narrow(farFirstU);
    const long double farFirstV = One() - Wide(Field<float>(rectangle, 12)) * Wide(Global<float>(NFS_AT(sharedFloatZero)));
    work.quad[2].uv[1] = Narrow(farFirstV);
    work.quad[3].uv[0] = Narrow(firstU);
    work.quad[3].uv[1] = Narrow(farFirstV);

    const long double secondU = -Wide(Field<float>(rectangle));
    work.quad[0].uv[2] = Narrow(secondU);
    const long double secondV = -Wide(Field<float>(rectangle, 4));
    work.quad[0].uv[3] = Narrow(secondV);
    const long double farSecondU = One() - Wide(Field<float>(rectangle, 8));
    work.quad[1].uv[2] = Narrow(farSecondU);
    work.quad[1].uv[3] = Narrow(secondV);
    work.quad[2].uv[2] = Narrow(farSecondU);
    const long double farSecondV = One() - Wide(Field<float>(rectangle, 12));
    work.quad[2].uv[3] = Narrow(farSecondV);
    work.quad[3].uv[2] = Narrow(secondU);
    work.quad[3].uv[3] = Narrow(farSecondV);

    const long double thirdU = Wide(Field<float>(rectangle)) * Wide(Global<float>(NFS_AT(earlySharedFloatNegativeTwo)));
    work.quad[0].uv[4] = Narrow(thirdU);
    const long double thirdInputV = Wide(Field<float>(rectangle, 4));
    void* const effect = ShaderRegistry::ReadVolatile(11);
    const long double thirdV = thirdInputV * Wide(Global<float>(NFS_AT(earlySharedFloatNegativeTwo)));
    work.quad[0].uv[5] = Narrow(thirdV);
    const long double thirdInputU = Wide(Field<float>(rectangle, 8));
    const long double farThirdU = One() - (thirdInputU + thirdInputU);
    work.quad[1].uv[4] = Narrow(farThirdU);
    work.quad[1].uv[5] = Narrow(thirdV);
    work.quad[2].uv[4] = Narrow(farThirdU);
    const long double thirdFarInputV = Wide(Field<float>(rectangle, 12));
    const long double farThirdV = One() - (thirdFarInputV + thirdFarInputV);
    work.quad[2].uv[5] = Narrow(farThirdV);
    work.quad[3].uv[4] = Narrow(thirdU);
    work.quad[3].uv[5] = Narrow(farThirdV);

    const long double fourthU = Wide(Field<float>(rectangle)) * Wide(Global<float>(NFS_AT(sharedFloatNegative3)));
    work.quad[0].uv[6] = Narrow(fourthU);
    const long double fourthV = Wide(Field<float>(rectangle, 4)) * Wide(Global<float>(NFS_AT(sharedFloatNegative3)));
    work.quad[0].uv[7] = Narrow(fourthV);
    const long double farFourthU = One() - Wide(Field<float>(rectangle, 8)) * Wide(Global<float>(NFS_AT(sharedFloat3)));
    work.quad[1].uv[6] = Narrow(farFourthU);
    work.quad[1].uv[7] = Narrow(fourthV);
    work.quad[2].uv[6] = Narrow(farFourthU);
    const long double fourthInputV = Wide(Field<float>(rectangle, 12));
    Global<void*>(NFS_AT(bss_00982C80)) = effect;
    const long double farFourthV = One() - fourthInputV * Wide(Global<float>(NFS_AT(sharedFloat3)));
    work.quad[2].uv[7] = Narrow(farFourthV);
    work.quad[3].uv[6] = Narrow(fourthU);
    work.quad[3].uv[7] = Narrow(farFourthV);
    return effect;
}

void FullscreenPassRenderer::ConfigureFourTaps(FourTapArguments& arguments,
        FourTapWorkspace& work, void* effect) {
    int heldCount = arguments.count;
    for (unsigned tap = 0; tap < 4; ++tap)
        Field<unsigned>(work.slots.slots, tap * 4) = 0x1fu + tap;
    if (heldCount > 0) {
        const unsigned* const vector = arguments.vectorWords;
        int tap = 0;
        do {
            void* const fx = Effect(effect);
            void* const texture = arguments.texture;
            const unsigned slot = Field<unsigned>(work.slots.slots, static_cast<unsigned>(tap) * 4u);
            void* const handle = Handle(effect, slot * 0x28u + 0x24u);
            ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(handle), texture);
            const unsigned x = Field<unsigned>(vector);
            const unsigned y = Field<unsigned>(vector, 4);
            const unsigned z = Field<unsigned>(vector, 8);
            Field<unsigned>(work.vectors, static_cast<unsigned>(tap) * 16u) = x;
            const unsigned w = Field<unsigned>(vector, 12);
            Field<unsigned>(work.vectors, static_cast<unsigned>(tap) * 16u + 4) = y;
            heldCount = arguments.count;
            Field<unsigned>(work.vectors, static_cast<unsigned>(tap) * 16u + 8) = z;
            Field<unsigned>(work.vectors, static_cast<unsigned>(tap) * 16u + 12) = w;
            ++tap;
        } while (tap < heldCount);
    }
    for (int tap = heldCount; tap < 4; ++tap) {
        void* const fx = Effect(effect);
        const unsigned slot = Field<unsigned>(work.slots.slots, static_cast<unsigned>(tap) * 4u);
        void* const handle = Handle(effect, slot * 0x28u + 0x24u);
        ::nfs::platform::render::MaterialSetTexture(static_cast<::nfs::platform::render::Material*>(fx),static_cast<::nfs::platform::render::MaterialParameter*>(handle), nullptr);
        for (unsigned component = 0; component < 4; ++component)
            Field<unsigned>(work.vectors, static_cast<unsigned>(tap) * 16u + component * 4u) = 0;
    }
    SetVectors(effect, work.vectors);
}

struct FullscreenPassRendererEntries {
    __attribute__((used, noinline)) static long Render(void* arguments) {
        return FullscreenPassRenderer::RenderBorrowed(
            *static_cast<FullscreenPassRenderer::RenderArguments*>(arguments));
    }
    __attribute__((used, noinline)) static long Taps(void* arguments) {
        return FullscreenPassRenderer::RenderTapsBorrowed(
            *static_cast<FullscreenPassRenderer::TapArguments*>(arguments));
    }
    __attribute__((used, noinline)) static long FourTaps(void* arguments) {
        return FullscreenPassRenderer::RenderFourTapsBorrowed(
            *static_cast<FullscreenPassRenderer::FourTapArguments*>(arguments));
    }
};

__attribute__((naked, noinline)) long DrawFullScreen_6d33b0(
        [[maybe_unused]] void* target, [[maybe_unused]] unsigned texture,
        [[maybe_unused]] unsigned mode, [[maybe_unused]] unsigned blend,
        [[maybe_unused]] unsigned source, [[maybe_unused]] unsigned destination,
        [[maybe_unused]] unsigned pass) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&FullscreenPassRendererEntries::Render));
}

__attribute__((naked, noinline)) long DrawTaps_6d2cd0(
        [[maybe_unused]] void* target, [[maybe_unused]] void* texture,
        [[maybe_unused]] int count, [[maybe_unused]] const unsigned char* offsets,
        [[maybe_unused]] int mode) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&FullscreenPassRendererEntries::Taps));
}

__attribute__((naked, noinline)) long DrawFourTaps_6d2840(
        [[maybe_unused]] void* target, [[maybe_unused]] unsigned texture,
        [[maybe_unused]] int count, [[maybe_unused]] const unsigned* vector,
        [[maybe_unused]] const float* rectangle) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&FullscreenPassRendererEntries::FourTaps));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006d33b0, nfs::render::DrawFullScreen_6d33b0);
NFS_DIAGNOSTIC_CODE(0x006d33b0, nfs::render::DrawFullScreen_6d33b0);
NFS_BIND_CODE(0x006d2cd0, nfs::render::DrawTaps_6d2cd0);
NFS_DIAGNOSTIC_CODE(0x006d2cd0, nfs::render::DrawTaps_6d2cd0);
NFS_BIND_CODE(0x006d2840, nfs::render::DrawFourTaps_6d2840);
NFS_DIAGNOSTIC_CODE(0x006d2840, nfs::render::DrawFourTaps_6d2840);
#endif
