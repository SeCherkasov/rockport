#include "game/file/archives/jdlz_encoder.h"
#include "core/hook.h"

namespace nfs::file {
__attribute__((naked, noipa)) unsigned JdlzEncoder::Encode(const void*, unsigned, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&JdlzEncoder::EncodeIncoming) : "memory");
}
} // namespace nfs::file
NFS_BIND_CODE(0x0065aff0, nfs::file::JdlzEncoder::Encode);
NFS_DIAGNOSTIC_CODE(0x0065aff0, nfs::file::JdlzEncoder::Encode);
