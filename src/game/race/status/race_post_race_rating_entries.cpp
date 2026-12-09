#if !defined(__x86_64__)
#include "game/race/status/race_status.h"
#include "game/race/status/race_post_race_rating_internal.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::race {
void AdjustPostRaceIncoming(RaceStatus* status, volatile PostRaceRatingArguments* arguments) {
    status->AdjustPostRaceRating(*arguments);
}

// Only this bridge needs assembly: native callbacks can observe/reuse the two
// original formal words, so copying them into ordinary C++ parameters is wrong.
__attribute__((naked, noipa))
void NFS_THISCALL Adjust_5ff2e0(void*, int, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        :: [body] "i"(&AdjustPostRaceIncoming) : "memory");
}
}  // namespace nfs::race
NFS_BIND_CODE(0x005ff2e0, nfs::race::Adjust_5ff2e0);
NFS_DIAGNOSTIC_CODE(0x005ff2e0, nfs::race::Adjust_5ff2e0);

#endif
