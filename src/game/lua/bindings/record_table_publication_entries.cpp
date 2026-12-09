#include "game/lua/bindings/record_table_publication.h"
#include "core/hook.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {
// Only these ABI fronts borrow the original two cdecl words.
void __attribute__((naked, noipa)) PublishRecord_624730(void*, const void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %[key]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [key] "i"(&::nfs::copy::raw::rdata_008A72F0[0]),
           [run] "i"(&RecordTablePublication::Signed)
        : "eax", "ecx", "edx", "memory", "cc");
}
void __attribute__((naked, noipa)) PublishRecord_624cc0(void*, const void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %[key]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [key] "i"(&::nfs::copy::raw::rdata_008A7400[0]),
           [run] "i"(&RecordTablePublication::Flag)
        : "eax", "ecx", "edx", "memory", "cc");
}
void __attribute__((naked, noipa)) PublishRecord_625610(void*, const void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %[key]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [key] "i"(&::nfs::copy::raw::rdata_008A7620[0]),
           [run] "i"(&RecordTablePublication::Signed)
        : "eax", "ecx", "edx", "memory", "cc");
}
void __attribute__((naked, noipa)) PublishRecord_625d60(void*, const void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %[key]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [key] "i"(&::nfs::copy::raw::rdata_008A7790[0]),
           [run] "i"(&RecordTablePublication::Signed)
        : "eax", "ecx", "edx", "memory", "cc");
}
void __attribute__((naked, noipa)) PublishRecord_625dc0(void*, const void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %[key]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [key] "i"(&::nfs::copy::raw::rdata_008A77A0[0]),
           [run] "i"(&RecordTablePublication::Unsigned)
        : "eax", "ecx", "edx", "memory", "cc");
}
void __attribute__((naked, noipa)) PublishRecord_626160(void*, const void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %[key]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [key] "i"(&::nfs::copy::raw::rdata_008A7838[0]),
           [run] "i"(&RecordTablePublication::Flag)
        : "eax", "ecx", "edx", "memory", "cc");
}
void __attribute__((naked, noipa)) PublishRecord_626240(void*, const void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %[key]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [key] "i"(&::nfs::copy::raw::rdata_008A7868[0]),
           [run] "i"(&RecordTablePublication::NumberBits)
        : "eax", "ecx", "edx", "memory", "cc");
}
void __attribute__((naked, noipa)) PublishRecord_626510(void*, const void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %[key]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [key] "i"(&::nfs::copy::raw::rdata_008A78E8[0]),
           [run] "i"(&RecordTablePublication::Flag)
        : "eax", "ecx", "edx", "memory", "cc");
}
void __attribute__((naked, noipa)) PublishRecord_626660(void*, const void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %[key]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [key] "i"(&::nfs::copy::raw::rdata_008A7918[0]),
           [run] "i"(&RecordTablePublication::Signed)
        : "eax", "ecx", "edx", "memory", "cc");
}
void __attribute__((naked, noipa)) PublishRecord_6266a0(void*, const void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %[key]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [key] "i"(&::nfs::copy::raw::rdata_008A7924[0]),
           [run] "i"(&RecordTablePublication::Signed)
        : "eax", "ecx", "edx", "memory", "cc");
}
void __attribute__((naked, noipa)) PublishRecord_6266e0(void*, const void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %[key]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [key] "i"(&::nfs::copy::raw::rdata_008A792C[0]),
           [run] "i"(&RecordTablePublication::Flag)
        : "eax", "ecx", "edx", "memory", "cc");
}
void __attribute__((naked, noipa)) PublishRecord_6268d0(void*, const void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[run]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [run] "i"(&RecordTablePublication::OptionalText)
        : "eax", "ecx", "edx", "memory", "cc");
}
}  // namespace nfs::lua
NFS_BIND_CODE(0x00624730, nfs::lua::PublishRecord_624730);
NFS_DIAGNOSTIC_CODE(0x00624730, nfs::lua::PublishRecord_624730);
NFS_BIND_CODE(0x00624cc0, nfs::lua::PublishRecord_624cc0);
NFS_DIAGNOSTIC_CODE(0x00624cc0, nfs::lua::PublishRecord_624cc0);
NFS_BIND_CODE(0x00625610, nfs::lua::PublishRecord_625610);
NFS_DIAGNOSTIC_CODE(0x00625610, nfs::lua::PublishRecord_625610);
NFS_BIND_CODE(0x00625d60, nfs::lua::PublishRecord_625d60);
NFS_DIAGNOSTIC_CODE(0x00625d60, nfs::lua::PublishRecord_625d60);
NFS_BIND_CODE(0x00625dc0, nfs::lua::PublishRecord_625dc0);
NFS_DIAGNOSTIC_CODE(0x00625dc0, nfs::lua::PublishRecord_625dc0);
NFS_BIND_CODE(0x00626160, nfs::lua::PublishRecord_626160);
NFS_DIAGNOSTIC_CODE(0x00626160, nfs::lua::PublishRecord_626160);
NFS_BIND_CODE(0x00626240, nfs::lua::PublishRecord_626240);
NFS_DIAGNOSTIC_CODE(0x00626240, nfs::lua::PublishRecord_626240);
NFS_BIND_CODE(0x00626510, nfs::lua::PublishRecord_626510);
NFS_DIAGNOSTIC_CODE(0x00626510, nfs::lua::PublishRecord_626510);
NFS_BIND_CODE(0x00626660, nfs::lua::PublishRecord_626660);
NFS_DIAGNOSTIC_CODE(0x00626660, nfs::lua::PublishRecord_626660);
NFS_BIND_CODE(0x006266a0, nfs::lua::PublishRecord_6266a0);
NFS_DIAGNOSTIC_CODE(0x006266a0, nfs::lua::PublishRecord_6266a0);
NFS_BIND_CODE(0x006266e0, nfs::lua::PublishRecord_6266e0);
NFS_DIAGNOSTIC_CODE(0x006266e0, nfs::lua::PublishRecord_6266e0);
NFS_BIND_CODE(0x006268d0, nfs::lua::PublishRecord_6268d0);
NFS_DIAGNOSTIC_CODE(0x006268d0, nfs::lua::PublishRecord_6268d0);
