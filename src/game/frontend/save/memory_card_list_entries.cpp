#include "game/frontend/save/memory_card.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
struct MemoryCardListEntries {
    static unsigned DeletedIncoming(char* const volatile* name) {
        return MemoryCard::CompleteDeletedSaveBorrowed(*name);
    }
    static unsigned RecordsIncoming(void* const volatile* stream) {
        return MemoryCard::CompleteRecordListBorrowed(*stream);
    }
    // ECX is ignored; the physical S+4 is first read after the trace callback.
    __attribute__((naked, noipa)) static unsigned NFS_THISCALL Deleted(void*, char*) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
                     :: "i"(&DeletedIncoming) : "memory");
    }
    __attribute__((naked, noipa)) static unsigned NFS_STDCALL Records(void*) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
                     :: "i"(&RecordsIncoming) : "memory");
    }
    static unsigned NFS_THISCALL Continue(MemoryCard* card) {
        return card->ContinueAfterRecordListReply();
    }
    static unsigned NFS_THISCALL AutoSave(MemoryCard* card) {
        return card->HandleAutoSaveFailureReply();
    }
};
}  // namespace nfs::frontend
NFS_BIND_CODE(0x00519050, nfs::frontend::MemoryCardListEntries::Deleted);
NFS_DIAGNOSTIC_CODE(0x00519050, nfs::frontend::MemoryCardListEntries::Deleted);
NFS_BIND_CODE(0x0054f6d0, nfs::frontend::MemoryCardListEntries::Records);
NFS_DIAGNOSTIC_CODE(0x0054f6d0, nfs::frontend::MemoryCardListEntries::Records);
NFS_BIND_CODE(0x0054f5d0, nfs::frontend::MemoryCardListEntries::Continue);
NFS_DIAGNOSTIC_CODE(0x0054f5d0, nfs::frontend::MemoryCardListEntries::Continue);
NFS_BIND_CODE(0x00560940, nfs::frontend::MemoryCardListEntries::AutoSave);
NFS_DIAGNOSTIC_CODE(0x00560940, nfs::frontend::MemoryCardListEntries::AutoSave);
