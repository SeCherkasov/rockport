#pragma once

#include "core/original.h"

namespace nfs::thread {
struct WorkerTaskRecord;

// A fixed pool of 32 worker records, with heap overflow and two-step release.
class WorkerRecordPool {
public:
    static WorkerTaskRecord* NFS_THISCALL Initialize(WorkerTaskRecord*);
    static int NFS_THISCALL AddReference(WorkerTaskRecord*);
    static WorkerTaskRecord* FindByHandle(void* handle);
    static WorkerTaskRecord* Acquire();
    static void* Recycle(WorkerTaskRecord* record);
    static unsigned NFS_THISCALL Release(WorkerTaskRecord* record);
    static int NFS_THISCALL Close(WorkerTaskRecord* record);
    static WorkerTaskRecord* NFS_THISCALL __attribute__((naked, noipa)) Delete(
        WorkerTaskRecord* record, unsigned flags);
};
}  // namespace nfs::thread
