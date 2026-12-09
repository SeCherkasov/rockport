#include "game/car/physics/body_registry.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"

namespace nfs::car {

constinit containers::RingLinks PhysicsBodyRings::rigid_{};
constinit containers::RingLinks PhysicsBodyRings::simple_{};

PhysicsBodyRegistry PhysicsBodyRegistry::Rigid() {
    return {OpaqueAt<void*>(NFS_AT(bss_009376C8)), 0x40};
}

PhysicsBodyRegistry PhysicsBodyRegistry::Simple() {
    return {OpaqueAt<void*>(NFS_AT(bss_00937548)), 0x60};
}

int PhysicsBodyRegistry::FirstFreeIndex() const {
    for (unsigned index = 0; index < capacity_; ++index)
        if (slots_[index] == nullptr) return static_cast<int>(index);
    return -1;
}

void* PhysicsBodyRegistry::InterfaceAt(unsigned index) const {
    if (index >= capacity_) return nullptr;
    void* const body = slots_[index];
    return body == nullptr ? nullptr : static_cast<unsigned char*>(body) + 0x48;
}

void PhysicsBodyRegistry::Store(unsigned index, void* body) const {
    // Construction/destruction use their stored BYTE index without a guard.
    slots_[index] = body;
}

}  // namespace nfs::car
