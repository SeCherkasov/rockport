#include "game/frontend/save/memory_card.h"
#include "game/frontend/save/memory_card_dialog_screen.h"
#include "game/save/storage.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
struct MemoryCardDirectoryEntries {
    static unsigned NFS_STDCALL Read(save::StorageFileRecord* record) {
        return MemoryCard::ReplayDirectoryRecordReply(*record);
    }
    static unsigned ReceiveIncoming(save::StorageFileRecord* const volatile* record) {
        return MemoryCard::ReceiveDirectoryRecordBorrowed(*record);
    }
    static bool AppendIncoming(MemoryCardDialogScreen* screen,
                               volatile MemoryCardRowRequest* request) {
        return screen->AppendSaveRowBorrowed(*request);
    }

    // Trace10 can modify the original record word before it is held.
    __attribute__((naked, noipa)) static unsigned NFS_THISCALL Receive(
        void*, save::StorageFileRecord*) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
                     :: "i"(&ReceiveIncoming) : "memory");
    }
    // Borrow all four true words through Allocate/CopyN/Copy; do not rebuild
    // a synthetic packet before those callbacks have completed.
    __attribute__((naked, noipa)) static bool NFS_THISCALL Append(
        MemoryCardDialogScreen*, const char*, const char*, unsigned, unsigned) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                     :: "i"(&AppendIncoming) : "memory");
    }
};
}  // namespace nfs::frontend
NFS_BIND_CODE(0x00517e90, nfs::frontend::MemoryCardDirectoryEntries::Read);
NFS_DIAGNOSTIC_CODE(0x00517e90, nfs::frontend::MemoryCardDirectoryEntries::Read);
NFS_BIND_CODE(0x0054f610, nfs::frontend::MemoryCardDirectoryEntries::Receive);
NFS_DIAGNOSTIC_CODE(0x0054f610, nfs::frontend::MemoryCardDirectoryEntries::Receive);
NFS_BIND_CODE(0x005438c0, nfs::frontend::MemoryCardDirectoryEntries::Append);
NFS_DIAGNOSTIC_CODE(0x005438c0, nfs::frontend::MemoryCardDirectoryEntries::Append);
