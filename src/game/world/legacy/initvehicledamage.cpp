#include "game/car/original_data/car_resource_slots.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void* OpenNamedPool_4662e0(unsigned size, unsigned count, const char* name, unsigned flags);
}  // namespace nfs::memory



// InitVehicleDamage, zWorld.obj.

namespace nfs::world {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0073EB20, 49 bytes. InitVehicleDamage: opens two named slot pools
// (bNewSlotPool 0x004662E0, cdecl) of 0xF0 slots of 0x70 bytes and of 0x64
// slots of 0x18 bytes, named by the strings at 0x008B4AFC and 0x008B4ADC,
// and keeps them at 0x009B0A78 and 0x009B0A7C. Cdecl, bare `ret`.
using InitDamage73eb20PoolFn = void*(unsigned size, unsigned count,
                                     const char* name, unsigned flags);

void InitVehicleDamage_73eb20() {
    NFS_OBJ(vehicleDamagePartPool) = ::nfs::Named<InitDamage73eb20PoolFn>(&::nfs::memory::OpenNamedPool_4662e0)(
        0x70, 0xf0, reinterpret_cast<const char*>(NFS_AT(rdata_008B4AFC)), 0);
    NFS_OBJ(vehicleDamageZonePoolStorage, .pool) = ::nfs::Named<InitDamage73eb20PoolFn>(&::nfs::memory::OpenNamedPool_4662e0)(
        0x18, 0x64, reinterpret_cast<const char*>(NFS_AT(rdata_008B4ADC)), 0);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0073eb20, nfs::world::InitVehicleDamage_73eb20);
NFS_DIAGNOSTIC_CODE(0x0073eb20, nfs::world::InitVehicleDamage_73eb20);
