#include "game/car/damage/damageracer.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/car/damage/damagevehicle.h"
#include "game/car/physics/body_interfaces.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
void Publish(void* owner, unsigned offset, unsigned table) {
    *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(owner) + offset) = table;
}
void* Offset(void* owner, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(owner) + offset);
}
// The accepted base entry has a void API. Transport its complete physical EAX
// without replacing it with self, zero or the outer Racer cleanup frame word.
unsigned NFS_THISCALL DestroyBaseReply(void*) __attribute__((naked, noipa));
unsigned NFS_THISCALL DestroyBaseReply(void*) {
    asm volatile("jmp %P[base]" : : [base] "i"(&DamageVehicle::DestroyEntry));
}
}  // namespace

void DamageRacer::InstallDestructionTables() {
    Publish(this, 0, NFS_AT(rdata_008AD230, 0x120));
    Publish(this, 8, NFS_AT(rdata_008AD230, 0x118));
    Publish(this, 0x4c, NFS_AT(rdata_008AD230, 0xf4));
    Publish(this, 0x54, NFS_AT(rdata_008AD230, 0xf0));
    Publish(this, 0x58, NFS_AT(rdata_008AD230, 0xe4));
    Publish(this, 0x60, NFS_AT(rdata_008AD230, 0xdc));
    Publish(this, 0xb8, NFS_AT(rdata_008AD230, 0xcc));
}

struct DamageRacer::Destruction {
    DamageRacer* const owner;
    const volatile Word* const savedSelf;
    volatile int baseCredit = -1;
    unsigned reply = 0;

    static void Run(void* payload) {
        auto& state = *static_cast<Destruction*>(payload);
        DamageRacer* const owner = Opaque(state.owner);
        owner->InstallDestructionTables();
        // Native credit0 is armed before the embedded link's first table
        // replacement and remains armed through unregister/remove callbacks.
        state.baseCredit = 0;
        PhysicsBodyInterfaces::DestroySmackable(Offset(owner, 0xb8));
        state.baseCredit = -1;
        state.reply = DestroyBaseReply(owner);
    }
    static void Release(void* payload) {
        auto& state = *static_cast<Destruction*>(payload);
        if (state.baseCredit != 0) return;
        state.baseCredit = -1;
        // Native action87DD00 reads originalESP-16 late; an intervening
        // unregister/remove callback can change that actual saved home.
        DestroyBaseReply(reinterpret_cast<void*>(*state.savedSelf));
    }
};

unsigned DamageRacer::DestroyIncoming(DamageRacer* owner, volatile unsigned& savedSelf) {
    Destruction state{owner, reinterpret_cast<const volatile Word*>(&savedSelf)};
    platform::RunWithRuntimeCleanup(Destruction::Run, Destruction::Release, &state);
    return state.reply;
}

unsigned DamageRacer::Destroy() {
    volatile unsigned savedSelf = reinterpret_cast<unsigned>(this);
    return DestroyIncoming(this, savedSelf);
}

unsigned NFS_THISCALL DamageRacer::DestroyEntry(DamageRacer*) {
    // Preserve the native saved-self home at originalESP-16 independently of
    // the held receiver used on the normal base call. Native TC0 uses bare RET.
    asm volatile("sub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\t"
                 "mov %%ecx,(%%esp)\n\tmov %%esp,%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $24,%%esp\n\t.cfi_adjust_cfa_offset -24\n\tret"
        : : [body] "i"(&DestroyIncoming) : "memory");
}

DamageRacer* DamageRacer::DeleteIncoming(DamageRacer* owner,
                                        const volatile unsigned char* flags) {
    DamageRacer* const heldOwner = Opaque(owner);
    DestroyEntry(heldOwner);
    // Native TEST BYTE observes the actual S4 only after destruction returns.
    if ((*flags & 1u) != 0 && heldOwner != nullptr) {
        memory::FastMemFree(memory::kFastMem, heldOwner, 0xd8u, nullptr);
    }
    return heldOwner;
}
DamageRacer* NFS_THISCALL DamageRacer::DeleteEntry(DamageRacer*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&DeleteIncoming) : "memory");
}
DamageRacer* NFS_THISCALL DamageRacer::DeleteFrom08(void*, unsigned) {
    asm volatile("sub $8,%%ecx\n\tjmp %P[entry]" : : [entry] "i"(&DeleteEntry));
}
DamageRacer* NFS_THISCALL DamageRacer::DeleteFrom4C(void*, unsigned) {
    asm volatile("sub $0x4c,%%ecx\n\tjmp %P[entry]" : : [entry] "i"(&DeleteEntry));
}
DamageRacer* NFS_THISCALL DamageRacer::DeleteFrom58(void*, unsigned) {
    asm volatile("sub $0x58,%%ecx\n\tjmp %P[entry]" : : [entry] "i"(&DeleteEntry));
}
DamageRacer* NFS_THISCALL DamageRacer::DeleteFrom60(void*, unsigned) {
    asm volatile("sub $0x60,%%ecx\n\tjmp %P[entry]" : : [entry] "i"(&DeleteEntry));
}
DamageRacer* NFS_THISCALL DamageRacer::DeleteFromB8(void*, unsigned) {
    asm volatile("sub $0xb8,%%ecx\n\tjmp %P[entry]" : : [entry] "i"(&DeleteEntry));
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006b8a00, nfs::car::DamageRacer::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006b8a00, nfs::car::DamageRacer::DestroyEntry);
NFS_BIND_CODE(0x006b9bf0, nfs::car::DamageRacer::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b9bf0, nfs::car::DamageRacer::DeleteEntry);
NFS_BIND_CODE(0x006b8aa0, nfs::car::DamageRacer::DeleteFrom08);
NFS_DIAGNOSTIC_CODE(0x006b8aa0, nfs::car::DamageRacer::DeleteFrom08);
NFS_BIND_CODE(0x006b8ab0, nfs::car::DamageRacer::DeleteFrom4C);
NFS_DIAGNOSTIC_CODE(0x006b8ab0, nfs::car::DamageRacer::DeleteFrom4C);
NFS_BIND_CODE(0x006b8ac0, nfs::car::DamageRacer::DeleteFrom58);
NFS_DIAGNOSTIC_CODE(0x006b8ac0, nfs::car::DamageRacer::DeleteFrom58);
NFS_BIND_CODE(0x006b8ad0, nfs::car::DamageRacer::DeleteFrom60);
NFS_DIAGNOSTIC_CODE(0x006b8ad0, nfs::car::DamageRacer::DeleteFrom60);
NFS_BIND_CODE(0x006b8ae0, nfs::car::DamageRacer::DeleteFromB8);
NFS_DIAGNOSTIC_CODE(0x006b8ae0, nfs::car::DamageRacer::DeleteFromB8);

NFS_BIND_CODE(0x006b9cc0, nfs::car::DamageRacer::DeleteEntry);
NFS_BIND_CODE(0x006b9c70, nfs::car::DamageRacer::DeleteFrom08);
NFS_BIND_CODE(0x006b9c80, nfs::car::DamageRacer::DeleteFrom4C);
NFS_BIND_CODE(0x006b9c90, nfs::car::DamageRacer::DeleteFrom58);
NFS_BIND_CODE(0x006b9ca0, nfs::car::DamageRacer::DeleteFrom60);
NFS_BIND_CODE(0x006b9cb0, nfs::car::DamageRacer::DeleteFromB8);
