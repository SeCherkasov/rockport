#include "game/world/roads/point_tracker.h"
#include "core/hook.h"

namespace nfs::world {

// 72C6B0: ECX tracker, three original stack words, AL answer, RET12.
__attribute__((naked)) bool NFS_THISCALL Refresh_72c6b0(
    [[maybe_unused]] PointTracker* self, [[maybe_unused]] const float* point,
    [[maybe_unused]] void* manager, [[maybe_unused]] float slack) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P[refresh]\n\t.cfi_adjust_cfa_offset -4\n\tret $12"
                 : : [refresh] "i"(&PointTracker::RefreshArguments));
}

} // namespace nfs::world

NFS_BIND_CODE(0x0072c6b0, nfs::world::Refresh_72c6b0);
NFS_DIAGNOSTIC_CODE(0x0072c6b0, nfs::world::Refresh_72c6b0);
