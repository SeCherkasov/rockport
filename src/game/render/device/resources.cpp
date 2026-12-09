#include "game/render/textures/surface_binding.h"
#include "game/render/textures/postprocess_targets.h"
#include "game/render/shaders/shader_texture_state.h"
#include "game/render/textures/cube_map_targets.h"
#include "game/render/textures/road_reflection_targets.h"
#include "game/render/lighting/shadow_targets.h"
#include "game/render/device/resources.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/render.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
namespace {

// Clear only a slot that held a reference, after the callback has finished.
void ReleaseAndClear(void** slot) {
    void* const held = *slot;
    if (held != nullptr) {
        platform::render::ReleaseObject(held);
        *slot = nullptr;
    }
}

// Unlike ReleaseAndClear twice, both clears follow both callbacks and occur
// even when a slot was null. The second value must be read after the first call.
void ReleaseThenClearPair(void** first, void** second) {
    void* const held = *first;
    if (held != nullptr) platform::render::ReleaseObject(held);
    void* const partner = *second;
    if (partner != nullptr) platform::render::ReleaseObject(partner);
    *first = nullptr;
    *second = nullptr;
}

void ReleaseCoupledObjects() {
    void** const first = OpaqueAt<void*>(NFS_AT(bss_00982C64));
    void* const held = *first;
    if (held == nullptr) return;
    platform::render::ReleaseObject(held);
    void** const second = OpaqueAt<void*>(NFS_AT(bss_00982C68));
    void* const partner = *second;
    *first = nullptr;
    // The first slot alone gates both releases; the partner has no null test.
    platform::render::ReleaseObject(partner);
    *second = nullptr;
}

}  // namespace

void DeviceResources::ReleaseRenderResources() {
    auto* const records = Opaque(SurfaceBindings::Data());
    for (unsigned index = 0; index < SurfaceBindings::kCount; ++index) {
        SurfaceBinding& record = records[index];
        record.index = static_cast<int>(index);
        // Only the first record releases its depth surface, without clearing it.
        if (index == 0) platform::render::ReleaseObject(record.depth);
    }

    CubeMapTargetSlots& cube = CubeMapTargets::Slots();
    CubeMapTargets::ReleaseSamplingSnapshot();
    void** const slots = Opaque(&cube.depthSurfaces[0]);
    for (unsigned index = 0; index < CubeMapTargetSlots::FaceCount; ++index)
        ReleaseAndClear(slots + index);
    ReleaseAndClear(&cube.renderTexture);

    // The order is observable through Release callbacks. Fetch each slot's
    // current value on its turn rather than capturing all interface values.
    ReleaseAndClear(OpaqueAt<void*>(NFS_AT(bss_00982A24)));
    ReleaseAndClear(OpaqueAt<void*>(NFS_AT(bss_00982A28)));
    ReleaseAndClear(OpaqueAt<void*>(NFS_AT(bss_00982A2C)));

    auto& reflection = RoadReflectionTargets::Slots();
    ReleaseAndClear(Opaque(&reflection.depthSurface));
    ReleaseAndClear(Opaque(&reflection.primarySurface));
    ReleaseAndClear(Opaque(&reflection.primaryTexture));
    ReleaseAndClear(Opaque(&reflection.secondarySurface));
    ReleaseAndClear(Opaque(&reflection.secondaryTexture));

    static const unsigned singleSlots[] = {
        NFS_AT(bss_00982A84), NFS_AT(bss_00982A80), NFS_AT(bss_00982A7C),
    };
    for (unsigned address : singleSlots) ReleaseAndClear(OpaqueAt<void*>(address));
    ShadowTargets::ReleaseAndClearReferences();
}

void DeviceResources::ReleaseDeviceObjects() {
    void** const first = OpaqueAt<void*>(shader_texture_state::SurfaceAddress());
    void** const second = OpaqueAt<void*>(shader_texture_state::TextureAddress());
    for (unsigned index = 0; index < 2; ++index) {
        ReleaseThenClearPair(first + index, second + index);
    }

    void** const surfaces = Opaque(PostprocessTargets::ReducedSurfaces());
    void** const textures = Opaque(PostprocessTargets::ReducedTextures());
    for (unsigned index = 0; index < PostprocessTargets::ReducedCount; ++index) {
        ReleaseAndClear(surfaces + index);
        ReleaseAndClear(textures + index);
    }

    ReleaseAndClear(OpaqueAt<void*>(NFS_AT(bss_00982960)));
    ReleaseAndClear(OpaqueAt<void*>(NFS_AT(bss_0093E7BC)));
    ReleaseAndClear(OpaqueAt<void*>(NFS_AT(bss_0093E7B8)));
    ReleaseCoupledObjects();
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006bd620, nfs::render::DeviceResources::ReleaseRenderResources);
NFS_DIAGNOSTIC_CODE(0x006bd620, nfs::render::DeviceResources::ReleaseRenderResources);
NFS_BIND_CODE(0x006c3360, nfs::render::DeviceResources::ReleaseDeviceObjects);
NFS_DIAGNOSTIC_CODE(0x006c3360, nfs::render::DeviceResources::ReleaseDeviceObjects);
