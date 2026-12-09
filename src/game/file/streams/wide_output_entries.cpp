#include "game/file/streams/wide_output.h"
#include "core/hook.h"

namespace nfs::file {
__attribute__((naked, noipa)) unsigned short StreamWideOutput::Put(unsigned short, Stream*) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StreamWideOutput::PutIncoming) : "memory");
}

__attribute__((naked, noipa)) unsigned short StreamWideOutput::PutUnlocked(int, Stream*) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StreamWideOutput::WriteIncoming) : "memory");
}

__attribute__((naked, noipa)) unsigned StreamWideOutput::DrainAndPut(int, Stream*) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StreamWideOutput::DrainIncoming) : "memory");
}

}  // namespace nfs::file

NFS_BIND_CODE(0x00860ac0, nfs::file::StreamWideOutput::Put);
NFS_DIAGNOSTIC_CODE(0x00860ac0, nfs::file::StreamWideOutput::Put);
NFS_BIND_CODE(0x00860b70, nfs::file::StreamWideOutput::PutUnlocked);
NFS_DIAGNOSTIC_CODE(0x00860b70, nfs::file::StreamWideOutput::PutUnlocked);
NFS_BIND_CODE(0x00860d20, nfs::file::StreamWideOutput::DrainAndPut);
NFS_DIAGNOSTIC_CODE(0x00860d20, nfs::file::StreamWideOutput::DrainAndPut);
