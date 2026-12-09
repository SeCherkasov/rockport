#include "game/frontend/save/memory_card_imp.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::frontend {
struct MemoryCardImpEntries {
    static MemoryCardSaveInfo* CreateIncoming(
        MemoryCardImp* owner, const volatile unsigned* words) {
        return owner->CreateSaveInfoBorrowed(words[0], words[2]);
    }
    // Mode is read after Clear; extra is read after the title publication.
    __attribute__((naked, noipa)) static MemoryCardSaveInfo* NFS_THISCALL Create(
        MemoryCardImp*, unsigned, unsigned, unsigned) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                     "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                     :: "i"(&CreateIncoming) : "memory");
    }
    static void NFS_THISCALL Release(MemoryCardImp* owner) {
        owner->ReleaseSaveInfo();
    }
    static const char* NFS_THISCALL Prefix(MemoryCardImp* owner) {
        return MemoryCardImp::Prefix(owner);
    }
};
}  // namespace nfs::frontend

NFS_BIND_CODE(0x006cbe40, nfs::frontend::MemoryCardImpEntries::Create);
NFS_DIAGNOSTIC_CODE(0x006cbe40, nfs::frontend::MemoryCardImpEntries::Create);
NFS_BIND_CODE(0x006cbee0, nfs::frontend::MemoryCardImpEntries::Release);
NFS_DIAGNOSTIC_CODE(0x006cbee0, nfs::frontend::MemoryCardImpEntries::Release);
NFS_BIND_CODE(0x006cbe20, nfs::frontend::MemoryCardImpEntries::Prefix);
NFS_DIAGNOSTIC_CODE(0x006cbe20, nfs::frontend::MemoryCardImpEntries::Prefix);
