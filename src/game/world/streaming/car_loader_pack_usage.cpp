#include "game/world/streaming/car_loader_pack_usage.h"
#include "game/world/streaming/carloader.h"
#include "core/hook.h"

namespace nfs::world {
namespace {
constexpr unsigned char kNotRequested = 0;
constexpr unsigned char kPending = 1;
constexpr unsigned char kLoaded = 2;

void ReleaseLayerReference(CarSkinLayerEntry& entry) {
    entry.references = static_cast<unsigned short>(entry.references - 1u);
}
}  // namespace

CarSolidPack* NFS_STDCALL CarLoaderPackUsage::ReleaseSolid(CarSolidPack* pack) {
    volatile unsigned short& references = pack->references;
    references = static_cast<unsigned short>(references - 1u);
    return pack;
}

CarSkinLayerEntry* NFS_STDCALL
CarLoaderPackUsage::ReleaseLayer(CarSkinLayerEntry* entry) {
    ReleaseLayerReference(*entry);
    return entry;
}

void NFS_STDCALL CarLoaderPackUsage::ReleaseLayers(
    CarSkinLayerPointer const* entries, int count) {
    for (int index = 0; index < count; ++index) {
        CarSkinLayerEntry* const entry = entries[index];
        if (entry != nullptr) {
            ReleaseLayerReference(*entry);
        }
    }
}

int NFS_STDCALL CarLoaderPackUsage::CollectPending(
    void** destination, int, CarSkinLayerPointer const* entries, int count) {
    int written = 0;
    auto* const output = static_cast<void* volatile*>(destination);
    for (int index = 0; index < count; ++index) {
        CarSkinLayerEntry* const entry = entries[index];
        if (entry == nullptr || entry->loadState != kNotRequested) {
            continue;
        }
        // Native publication precedes the fresh name load and output store.
        entry->loadState = kPending;
        output[written] = entry->resourceName;
        ++written;
    }
    return written;
}

void NFS_STDCALL CarLoaderPackUsage::CompletePending(
    CarSkinLayerPointer const* entries, int count) {
    for (int index = 0; index < count; ++index) {
        CarSkinLayerEntry* const entry = entries[index];
        if (entry != nullptr && entry->loadState == kPending) {
            entry->loadState = kLoaded;
        }
    }
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0073a5a0, nfs::world::CarLoaderPackUsage::ReleaseSolid);
NFS_DIAGNOSTIC_CODE(0x0073a5a0, nfs::world::CarLoaderPackUsage::ReleaseSolid);
NFS_BIND_CODE(0x0073a5d0, nfs::world::CarLoaderPackUsage::ReleaseLayer);
NFS_DIAGNOSTIC_CODE(0x0073a5d0, nfs::world::CarLoaderPackUsage::ReleaseLayer);
NFS_BIND_CODE(0x0073a620, nfs::world::CarLoaderPackUsage::ReleaseLayers);
NFS_DIAGNOSTIC_CODE(0x0073a620, nfs::world::CarLoaderPackUsage::ReleaseLayers);
NFS_BIND_CODE(0x0073a650, nfs::world::CarLoaderPackUsage::CollectPending);
NFS_DIAGNOSTIC_CODE(0x0073a650, nfs::world::CarLoaderPackUsage::CollectPending);
NFS_BIND_CODE(0x0073a690, nfs::world::CarLoaderPackUsage::CompletePending);
NFS_DIAGNOSTIC_CODE(0x0073a690, nfs::world::CarLoaderPackUsage::CompletePending);
