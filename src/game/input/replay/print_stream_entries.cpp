#include "game/input/replay/print_stream.h"
#include "core/hook.h"

namespace nfs::replay {
__attribute__((naked, noipa)) int ReplayPrintStream::Read(unsigned char*, int, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ReplayPrintStream::ReadIncoming) : "memory");
}
} // namespace nfs::replay
NFS_BIND_CODE(0x0064c8b0, nfs::replay::ReplayPrintStream::Read);
NFS_DIAGNOSTIC_CODE(0x0064c8b0, nfs::replay::ReplayPrintStream::Read);
NFS_BIND_CODE(0x00660730, nfs::replay::ReplayPrintStream::DrainFile);
NFS_DIAGNOSTIC_CODE(0x00660730, nfs::replay::ReplayPrintStream::DrainFile);
