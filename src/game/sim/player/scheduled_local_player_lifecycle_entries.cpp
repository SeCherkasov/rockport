#include "game/sim/player/scheduled_local_player.h"

#include "core/hook.h"

namespace nfs::sim {
// 6F9070: actual S-4 stage, S-10 saved self and S-14 saved ESI. The
// substituted runtime owns exception dispatch; native FS header identity
// (the two remaining reserved words) is outside this bridge's contract.
__attribute__((naked)) void NFS_THISCALL ScheduledLocalPlayer::ReleaseStorage(
    [[maybe_unused]] void* storage) {
    asm volatile("sub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\t"
                 "movl $-1,12(%%esp)\n\t"
                 "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-24\n\t"
                 "mov %%ecx,%%esi\n\tmov %%esi,4(%%esp)\n\t"
                 "lea 16(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "lea 8(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[destroy]\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
                 "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
                 "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
                 :: [destroy] "i"(&ScheduledLocalPlayer::DestroyBorrowed) : "memory");
}

// 8B0BBC[3] is the +8C world interface. Preserve full held-pointer EAX
// and incoming ECX's upper 24 bits around the phase byte publication.
__attribute__((naked)) void NFS_THISCALL AdvanceScheduledPlayerPhase(
    [[maybe_unused]] void* face) {
    asm volatile("push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 2,-8\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "sub $0x8c,%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[advance]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "mov %%edx,%%ecx\n\tpop %%edx\n\t.cfi_adjust_cfa_offset -4\n\t"
                 ".cfi_restore 2\n\tret"
                 :: [advance] "i"(&ScheduledLocalPlayer::AdvanceHeldPhase) : "memory");
}

// Original 8E24C4 unwind action retains its native EBP frame origin.
__attribute__((naked)) void ScheduledPlayerDestructionBaseCleanup() {
    asm volatile("mov -0x10(%%ebp),%%ecx\n\tjmp " NFS_ASM_CODE(7310768) ::: "memory");
}

template <unsigned Offset>
void* NFS_THISCALL DeleteScheduledLocalPlayerFromInterface(void* face, unsigned flags) {
    return ScheduledLocalPlayer::Delete(static_cast<char*>(face) - Offset, flags);
}
} // namespace nfs::sim

NFS_BIND_CODE(0x006f9070, nfs::sim::ScheduledLocalPlayer::ReleaseStorage);
NFS_DIAGNOSTIC_CODE(0x006f9070, nfs::sim::ScheduledLocalPlayer::ReleaseStorage);
NFS_BIND_CODE(0x006f9160, nfs::sim::AdvanceScheduledPlayerPhase);
NFS_DIAGNOSTIC_CODE(0x006f9160, nfs::sim::AdvanceScheduledPlayerPhase);
NFS_BIND_CODE(0x0087f1d0, nfs::sim::ScheduledPlayerDestructionBaseCleanup);
NFS_DIAGNOSTIC_CODE(0x0087f1d0, nfs::sim::ScheduledPlayerDestructionBaseCleanup);

NFS_BIND_CODE(0x006f9180, nfs::sim::DeleteScheduledLocalPlayerFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x006f9180, nfs::sim::DeleteScheduledLocalPlayerFromInterface<0x08u>);
NFS_BIND_CODE(0x006f9190, nfs::sim::DeleteScheduledLocalPlayerFromInterface<0x2cu>);
NFS_DIAGNOSTIC_CODE(0x006f9190, nfs::sim::DeleteScheduledLocalPlayerFromInterface<0x2cu>);
NFS_BIND_CODE(0x006f91a0, nfs::sim::DeleteScheduledLocalPlayerFromInterface<0x38u>);
NFS_DIAGNOSTIC_CODE(0x006f91a0, nfs::sim::DeleteScheduledLocalPlayerFromInterface<0x38u>);
NFS_BIND_CODE(0x006f91b0, nfs::sim::DeleteScheduledLocalPlayerFromInterface<0x4cu>);
NFS_DIAGNOSTIC_CODE(0x006f91b0, nfs::sim::DeleteScheduledLocalPlayerFromInterface<0x4cu>);
NFS_BIND_CODE(0x006f91c0, nfs::sim::DeleteScheduledLocalPlayerFromInterface<0x8cu>);
NFS_DIAGNOSTIC_CODE(0x006f91c0, nfs::sim::DeleteScheduledLocalPlayerFromInterface<0x8cu>);
