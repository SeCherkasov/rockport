#include "game/car/damage/damagecopcar.h"

#include "core/hook.h"
#include "game/car/damage/damagevehicle.h"

namespace nfs::car {
namespace {
// Preserve the actual physical word of the established void provider.
unsigned NFS_THISCALL CommonResetReply(void*) __attribute__((naked, noipa));
unsigned NFS_THISCALL CommonResetReply(void*) {
    asm volatile("jmp %P[reset]" : : [reset] "i"(&DamageVehicle::ResetDamageEntry));
}
}  // namespace

unsigned DamageCopCar::ResetDamageOwner(DamageCopCar* damage) {
    void* const listener = reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(damage) + 0x4cu);
    const unsigned reply = CommonResetReply(listener);
    // Native clears listener +0x6C only after the common reset returns.
    static_cast<volatile DamageCopCar*>(damage)->uprightTime = 0.0f;
    return reply;
}

unsigned NFS_THISCALL DamageCopCar::ResetDamageEntry(void*) {
    asm volatile("leal -0x4c(%%ecx), %%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ResetDamageOwner) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0069ca10, nfs::car::DamageCopCar::ResetDamageEntry);
NFS_DIAGNOSTIC_CODE(0x0069ca10, nfs::car::DamageCopCar::ResetDamageEntry);
