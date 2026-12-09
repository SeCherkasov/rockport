#pragma once
#include "core/original.h"
#include "game/world/streaming/carloader.h"

namespace nfs::world {
// Borrowed ride prefix: completion owns no storage and releases no references.
struct __attribute__((may_alias)) CarCompletedRide {
    unsigned char unk_00[0x18];
    volatile unsigned state;
};
static_assert(offsetof(CarCompletedRide, state) == 0x18);

// Resource state publication and resumption form one completion protocol.
class CarLoaderCompletion final {
public:
    static void NFS_THISCALL Solid(CarLoader* loader, CarSolidPack* pack);
    static void NFS_THISCALL Texture(CarLoader* loader, CarTexturePack* pack);
    static void NFS_THISCALL Ride(CarLoader* loader, CarCompletedRide* ride);
    static void StreamedSolidCallback(void* pack);
    static void FileSolidCallback(unsigned context);
    static void TextureCallback(void* pack);
    static void SkinCallback(void* record);
    // Complete the held texture-layer batch before resuming the loader.
    static void NFS_THISCALL CompletePendingTextures(CarLoader* loader)
        __attribute__((force_align_arg_pointer));
    static void PendingTexturesCallback(void* context);
    // Original 75A120 binds the loader and has no formal context word.
    static void PendingTexturesNativeCallback()
        __attribute__((force_align_arg_pointer));
private:
    struct TextureLayerCompletion;
    static void PublishPendingLayers(TextureLayerCompletion& completion);
    static void UnpinPendingLayers(TextureLayerCompletion& completion);
    static void ReleasePendingLayers(TextureLayerCompletion& completion);
    static void Resume(CarLoader* loader);
};
}  // namespace nfs::world
