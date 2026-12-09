#include "game/sim/physics/collision_map.h"
#include "game/car/physics/body_registry.h"
#include "core/hook.h"

namespace nfs::sim {

bool CollisionMap::HasContacts() const {
    for (unsigned pair = 0; pair < 3; ++pair) {
        const unsigned low = words[pair * 2];
        const unsigned high = words[pair * 2 + 1];
        if ((low | high) != 0) return true;
    }
    return false;
}

int CollisionMap::Contains(unsigned order) const {
    // Both original words are read before selecting the shifted bit. The
    // native entries do not bounds-check the index; retain that contract.
    const auto* pair = reinterpret_cast<const volatile unsigned*>(
        reinterpret_cast<const unsigned char*>(this) + (order >> 6) * 8u);
    const unsigned low = pair[0];
    const unsigned high = pair[1];
    const unsigned shift = order & 63u;
    const unsigned shifted = shift < 32u ? low >> shift : high >> (shift - 32u);
    return static_cast<int>(shifted & 1u);
}

void* CollisionMap::BodyAt(unsigned order) {
    if (order < 0x40u) return car::PhysicsBodyRegistry::Rigid().InterfaceAt(order);
    return car::PhysicsBodyRegistry::Simple().InterfaceAt(order - 0x40u);
}

unsigned NFS_THISCALL CollisionMap::HasContactsEntry(const void* map) {
    return static_cast<unsigned>(static_cast<const CollisionMap*>(map)->HasContacts());
}
int NFS_THISCALL CollisionMap::ContainsEntry(const void* map, unsigned order) {
    return static_cast<const CollisionMap*>(map)->Contains(order);
}
void* NFS_THISCALL CollisionMap::BodyAtEntry(const void*, unsigned order) {
    return BodyAt(order);
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x00667aa0, nfs::sim::CollisionMap::HasContactsEntry);
NFS_DIAGNOSTIC_CODE(0x00667aa0, nfs::sim::CollisionMap::HasContactsEntry);
NFS_BIND_CODE(0x00667a60, nfs::sim::CollisionMap::ContainsEntry);
NFS_DIAGNOSTIC_CODE(0x00667a60, nfs::sim::CollisionMap::ContainsEntry);
NFS_BIND_CODE(0x00667ac0, nfs::sim::CollisionMap::ContainsEntry);
NFS_DIAGNOSTIC_CODE(0x00667ac0, nfs::sim::CollisionMap::ContainsEntry);
NFS_BIND_CODE(0x006e8be0, nfs::sim::CollisionMap::BodyAtEntry);
NFS_DIAGNOSTIC_CODE(0x006e8be0, nfs::sim::CollisionMap::BodyAtEntry);
