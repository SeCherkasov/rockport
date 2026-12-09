#include "game/file/archives/resource_address_collection.h"
#include "core/hook.h"

namespace nfs::sweep41 {
// Native ignores ECX, returns EAX and consumes three stack arguments.
// The output cell remains live across registry and child-buffer callbacks.
__attribute__((naked, noinline)) int NFS_THISCALL CollectOwnedHandles(
        void*, void*, unsigned*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret $12"
                 :: "i"(&file::ResourceAddressCollection::AppendOwnedListsBorrowed)
                 : "memory");
}
}  // namespace nfs::sweep41

NFS_BIND_CODE(0x00748700, nfs::sweep41::CollectOwnedHandles);
NFS_DIAGNOSTIC_CODE(0x00748700, nfs::sweep41::CollectOwnedHandles);
