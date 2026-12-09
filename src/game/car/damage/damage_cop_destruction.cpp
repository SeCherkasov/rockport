#include "game/car/damage/damagecopcar.h"

#include "core/hook.h"
#include "game/car/damage/damagevehicle.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"

namespace nfs::sim {
// Existing 6E9C90 entry: ECX is the object, one task token, callee RET4.
void NFS_THISCALL Sim_Object_RemoveTask(void*, const void*);
}

namespace nfs::car {
namespace {
// The base has a void API; this bridge transports only its physical EAX word.
unsigned NFS_THISCALL DestroyBaseReply(void*) __attribute__((naked, noipa));
unsigned NFS_THISCALL DestroyBaseReply(void*) {
    asm volatile("jmp %P[base]" : : [base] "i"(&DamageVehicle::DestroyEntry));
}
}  // namespace

struct DamageCopCar::Destruction {
    DamageCopCar* const owner;
    volatile unsigned baseCredit = 0;
    volatile unsigned reply = 0;

    // Native pushes the BC token before arming its one base cleanup credit.
    static void RemoveTaskArmed(Destruction*) __attribute__((naked, noipa));
    static void Run(void*) __attribute__((noipa));
    static void Release(void*) __attribute__((noipa));
};

void DamageCopCar::Destruction::RemoveTaskArmed(Destruction*) {
    static_assert(offsetof(Destruction, owner) == 0);
    static_assert(offsetof(Destruction, baseCredit) == 4);
    asm volatile("mov 4(%%esp),%%eax\n\t"
                 "mov (%%eax),%%ecx\n\t"
                 "push 0xbc(%%ecx)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "movl $1,4(%%eax)\n\t"
                 "call %P[remove]\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [remove] "i"(&sim::Sim_Object_RemoveTask) : "memory");
}

void DamageCopCar::Destruction::Run(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    auto& owner = *static_cast<volatile DamageCopCar*>(state.owner);
    owner.field_0 = NFS_AT(rdata_008AD230, 0x208);
    owner.field_8 = NFS_AT(rdata_008AD230, 0x200);
    owner.field_4c = NFS_AT(rdata_008AD230, 0x1dc);
    owner.field_54 = NFS_AT(rdata_008AD230, 0x1d8);
    owner.field_58 = NFS_AT(rdata_008AD230, 0x1cc);
    owner.field_60 = NFS_AT(rdata_008AD230, 0x1c4);
    RemoveTaskArmed(&state);
    state.baseCredit = 0;
    state.reply = DestroyBaseReply(state.owner);
}

void DamageCopCar::Destruction::Release(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    if (!state.baseCredit) return;
    state.baseCredit = 0;
    DestroyBaseReply(state.owner);
}

unsigned NFS_THISCALL DamageCopCar::DestroyEntry(DamageCopCar* owner) {
    Destruction state{owner};
    platform::RunWithRuntimeCleanup(Destruction::Run, Destruction::Release, &state);
    return state.reply;
}

DamageCopCar* DamageCopCar::DeleteIncoming(DamageCopCar* owner,
                                          const volatile unsigned char* flags) {
    DestroyEntry(owner);
    // The callback may replace the original S4 word; only its late low byte counts.
    if ((*flags & 1u) != 0 && owner) {
        memory::FastMemFree(memory::kFastMem, owner, 0xc0u, nullptr);
    }
    return owner;
}

DamageCopCar* NFS_THISCALL DamageCopCar::DeleteEntry(DamageCopCar*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [run] "i"(&DeleteIncoming) : "memory");
}

DamageCopCar* NFS_THISCALL DamageCopCar::DeleteFrom08(void*, unsigned) {
    asm volatile("sub $8,%%ecx\n\tjmp %P[entry]"
                 : : [entry] "i"(&DeleteEntry));
}
DamageCopCar* NFS_THISCALL DamageCopCar::DeleteFrom4C(void*, unsigned) {
    asm volatile("sub $0x4c,%%ecx\n\tjmp %P[entry]"
                 : : [entry] "i"(&DeleteEntry));
}
DamageCopCar* NFS_THISCALL DamageCopCar::DeleteFrom58(void*, unsigned) {
    asm volatile("sub $0x58,%%ecx\n\tjmp %P[entry]"
                 : : [entry] "i"(&DeleteEntry));
}
DamageCopCar* NFS_THISCALL DamageCopCar::DeleteFrom60(void*, unsigned) {
    asm volatile("sub $0x60,%%ecx\n\tjmp %P[entry]"
                 : : [entry] "i"(&DeleteEntry));
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006b8b60, nfs::car::DamageCopCar::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006b8b60, nfs::car::DamageCopCar::DestroyEntry);
NFS_BIND_CODE(0x006b9e40, nfs::car::DamageCopCar::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b9e40, nfs::car::DamageCopCar::DeleteEntry);
NFS_BIND_CODE(0x006b8be0, nfs::car::DamageCopCar::DeleteFrom08);
NFS_DIAGNOSTIC_CODE(0x006b8be0, nfs::car::DamageCopCar::DeleteFrom08);
NFS_BIND_CODE(0x006b8bf0, nfs::car::DamageCopCar::DeleteFrom4C);
NFS_DIAGNOSTIC_CODE(0x006b8bf0, nfs::car::DamageCopCar::DeleteFrom4C);
NFS_BIND_CODE(0x006b8c00, nfs::car::DamageCopCar::DeleteFrom58);
NFS_DIAGNOSTIC_CODE(0x006b8c00, nfs::car::DamageCopCar::DeleteFrom58);
NFS_BIND_CODE(0x006b8c10, nfs::car::DamageCopCar::DeleteFrom60);
NFS_DIAGNOSTIC_CODE(0x006b8c10, nfs::car::DamageCopCar::DeleteFrom60);
