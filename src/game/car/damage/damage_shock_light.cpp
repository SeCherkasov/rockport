#include "game/car/damage/damagevehicle.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }

unsigned LightPermissionReply(DamageVehicle*) __attribute__((naked, noipa));
unsigned LightPermissionReply(DamageVehicle*) {
    // The native boolean callback may change AL only; seed its whole EAX.
    asm volatile("mov 4(%%esp),%%ecx\n\tmov (%%ecx),%%eax\n\t"
                 "call *0x2c(%%eax)\n\tret" : : : "memory");
}

unsigned PositiveStatus(unsigned reply, const volatile float& value) {
    const auto& zero = *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
    asm volatile("flds %[value]\n\tfcomps %[zero]\n\tfnstsw %%ax"
        : "+a"(reply) : [value] "m"(value), [zero] "m"(zero)
        : "st", "memory");
    return reply;
}

void* ShockBodyReply(void*, unsigned) __attribute__((naked, noipa));
void* ShockBodyReply(void*, unsigned) {
    asm volatile("mov 4(%%esp),%%ecx\n\tmov 8(%%esp),%%eax\n\t"
                 "mov (%%ecx),%%edx\n\tcall *0x54(%%edx)\n\tret"
        : : : "memory");
}

unsigned ApplyNormalizedShock(void*, void*, const volatile float*, const volatile float*)
    __attribute__((naked, noipa));
unsigned ApplyNormalizedShock(void*, void*, const volatile float*, const volatile float*) {
    // Keep the callback's divisor in ST0: no F32/F64/80 spill. Native order
    // is 1 / fresh mass, late actual force / divisor, multiply, one F32 store.
    // The final callback enters with EAX equal to the live listener table.
    asm volatile("mov 8(%%esp),%%eax\n\tmov (%%eax),%%edx\n\tmov %%eax,%%ecx\n\t"
                 "call *0x18(%%edx)\n\tmov 16(%%esp),%%edx\n\tflds (%%edx)\n\t"
                 "mov 4(%%esp),%%ecx\n\tmov 0x2c(%%ecx),%%edx\n\t"
                 "fdivs 0x5c(%%edx)\n\tmov (%%ecx),%%eax\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov 16(%%esp),%%edx\n\tflds (%%edx)\n\tfdiv %%st(2),%%st\n\t"
                 "fmulp %%st,%%st(1)\n\tfstps (%%esp)\n\tfstp %%st(0)\n\t"
                 "call *4(%%eax)\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : : "memory");
}
}  // namespace

unsigned DamageVehicle::DamageLightIncoming(DamageVehicle* subject,
                                             const volatile unsigned* maskHome,
                                             const volatile unsigned char* setHome) {
    DamageVehicle* const self = Opaque(subject);
    const unsigned permission = LightPermissionReply(self);
    if ((permission & 0xffu) == 0) return permission;
    const unsigned char set = *setHome;
    const unsigned lights = self->lightDamageMask;
    const unsigned mask = *maskHome;
    const unsigned changed = set != 0 ? lights | mask : lights & ~mask;
    self->lightDamageMask = changed;
    return changed;
}

unsigned DamageVehicle::DamageLight(unsigned mask, unsigned char set) {
    volatile unsigned maskHome = mask;
    volatile unsigned char setHome = set;
    return DamageLightIncoming(this, &maskHome, &setHome);
}

unsigned DamageVehicle::ShockForceIncoming(void* subject,
                                           const volatile float& forceHome,
                                           unsigned incomingReply) {
    void* const listener = Opaque(subject);
    unsigned reply = PositiveStatus(incomingReply, forceHome);
    if ((reply & 0x4100u) != 0) return reply;
    auto* const self = reinterpret_cast<DamageVehicle*>(
        static_cast<unsigned char*>(listener) - 0x4c);
    DamageShockParameters* const parameters = self->shockParameters;
    reply = PositiveStatus(Address(parameters), parameters->forceDivisor);
    if ((reply & 0x4100u) != 0) return reply;
    // The callback can replace parameters and mutate the original force home.
    void* const owner = self->behaviorOwner;
    void* const body = ShockBodyReply(owner, reply);
    const auto* const one = reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
    return ApplyNormalizedShock(listener, body, &forceHome, one);
}

unsigned DamageVehicle::SetShockForce(float force, unsigned incomingReply) {
    volatile float forceHome = force;
    return ShockForceIncoming(reinterpret_cast<unsigned char*>(this) + 0x4c,
                              forceHome, incomingReply);
}

unsigned NFS_THISCALL DamageVehicle::DamageLightEntry(void*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tlea 8(%%esp),%%edx\n\t"
                 "lea -0x58(%%ecx),%%ecx\n\tpush %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
                 "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $8"
        : : [body] "i"(&DamageLightIncoming) : "memory");
}

unsigned NFS_THISCALL DamageVehicle::SetShockForceEntry(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%edx\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
                 "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $4"
        : : [body] "i"(&ShockForceIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0068cbb0, nfs::car::DamageVehicle::SetShockForceEntry);
NFS_DIAGNOSTIC_CODE(0x0068cbb0, nfs::car::DamageVehicle::SetShockForceEntry);
NFS_BIND_CODE(0x006b8910, nfs::car::DamageVehicle::DamageLightEntry);
NFS_DIAGNOSTIC_CODE(0x006b8910, nfs::car::DamageVehicle::DamageLightEntry);
