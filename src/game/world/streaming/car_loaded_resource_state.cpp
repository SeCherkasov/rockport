#include "game/world/streaming/car_loaded_resource_state.h"
#include "core/hook.h"

namespace nfs::world {
namespace {
constexpr unsigned kLoaded = 2;
}  // namespace

int NFS_THISCALL CarLoadedResourceState::SkinIsComplete(
    const CarLoadedSkinState* skin) {
    if (skin->permanentState != kLoaded) {
        return 0;
    }
    if (skin->temporaryState != kLoaded) {
        return 0;
    }
    return skin->compositeReady != 0 ? 1 : 0;
}

int NFS_STDCALL CarLoadedResourceState::IsComplete(
    const CarLoadedResourceLinks* resources) {
    // Read each next link only after the preceding stage is complete.
    const CarLoadedSolidState* const solid = resources->solid;
    if (solid == nullptr || solid->state != kLoaded) {
        return 0;
    }
    const CarLoadedWheelState* const wheels = resources->wheels;
    if (wheels == nullptr || wheels->state != kLoaded) {
        return 0;
    }
    const CarLoadedSkinState* const skin = resources->skin;
    if (skin == nullptr) {
        return 0;
    }
    return SkinIsComplete(skin);
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0073a2a0, nfs::world::CarLoadedResourceState::SkinIsComplete);
NFS_DIAGNOSTIC_CODE(0x0073a2a0, nfs::world::CarLoadedResourceState::SkinIsComplete);
NFS_BIND_CODE(0x0073a760, nfs::world::CarLoadedResourceState::IsComplete);
NFS_DIAGNOSTIC_CODE(0x0073a760, nfs::world::CarLoadedResourceState::IsComplete);
