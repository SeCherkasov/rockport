#include "game/runtime/locale/multibyte_tables.h"
#include "core/hook.h"

namespace nfs::runtime {
// GetCPInfo can run before the requested page is published. Keep the actual
// incoming cell available to the later read, as in the native cdecl frame.
__attribute__((naked, noipa)) int MultibyteTables::Select(int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&MultibyteTables::ApplySelection) : "memory");
}
}
NFS_BIND_CODE(0x007dd4d0, nfs::runtime::MultibyteTables::Select);
NFS_DIAGNOSTIC_CODE(0x007dd4d0, nfs::runtime::MultibyteTables::Select);
NFS_BIND_CODE(0x007dd8c0, nfs::runtime::MultibyteTables::PublishCaseMap);
NFS_DIAGNOSTIC_CODE(0x007dd8c0, nfs::runtime::MultibyteTables::PublishCaseMap);
