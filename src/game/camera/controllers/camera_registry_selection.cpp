#include "game/camera/controllers/camera_registry_storage.h"
#include "game/sim/world.h"
#include "game/camera/controllers/camera_registry.h"
#include "game/camera/controllers/cameraai_director.h"

#include "core/hook.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// Existing user-mode endpoint; this owner does not change mode state.

namespace nfs::camera {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

unsigned RegistryBase() {
    return Global<unsigned>(::nfs::camera::CameraDirectorRegistryDataAddress());
}
unsigned RegistryCount() {
    return Global<unsigned>(::nfs::camera::CameraDirectorRegistryCountAddress());
}
unsigned RegistryEnd(unsigned base, unsigned count) {
    // Native LEA wraps both count*4 and the final address as DWORDs.
    return base + count * 4u;
}
CameraAI_Director* DirectorAt(unsigned address) {
    return Global<CameraAI_Director*>(address);
}

struct RegistryVehicle;
struct RegistryVehicleTable {
    unsigned char unknown00[0x2c];
    unsigned NFS_THISCALL (*key)(RegistryVehicle*);
};
struct __attribute__((may_alias)) RegistryVehicle {
    const RegistryVehicleTable* volatile callbacks;
};
static_assert(offsetof(RegistryVehicleTable, key) == 0x2c);
} // namespace

CameraAI_Director* CameraRegistry::FindBySlot(int slot) {
    unsigned cursor = RegistryBase();
    const unsigned count = RegistryCount();
    const unsigned end = RegistryEnd(cursor, count);
    while (cursor != end) {
        CameraAI_Director* const director = DirectorAt(cursor);
        if (director->slot == slot) return director;
        cursor += 4u;
    }
    return nullptr;
}

void* CameraRegistry::QueryAction(int slot) {
    CameraAI_Director* const director = FindBySlot(slot);
    if (director == nullptr) return nullptr;
    CameraDirectorAction* const action = director->action;
    if (action == nullptr) return nullptr;
    return action->callbacks->queryAction(action);
}

void CameraRegistry::StartMatchingVehicle(void* const volatile& actualVehicle) {
    if (::nfs::sim::SimulationWorld::UserMode() != 0) return;
    const unsigned initialCount = RegistryCount();
    unsigned cursor = RegistryBase();
    if (cursor == RegistryEnd(cursor, initialCount)) return;

    // Native reads the original vehicle formal only after the mode callback
    // and nonempty-range test, then holds it through all iterations.
    auto* const target = static_cast<RegistryVehicle*>(actualVehicle);
    do {
        CameraAI_Director* const director = DirectorAt(cursor);
        const RegistryVehicleTable* const callbacks = target->callbacks;
        const unsigned key = static_cast<unsigned>(director->slot);
        // The callback can rewrite the director's slot; compare its held key.
        if (key == callbacks->key(target)) director->TotaledStart();

        const unsigned base = RegistryBase();
        const unsigned count = RegistryCount();
        cursor += 4u;
        if (cursor == RegistryEnd(base, count)) return;
    } while (true);
}

// 471A40 receives its key in ESI and returns the matching director in EAX.
CameraAI_Director* FindCameraDirectorInEsiBody(int slot) {
    return CameraRegistry::FindBySlot(slot);
}
NFS_TAKE_ESI_CDECL_R(0, CameraAI_Director*, FindCameraDirectorInEsi,
                     ([[maybe_unused]] int slot), FindCameraDirectorInEsiBody)

void* QueryCameraDirectorAction(int slot) { return CameraRegistry::QueryAction(slot); }
__attribute__((noipa, optimize("no-optimize-sibling-calls")))
void StartCameraDirectorsForVehicle(void* vehicle) {
    CameraRegistry::StartMatchingVehicle(vehicle);
}
} // namespace nfs::camera

NFS_BIND_CODE(0x00471a40, nfs::camera::FindCameraDirectorInEsi);
NFS_DIAGNOSTIC_CODE(0x00471a40, nfs::camera::FindCameraDirectorInEsi);
NFS_BIND_CODE(0x00471b20, nfs::camera::QueryCameraDirectorAction);
NFS_DIAGNOSTIC_CODE(0x00471b20, nfs::camera::QueryCameraDirectorAction);
NFS_BIND_CODE(0x00479f20, nfs::camera::StartCameraDirectorsForVehicle);
NFS_DIAGNOSTIC_CODE(0x00479f20, nfs::camera::StartCameraDirectorsForVehicle);
