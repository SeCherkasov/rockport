#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::thread {
using WorkerFunction = unsigned(void* argument);
struct WorkerObject;
struct WorkerObjectTable {
    unsigned NFS_THISCALL (*run)(WorkerObject* self, unsigned argument);
};
// Only the entry slot used by RunObject is known here.
struct __attribute__((may_alias)) WorkerObject {
    WorkerObjectTable* volatile table;
};
union WorkerTarget {
    WorkerFunction* volatile function;
    WorkerObject* volatile object;
};
enum class WorkerTaskState : unsigned { Ready = 0, Running = 1, Finished = 2 };
struct __attribute__((may_alias)) WorkerTaskRecord {
    void* volatile handle;
    WorkerTaskState volatile state;
    unsigned volatile result;
    WorkerTarget target;
    unsigned volatile argument;
    void* volatile context;
    unsigned volatile references;
};
// Borrowed options prefix: startup reads through +8, while the native
// initializer additionally writes +0xC and the byte at +0x10. No allocation
// size or meaning for those last fields is inferred from that initializer.
struct __attribute__((may_alias)) WorkerTaskOptions {
    unsigned volatile unk_00;
    unsigned volatile stackSize;
    int volatile priority;
    int volatile unk_0c;
    unsigned char volatile unk_10;

    static WorkerTaskOptions* NFS_THISCALL Initialize(WorkerTaskOptions*);
};
static_assert(sizeof(WorkerTaskRecord) == 28);
static_assert(offsetof(WorkerTaskRecord, state) == 4);
static_assert(offsetof(WorkerTaskRecord, result) == 8);
static_assert(offsetof(WorkerTaskRecord, target) == 12);
static_assert(offsetof(WorkerTaskRecord, argument) == 16);
static_assert(offsetof(WorkerTaskRecord, context) == 20);
static_assert(offsetof(WorkerTaskRecord, references) == 24);
static_assert(offsetof(WorkerTaskOptions, stackSize) == 4);
static_assert(offsetof(WorkerTaskOptions, priority) == 8);
static_assert(offsetof(WorkerTaskOptions, unk_0c) == 12);
static_assert(offsetof(WorkerTaskOptions, unk_10) == 16);

// One-cell task owner over the shared worker-record pool.
class __attribute__((may_alias)) WorkerTask {
public:
    WorkerTaskRecord* volatile record;

    static WorkerTask* NFS_THISCALL Initialize(WorkerTask*);
    static WorkerTask* InitializeInPlace(WorkerTask*);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) PinTo(WorkerTask*, int index);
    static int NFS_THISCALL __attribute__((naked, noipa))
        Join(WorkerTask*, const unsigned* deadline, unsigned* result);
    static int NFS_THISCALL __attribute__((naked, noipa)) Poll(WorkerTask*, unsigned* result);
    static void* NFS_THISCALL Handle(WorkerTask*);
    static int NFS_THISCALL Priority(WorkerTask*);
    static unsigned NFS_THISCALL SetPriority(WorkerTask*, int level);
    static void NFS_STDCALL OnWake(unsigned long);
    static unsigned NFS_THISCALL Wake(WorkerTask*);
    static void NFS_THISCALL Destroy(WorkerTask*);
    static WorkerTask* NFS_THISCALL __attribute__((naked, noipa)) Delete(WorkerTask*, unsigned flags);
    static WorkerTask* DestroyOnly(WorkerTask*);
    static void Release(WorkerTask*);

    static void* NFS_THISCALL __attribute__((naked, noipa)) StartFunction(
        WorkerTask* self, WorkerFunction* function, void* argument,
        const WorkerTaskOptions* options);
    static void* NFS_THISCALL __attribute__((naked, noipa)) StartObject(
        WorkerTask* self, WorkerObject* object, unsigned argument,
        const WorkerTaskOptions* options);
    static unsigned NFS_STDCALL RunFunction(WorkerTaskRecord* record);
    static unsigned NFS_STDCALL RunObject(WorkerTaskRecord* record);
};
static_assert(sizeof(WorkerTask) == 4);
}  // namespace nfs::thread
