#include "game/car/physics/rbcop.h"

#include "core/hook.h"
#include "game/car/physics/rbvehicle.h"
#include "game/car/physics/body_creation.h"
#include "core/opaque.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"

namespace nfs::car {

void RBCop::InstallInterfaceTables() {
    primaryTable = NFS_AT(rdata_008AD008);
    interfaceTable_08 = NFS_AT(rdata_008ACDE0, 0x21c);
    interfaceTable_48 = NFS_AT(rdata_008ACDE0, 0x170);
    interfaceTable_50 = NFS_AT(rdata_008ACDE0, 0xc8);
    interfaceTable_58 = NFS_AT(rdata_008ACDE0, 0xc4);
    interfaceTable_60 = NFS_AT(rdata_008ACDE0, 0x8c);
    interfaceTable_64 = NFS_AT(rdata_008ACDE0, 0x88);
    interfaceTable_68 = NFS_AT(rdata_008ACDE0, 0x78);
    interfaceTable_130 = NFS_AT(rdata_008ACDE0, 0x58);
}

void* RBCop::ConstructIncoming(void* self, volatile unsigned* originalWords) {
    void* second = reinterpret_cast<void*>(originalWords[1]);
    asm volatile("" : "+r"(second) : : "memory");
    void* const first = reinterpret_cast<void*>(originalWords[0]);
    RBVehicle::ConstructEntry(self, first, second);
    static_cast<RBCop*>(self)->InstallInterfaceTables();
    return self;
}

__attribute__((naked, noipa)) void* NFS_THISCALL RBCop::ConstructEntry(void*, void**, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : [run] "i"(&RBCop::ConstructIncoming) : "memory");
}

void NFS_THISCALL RBCop::DestroyEntry(void* self) {
    static_cast<RBCop*>(self)->InstallInterfaceTables();
    RBVehicle::DestroyEntry(self);
}

void* RBCop::CreateIncoming(volatile unsigned* originalWord) {
    return body_creation::Create<RBCop>(originalWord);
}

__attribute__((naked, noipa)) void* RBCop::CreateEntry(void**) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[run]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [run] "i"(&RBCop::CreateIncoming) : "memory");
}

void* RBCop::DeleteIncoming(void* self, const volatile unsigned char* flags) {
    DestroyEntry(self);
    if ((*flags & 1u) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, sizeof(RBCop), nullptr);
    }
    return self;
}

__attribute__((naked, noipa)) void* NFS_THISCALL RBCop::DeleteEntry(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [run] "i"(&RBCop::DeleteIncoming) : "memory");
}

#define COP_DELETE_ADJUSTER(Name, Offset) \
    __attribute__((naked, noipa)) void* NFS_THISCALL RBCop::Name(void*, unsigned) { \
        asm volatile("sub $%c[offset],%%ecx\n\tjmp %P[target]" \
                     : : [offset] "i"(Offset), [target] "i"(&RBCop::DeleteEntry) : "memory"); \
    }
COP_DELETE_ADJUSTER(DeleteFrom08, 0x08)
COP_DELETE_ADJUSTER(DeleteFrom48, 0x48)
COP_DELETE_ADJUSTER(DeleteFrom50, 0x50)
COP_DELETE_ADJUSTER(DeleteFrom58, 0x58)
COP_DELETE_ADJUSTER(DeleteFrom68, 0x68)
COP_DELETE_ADJUSTER(DeleteFrom130, 0x130)
#undef COP_DELETE_ADJUSTER

}  // namespace nfs::car

NFS_BIND_CODE(0x006b8540, nfs::car::RBCop::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b8540, nfs::car::RBCop::ConstructEntry);
NFS_BIND_CODE(0x006b8600, nfs::car::RBCop::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006b8600, nfs::car::RBCop::DestroyEntry);
NFS_BIND_CODE(0x006b96c0, nfs::car::RBCop::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006b96c0, nfs::car::RBCop::CreateEntry);
NFS_BIND_CODE(0x006b97c0, nfs::car::RBCop::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b97c0, nfs::car::RBCop::DeleteEntry);
NFS_BIND_CODE(0x006b85a0, nfs::car::RBCop::DeleteFrom08);
NFS_DIAGNOSTIC_CODE(0x006b85a0, nfs::car::RBCop::DeleteFrom08);
NFS_BIND_CODE(0x006b85b0, nfs::car::RBCop::DeleteFrom48);
NFS_DIAGNOSTIC_CODE(0x006b85b0, nfs::car::RBCop::DeleteFrom48);
NFS_BIND_CODE(0x006b85c0, nfs::car::RBCop::DeleteFrom50);
NFS_DIAGNOSTIC_CODE(0x006b85c0, nfs::car::RBCop::DeleteFrom50);
NFS_BIND_CODE(0x006b85d0, nfs::car::RBCop::DeleteFrom58);
NFS_DIAGNOSTIC_CODE(0x006b85d0, nfs::car::RBCop::DeleteFrom58);
NFS_BIND_CODE(0x006b85e0, nfs::car::RBCop::DeleteFrom68);
NFS_DIAGNOSTIC_CODE(0x006b85e0, nfs::car::RBCop::DeleteFrom68);
NFS_BIND_CODE(0x006b85f0, nfs::car::RBCop::DeleteFrom130);
NFS_DIAGNOSTIC_CODE(0x006b85f0, nfs::car::RBCop::DeleteFrom130);
