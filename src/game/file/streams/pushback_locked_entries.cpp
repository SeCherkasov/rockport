#include "game/file/streams/stream.h"
#include "core/hook.h"

namespace nfs::file {
__attribute__((naked, noipa)) int StreamService::PushBackByteLocked(int, Stream*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StreamService::PushBackLockedIncoming) : "memory");
}
} // namespace nfs::file
NFS_BIND_CODE(0x007cb380, nfs::file::StreamService::PushBackByteLocked);
NFS_DIAGNOSTIC_CODE(0x007cb380, nfs::file::StreamService::PushBackByteLocked);
