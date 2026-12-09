#include "game/frontend/online/onlineracer.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
void ApplyModeAndTagBorrowed(OnlineRacer* racer, OnlineRacer::ModeArguments* arguments) {
    racer->SetSessionModeAndTag(*arguments);
}

// Keep both original words, including the tag read after mode publications.
__attribute__((naked, noipa))
void NFS_THISCALL OnlineRacer::ModeAndTagEntry(void*, int, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 :: "i"(&ApplyModeAndTagBorrowed) : "memory");
}
}

NFS_BIND_CODE(0x007350a0, nfs::frontend::OnlineRacer::ModeAndTagEntry);
NFS_DIAGNOSTIC_CODE(0x007350a0, nfs::frontend::OnlineRacer::ModeAndTagEntry);
