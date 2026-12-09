#include "game/car/damage/damagevehicle.h"
#if defined(__x86_64__)
namespace nfs::car {
unsigned DamageVehicle::IsTotaled() const volatile { return DamageIsTotaled(totaledDamage); }
unsigned DamageRacer::IsTotaled() const volatile { return DamageIsTotaled(totaledDamage); }
void DamageVehicle::Total() { TotalVehicleDamage(*this); }
void DamageRacer::Total() { TotalVehicleDamage(*this); }
}
#else

#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {

unsigned DamageVehicle::IsTotaled() const volatile {
    unsigned short status;
    // Ordered FCOMP preserves the native QNaN exception and C0 behavior.
    asm volatile("flds %[damage]\n\t"
                 "fcomps " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
                 "fnstsw %%ax"
                 : "=a"(status)
                 : [damage] "m"(totaledDamage)
                 : "cc", "memory", "st");
    return (status & 0x0100u) == 0 ? 1u : 0u;
}

unsigned NFS_THISCALL DamageVehicle::IsTotaledEntry(const void* listener) {
    const auto* owner = reinterpret_cast<const volatile DamageVehicle*>(
        reinterpret_cast<unsigned>(listener) - 0x4cu);
    return owner->IsTotaled();
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006b89a0, nfs::car::DamageVehicle::IsTotaledEntry);
NFS_DIAGNOSTIC_CODE(0x006b89a0, nfs::car::DamageVehicle::IsTotaledEntry);
#endif
