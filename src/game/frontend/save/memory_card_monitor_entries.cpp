#include "game/frontend/save/memory_card.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
struct MemoryCardMonitorEntries {
    static void MessageIncoming(void* source, void* const volatile* message) {
        MemoryCard::HandleStorageMessageBorrowed(source, *message);
    }
    static void MonitorIncoming(MemoryCard* card, const volatile unsigned char* monitor) {
        card->ResetStorageMonitorBorrowed(*monitor);
    }
    // Borrow S+4 through the trace before the message pointer is captured.
    __attribute__((naked, noipa)) static void NFS_THISCALL Message(void*, void*) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                     :: "i"(&MessageIncoming) : "memory");
    }
    // Only the original low BYTE is consumed, after the replay callback.
    __attribute__((naked, noipa)) static void NFS_THISCALL Monitor(
        MemoryCard*, unsigned char) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                     :: "i"(&MonitorIncoming) : "memory");
    }
    static unsigned Replay() {
        return MemoryCard::ReplayStorageEvent();
    }
};
}  // namespace nfs::frontend
NFS_BIND_CODE(0x00560bd0, nfs::frontend::MemoryCardMonitorEntries::Message);
NFS_DIAGNOSTIC_CODE(0x00560bd0, nfs::frontend::MemoryCardMonitorEntries::Message);
NFS_BIND_CODE(0x00562b20, nfs::frontend::MemoryCardMonitorEntries::Monitor);
NFS_DIAGNOSTIC_CODE(0x00562b20, nfs::frontend::MemoryCardMonitorEntries::Monitor);
NFS_BIND_CODE(0x00562a90, nfs::frontend::MemoryCardMonitorEntries::Replay);
NFS_DIAGNOSTIC_CODE(0x00562a90, nfs::frontend::MemoryCardMonitorEntries::Replay);
