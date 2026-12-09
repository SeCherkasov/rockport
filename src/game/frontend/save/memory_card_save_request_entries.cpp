#include "game/frontend/save/memory_card.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
struct MemoryCardSaveEntries {
    static void SaveIncoming(MemoryCard* card, const char* const volatile* name) {
        card->SaveBorrowed(*name);
    }
    // Borrow the original S+4 name cell across the size callback; native RET4.
    __attribute__((naked, noipa)) static void NFS_THISCALL Save(MemoryCard*, const char*) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                     :: "i"(&SaveIncoming) : "memory");
    }
    static unsigned char NFS_THISCALL Allow(MemoryCard* card, unsigned char forced) {
        return card->IsSaveAllowed(forced);
    }
    static void NFS_THISCALL ClearFlags(MemoryCard* card) {
        card->ClearSaveFlags();
    }
};
}
NFS_BIND_CODE(0x005188f0, nfs::frontend::MemoryCardSaveEntries::Save);
NFS_DIAGNOSTIC_CODE(0x005188f0, nfs::frontend::MemoryCardSaveEntries::Save);
NFS_BIND_CODE(0x005184d0, nfs::frontend::MemoryCardSaveEntries::Allow);
NFS_DIAGNOSTIC_CODE(0x005184d0, nfs::frontend::MemoryCardSaveEntries::Allow);
NFS_BIND_CODE(0x00518600, nfs::frontend::MemoryCardSaveEntries::ClearFlags);
NFS_DIAGNOSTIC_CODE(0x00518600, nfs::frontend::MemoryCardSaveEntries::ClearFlags);
