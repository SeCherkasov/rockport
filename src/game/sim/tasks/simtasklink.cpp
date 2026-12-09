#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/sim/tasks/simtask.h"
#include "game/sim/tasks/task_queue.h"

namespace nfs::sim {

namespace {

void NFS_THISCALL LinkEntry(void* self) { TaskQueue::Link(static_cast<SimTask*>(self)); }
}
NFS_KEEP_ECX_THISCALL_R(0, void, SimTask_Link, ([[maybe_unused]] void* self), LinkEntry)
}  // namespace nfs::sim

NFS_BIND_CODE(0x006e89a0, nfs::sim::SimTask_Link);
NFS_DIAGNOSTIC_CODE(0x006e89a0, nfs::sim::SimTask_Link);
