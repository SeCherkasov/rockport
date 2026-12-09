#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::file {
struct FileDeviceWorker;
struct FileHandleRecord;
struct FileOperation;

// Four callbacks shared by the base operation and its concrete request tables.
// Payload cleanup belongs to Finish; deleting destruction only restores the
// base and optionally releases the object allocation.
struct __attribute__((may_alias)) FileOperationDispatch {
    using Destroy = FileOperation* NFS_THISCALL(FileOperation*, unsigned flags);
    using Run = void NFS_THISCALL(FileOperation*, FileDeviceWorker*);
    using Finish = unsigned long long NFS_THISCALL(FileOperation*);
    using Cancel = void NFS_THISCALL(FileOperation*, FileDeviceWorker*);
    Destroy* destroy;
    Run* run;
    Finish* finish;
    Cancel* cancel;
};
static_assert(sizeof(FileOperationDispatch) == 0x10);
static_assert(offsetof(FileOperationDispatch, run) == 4);
static_assert(offsetof(FileOperationDispatch, finish) == 8);
static_assert(offsetof(FileOperationDispatch, cancel) == 0xc);

// Common prefix shared by the concrete operations in the file-system pool.
struct FileOperation {
    using Completion = void(void* handle, int status, void* user);
    unsigned vtable;
    unsigned unk_04;
    void* nextHook;
    unsigned handle;
    unsigned char failed;
    signed char finished;
    unsigned char priority;
    unsigned char unk_13;
    union {
        int result;
        FileHandleRecord* file;
    };
    void* user;
    Completion* completion;
    unsigned offsetLow;
    unsigned offsetHigh;
    unsigned quantityLow;
    unsigned quantityHigh;
    void* storage;

    // Common state transitions and default replies used by the operation tables.
    static void NFS_THISCALL RestoreBaseTable(FileOperation* operation);
    static int NFS_THISCALL FinishedState(const FileOperation* operation);
    static void NFS_THISCALL ClearHandle(FileOperation* operation);
    static unsigned NFS_THISCALL ReadPriority(const FileOperation* operation);
    // Native failure is exactly byte value 1, with a complete DWORD answer.
    static unsigned NFS_THISCALL HasFailed(const FileOperation* operation);
    static void NFS_THISCALL SetPriority(FileOperation* operation, unsigned value);
    static FileOperation* NFS_THISCALL Destroy(FileOperation*, unsigned flags);
    static void NFS_THISCALL IgnoreCancellation(FileOperation*, FileDeviceWorker*);
    static void NFS_THISCALL Finish(FileOperation* operation, unsigned unused);
    static void IgnoreCompletion(void* handle, int status, void* user);

    static FileOperation* NFS_THISCALL Construct(void* storage, unsigned char priority,
                                    unsigned user, FileDeviceWorker* device);
    unsigned PriorityKey() const;
    const FileOperationDispatch* Dispatch() const {
        return reinterpret_cast<const FileOperationDispatch*>(vtable);
    }
    FileOperation* Next() const;
    static int NFS_THISCALL EnqueueOnDevice(FileOperation* operation);
    int Enqueue() { return EnqueueOnDevice(this); }
    void Run(FileDeviceWorker* device);
    void Cancel(FileDeviceWorker* device);
};
static_assert(sizeof(FileOperation) == 0x34);
static_assert(offsetof(FileOperation, nextHook) == 8);
static_assert(offsetof(FileOperation, handle) == 0xc);
static_assert(offsetof(FileOperation, failed) == 0x10);
static_assert(offsetof(FileOperation, finished) == 0x11);
static_assert(offsetof(FileOperation, priority) == 0x12);
static_assert(offsetof(FileOperation, result) == 0x14);
static_assert(offsetof(FileOperation, user) == 0x18);
static_assert(offsetof(FileOperation, completion) == 0x1c);
static_assert(offsetof(FileOperation, storage) == 0x30);

struct FileOperationQueue {
    FileOperation* head;
    FileOperation* tail;
    unsigned count;

    void PushFront(FileOperation* operation);
    FileOperation* PopFront();
    void PushBack(FileOperation* operation);
    bool Erase(FileOperation* operation);
    static FileOperation* NFS_THISCALL Find(FileOperationQueue* queue,
        unsigned handle, unsigned char unlink);
    void InsertAfter(FileOperation* previous, FileOperation* operation);
};
static_assert(sizeof(FileOperationQueue) == 0xc);

// Device slot shared by the file-system registry and its worker thread.
// The first word is the intrusive registry link; the driver has its own vtable.
struct FileDeviceWorker {
    union {
        unsigned vtable;
        FileDeviceWorker* nextSlot;
    };
    int running;
    int stop;
    FileOperation* current;
    FileOperationQueue pending;
    FileOperationQueue completed;
    unsigned char queueLock[0x1c];
    unsigned char workEvent[8];
    unsigned char completionLock[0x1c];
    unsigned char threadRecord[0xc];
    unsigned threadStartOption;
    void* completionEvent;
    int priorityLimit;
    void* driver;

    using Job = int(unsigned priority, void* request);
    int Execute(Job* job, unsigned priority, void* request);
    FileOperation* Find(unsigned handle, int* pending);
    void Start();
    static int Run(FileDeviceWorker* worker);
};
static_assert(sizeof(FileDeviceWorker) == 0x84);
static_assert(offsetof(FileDeviceWorker, running) == 4);
static_assert(offsetof(FileDeviceWorker, stop) == 8);
static_assert(offsetof(FileDeviceWorker, current) == 0xc);
static_assert(offsetof(FileDeviceWorker, pending) == 0x10);
static_assert(offsetof(FileDeviceWorker, completed) == 0x1c);
static_assert(offsetof(FileDeviceWorker, queueLock) == 0x28);
static_assert(offsetof(FileDeviceWorker, workEvent) == 0x44);
static_assert(offsetof(FileDeviceWorker, completionLock) == 0x4c);
static_assert(offsetof(FileDeviceWorker, threadRecord) == 0x68);
static_assert(offsetof(FileDeviceWorker, threadStartOption) == 0x74);
static_assert(offsetof(FileDeviceWorker, driver) == 0x80);
static_assert(offsetof(FileDeviceWorker, completionEvent) == 0x78);
static_assert(offsetof(FileDeviceWorker, priorityLimit) == 0x7c);
}  // namespace nfs::file
