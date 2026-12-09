#include "game/file/archives/huffman_tree.h"
#include "core/hook.h"

namespace nfs::file {
__attribute__((naked, noipa)) void HuffmanTreeBuilder::Build(void*) {
    // Preserve the native uninitialized names[0] cell at entry ESP-0x408,
    // together with the original argument that is reloaded after merges.
    asm volatile("subl $0x830,%%esp\n\t.cfi_adjust_cfa_offset 0x830\n\t"
        "movl %%esp,%%edx\n\tleal 0x834(%%esp),%%eax\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $0x838,%%esp\n\t"
        ".cfi_adjust_cfa_offset -0x838\n\tret"
        : : [body] "i"(&HuffmanTreeBuilder::BuildIncoming) : "memory");
}
} // namespace nfs::file
NFS_BIND_CODE(0x0064ea60, nfs::file::HuffmanTreeBuilder::Build);
NFS_DIAGNOSTIC_CODE(0x0064ea60, nfs::file::HuffmanTreeBuilder::Build);
NFS_BIND_CODE(0x0064ea00, nfs::file::HuffmanTreeBuilder::AssignWidths);
NFS_DIAGNOSTIC_CODE(0x0064ea00, nfs::file::HuffmanTreeBuilder::AssignWidths);
