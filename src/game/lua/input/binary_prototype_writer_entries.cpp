#include "game/lua/input/binary_prototype_writer.h"
#include "core/hook.h"

namespace nfs::lua {
void BinaryPrototypeWriter::WriteFunction(FunctionPrototype*, PrototypeName*, BinaryPrototypeOutput*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
        :: "i"(&WriteFunctionIncoming) : "memory");
}
void BinaryPrototypeWriter::WriteLocals(FunctionPrototype*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&WriteLocalsIncoming) : "memory");
}
void BinaryPrototypeWriter::WriteUpvalues(FunctionPrototype*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&WriteUpvaluesIncoming) : "memory");
}
void BinaryPrototypeWriter::WriteConstants(FunctionPrototype*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&WriteConstantsIncoming) : "memory");
}
void __attribute__((naked, noipa)) DumpString_606e60() {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&BinaryPrototypeWriter::WriteString) : "memory");
}
void __attribute__((naked, noipa)) DumpCode_606ec0() {
    asm volatile("push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&BinaryPrototypeWriter::WriteInstructions) : "memory");
}
void __attribute__((naked, noipa)) DumpLines_606ff0() {
    asm volatile("push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&BinaryPrototypeWriter::WriteLines) : "memory");
}
}  // namespace nfs::lua
NFS_BIND_CODE(0x00606e60, nfs::lua::DumpString_606e60);
NFS_DIAGNOSTIC_CODE(0x00606e60, nfs::lua::DumpString_606e60);
NFS_BIND_CODE(0x00606ec0, nfs::lua::DumpCode_606ec0);
NFS_DIAGNOSTIC_CODE(0x00606ec0, nfs::lua::DumpCode_606ec0);
NFS_BIND_CODE(0x00606f00, nfs::lua::BinaryPrototypeWriter::WriteLocals);
NFS_DIAGNOSTIC_CODE(0x00606f00, nfs::lua::BinaryPrototypeWriter::WriteLocals);
NFS_BIND_CODE(0x00606ff0, nfs::lua::DumpLines_606ff0);
NFS_DIAGNOSTIC_CODE(0x00606ff0, nfs::lua::DumpLines_606ff0);
NFS_BIND_CODE(0x00607030, nfs::lua::BinaryPrototypeWriter::WriteUpvalues);
NFS_DIAGNOSTIC_CODE(0x00607030, nfs::lua::BinaryPrototypeWriter::WriteUpvalues);
NFS_BIND_CODE(0x006070d0, nfs::lua::BinaryPrototypeWriter::WriteConstants);
NFS_DIAGNOSTIC_CODE(0x006070d0, nfs::lua::BinaryPrototypeWriter::WriteConstants);
NFS_BIND_CODE(0x00607200, nfs::lua::BinaryPrototypeWriter::WriteFunction);
NFS_DIAGNOSTIC_CODE(0x00607200, nfs::lua::BinaryPrototypeWriter::WriteFunction);
