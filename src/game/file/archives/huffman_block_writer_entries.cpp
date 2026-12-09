#include "game/file/archives/huffman_block_writer.h"
#include "core/hook.h"

namespace nfs::file {
namespace {
// Original EAX=sink, ECX=context, EDI=source, S+4=declared extent.
__attribute__((naked, noipa)) int WriteHuffmanBlock() {
    asm volatile("leal 4(%%esp),%%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
        : : [body] "i"(&HuffmanBlockWriter::WriteIncoming) : "memory");
}
}
}
NFS_BIND_CODE(0x0064ff50, nfs::file::WriteHuffmanBlock);
NFS_DIAGNOSTIC_CODE(0x0064ff50, nfs::file::WriteHuffmanBlock);
