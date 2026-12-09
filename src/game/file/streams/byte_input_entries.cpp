#include "game/file/streams/byte_input.h"
#include "core/hook.h"

namespace nfs::file {
__attribute__((naked, noipa)) int StreamByteInput::Read(Stream*) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl $0x29\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&StreamByteInput::ReadIncoming) : "memory");
}

__attribute__((naked, noipa)) int StreamByteInput::ReadAgain(Stream*) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl $0x44\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&StreamByteInput::ReadIncoming) : "memory");
}

}  // namespace nfs::file

NFS_BIND_CODE(0x007cb550, nfs::file::StreamByteInput::Read);
NFS_DIAGNOSTIC_CODE(0x007cb550, nfs::file::StreamByteInput::Read);
NFS_BIND_CODE(0x007cb630, nfs::file::StreamByteInput::ReadAgain);
NFS_DIAGNOSTIC_CODE(0x007cb630, nfs::file::StreamByteInput::ReadAgain);
