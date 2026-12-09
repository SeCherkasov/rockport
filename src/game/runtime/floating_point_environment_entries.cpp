#include "game/runtime/floating_point_environment.h"
#include "core/hook.h"

namespace nfs::runtime {
__attribute__((naked, noipa)) unsigned FloatingPointEnvironment::Control(unsigned, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&FloatingPointEnvironment::ControlIncoming) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007c4360, nfs::runtime::FloatingPointEnvironment::InitializeRuntime);
NFS_DIAGNOSTIC_CODE(0x007c4360, nfs::runtime::FloatingPointEnvironment::InitializeRuntime);
NFS_BIND_CODE(0x7cbb80, nfs::runtime::FloatingPointEnvironment::Control);
NFS_DIAGNOSTIC_CODE(0x7cbb80, nfs::runtime::FloatingPointEnvironment::Control);
NFS_BIND_CODE(0x7cbbd0, nfs::runtime::FloatingPointEnvironment::ControlWithoutDenormal);
NFS_DIAGNOSTIC_CODE(0x7cbbd0, nfs::runtime::FloatingPointEnvironment::ControlWithoutDenormal);
NFS_BIND_CODE(0x7cbc40, nfs::runtime::FloatingPointEnvironment::ControlFlags);
NFS_DIAGNOSTIC_CODE(0x7cbc40, nfs::runtime::FloatingPointEnvironment::ControlFlags);
NFS_BIND_CODE(0x7cbd90, nfs::runtime::FloatingPointEnvironment::ControlWord);
NFS_DIAGNOSTIC_CODE(0x7cbd90, nfs::runtime::FloatingPointEnvironment::ControlWord);
