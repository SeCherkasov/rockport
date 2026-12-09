#include "game/sim/object_lists.h"
#include "game/sim/tasks/task_queue.h"
#include "core/hook.h"

namespace nfs::array {

void SweepAll_6f6cc0() {
    sim::CollectObjectLists();
    sim::TaskQueue::Collect();
}

}  // namespace nfs::array

NFS_BIND_CODE(0x006f6cc0, nfs::array::SweepAll_6f6cc0);
NFS_DIAGNOSTIC_CODE(0x006f6cc0, nfs::array::SweepAll_6f6cc0);
