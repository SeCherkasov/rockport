#include "game/file/archives/huffman_code_cost.h"
#include "core/hook.h"

namespace nfs::file {
__attribute__((naked, noipa)) int HuffmanCodeCost::Evaluate(void*, unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&HuffmanCodeCost::EvaluateIncoming) : "memory");
}
} // namespace nfs::file
NFS_BIND_CODE(0x0064ebf0, nfs::file::HuffmanCodeCost::Evaluate);
NFS_DIAGNOSTIC_CODE(0x0064ebf0, nfs::file::HuffmanCodeCost::Evaluate);
