#include "game/frontend/packages/package_object_initialization.h"
#include "game/frontend/widgets/feobject.h"

#include "core/hook.h"

namespace nfs::frontend {
extern "C" unsigned __attribute__((noipa, force_align_arg_pointer))
PackageObjectInitializationBody(FEPackage* package, PackageObjectInitializationFrame* frame) {
    return package->InitializeObjectStatesBorrowed(*frame);
}
extern "C" unsigned __attribute__((noipa, force_align_arg_pointer))
PackageObjectScriptStateBody(FEObject* object) {
    return object->InitializePackageScriptState();
}

// Provider argument homes and this bridge's numerical frame distance are
// private. The visitor pointer names the actual native S-10 cell of its owner.
extern "C" unsigned __attribute__((naked, noipa))
PackageInitializeVisitReply(FEPackage*, PackageObjectInitializer*) {
    asm volatile(
        "pushl %ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %ebp, -8\n\t"
        "movl %esp, %ebp\n\t.cfi_def_cfa_register %ebp\n\t"
        "andl $-16, %esp\n\tsubl $12, %esp\n\t"
        "movl 8(%ebp), %ecx\n\tpushl 12(%ebp)\n\t"
        "call " NFS_ASM_CODE(5969248) "\n\t"
        "leave\n\t.cfi_def_cfa %esp, 4\n\t.cfi_restore %ebp\n\tret\n\t");
}

unsigned NFS_THISCALL __attribute__((naked, noipa))
FEPackage::InitializeObjectStates(FEPackage*) {
    asm volatile(
        "pushl $-1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "subl $8, %%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        // Native PUSH ECX initializes the actual visitorS-10 before its table.
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "subl $4, %%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %%esp, %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "addl $20, %%esp\n\t.cfi_adjust_cfa_offset -20\n\tret\n\t"
        :: [body] "i"(&PackageObjectInitializationBody) : "memory");
}

unsigned NFS_THISCALL __attribute__((naked, noipa))
PackageObjectInitializer::Visit(PackageObjectInitializer*, FEObject*) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -8\n\t"
        "movl 8(%%esp), %%esi\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret $4\n\t"
        :: [body] "i"(&PackageObjectScriptStateBody) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b8510, nfs::frontend::FEPackage::InitializeObjectStates);
NFS_DIAGNOSTIC_CODE(0x005b8510, nfs::frontend::FEPackage::InitializeObjectStates);
NFS_BIND_CODE(0x005b8470, nfs::frontend::PackageObjectInitializer::Visit);
NFS_DIAGNOSTIC_CODE(0x005b8470, nfs::frontend::PackageObjectInitializer::Visit);
