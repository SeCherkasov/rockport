#include "game/car/physics/rbremote.h"

#include "core/hook.h"
#include "game/car/physics/rbvehicle.h"
#include "game/car/physics/body_creation.h"
#include "core/opaque.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"

namespace nfs::car {

struct RemoteBodyInterface130;
__attribute__((naked, noipa)) unsigned NFS_THISCALL RemoteBodyInterface130DefaultSlot5(
    const RemoteBodyInterface130*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

void RBRemote::InstallInterfaceTables() {
    primaryTable = NFS_AT(rdata_008AD230);
    interfaceTable_08 = NFS_AT(rdata_008AD008, 0x21c);
    interfaceTable_48 = NFS_AT(rdata_008AD008, 0x170);
    interfaceTable_50 = NFS_AT(rdata_008AD008, 0xc8);
    interfaceTable_58 = NFS_AT(rdata_008AD008, 0xc4);
    interfaceTable_60 = NFS_AT(rdata_008AD008, 0x8c);
    interfaceTable_64 = NFS_AT(rdata_008AD008, 0x88);
    interfaceTable_68 = NFS_AT(rdata_008AD008, 0x78);
    interfaceTable_130 = NFS_AT(rdata_008AD008, 0x58);
}

void* RBRemote::ConstructIncoming(void* self, volatile unsigned* originalWords) {
    void* second = reinterpret_cast<void*>(originalWords[1]);
    asm volatile("" : "+r"(second) : : "memory");
    void* const first = reinterpret_cast<void*>(originalWords[0]);
    RBVehicle::ConstructEntry(self, first, second);
    static_cast<RBRemote*>(self)->InstallInterfaceTables();
    return self;
}

__attribute__((naked, noipa)) void* NFS_THISCALL RBRemote::ConstructEntry(void*, void**, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : [run] "i"(&RBRemote::ConstructIncoming) : "memory");
}

void NFS_THISCALL RBRemote::DestroyEntry(void* self) {
    static_cast<RBRemote*>(self)->InstallInterfaceTables();
    RBVehicle::DestroyEntry(self);
}

void* RBRemote::CreateIncoming(volatile unsigned* originalWord) {
    return body_creation::Create<RBRemote>(originalWord);
}

__attribute__((naked, noipa)) void* RBRemote::CreateEntry(void**) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[run]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [run] "i"(&RBRemote::CreateIncoming) : "memory");
}

void* RBRemote::DeleteIncoming(void* self, const volatile unsigned char* flags) {
    DestroyEntry(self);
    if ((*flags & 1u) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, sizeof(RBRemote), nullptr);
    }
    return self;
}

__attribute__((naked, noipa)) void* NFS_THISCALL RBRemote::DeleteEntry(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [run] "i"(&RBRemote::DeleteIncoming) : "memory");
}

#define REMOTE_DELETE_ADJUSTER(Name, Offset) \
    __attribute__((naked, noipa)) void* NFS_THISCALL RBRemote::Name(void*, unsigned) { \
        asm volatile("sub $%c[offset],%%ecx\n\tjmp %P[target]" \
                     : : [offset] "i"(Offset), [target] "i"(&RBRemote::DeleteEntry) : "memory"); \
    }
REMOTE_DELETE_ADJUSTER(DeleteFrom08, 0x08)
REMOTE_DELETE_ADJUSTER(DeleteFrom48, 0x48)
REMOTE_DELETE_ADJUSTER(DeleteFrom50, 0x50)
REMOTE_DELETE_ADJUSTER(DeleteFrom58, 0x58)
REMOTE_DELETE_ADJUSTER(DeleteFrom68, 0x68)
REMOTE_DELETE_ADJUSTER(DeleteFrom130, 0x130)
#undef REMOTE_DELETE_ADJUSTER

}  // namespace nfs::car

NFS_BIND_CODE(0x006b8650, nfs::car::RBRemote::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b8650, nfs::car::RBRemote::ConstructEntry);
NFS_BIND_CODE(0x006b8730, nfs::car::RBRemote::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006b8730, nfs::car::RBRemote::DestroyEntry);
NFS_BIND_CODE(0x006b97f0, nfs::car::RBRemote::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006b97f0, nfs::car::RBRemote::CreateEntry);
NFS_BIND_CODE(0x006b98f0, nfs::car::RBRemote::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b98f0, nfs::car::RBRemote::DeleteEntry);
NFS_BIND_CODE(0x006b86d0, nfs::car::RBRemote::DeleteFrom08);
NFS_DIAGNOSTIC_CODE(0x006b86d0, nfs::car::RBRemote::DeleteFrom08);
NFS_BIND_CODE(0x006b86e0, nfs::car::RBRemote::DeleteFrom48);
NFS_DIAGNOSTIC_CODE(0x006b86e0, nfs::car::RBRemote::DeleteFrom48);
NFS_BIND_CODE(0x006b86f0, nfs::car::RBRemote::DeleteFrom50);
NFS_DIAGNOSTIC_CODE(0x006b86f0, nfs::car::RBRemote::DeleteFrom50);
NFS_BIND_CODE(0x006b8700, nfs::car::RBRemote::DeleteFrom58);
NFS_DIAGNOSTIC_CODE(0x006b8700, nfs::car::RBRemote::DeleteFrom58);
NFS_BIND_CODE(0x006b8710, nfs::car::RBRemote::DeleteFrom68);
NFS_DIAGNOSTIC_CODE(0x006b8710, nfs::car::RBRemote::DeleteFrom68);
NFS_BIND_CODE(0x006b8720, nfs::car::RBRemote::DeleteFrom130);
NFS_DIAGNOSTIC_CODE(0x006b8720, nfs::car::RBRemote::DeleteFrom130);

NFS_BIND_CODE(0x006b86c0, nfs::car::RemoteBodyInterface130DefaultSlot5);
NFS_DIAGNOSTIC_CODE(0x006b86c0, nfs::car::RemoteBodyInterface130DefaultSlot5);
