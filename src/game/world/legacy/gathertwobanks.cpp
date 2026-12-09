#include "game/file/archives/resource_address_collection.h"
#include "core/hook.h"

namespace nfs::sweep19 {
// Native ignores ECX, returns EAX and consumes three stack arguments.
// The owner is reread between banks and before the solid-key stage.
__attribute__((naked, noinline)) int NFS_THISCALL GatherTwoBanks_7485b0(
        void*, void*, void**, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret $12"
                 :: "i"(&file::ResourceAddressCollection::AppendTwoBanksBorrowed)
                 : "memory");
}
}  // namespace nfs::sweep19

NFS_BIND_CODE(0x007485b0, nfs::sweep19::GatherTwoBanks_7485b0);
NFS_DIAGNOSTIC_CODE(0x007485b0, nfs::sweep19::GatherTwoBanks_7485b0);
