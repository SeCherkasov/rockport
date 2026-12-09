#include "game/car/original_data/car_resource_slots.h"
#include "game/frontend/garage/car_render_record_index.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/car/render/car_render_record_catalog.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
struct VehicleRecordLookup {
    attrib::CollectionHandle handle;
    void* vehicle;
    volatile bool armed;
    unsigned result;
};

void ResolveVehicleRecord(void* payload) {
    auto& lookup = *static_cast<VehicleRecordLookup*>(payload);
    const unsigned collectionKey =
        *reinterpret_cast<const volatile unsigned*>(
            reinterpret_cast<unsigned>(lookup.vehicle) + 0x8u);
    attrib::CollectionHandle::BindPhysicsVehicle(
        &lookup.handle, collectionKey, 0u, nullptr);

    const unsigned nameAddress = lookup.handle.base + 0x1cu;
    const char* name = *reinterpret_cast<const char* volatile*>(nameAddress);
    lookup.armed = true;
    if (name == nullptr) {
        name = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    }

    const unsigned nameHash = str::Hash(name);
    lookup.result = car::CarRenderRecordCatalog::FindIndex(
        reinterpret_cast<void*>(NFS_AT(carPartTableCatalog)), nameHash);
}

void ReleaseVehicleRecord(void* payload) {
    auto& lookup = *static_cast<VehicleRecordLookup*>(payload);
    if (lookup.armed) {
        lookup.armed = false;
        lookup.handle.Release();
    }
}
}  // namespace

unsigned NFS_THISCALL FindCarRenderRecordIndex(void* vehicle) {
    VehicleRecordLookup lookup{};
    lookup.vehicle = vehicle;
    platform::RunWithRuntimeCleanup(
        ResolveVehicleRecord, ReleaseVehicleRecord, &lookup);
    return lookup.result;
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005816b0, nfs::frontend::FindCarRenderRecordIndex);
NFS_DIAGNOSTIC_CODE(0x005816b0, nfs::frontend::FindCarRenderRecordIndex);
