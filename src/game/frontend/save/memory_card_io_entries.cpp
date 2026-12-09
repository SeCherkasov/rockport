#include "game/frontend/save/memory_card.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
struct MemoryCardIoEntries {
    static void LoadIncoming(MemoryCard* card, const char* const volatile* name) {
        card->LoadBorrowed(*name);
    }
    static void BeginRunIncoming(MemoryCard* card, const volatile unsigned char* flag) {
        card->BeginRunBorrowed(*flag);
    }
    // The native name is read after the profile-size callback, not on entry.
    __attribute__((naked, noipa)) static void NFS_THISCALL Load(MemoryCard*, const char*) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                     :: "i"(&LoadIncoming) : "memory");
    }
    // The native BYTE is first read after both storage flag callbacks.
    __attribute__((naked, noipa)) static void NFS_THISCALL BeginRun(
        MemoryCard*, unsigned char) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                     :: "i"(&BeginRunIncoming) : "memory");
    }
    static void NFS_THISCALL Delete(MemoryCard* card, const char* name) {
        card->Delete(name);
    }
    static void NFS_THISCALL ProcessQueue(MemoryCard* card) {
        card->ProcessQueuedOperation();
    }
};
}  // namespace nfs::frontend
NFS_BIND_CODE(0x005189f0, nfs::frontend::MemoryCardIoEntries::Load);
NFS_DIAGNOSTIC_CODE(0x005189f0, nfs::frontend::MemoryCardIoEntries::Load);
NFS_BIND_CODE(0x00518ac0, nfs::frontend::MemoryCardIoEntries::Delete);
NFS_DIAGNOSTIC_CODE(0x00518ac0, nfs::frontend::MemoryCardIoEntries::Delete);
NFS_BIND_CODE(0x005268b0, nfs::frontend::MemoryCardIoEntries::BeginRun);
NFS_DIAGNOSTIC_CODE(0x005268b0, nfs::frontend::MemoryCardIoEntries::BeginRun);
NFS_BIND_CODE(0x00563cb0, nfs::frontend::MemoryCardIoEntries::ProcessQueue);
NFS_DIAGNOSTIC_CODE(0x00563cb0, nfs::frontend::MemoryCardIoEntries::ProcessQueue);
