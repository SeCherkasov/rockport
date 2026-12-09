#include "game/frontend/packages/package_object_advance.h"

#include "core/hook.h"

namespace nfs::frontend {
namespace {
void AdvanceObjectIncoming(FEPackage* package, PackageObjectPacket* packet) {
    package->AdvanceObjectBorrowed(*packet);
}

void AdvanceGroupIncoming(FEPackage* package, PackageObjectPacket* packet) {
    package->AdvanceGroupBorrowed(*packet);
}
}  // namespace

// Object elapsed is first read at the type dispatch, after script callbacks.
__attribute__((naked, noipa))
void NFS_THISCALL FEPackage::AdvanceObject(FEPackage*, FEObject*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 :: "i"(&AdvanceObjectIncoming) : "memory");
}

// Group elapsed is read only after the held group has a non-null first child.
__attribute__((naked, noipa))
void NFS_THISCALL FEPackage::AdvanceGroup(FEPackage*, FEObject*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 :: "i"(&AdvanceGroupIncoming) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005c17e0, nfs::frontend::FEPackage::AdvanceObject);
NFS_DIAGNOSTIC_CODE(0x005c17e0, nfs::frontend::FEPackage::AdvanceObject);
NFS_BIND_CODE(0x005b1670, nfs::frontend::FEPackage::AdvanceGroup);
NFS_DIAGNOSTIC_CODE(0x005b1670, nfs::frontend::FEPackage::AdvanceGroup);
