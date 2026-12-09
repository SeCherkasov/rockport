#include "platform/render/materials.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/camera_support_tables.h"
#include "game/render/scene/sky_rotation_storage.h"
#include "game/render/scene/sky_environment.h"
#include "game/render/shaders/shader_registry.h"
#include "game/render/scene/sky_renderer.h"
#include "game/render/models/scene_model.h"
#include "game/render/passes/effect_draw_queue.h"
#include "game/render/scene/model_renderer.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/scene/scene_view.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void* eCreateRotationZ(float* result, unsigned angle);
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
void* NFS_STDCALL MatrixMultiply_7e7d5e(void* out, const void* first, const void* second);
}  // namespace nfs::render

namespace nfs::render {
namespace {

template <class T>
inline volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline float Bits(unsigned pattern) {
    return __builtin_bit_cast(float, pattern);
}

inline long double Wide(float value) { return value; }

// One `fstp` of the original into four bytes. Naming a local `float` is not a
// narrowing at -O3 when the expression is made of floats; the volatile slot is
// the only thing that always narrows.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

inline int Truncate(long double value) { return static_cast<int>(value); }

inline void ResetTransform(SkyTransform& transform) {
    for (unsigned i = 0; i != 16; ++i)
        transform.cells[i] = i % 5 == 0 ? 1.0f : 0.0f;
}

inline void PlaceTransform(SkyTransform& transform, float x, float y, float z) {
    transform.cells[12] = x;
    transform.cells[13] = y;
    transform.cells[14] = z;
}

inline void ScaleTransform(SkyTransform& transform, long double factor, float lift) {
    transform.cells[0] = Narrow(Wide(transform.cells[0]) * factor);
    transform.cells[5] = Narrow(Wide(transform.cells[5]) * factor);
    transform.cells[10] = Narrow(factor * transform.cells[10]);
    transform.cells[14] = Narrow(Wide(transform.cells[14]) + lift);
}

inline void RotateTransform(SkyTransform& transform, unsigned angle) {
    float rotation[16];
    math::eCreateRotationZ(rotation, angle);
    MatrixMultiply_7e7d5e(&transform, rotation, &transform);
}

struct LayerStyle {
    float scale = 1.0f;
    float lift = 0.0f;
    bool rotates = false;
};

LayerStyle ConfigureLayer(int mode) {
    LayerStyle style;
    if (mode == 1) {
        style.scale = Bits(0x3f666666u);
    } else if (mode == 2) {
        style.scale = Bits(0x3f4ccccdu);
        style.rotates = true;
    } else if (mode == 4) {
        style.scale = Bits(0x3d75c28fu);
        SkyEnvironment::ModelTransform().cells[10] = -1.0f;
        style.lift = 130.0f;
        style.rotates = true;
    }
    return style;
}

bool ApplyLayerColour(SceneView* view, int mode, const volatile float& weight) {
    if (At<unsigned char>(ShaderRegistry::ReadVolatile(19), 0x40) != 0)
        return true;
    SkyEnvironment::SelectTextures(mode);
    float channels[4];
    SkyEnvironment::BlendColour(view, mode, &channels[0], &channels[1],
                       &channels[2], &channels[3]);
    // Only the leading channel stays extended until integer conversion.
    const long double leading = Wide(channels[0]) * weight;
    channels[1] = Narrow(Wide(channels[1]) * weight);
    channels[2] = Narrow(Wide(channels[2]) * weight);
    if (mode == 2 && channels[3] == 0.0f) return false;

    const float full = Constant(NFS_AT(sharedUnsignedByteMaximum));
    void* const effect = At<void*>(ShaderRegistry::ReadVolatile(21), 0x48);
    unsigned packed = static_cast<unsigned>(Truncate(leading * full)) & 0xffu;
    packed |= static_cast<unsigned>(Truncate(Wide(channels[3]) * full)) << 8;
    packed <<= 8;
    packed |= static_cast<unsigned>(Truncate(Wide(channels[1]) * full)) & 0xffu;
    packed <<= 8;
    packed |= static_cast<unsigned>(Truncate(Wide(channels[2]) * full)) & 0xffu;
    void* const handle = At<void*>(
        At<void*>(ShaderRegistry::ReadVolatile(21), 0x44), 0x45c);
    platform::render::MaterialSetInt(static_cast<::nfs::platform::render::Material*>(effect),static_cast<::nfs::platform::render::MaterialParameter*>(handle), packed);
    return true;
}

}  // namespace

void SkyRenderer::PrepareLayerArguments(SceneView* subject, int mode, const volatile float& weight) {
    if (Global<unsigned char>(NFS_AT(bss_00982BCC)) == 0u) {
        return;
    }

    const float seed = Bits(Global<unsigned>(NFS_AT(bss_00925970)));
    void* const anchor = subject->camera;
    const float anchor_x = At<float>(anchor, 0x40u);
    const float anchor_y = At<float>(anchor, 0x44u);
    const float anchor_z = At<float>(anchor, 0x48u);

    auto& transform = SkyEnvironment::ModelTransform();
    ResetTransform(transform);
    const int kind = subject->index;
    LayerStyle style = ConfigureLayer(mode);

    if (kind >= 0x12 && kind <= 0x17) {
        style.scale = Bits(0x3bd4fdf4u);
        if (Global<unsigned>(NFS_AT(data_008F9364)) == 0u) {
            return;
        }
    } else if (kind == 3) {
        style.scale = Bits(0x3cf5c28fu);
    }

    PlaceTransform(transform, anchor_x, anchor_y, anchor_z);
    if (!ApplyLayerColour(subject, mode, weight)) return;

    if (kind >= 1 && kind <= 3) {
        if (NFS_OBJ(data_008F9360) == 0u) return;
        const long double factor = Wide(NFS_OBJ(data_008F935C)) * style.scale;
        ScaleTransform(transform, factor, style.lift);
        if (style.rotates) {
            const int ticks = Truncate(Wide(seed) * Constant(NFS_AT(sharedFloat300)));
            const auto angle = static_cast<unsigned short>(
                Global<unsigned short>(::nfs::render::SkyRotationAngleAddress()) +
                static_cast<unsigned short>(ticks));
            Global<unsigned short>(::nfs::render::SkyRotationAngleAddress()) = angle;
            RotateTransform(transform, angle);
        }
    } else {
        ScaleTransform(transform, style.scale, style.lift);
    }

    ::nfs::render::ModelRenderer::PrepareVisibleElements(
        subject,
        &SceneModel::Sky(),
        &transform,
        nullptr,
        0x20000,
        nullptr);
}


void SkyRenderer::PrepareLayer(SceneView* view, int mode, float weight) {
    PrepareLayerArguments(view, mode, weight);
}

void SkyRenderer::DrawLayers(SceneView* view, float blend, int mode) {
    // Match the original save/read order around the blend store (0x6DE210).
    const unsigned keptF8 = Global<unsigned>(NFS_AT(data_008FADF8));
    const unsigned keptFC = Global<unsigned>(NFS_AT(data_008FADFC));
    const unsigned keptE0 = Global<unsigned>(NFS_AT(data_008FADE0));
    Global<unsigned>(NFS_AT(data_008FADE0)) = __builtin_bit_cast(unsigned, blend);
    const bool singleLayer = At<unsigned char>(ShaderRegistry::ReadVolatile(19), 0x40) != 0;
    const unsigned keptF0 = Global<unsigned>(NFS_AT(data_008FADF0));
    const unsigned keptF4 = Global<unsigned>(NFS_AT(data_008FADF4));

    const auto draw = [view](int layer, float weight) {
        PrepareLayer(view, layer, weight);
        EffectDrawQueue::SortAndFlush();
    };
    if (singleLayer) {
        draw(mode, blend);
    } else if (mode == 0) {
        draw(0, blend);
        draw(1, blend);
        draw(2, blend);
    } else if (mode == 4) {
        draw(4, blend);
    } else if (mode == 3) {
        draw(3, 0.5f);
    }

    Global<unsigned>(NFS_AT(data_008FADF4)) = keptF4;
    Global<unsigned>(NFS_AT(data_008FADF0)) = keptF0;
    Global<unsigned>(NFS_AT(data_008FADF8)) = keptF8;
    Global<unsigned>(NFS_AT(data_008FADFC)) = keptFC;
    Global<unsigned>(NFS_AT(data_008FADE0)) = keptE0;
}

struct SkyRendererEntries {
    __attribute__((used, noinline)) static void Prepare(SceneView* view, int mode,
                                                        const volatile float& weight) {
        SkyRenderer::PrepareLayerArguments(view, mode, weight);
    }
};

// Native reloads the physical weight cell after the texture and colour callbacks.
__attribute__((naked, noinline)) void ComposeAndSubmit_6db310(
        [[maybe_unused]] SceneView* view, [[maybe_unused]] int mode,
        [[maybe_unused]] float weight) {
    asm volatile("lea 12(%%esp),%%eax\n\tpush %%eax\n\t"
                 "push 12(%%esp)\n\tpush 12(%%esp)\n\tcall %P0\n\t"
                 "lea 12(%%esp),%%esp\n\tret"
                 :: "i"(&SkyRendererEntries::Prepare));
}

void RunDrawModes_6de210(SceneView* view, float blend, int mode) {
    SkyRenderer::DrawLayers(view, blend, mode);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006db310, nfs::render::ComposeAndSubmit_6db310);
NFS_DIAGNOSTIC_CODE(0x006db310, nfs::render::ComposeAndSubmit_6db310);
NFS_BIND_CODE(0x006de210, nfs::render::RunDrawModes_6de210);
NFS_DIAGNOSTIC_CODE(0x006de210, nfs::render::RunDrawModes_6de210);
