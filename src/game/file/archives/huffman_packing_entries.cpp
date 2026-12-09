#include "game/file/archives/huffman_block_writer.h"
#include "core/hook.h"

namespace nfs::file {
__attribute__((naked, noipa)) unsigned HuffmanBlockWriter::PackPayload(void*, const void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&HuffmanBlockWriter::PackIncoming) : "memory");
}
__attribute__((naked, noipa)) unsigned HuffmanBlockWriter::WriteTaggedBlock(const void*, unsigned, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&HuffmanBlockWriter::WriteTaggedIncoming) : "memory");
}
} // namespace nfs::file
NFS_BIND_CODE(0x00650090, nfs::file::HuffmanBlockWriter::PackPayload);
NFS_DIAGNOSTIC_CODE(0x00650090, nfs::file::HuffmanBlockWriter::PackPayload);
NFS_BIND_CODE(0x00650120, nfs::file::HuffmanBlockWriter::WriteTaggedBlock);
NFS_DIAGNOSTIC_CODE(0x00650120, nfs::file::HuffmanBlockWriter::WriteTaggedBlock);
