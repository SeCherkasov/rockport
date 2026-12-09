#include "game/car/damage/damageracer.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
// These status slots define AL. Keep the actual EAX for the native partial replies.
unsigned StatusReply(void*, unsigned) __attribute__((naked, noipa));
unsigned StatusReply(void*, unsigned) {
    asm volatile("mov 4(%%esp),%%ecx\n\t"
                 "mov 8(%%esp),%%edx\n\t"
                 "mov (%%ecx),%%eax\n\tcall *(%%eax,%%edx)\n\tret"
                 : : : "memory");
}
using Word = unsigned __attribute__((may_alias));
using Byte = unsigned char __attribute__((may_alias));
void* Face(DamageRacer* owner, unsigned offset) {
    return reinterpret_cast<unsigned char*>(owner) + offset;
}
}  // namespace

unsigned DamageRacer::GetTireState(unsigned index) const {
    if (index >= 4u) return 0u;
    return static_cast<const volatile DamageRacer*>(this)->tireDamage[index];
}

unsigned NFS_THISCALL DamageRacer::GetTireStateEntry(void* face, unsigned index) {
    const auto* owner = reinterpret_cast<const DamageRacer*>(
        reinterpret_cast<unsigned>(face) - 0xb8u);
    return owner->GetTireState(index);
}

unsigned DamageRacer::CountBlownTires(const DamageRacer* damage) {
    const auto& owner = *static_cast<const volatile DamageRacer*>(damage);
    unsigned count = owner.tireDamage[0] == 2u ? 1u : 0u;
    if (owner.tireDamage[1] == 2u) ++count;
    if (owner.tireDamage[2] == 2u) ++count;
    if (owner.tireDamage[3] == 2u) ++count;
    return count;
}

unsigned DamageRacer::IsLightDamagedIncoming(DamageRacer* damage,
                                             const volatile unsigned* maskHome) {
    const unsigned enabled = StatusReply(damage, 0x2cu);
    if ((enabled & 0xffu) == 0) return enabled;
    const unsigned totaled = StatusReply(Face(damage, 0x4cu), 0x18u);
    if ((totaled & 0xffu) != 0) return (totaled & 0xffffff00u) | 1u;
    // Both callbacks precede the actual S4 reload and the fresh light word.
    const unsigned mask = *maskHome;
    const unsigned lights = static_cast<const volatile DamageRacer*>(damage)->lightDamageMask;
    return (mask & 0xffffff00u) | ((lights & mask) != 0 ? 1u : 0u);
}

unsigned* DamageRacer::GetZoneDamageIncoming(DamageRacer* damage,
                                             unsigned* const volatile* outputHome) {
    const unsigned enabled = StatusReply(damage, 0x2cu);
    unsigned* const output = *outputHome;
    if ((enabled & 0xffu) == 0) {
        *static_cast<volatile unsigned*>(output) = 0;
    } else {
        *static_cast<volatile unsigned*>(output) =
            static_cast<const volatile DamageRacer*>(damage)->zoneDamage;
    }
    return output;
}

unsigned NFS_THISCALL DamageRacer::CanDamageVisualsEntry(DamageRacer*) {
    const unsigned holder = *reinterpret_cast<const volatile Word*>(NFS_AT(bss_0091CF90));
    if (holder == 0) return 1u;
    const unsigned session = *reinterpret_cast<const volatile Word*>(holder + 0x10u);
    const unsigned char enabled = *reinterpret_cast<const volatile Byte*>(session + 0x3au);
    return (session & 0xffffff00u) | (enabled != 0 ? 1u : 0u);
}

unsigned NFS_THISCALL DamageRacer::CountBlownTiresEntry(void*) {
    asm volatile("lea -0xb8(%%ecx),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [body] "i"(&CountBlownTires) : "memory");
}

unsigned NFS_THISCALL DamageRacer::IsLightDamagedEntry(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "lea -0x58(%%ecx),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [body] "i"(&IsLightDamagedIncoming) : "memory");
}

unsigned* NFS_THISCALL DamageRacer::GetZoneDamageEntry(void*, unsigned*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "lea -0x4c(%%ecx),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [body] "i"(&GetZoneDamageIncoming) : "memory");
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0068cc80, nfs::car::DamageRacer::GetTireStateEntry);
NFS_DIAGNOSTIC_CODE(0x0068cc80, nfs::car::DamageRacer::GetTireStateEntry);
NFS_BIND_CODE(0x0068cca0, nfs::car::DamageRacer::CountBlownTiresEntry);
NFS_DIAGNOSTIC_CODE(0x0068cca0, nfs::car::DamageRacer::CountBlownTiresEntry);
NFS_BIND_CODE(0x0068ccd0, nfs::car::DamageRacer::IsLightDamagedEntry);
NFS_DIAGNOSTIC_CODE(0x0068ccd0, nfs::car::DamageRacer::IsLightDamagedEntry);
NFS_BIND_CODE(0x0068cd10, nfs::car::DamageRacer::GetZoneDamageEntry);
NFS_DIAGNOSTIC_CODE(0x0068cd10, nfs::car::DamageRacer::GetZoneDamageEntry);
NFS_BIND_CODE(0x0068cd40, nfs::car::DamageRacer::CanDamageVisualsEntry);
NFS_DIAGNOSTIC_CODE(0x0068cd40, nfs::car::DamageRacer::CanDamageVisualsEntry);
