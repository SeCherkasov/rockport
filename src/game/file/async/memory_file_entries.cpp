#include "game/file/async/memory_file.h"
#include "core/hook.h"

namespace nfs::file {
void AddMemoryFile(void* image);

__attribute__((naked, noipa)) unsigned MemoryFile::Complete(void*) {
    // The accepted publication provider is void; native forwards its raw EAX.
    asm volatile("movl 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[publish]\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [publish] "i"(&AddMemoryFile) : "memory");
}
} // namespace nfs::file
NFS_BIND_CODE(0x006617a0, nfs::file::MemoryFile::Load);
NFS_DIAGNOSTIC_CODE(0x006617a0, nfs::file::MemoryFile::Load);
NFS_BIND_CODE(0x0065d540, nfs::file::MemoryFile::Complete);
NFS_DIAGNOSTIC_CODE(0x0065d540, nfs::file::MemoryFile::Complete);
