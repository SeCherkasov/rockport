#include "game/lua/tables/table_insertion.h"
#include "core/hook.h"

namespace nfs::lua {
Value* TableInsertion::Insert(ValueStack*, TableStorage*, const Value*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&InsertIncoming) : "memory");
}
Value* TableInsertion::InsertInteger(ValueStack*, TableStorage*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&InsertIntegerIncoming) : "memory");
}
int TableInsertion::Measure(TableStorage*, int*, int*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&MeasureIncoming) : "memory");
}
unsigned* __attribute__((naked, noipa)) NewKey_60bd50(void*, void*, const unsigned*) {
    asm volatile("jmp %P0" : : "i"(&TableInsertion::Insert) : "memory");
}
void __attribute__((naked, noipa)) MeasureTableSpread_6079b0(void*, int*, int*) {
    asm volatile("jmp %P0" : : "i"(&TableInsertion::Measure) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x0060bd50, nfs::lua::NewKey_60bd50);
NFS_DIAGNOSTIC_CODE(0x0060bd50, nfs::lua::NewKey_60bd50);
NFS_BIND_CODE(0x006079b0, nfs::lua::MeasureTableSpread_6079b0);
NFS_DIAGNOSTIC_CODE(0x006079b0, nfs::lua::MeasureTableSpread_6079b0);

NFS_BIND_CODE(0x0060be50, nfs::lua::TableInsertion::InsertInteger);
NFS_DIAGNOSTIC_CODE(0x0060be50, nfs::lua::TableInsertion::InsertInteger);
