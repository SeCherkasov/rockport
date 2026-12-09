#include "game/frontend/packages/package_reader.h"
#include "game/frontend/widgets/fe_list.h"
#include "core/hook.h"

namespace nfs::frontend {
struct PackageLayoutEntries {
    static void __attribute__((noipa, force_align_arg_pointer)) Cell(PackageReader* reader,
        const package_reading::RecordChunk* record, FEList* grid, unsigned tag,
        volatile unsigned* scratch) {
        reader->ApplyLayoutCell(record, grid, tag, scratch);
    }
};
void NFS_THISCALL PackageReader::ApplyLayoutRecord(PackageReader*,
                                                 const package_reading::RecordChunk*) {
    asm volatile(
        "subl $0x10,%%esp\n\t.cfi_adjust_cfa_offset 16\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-24\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-28\n\t"
        "movl 0x1c(%%esp),%%esi\n\tmovzwl (%%esi),%%eax\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-32\n\t"
        "movl %%ecx,%%edi\n\tmovl 0xc(%%edi),%%ebx\n\t"
        "cmpl $0x634c,%%eax\n\tje 1f\n\tcmpl $0x724c,%%eax\n\tje 2f\n\t"
        "cmpl $0x734c,%%eax\n\tje 3f\n\tcmpl $0x764c,%%eax\n\tje 4f\n\t"
        "leal 0xc(%%esp),%%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $20,%%esp\n\t.cfi_adjust_cfa_offset -20\n\tjmp 5f\n\t"
        // Axis stores cross native POP boundaries; keep those physical reads.
        ".cfi_remember_state\n\t1: movl 0x24(%%edi),%%eax\n\tincl %%eax\n\tmovl %%eax,0x24(%%edi)\n\t"
        "movl 0x78(%%ebx),%%ecx\n\tmovl 4(%%esi),%%edx\n\t"
        "movl %%eax,%%edi\n\tleal (%%edi,%%edi,2),%%eax\n\tleal (%%ecx,%%eax,4),%%eax\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\tmovl %%edx,(%%eax)\n\t"
        "movl 8(%%esi),%%ecx\n\tpopl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "movl %%ecx,8(%%eax)\n\tjmp 6f\n\t.cfi_restore_state\n\t"
        ".cfi_remember_state\n\t2: movl 0x28(%%edi),%%eax\n\tincl %%eax\n\tmovl %%eax,0x28(%%edi)\n\t"
        "movl 0x7c(%%ebx),%%edx\n\tmovl %%eax,%%edi\n\tleal (%%edi,%%edi,2),%%ecx\n\t"
        "leal (%%edx,%%ecx,4),%%eax\n\tmovl 4(%%esi),%%ecx\n\t"
        "popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\tmovl %%ecx,(%%eax)\n\t"
        "movl 8(%%esi),%%edx\n\tpopl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "movl %%edx,8(%%eax)\n\tjmp 6f\n\t.cfi_restore_state\n\t"
        ".cfi_remember_state\n\t3: xorl %%eax,%%eax\n\tflds 8(%%esi)\n\tpopl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "flds 4(%%esi)\n\tpopl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "fstps 0x80(%%ebx)\n\tfstps 0x84(%%ebx)\n\tjmp 6f\n\t.cfi_restore_state\n\t"
        "4: flds 8(%%esi)\n\tflds 4(%%esi)\n\tfstps 0x68(%%ebx)\n\tfstps 0x6c(%%ebx)\n\t"
        "5: popl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "6: popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\t"
        "addl $0x10,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret $4"
        : : "i"(&PackageLayoutEntries::Cell) : "memory");
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x005bc790, nfs::frontend::PackageReader::ApplyLayoutRecord);
NFS_DIAGNOSTIC_CODE(0x005bc790, nfs::frontend::PackageReader::ApplyLayoutRecord);
