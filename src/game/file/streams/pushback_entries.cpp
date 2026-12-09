#include "game/file/streams/stream.h"
#include "core/hook.h"

namespace nfs::file {
__attribute__((naked, noipa)) int StreamService::PushBackByte(int, Stream*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StreamService::PushBackIncoming) : "memory");
}
} // namespace nfs::file
NFS_BIND_CODE(0x007cb420, nfs::file::StreamService::PushBackByte);
NFS_DIAGNOSTIC_CODE(0x007cb420, nfs::file::StreamService::PushBackByte);
