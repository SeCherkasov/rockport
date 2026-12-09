#include "game/car/damage/damagevehicle.h"

#include "core/hook.h"
#include "core/opaque.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));

// The native call seeds EAX with the live listener table, not the target.
// Preserve the complete physical callback reply even when only AL is tested.
unsigned LightStatusReply(const DamageVehicle*) __attribute__((naked, noipa));
unsigned LightStatusReply(const DamageVehicle*) {
    asm volatile("mov 4(%%esp),%%ecx\n\tlea 0x4c(%%ecx),%%ecx\n\t"
                 "mov (%%ecx),%%eax\n\tcall *0x18(%%eax)\n\tret"
                 : : : "memory");
}
}  // namespace

unsigned DamageVehicle::IsLightDamagedIncoming(const DamageVehicle* vehicle,
                                               const volatile unsigned* maskHome) {
    const DamageVehicle* const owner = Opaque(vehicle);
    const unsigned reply = LightStatusReply(owner);
    if ((reply & 0xffu) != 0) return (reply & 0xffffff00u) | 1u;
    // Native loads the light word before its late read of original S4.
    const unsigned lights = owner->lightDamageMask;
    const unsigned mask = *maskHome;
    return (lights & mask) != 0 ? 1u : 0u;
}

unsigned DamageVehicle::IsLightDamaged(unsigned mask) const {
    volatile unsigned maskHome = mask;
    return IsLightDamagedIncoming(this, &maskHome);
}

unsigned* DamageVehicle::GetZoneDamageIncoming(const DamageVehicle* vehicle,
                                               unsigned* const volatile* outputHome) {
    const unsigned zone = vehicle->zoneDamage;
    unsigned* const output = *outputHome;
    *reinterpret_cast<volatile Word*>(output) = zone;
    return output;
}

unsigned* DamageVehicle::GetZoneDamage(unsigned* output) const {
    unsigned* volatile outputHome = output;
    return GetZoneDamageIncoming(this, &outputHome);
}

unsigned DamageVehicle::CanDamageVisuals(unsigned incomingReply) {
    return (incomingReply & 0xffffff00u) | 1u;
}

unsigned NFS_THISCALL DamageVehicle::IsLightDamagedEntry(const void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tlea -0x58(%%ecx),%%edx\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&IsLightDamagedIncoming) : "memory");
}

unsigned* NFS_THISCALL DamageVehicle::GetZoneDamageEntry(const void*, unsigned*) {
    asm volatile("lea 4(%%esp),%%eax\n\tlea -0x4c(%%ecx),%%edx\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&GetZoneDamageIncoming) : "memory");
}

unsigned NFS_THISCALL DamageVehicle::CanDamageVisualsEntry(const void*) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "pop %%edx\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&CanDamageVisuals) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0068c1d0, nfs::car::DamageVehicle::IsLightDamagedEntry);
NFS_DIAGNOSTIC_CODE(0x0068c1d0, nfs::car::DamageVehicle::IsLightDamagedEntry);
NFS_BIND_CODE(0x0068c200, nfs::car::DamageVehicle::GetZoneDamageEntry);
NFS_DIAGNOSTIC_CODE(0x0068c200, nfs::car::DamageVehicle::GetZoneDamageEntry);
NFS_BIND_CODE(0x0068c210, nfs::car::DamageVehicle::CanDamageVisualsEntry);
NFS_DIAGNOSTIC_CODE(0x0068c210, nfs::car::DamageVehicle::CanDamageVisualsEntry);
