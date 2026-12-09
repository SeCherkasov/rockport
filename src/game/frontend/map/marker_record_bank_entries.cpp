#include "game/frontend/map/marker_record_bank.h"
#include "core/hook.h"
namespace nfs::frontend::marker_bank_entries {
void __attribute__((noipa, force_align_arg_pointer)) ReadBody(void* storage,
        const volatile unsigned* homes, MarkerRecordBank::ReadReply* reply) {
    const unsigned index = homes[0];
    auto* first = reinterpret_cast<unsigned* const volatile*>(homes + 1);
    auto* second = reinterpret_cast<unsigned* const volatile*>(homes + 2);
    *reply = MarkerRecordBank(storage).ReadSecondaryBorrowed(index, *first, *second);
}
unsigned NFS_THISCALL Read(void*, unsigned, unsigned*, unsigned*) {
    asm volatile("subl $12, %%esp\n\t.cfi_adjust_cfa_offset 12\n\t"
                 "movl %%esp, %%edx\n\tleal 16(%%esp), %%eax\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
                 "popl %%eax\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "popl %%edx\n\t.cfi_adjust_cfa_offset -4\n\tret $12"
                 : : "i"(&ReadBody));
}
unsigned __attribute__((noipa, force_align_arg_pointer)) InsertBody(void* storage,
        const volatile unsigned* homes) {
    return MarkerRecordBank(storage).InsertSecondaryBorrowed(homes[0], homes[1]);
}
unsigned NFS_THISCALL Insert(void*, unsigned, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 : : "i"(&InsertBody));
}
void* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) Clear(void* s, unsigned a, unsigned b) { return MarkerRecordBank(s).Clear(a, b); }
void* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) ReleasePart(void* s, unsigned c) { return MarkerRecordBank(s).ReleasePart(c); }
void* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) ReleaseCategory(void* s, unsigned c) { return MarkerRecordBank(s).ReleaseCategory(c); }
unsigned NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) Contains(void* s, unsigned a, unsigned b) { return MarkerRecordBank(s).ContainsWord(a, b); }
void* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) CopyOut(void* s, void* out) { return MarkerRecordBank(s).CopyOut(out); }
void* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) CopyIn(void* s, void* in) { return MarkerRecordBank(s).CopyIn(in); }
}
NFS_BIND_CODE(0x00576b50, nfs::frontend::marker_bank_entries::Read);
NFS_DIAGNOSTIC_CODE(0x00576b50, nfs::frontend::marker_bank_entries::Read);
NFS_BIND_CODE(0x00576b80, nfs::frontend::marker_bank_entries::Insert);
NFS_DIAGNOSTIC_CODE(0x00576b80, nfs::frontend::marker_bank_entries::Insert);
NFS_BIND_CODE(0x00576c90, nfs::frontend::marker_bank_entries::Clear);
NFS_DIAGNOSTIC_CODE(0x00576c90, nfs::frontend::marker_bank_entries::Clear);
NFS_BIND_CODE(0x00576ce0, nfs::frontend::marker_bank_entries::ReleasePart);
NFS_DIAGNOSTIC_CODE(0x00576ce0, nfs::frontend::marker_bank_entries::ReleasePart);
NFS_BIND_CODE(0x00576e30, nfs::frontend::marker_bank_entries::ReleaseCategory);
NFS_DIAGNOSTIC_CODE(0x00576e30, nfs::frontend::marker_bank_entries::ReleaseCategory);
NFS_BIND_CODE(0x00576ed0, nfs::frontend::marker_bank_entries::Contains);
NFS_DIAGNOSTIC_CODE(0x00576ed0, nfs::frontend::marker_bank_entries::Contains);
NFS_BIND_CODE(0x00577600, nfs::frontend::marker_bank_entries::CopyOut);
NFS_DIAGNOSTIC_CODE(0x00577600, nfs::frontend::marker_bank_entries::CopyOut);
NFS_BIND_CODE(0x00577620, nfs::frontend::marker_bank_entries::CopyIn);
NFS_DIAGNOSTIC_CODE(0x00577620, nfs::frontend::marker_bank_entries::CopyIn);
