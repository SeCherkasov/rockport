#include "game/frontend/save/memory_card.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
struct MemoryCardCompletionEntries {
    static unsigned SaveIncoming(volatile unsigned* which) {
        return MemoryCard::CompleteSaveBorrowed(*which);
    }
    static unsigned ModeIncoming(void* const volatile* words) {
        return MemoryCard::CompleteModeChangeBorrowed(words[0], words[1]);
    }
    static unsigned HeaderIncoming(volatile MemoryCardHeaderCompletion* packet) {
        return MemoryCard::CompleteHeaderBorrowed(*packet);
    }

    // ECX is intentionally ignored, as in the original callback table slots.
    // Borrow the physical word: native 526B73 publishes 1 into this same cell.
    __attribute__((naked, noipa)) static unsigned NFS_THISCALL Save(void*, unsigned) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
                     :: "i"(&SaveIncoming) : "memory");
    }
    // Both words are first read after the optional trace; the first is read
    // only after resolving the second. Neither is copied at the entry.
    __attribute__((naked, noipa)) static unsigned NFS_THISCALL Mode(void*, void*, void*) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $8"
                     :: "i"(&ModeIncoming) : "memory");
    }
    // Original S+8 and S+C remain adjacent scratch, including provider output.
    __attribute__((naked, noipa)) static unsigned NFS_STDCALL Header(
        void*, unsigned, unsigned, unsigned) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $16"
                     :: "i"(&HeaderIncoming) : "memory");
    }
};
}  // namespace nfs::frontend
NFS_BIND_CODE(0x00526ac0, nfs::frontend::MemoryCardCompletionEntries::Save);
NFS_DIAGNOSTIC_CODE(0x00526ac0, nfs::frontend::MemoryCardCompletionEntries::Save);
NFS_BIND_CODE(0x00526f60, nfs::frontend::MemoryCardCompletionEntries::Mode);
NFS_DIAGNOSTIC_CODE(0x00526f60, nfs::frontend::MemoryCardCompletionEntries::Mode);
NFS_BIND_CODE(0x00559ac0, nfs::frontend::MemoryCardCompletionEntries::Header);
NFS_DIAGNOSTIC_CODE(0x00559ac0, nfs::frontend::MemoryCardCompletionEntries::Header);
