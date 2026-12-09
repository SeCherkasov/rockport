#include "game/car/damage/damageheli.h"
#include "platform/debug_break.h"

#include "core/hook.h"
#include "game/car/damage/damagevehicle.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"

namespace nfs::message { unsigned* DamageParams_TypeName(unsigned*); }
namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));

template <class T>
T Read(const void* object, unsigned displacement) {
    return *reinterpret_cast<const volatile T*>(reinterpret_cast<unsigned>(object) + displacement);
}
}  // namespace

void DamageHeli::InstallInterfaceTables() {
    primaryTable = NFS_AT(rdata_008AD230, 0x194);
    interfaceTable08 = NFS_AT(rdata_008AD230, 0x18c);
    damageListenerTable = NFS_AT(rdata_008AD230, 0x168);
    collisionListenerTable = NFS_AT(rdata_008AD230, 0x164);
    eventListenerTable = NFS_AT(rdata_008AD230, 0x158);
    sequencerListenerTable = NFS_AT(rdata_008AD230, 0x150);
}

void* DamageHeli::ConstructIncoming(void* self, volatile unsigned* originalWords) {
    // Native 6B9D00 holds the second word before observing the first word.
    void* second = reinterpret_cast<void*>(originalWords[1]);
    asm volatile("" : "+r"(second) : : "memory");
    void* const first = reinterpret_cast<void*>(originalWords[0]);
    DamageVehicle::ConstructEntry(self, first, second);
    auto& owner = *static_cast<DamageHeli*>(self);
    owner.unk_b8 = 0;
    owner.unk_bc = 0;
    owner.InstallInterfaceTables();
    return self;
}

__attribute__((naked, noipa)) void* NFS_THISCALL DamageHeli::ConstructEntry(void*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : [run] "i"(&DamageHeli::ConstructIncoming) : "memory");
}

void NFS_THISCALL DamageHeli::DestroyEntry(void* self) {
    static_cast<DamageHeli*>(self)->InstallInterfaceTables();
    DamageVehicle::DestroyEntry(self);
}

struct DamageHeli::Creation {
    volatile unsigned* const originalWord;
    void** const source;
    void* result = nullptr;
    volatile bool allocationCredit = false;

    static void Build(void* payload) {
        auto& state = *static_cast<Creation*>(payload);
        const void* record = Read<void*>(state.source, 0);
        message::DamageParams_TypeName(const_cast<unsigned*>(state.originalWord));
        if (Read<Word>(record, 4) == 0xa6b47facu) {
            unsigned name = Read<Word>(record, 0);
            asm volatile("" : "+r"(name) : : "memory");
            if (name != *state.originalWord) ::nfs::platform::BreakIntoDebugger();
        }
        void* allocation = memory::FastMemAlloc(memory::kFastMem, sizeof(DamageHeli), nullptr);
        *state.originalWord = reinterpret_cast<unsigned>(allocation);
        asm volatile("" : "+r"(allocation) : : "memory");
        state.allocationCredit = true;
        if (allocation != nullptr) {
            unsigned char scratch[16];
            state.result = ConstructEntry(allocation, state.source, scratch);
        }
        state.allocationCredit = false;
    }
    static void Release(void* payload) {
        auto& state = *static_cast<Creation*>(payload);
        if (!state.allocationCredit) return;
        state.allocationCredit = false;
        memory::FastMem::ReleaseBlock(reinterpret_cast<void*>(*state.originalWord), sizeof(DamageHeli));
    }
};

void* DamageHeli::CreateIncoming(volatile unsigned* originalWord) {
    void** const source = reinterpret_cast<void**>(*originalWord);
    Creation state{originalWord, source};
    platform::RunWithRuntimeCleanup(Creation::Build, Creation::Release, &state);
    return state.result;
}

__attribute__((naked, noipa)) void* DamageHeli::CreateEntry(void**) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[run]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [run] "i"(&DamageHeli::CreateIncoming) : "memory");
}

void* DamageHeli::DeleteIncoming(void* self, const volatile unsigned char* flags) {
    DestroyEntry(self);
    if ((*flags & 1u) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, sizeof(DamageHeli), nullptr);
    }
    return self;
}

__attribute__((naked, noipa)) void* NFS_THISCALL DamageHeli::DeleteEntry(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [run] "i"(&DamageHeli::DeleteIncoming) : "memory");
}

#define HELI_DELETE_ADJUSTER(Name, Displacement) \
    __attribute__((naked, noipa)) void* NFS_THISCALL DamageHeli::Name(void*, unsigned) { \
        asm volatile("sub $%c[offset],%%ecx\n\tjmp %P[target]" \
                     : : [offset] "i"(Displacement), [target] "i"(&DamageHeli::DeleteEntry) : "memory"); \
    }
HELI_DELETE_ADJUSTER(DeleteFrom08, 0x08)
HELI_DELETE_ADJUSTER(DeleteFrom4C, 0x4c)
HELI_DELETE_ADJUSTER(DeleteFrom58, 0x58)
HELI_DELETE_ADJUSTER(DeleteFrom60, 0x60)
#undef HELI_DELETE_ADJUSTER
}  // namespace nfs::car

NFS_BIND_CODE(0x006b9d00, nfs::car::DamageHeli::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b9d00, nfs::car::DamageHeli::ConstructEntry);
NFS_BIND_CODE(0x006b8af0, nfs::car::DamageHeli::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006b8af0, nfs::car::DamageHeli::DestroyEntry);
NFS_BIND_CODE(0x006baea0, nfs::car::DamageHeli::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006baea0, nfs::car::DamageHeli::CreateEntry);
NFS_BIND_CODE(0x006b9d60, nfs::car::DamageHeli::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b9d60, nfs::car::DamageHeli::DeleteEntry);
NFS_BIND_CODE(0x006b8b20, nfs::car::DamageHeli::DeleteFrom08);
NFS_DIAGNOSTIC_CODE(0x006b8b20, nfs::car::DamageHeli::DeleteFrom08);
NFS_BIND_CODE(0x006b8b30, nfs::car::DamageHeli::DeleteFrom4C);
NFS_DIAGNOSTIC_CODE(0x006b8b30, nfs::car::DamageHeli::DeleteFrom4C);
NFS_BIND_CODE(0x006b8b40, nfs::car::DamageHeli::DeleteFrom58);
NFS_DIAGNOSTIC_CODE(0x006b8b40, nfs::car::DamageHeli::DeleteFrom58);
NFS_BIND_CODE(0x006b8b50, nfs::car::DamageHeli::DeleteFrom60);
NFS_DIAGNOSTIC_CODE(0x006b8b50, nfs::car::DamageHeli::DeleteFrom60);
