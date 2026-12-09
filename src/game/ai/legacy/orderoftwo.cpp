#include "core/hook.h"
#include "game/ai/navigation/spawn_candidate_order.h"

// OrderOfTwo, zAI.obj.

namespace nfs::ai {
// 0x00404EF0. The order of two records, reversed while the global at
// 0x0090D5E8 is raised. The comparison is unsigned at both ends.
int OrderOfTwo(unsigned left, unsigned right) {
    if (SpawnCandidatesReversed() != 0) return left < right ? 1 : 0;
    return right < left ? 1 : 0;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00404ef0, nfs::ai::OrderOfTwo);
NFS_DIAGNOSTIC_CODE(0x00404ef0, nfs::ai::OrderOfTwo);
