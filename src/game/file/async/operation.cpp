#include "game/thread/event.h"
#include "game/file/original_data/objects.h"
#include "game/thread/system_mutex.h"
#include "game/file/async/concrete_operations.h"
#include "core/original_data/copy.h"
#include "game/file/filesystem/system.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include <new>

namespace nfs::file {

namespace detail {
NFS_COPY_CODE(8316760);
NFS_COPY_CODE(8318171);
NFS_COPY_CODE(8316733);
NFS_COPY_CODE(8311969);
NFS_COPY_CODE(8316917);
NFS_COPY_CODE(8316842);
NFS_COPY_CODE(8316881);
NFS_COPY_CODE(8316914);
NFS_COPY_CODE(8317066);
NFS_COPY_CODE(8318224);
NFS_COPY_CODE(8317009);
NFS_COPY_CODE(8317170);
NFS_COPY_CODE(8317154);
NFS_COPY_CODE(8317151);
NFS_COPY_CODE(8317289);
NFS_COPY_CODE(8317321);
NFS_COPY_CODE(8317282);
NFS_COPY_CODE(8317594);
NFS_COPY_CODE(8317626);
NFS_COPY_CODE(8317587);
NFS_COPY_CODE(8318032);
NFS_COPY_CODE(8317893);
NFS_COPY_CODE(8318025);
NFS_COPY_CODE(8318139);
NFS_COPY_CODE(8318110);
NFS_COPY_CODE(8318132);

const RawFileOperationRow concreteOperationRows[8] = {
    // Exists
    {&nfs_code_8316760, &nfs_code_8318171,
     &nfs_code_8316733, &nfs_code_8311969},
    // Remove
    {&nfs_code_8316917, &nfs_code_8316842,
     &nfs_code_8316881, &nfs_code_8316914},
    // Open
    {&nfs_code_8317066, &nfs_code_8318224,
     &nfs_code_8317009, &nfs_code_8311969},
    // Close
    {&nfs_code_8317170, reinterpret_cast<RawFileOperationRow::Code>(&::nfs::file::FileOperation::Finish),
     &nfs_code_8317154, &nfs_code_8317151},
    // Read
    {&nfs_code_8317289, &nfs_code_8317321,
     &nfs_code_8317282, &nfs_code_8311969},
    // Read64
    {&nfs_code_8317594, &nfs_code_8317626,
     &nfs_code_8317587, &nfs_code_8311969},
    // Write
    {&nfs_code_8318032, &nfs_code_8317893,
     &nfs_code_8318025, &nfs_code_8311969},
    // Size
    {&nfs_code_8318139, &nfs_code_8318110,
     &nfs_code_8318132, &nfs_code_8311969},
};
}  // namespace detail

FileOperation* NFS_THISCALL FileOperation::Construct(void* storage, unsigned char priority,
                                        unsigned user, FileDeviceWorker* device) {
    auto* const operation = ::new (storage) FileOperation;
    operation->vtable = NFS_AT(rdata_008C1FA4);
    if (device->running == 0) {
        device->Start();
    }
    operation->result = -1;
    SetPriority(operation, priority);
    operation->failed = 0;
    operation->finished = 0;
    operation->user = reinterpret_cast<void*>(user);
    operation->completion = &IgnoreCompletion;
    operation->offsetLow = 0;
    operation->offsetHigh = 0;
    operation->quantityLow = 0;
    operation->quantityHigh = 0;
    operation->storage = nullptr;
    operation->handle = FileSystem::NewOperationHandle(device);
    return operation;
}
unsigned FileOperation::PriorityKey() const {
    return (ReadPriority(this) << 24) | (handle & 0x00ffff00u);
}
// Default callback for operations with no completion observer (native 0x007ED00F).
void FileOperation::IgnoreCompletion(void*, int, void*) {}
int NFS_THISCALL FileOperation::EnqueueOnDevice(FileOperation* self) {
    auto* const device = FileSystem::DeviceForHandle(self->handle);
    ::nfs::thread::SystemMutex::Lock(device->queueLock);
    const unsigned key = self->PriorityKey();
    FileOperation* previous = nullptr;
    for (FileOperation* operation = device->pending.head; operation != nullptr;
         operation = operation->Next()) {
        if (key < operation->PriorityKey()) {
            break;
        }
        previous = operation;
    }
    device->pending.InsertAfter(previous, self);
    ::nfs::thread::SystemMutex::Unlock(device->queueLock);
    return ::nfs::thread::Event::Signal(device->workEvent);
}
void FileOperation::Run(FileDeviceWorker* device) {
    Dispatch()->run(this, device);
}

void FileOperation::Cancel(FileDeviceWorker* device) {
    failed = 1;
    if (!device->pending.Erase(this)) return;
    device->completed.PushFront(this);
    completion(reinterpret_cast<void*>(handle), -1, user);
}

}  // namespace nfs::file

NFS_BIND_CODE(0x007ed7df, nfs::file::FileOperation::Construct);
NFS_DIAGNOSTIC_CODE(0x007ed7df, nfs::file::FileOperation::Construct);
NFS_BIND_CODE(0x007ed884, nfs::file::FileOperation::EnqueueOnDevice);
NFS_DIAGNOSTIC_CODE(0x007ed884, nfs::file::FileOperation::EnqueueOnDevice);
NFS_BIND_ENTRY(0x007ed00f, nfs::file::FileOperation::IgnoreCompletion);
