#include "game/world/streaming/car_loader_completion.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "game/world/legacy/skinlayer.h"
#include "core/hook.h"
#include <cstdlib>

namespace nfs::world {
// Reuse the established service entry's no-stack-word thiscall packet.
void NFS_THISCALL CarLoader_ServiceLoading(void* self);
namespace {
using ServiceLoading = void NFS_THISCALL(void* self);
}  // namespace

struct CarLoaderCompletion::TextureLayerCompletion {
    CarLoader* loader;
    void** layers;
    unsigned textures[0x200];
};

void CarLoaderCompletion::PublishPendingLayers(TextureLayerCompletion& completion) {
    auto* const car_loader = completion.loader;
    void** const layers = completion.layers;
    const int marked = car_loader->field_ac;
    if (static_cast<unsigned>(marked) > 512u) {
        std::abort();
    }
    for (int i = 0; i < marked; ++i) {
        void* const layer = layers[i];
        if (layer != nullptr && static_cast<::nfs::world::SkinLayerPrefix*>(layer)->state_0e == 1) {
            static_cast<::nfs::world::SkinLayerPrefix*>(layer)->state_0e = 2;
        }
    }
}

void CarLoaderCompletion::UnpinPendingLayers(TextureLayerCompletion& completion) {
    auto* const car_loader = completion.loader;
    void** const layers = completion.layers;
    const int used = car_loader->field_ac;
    if (static_cast<unsigned>(used) > 512u) {
        std::abort();
    }
    for (int i = 0; i < used; ++i) {
        void* const layer = layers[i];
        if (layer != nullptr) {
            --static_cast<::nfs::world::SkinLayerPrefix*>(layer)->reference_count;
        }
    }
}

void CarLoaderCompletion::ReleasePendingLayers(TextureLayerCompletion& completion) {
    auto* const car_loader = completion.loader;
    void** const layers = completion.layers;
    if (static_cast<unsigned>(car_loader->field_ac) > 512u) {
        std::abort();
    }
    const int count = car_loader->ReleaseUnusedSkinLayers(
        completion.textures, layers, car_loader->field_ac);
    if (count != 0) {
        ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(completion.textures, count);
    }
    car_loader->field_ac = 0;
    car_loader->field_14 = 0;
    ::nfs::Named<ServiceLoading>(&::nfs::world::CarLoader_ServiceLoading)(car_loader);
}

void NFS_THISCALL CarLoaderCompletion::CompletePendingTextures(CarLoader* loader) {
    TextureLayerCompletion completion;
    completion.loader = loader;
    completion.layers = loader->field_b0;
    PublishPendingLayers(completion);
    UnpinPendingLayers(completion);
    ReleasePendingLayers(completion);
}

void CarLoaderCompletion::PendingTexturesCallback(void* /*context*/) {
    CompletePendingTextures(&CarLoader::Current());
}

void CarLoaderCompletion::PendingTexturesNativeCallback() {
    CompletePendingTextures(&CarLoader::Current());
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00759a20, nfs::world::CarLoaderCompletion::CompletePendingTextures);
NFS_DIAGNOSTIC_CODE(0x00759a20, nfs::world::CarLoaderCompletion::CompletePendingTextures);
NFS_BIND_CODE(0x0075a120, nfs::world::CarLoaderCompletion::PendingTexturesNativeCallback);
NFS_DIAGNOSTIC_CODE(0x0075a120, nfs::world::CarLoaderCompletion::PendingTexturesNativeCallback);
