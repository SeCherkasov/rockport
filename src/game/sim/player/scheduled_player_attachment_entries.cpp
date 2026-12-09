#include "game/sim/player/scheduled_local_player.h"
#include "game/frontend/online/onlineracer.h"
#include "core/hook.h"

namespace nfs::sim {
unsigned NFS_THISCALL ScheduledLocalPlayer::AttachPhaseTarget(
    [[maybe_unused]] RegisteredInterface* worldFace, [[maybe_unused]] void* target) {
    asm volatile(
        // Original S+4 is read before publishing saved ESI at actual S-4.
        "mov 4(%%esp),%%eax\n\tpush %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\t"
        // Private workers stay below the future notification packet S-8.
        "sub $100,%%esp\n\t.cfi_adjust_cfa_offset 100\n\t"
        "mov %%edx,(%%esp)\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea -0x8c(%%esi),%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[prepare]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "mov %%edx,%%ecx\n\tmov (%%esp),%%edx\n\t"
        "add $100,%%esp\n\t.cfi_adjust_cfa_offset -100\n\t"
        "test %%eax,%%eax\n\tjz 1f\n\t"
        "mov %%ecx,%%eax\n\tlea -0x60(%%esi),%%ecx\n\tcall *12(%%eax)\n\t"
        "sub $100,%%esp\n\t.cfi_adjust_cfa_offset 100\n\t"
        "mov %%edx,(%%esp)\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea -0x8c(%%esi),%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[resolve]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "mov %%edx,%%ecx\n\tmov (%%esp),%%edx\n\t"
        "add $100,%%esp\n\t.cfi_adjust_cfa_offset -100\n\t"
        // Only now is the native outgoing identity word published at S-8.
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[capture]\n\t.cfi_adjust_cfa_offset -4\n\t"
        "jmp 2f\n\t1: mov %%esi,%%ecx\n\t"
        "2: pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4"
        :: [prepare] "i"(&PreparePhaseAttachment),
           [resolve] "i"(&ResolvePhaseAttachment),
           [capture] "i"(&::nfs::frontend::OnlineRacer::CaptureVehicle) : "memory", "cc");
}
} // namespace nfs::sim
NFS_BIND_CODE(0x006f9120, nfs::sim::ScheduledLocalPlayer::AttachPhaseTarget);
NFS_DIAGNOSTIC_CODE(0x006f9120, nfs::sim::ScheduledLocalPlayer::AttachPhaseTarget);
