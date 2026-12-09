#include "game/frontend/packages/package_object_lookup.h"

#include "core/hook.h"

namespace nfs::frontend {
extern "C" FEObject* __attribute__((noipa, force_align_arg_pointer))
PackageGuidQueryBody(FEPackage* package, PackageGuidQueryFrame* frame) {
    return package->FindObjectByGuidBorrowed(*frame);
}

// The argument, tail read, receiver adjustment, and two outgoing words retain
// their native order. AddNode remains the accepted intrusive-list provider.
void* NFS_THISCALL __attribute__((naked, noipa))
FEPackage::AdoptObject(FEPackage*, FEObject*) {
    asm volatile(
        "movl 4(%esp), %eax\n\t"
        "movl 80(%ecx), %edx\n\taddl $68, %ecx\n\t"
        "pushl %eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(5959312) "\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4\n\t");
}

// Keep state S-4 and the three actual finder words S-18..S-10. The two
// native handler-control words are reserved; portable cleanup owns unwinding.
// Additional helper/call-return cells and their aliases are private.
FEObject* NFS_THISCALL __attribute__((naked, noipa))
FEPackage::FindObjectByGuid(FEPackage*, unsigned) {
    asm volatile(
        "pushl $-1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "subl $24, %%esp\n\t.cfi_adjust_cfa_offset 24\n\t"
        "movl %%esp, %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "addl $28, %%esp\n\t.cfi_adjust_cfa_offset -28\n\tret $4\n\t"
        :: [body] "i"(&PackageGuidQueryBody) : "memory");
}

// Partial AL keeps the upper 24 item-pointer bits; EDX keeps the serial read
// before comparison. No helper setup can move these native reads or stores.
unsigned NFS_THISCALL __attribute__((naked, noipa))
PackageGuidLookup::Visit(PackageGuidLookup*, FEObject*) {
    asm volatile(
        "movl 4(%esp), %eax\n\tmovl 12(%eax), %edx\n\t"
        "cmpl 4(%ecx), %edx\n\tjne 1f\n\t"
        "movl %eax, 8(%ecx)\n\txorb %al, %al\n\tret $4\n\t"
        "1: movb $1, %al\n\tret $4\n\t");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0050db90, nfs::frontend::FEPackage::AdoptObject);
NFS_DIAGNOSTIC_CODE(0x0050db90, nfs::frontend::FEPackage::AdoptObject);
NFS_BIND_CODE(0x005b85a0, nfs::frontend::FEPackage::FindObjectByGuid);
NFS_DIAGNOSTIC_CODE(0x005b85a0, nfs::frontend::FEPackage::FindObjectByGuid);
NFS_BIND_CODE(0x005b1620, nfs::frontend::PackageGuidLookup::Visit);
NFS_DIAGNOSTIC_CODE(0x005b1620, nfs::frontend::PackageGuidLookup::Visit);
