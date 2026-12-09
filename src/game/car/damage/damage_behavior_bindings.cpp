#include "game/car/damage/damagevehicle.h"
#include "game/car/damage/damageracer.h"

#include "core/hook.h"
#include "game/stl/algorithms/sortedmap.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {

// Only the registry prefix read by these callbacks is established here.
struct __attribute__((may_alias)) DamageBehaviorOwner {
    unsigned unknown0;
    void* volatile registry;
};
static_assert(offsetof(DamageBehaviorOwner, registry) == 4);
static_assert(sizeof(DamageBehaviorOwner) == 8);

namespace {
using Word = unsigned __attribute__((may_alias));

unsigned MessageIdentifier(const void* message) {
    unsigned identifier = *static_cast<const volatile Word*>(message);
    __asm__ volatile("" : "+r"(identifier) : : "memory");
    return identifier;
}

unsigned EventIdentifier(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
}  // namespace

void* DamageVehicle::ResolveBehaviorInterface(unsigned selector) {
    DamageBehaviorOwner* const owner = behaviorOwner;
    void* const registry = owner->registry;
    return stl::SortedFindValue8(registry, selector);
}

void DamageVehicle::RefreshDamageInterfaces() {
    boundInterface4039C0 = ResolveBehaviorInterface(CodeAddress(0x4039c0));
    // Publishing the first reply precedes the second fresh owner/registry read.
    boundInterface4039F0 = ResolveBehaviorInterface(CodeAddress(0x4039f0));
}

void DamageVehicle::RefreshEventInterface() {
    boundInterface404FF0 = ResolveBehaviorInterface(CodeAddress(0x404ff0));
}

// 0x0069BFC0: callbacks may change the owner, message, or event identifiers.
void DamageVehicle::RefreshBehaviorBindings(const void* message) {
    const unsigned damageMessage = MessageIdentifier(message);
    if (damageMessage == EventIdentifier(NFS_AT_INT(bss_0092C5E0))) {
        RefreshDamageInterfaces();
    }
    const unsigned eventMessage = MessageIdentifier(message);
    if (eventMessage == EventIdentifier(NFS_AT_INT(bss_0092C590))) {
        RefreshEventInterface();
    }
}

void NFS_THISCALL DamageVehicle::RefreshBehaviorBindingsEntry(
    void* self, const void* message) {
    static_cast<DamageVehicle*>(self)->RefreshBehaviorBindings(message);
}

// 0x0069C8F0 calls the shared DamageVehicle prefix before its racer binding.
void DamageRacer::RefreshBehaviorBindings(const void* message) {
    auto* const base = reinterpret_cast<DamageVehicle*>(this);
    base->RefreshBehaviorBindings(message);
    const unsigned vehicleMessage = MessageIdentifier(message);
    if (vehicleMessage == EventIdentifier(NFS_AT_INT(bss_0092C658))) {
        boundVehicleInterface = base->ResolveBehaviorInterface(CodeAddress(0x404040));
    }
}

void NFS_THISCALL DamageRacer::RefreshBehaviorBindingsEntry(
    void* self, const void* message) {
    static_cast<DamageRacer*>(self)->RefreshBehaviorBindings(message);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069bfc0, nfs::car::DamageVehicle::RefreshBehaviorBindingsEntry);
NFS_DIAGNOSTIC_CODE(0x0069bfc0, nfs::car::DamageVehicle::RefreshBehaviorBindingsEntry);
NFS_BIND_CODE(0x0069c8f0, nfs::car::DamageRacer::RefreshBehaviorBindingsEntry);
NFS_DIAGNOSTIC_CODE(0x0069c8f0, nfs::car::DamageRacer::RefreshBehaviorBindingsEntry);
