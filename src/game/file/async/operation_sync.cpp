#include "game/thread/thread_handle.h"
#include "game/thread/system_mutex.h"
#include "game/file/async/operations.h"
#include "game/file/filesystem/system.h"
#include "game/thread/timers.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"
namespace nfs::file {
unsigned THREAD_yield(unsigned milliseconds);

FileDeviceWorker* FileOperations::Device(unsigned handle) {
    return FileSystem::DeviceForHandle(handle);
}
FileOperation* FileDeviceWorker::Find(unsigned handle, int* pendingState) {
    *pendingState = 0;
    if (running == 0) return nullptr;
    FileOperation* const operation = current;
    if (operation != nullptr && operation->handle == handle) {
        *pendingState = -1;
        return operation;
    }
    FileOperation* const queued = FileOperationQueue::Find(&pending, handle, false);
    if (queued != nullptr) {
        *pendingState = 1;
        return queued;
    }
    return FileOperationQueue::Find(&completed, handle, false);
}
FileOperation* FileOperations::Find(unsigned handle, FileDeviceWorker* device,
                                     int* pending) {
    return device->Find(handle, pending);
}
int FileOperations::Status(unsigned handle) {
    FileDeviceWorker* const device = Device(handle);
    ::nfs::thread::SystemMutex::Lock(device->queueLock);
    int pending;
    FileOperation* const operation = device->Find(handle, &pending);
    int status = 0;
    if (pending == 0) {
        if (operation == nullptr) status = -3;
        else if (FileOperation::HasFailed(operation) != 0u) status = -1;
        else status = operation->finished;
    }
    ::nfs::thread::SystemMutex::Unlock(device->queueLock);
    return status;
}
int FileOperations::Wait(unsigned handle) {
    if (handle == 0) return -3;
    FileDeviceWorker* const device = Device(handle);
    if (device->running == 0) return -3;
    for (;;) {
        int pending;
        ::nfs::thread::SystemMutex::Lock(device->queueLock);
        FileOperation* const operation = device->Find(handle, &pending);
        pending &= operation != nullptr ? 1 : 0;
        ::nfs::thread::SystemMutex::Unlock(device->queueLock);
        if (pending == 0) break;
        if (::nfs::thread::ThreadHandle::IsCurrent(nullptr)) {
            ::nfs::thread::ServiceTimers();
            THREAD_yield(1);
        } else {
            FileDeviceWorker* const current = Device(handle);
            ::nfs::platform::WaitForObject(current->completionEvent, 0xffffffffu);
            ::nfs::platform::ResetEvent(current->completionEvent);
        }
    }
    return Status(handle);
}
void FileOperations::OnDone(unsigned handle, FileOperation::Completion* completion) {
    FileDeviceWorker* const device = Device(handle);
    ::nfs::thread::SystemMutex::Lock(device->queueLock);
    int pending;
    FileOperation* const operation = device->Find(handle, &pending);
    if (pending != 0) {
        operation->completion = completion;
    } else {
        completion(reinterpret_cast<void*>(operation->handle), operation->finished,
                   operation->user);
    }
    ::nfs::thread::SystemMutex::Unlock(device->queueLock);
}
void FileOperations::Cancel(unsigned handle) {
    FileDeviceWorker* const device = Device(handle);
    ::nfs::thread::SystemMutex::Lock(device->queueLock);
    int pending;
    FileOperation* const operation = device->Find(handle, &pending);
    if (operation != nullptr && pending != 0) {
        operation->Dispatch()->cancel(operation, device);
    }
    ::nfs::thread::SystemMutex::Unlock(device->queueLock);
}
unsigned long long FileOperations::Complete(unsigned handle) {
    FileDeviceWorker* const device = Device(handle);
    ::nfs::thread::SystemMutex::Lock(device->queueLock);
    FileOperation* const operation = FileOperationQueue::Find(&device->completed, handle, true);
    ::nfs::thread::SystemMutex::Unlock(device->queueLock);
    const unsigned long long result = operation->Dispatch()->finish(operation);
    operation->handle = 0;
    FileSystem* system = FileSystem::Current();
    ::nfs::thread::SystemMutex::Lock(system->operationLock);
    system = FileSystem::Current();
    system->freeOperations.PushBack(operation);
    ::nfs::thread::SystemMutex::Unlock(system->operationLock);
    return result;
}
namespace {
FileOperation* FindOperationFromRegisters(int* pending, FileDeviceWorker* device, unsigned handle) {
    return FileOperations::Find(handle, device, pending);
}
}
// Native callers pass pending in EBX, the device in ESI and one stack word.
NFS_TAKE_EBX_ESI_CDECL_R(1, FileOperation*, FindOperationEntry,
    ([[maybe_unused]] int* pending, [[maybe_unused]] FileDeviceWorker* device,
     [[maybe_unused]] unsigned handle), FindOperationFromRegisters)
}  // namespace nfs::file

NFS_BIND_CODE(0x007ed90b, nfs::file::FileOperations::Status);
NFS_DIAGNOSTIC_CODE(0x007ed90b, nfs::file::FileOperations::Status);
NFS_BIND_CODE(0x007ed960, nfs::file::FileOperations::Cancel);
NFS_DIAGNOSTIC_CODE(0x007ed960, nfs::file::FileOperations::Cancel);
NFS_BIND_CODE(0x007ed9a6, nfs::file::FileOperations::Wait);
NFS_DIAGNOSTIC_CODE(0x007ed9a6, nfs::file::FileOperations::Wait);
NFS_BIND_CODE(0x007edabb, nfs::file::FileOperations::OnDone);
NFS_DIAGNOSTIC_CODE(0x007edabb, nfs::file::FileOperations::OnDone);
NFS_BIND_CODE(0x007ed83c, nfs::file::FindOperationEntry);
NFS_DIAGNOSTIC_CODE(0x007ed83c, nfs::file::FindOperationEntry);
NFS_BIND_CODE(0x007eda45, nfs::file::FileOperations::Complete);
NFS_DIAGNOSTIC_CODE(0x007eda45, nfs::file::FileOperations::Complete);
NFS_BIND_CODE(0x007edab2, nfs::file::FileOperations::Complete);
NFS_DIAGNOSTIC_CODE(0x007edab2, nfs::file::FileOperations::Complete);
