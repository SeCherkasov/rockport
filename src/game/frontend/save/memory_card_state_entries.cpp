#include "game/frontend/save/memory_card.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
struct MemoryCardStateEntries {
    static bool Idle() {
        return MemoryCard::IsIdle();
    }
    static unsigned Result() {
        return MemoryCard::ResultCode();
    }
    static unsigned char Status() {
        return MemoryCard::StatusByte();
    }
    static void* Pending() {
        return MemoryCard::PendingContext();
    }
    static void ConfigureIncoming(const volatile unsigned* words) {
        MemoryCard::ConfigureRequestBorrowed(
            words[0], *reinterpret_cast<const char* const volatile*>(words + 1),
            *reinterpret_cast<void* const volatile*>(words + 2), words[3]);
    }
    // Borrow all four original words: an early publication can alias a later
    // argument or replace the global receiver. There is no copied input packet.
    __attribute__((naked, noipa)) static void Configure(
        unsigned, const char*, void*, unsigned) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                     :: "i"(&ConfigureIncoming) : "memory");
    }
    static void NFS_THISCALL EnableFlags(MemoryCard* card) {
        card->EnableSaveFlags();
    }
};
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00518090, nfs::frontend::MemoryCardStateEntries::Idle);
NFS_DIAGNOSTIC_CODE(0x00518090, nfs::frontend::MemoryCardStateEntries::Idle);
NFS_BIND_CODE(0x005180b0, nfs::frontend::MemoryCardStateEntries::Configure);
NFS_DIAGNOSTIC_CODE(0x005180b0, nfs::frontend::MemoryCardStateEntries::Configure);
NFS_BIND_CODE(0x005180f0, nfs::frontend::MemoryCardStateEntries::Result);
NFS_DIAGNOSTIC_CODE(0x005180f0, nfs::frontend::MemoryCardStateEntries::Result);
NFS_BIND_CODE(0x00518120, nfs::frontend::MemoryCardStateEntries::Status);
NFS_DIAGNOSTIC_CODE(0x00518120, nfs::frontend::MemoryCardStateEntries::Status);
NFS_BIND_CODE(0x00518710, nfs::frontend::MemoryCardStateEntries::EnableFlags);
NFS_DIAGNOSTIC_CODE(0x00518710, nfs::frontend::MemoryCardStateEntries::EnableFlags);
NFS_BIND_CODE(0x00518fd0, nfs::frontend::MemoryCardStateEntries::Pending);
NFS_DIAGNOSTIC_CODE(0x00518fd0, nfs::frontend::MemoryCardStateEntries::Pending);
