#include "game/world/streaming/car_loader_completion.h"
#include "core/hook.h"

namespace nfs::world {
namespace {
using StateByte = unsigned char __attribute__((may_alias));
using StateWord = unsigned __attribute__((may_alias));
// Both stores are native publication points, including when their views alias.
void PublishLoaded(unsigned char* state) {
    *reinterpret_cast<volatile StateByte*>(state) = 2;
}
}  // namespace

void CarLoaderCompletion::Resume(CarLoader* loader) {
    *reinterpret_cast<volatile StateWord*>(&loader->pendingState) = 0;
    loader->ServiceLoading();
}

void NFS_THISCALL CarLoaderCompletion::Solid(CarLoader* loader, CarSolidPack* pack) {
    PublishLoaded(&pack->state);
    Resume(loader);
}

void NFS_THISCALL CarLoaderCompletion::Texture(CarLoader* loader, CarTexturePack* pack) {
    PublishLoaded(&pack->state);
    Resume(loader);
}

void NFS_THISCALL CarLoaderCompletion::Ride(CarLoader* loader, CarCompletedRide* ride) {
    ride->state = 2;
    Resume(loader);
}

// The stream/file runners retain the single incoming word (cdecl, no RET4).
void CarLoaderCompletion::StreamedSolidCallback(void* pack) {
    PublishLoaded(&static_cast<CarSolidPack*>(pack)->state);
    Resume(&CarLoader::Current());
}

void CarLoaderCompletion::FileSolidCallback(unsigned context) {
    PublishLoaded(&reinterpret_cast<CarSolidPack*>(context)->state);
    Resume(&CarLoader::Current());
}

void CarLoaderCompletion::TextureCallback(void* pack) {
    PublishLoaded(&static_cast<CarTexturePack*>(pack)->state);
    Resume(&CarLoader::Current());
}

void CarLoaderCompletion::SkinCallback(void* record) {
    CarLoader::Current().LoadedSkin(record);
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0073a5b0, nfs::world::CarLoaderCompletion::Solid);
NFS_DIAGNOSTIC_CODE(0x0073a5b0, nfs::world::CarLoaderCompletion::Solid);
NFS_BIND_CODE(0x0073a5e0, nfs::world::CarLoaderCompletion::Texture);
NFS_DIAGNOSTIC_CODE(0x0073a5e0, nfs::world::CarLoaderCompletion::Texture);
NFS_BIND_CODE(0x0073a600, nfs::world::CarLoaderCompletion::Ride);
NFS_DIAGNOSTIC_CODE(0x0073a600, nfs::world::CarLoaderCompletion::Ride);
NFS_BIND_CODE(0x0073aac0, nfs::world::CarLoaderCompletion::StreamedSolidCallback);
NFS_DIAGNOSTIC_CODE(0x0073aac0, nfs::world::CarLoaderCompletion::StreamedSolidCallback);
NFS_BIND_CODE(0x0073aae0, nfs::world::CarLoaderCompletion::FileSolidCallback);
NFS_DIAGNOSTIC_CODE(0x0073aae0, nfs::world::CarLoaderCompletion::FileSolidCallback);
NFS_BIND_CODE(0x0073ab00, nfs::world::CarLoaderCompletion::TextureCallback);
NFS_DIAGNOSTIC_CODE(0x0073ab00, nfs::world::CarLoaderCompletion::TextureCallback);
