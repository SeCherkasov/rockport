#include "game/frontend/save/memory_card.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
struct MemoryCardLoadEntries {
    static unsigned CompleteIncoming(char* const volatile* name) {
        return MemoryCard::CompleteLoadBorrowed(*name);
    }
    // The ignored incoming ECX does not own the operation. The name remains
    // the original writable stack word through the initial trace callback.
    __attribute__((naked, noipa)) static unsigned NFS_THISCALL Complete(void*, char*) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
                     :: "i"(&CompleteIncoming) : "memory");
    }
};
}  // namespace nfs::frontend
NFS_BIND_CODE(0x00526c90, nfs::frontend::MemoryCardLoadEntries::Complete);
NFS_DIAGNOSTIC_CODE(0x00526c90, nfs::frontend::MemoryCardLoadEntries::Complete);
