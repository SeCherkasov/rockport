#include "game/frontend/save/memory_card.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
struct MemoryCardSaveSessionEntries {
    static void CompleteIncoming(volatile unsigned* words) {
        MemoryCard::CompleteAutoSaveBorrowed(words[0], words[1], words[2]);
    }
    // ECX is unused. Inputs are sampled between trace/track callbacks; the
    // third original word later carries the callback-visible tracked flag.
    __attribute__((naked, noipa)) static void NFS_STDCALL Complete(
        unsigned, unsigned, unsigned) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $12"
                     :: "i"(&CompleteIncoming) : "memory");
    }
    static void NFS_THISCALL Finish(MemoryCard* card) {
        card->FinishSaveSession();
    }
};
}  // namespace nfs::frontend
NFS_BIND_CODE(0x005271e0, nfs::frontend::MemoryCardSaveSessionEntries::Complete);
NFS_DIAGNOSTIC_CODE(0x005271e0, nfs::frontend::MemoryCardSaveSessionEntries::Complete);
NFS_BIND_CODE(0x00526860, nfs::frontend::MemoryCardSaveSessionEntries::Finish);
NFS_DIAGNOSTIC_CODE(0x00526860, nfs::frontend::MemoryCardSaveSessionEntries::Finish);
