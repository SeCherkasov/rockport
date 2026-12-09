#include "game/ai/pursuit/aipursuit.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::ai {
struct PursuitAttachmentEntries {
    static void Attach(AIPursuit* pursuit, void* volatile& attachment) {
        pursuit->AttachArgument(attachment);
    }
    static void Detach(AIPursuit* pursuit, void* volatile& attachment) {
        pursuit->DetachArgument(attachment);
    }
};

// The attachment callback publishes through the original caller's E+4 cell.
__attribute__((naked)) void NFS_THISCALL AIPursuit_OnAttached(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tsub $0x38,%%ecx\n\t"
                 "push %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&PursuitAttachmentEntries::Attach));
}

// The owner first captures the incoming pointer, then reuses the LOW BYTE of
// this original E+4 cell for the named-vehicle result across callbacks.
__attribute__((naked)) void NFS_THISCALL AIPursuit_OnDetached(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tsub $0x38,%%ecx\n\t"
                 "push %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&PursuitAttachmentEntries::Detach));
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00423df0, nfs::ai::AIPursuit_OnAttached);
NFS_DIAGNOSTIC_CODE(0x00423df0, nfs::ai::AIPursuit_OnAttached);
NFS_BIND_CODE(0x0042b550, nfs::ai::AIPursuit_OnDetached);
NFS_DIAGNOSTIC_CODE(0x0042b550, nfs::ai::AIPursuit_OnDetached);
