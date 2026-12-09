#include "game/file/filesystem/platform_settings.h"
#include "game/file/async/concrete_operations.h"
#include "core/original_data/shared/objects.h"
#include "game/file/filesystem/system.h"
#include "game/file/filesystem/file_driver.h"
#include "core/hook.h"
#include "game/file/original_data/objects.h"

namespace nfs::file {
namespace {
unsigned long long Pair(unsigned low, unsigned high) {
    return low | (static_cast<unsigned long long>(high) << 32);
}
void StorePair(unsigned& low, unsigned& high, unsigned long long value) {
    low = static_cast<unsigned>(value);
    high = static_cast<unsigned>(value >> 32);
}
}
FileTransferOperation* NFS_THISCALL FileTransferOperation::ConstructRead(void* storage,
    FileHandleRecord* file, int count, int position, void* buffer,
    unsigned priority, unsigned user, FileDeviceWorker* device) {
    auto* const self = static_cast<FileTransferOperation*>(storage);
    FileOperation::Construct(storage, static_cast<unsigned char>(priority), user, device);
    self->transferredLow = 0;
    self->transferredHigh = 0;
    self->operation.file = file;
    self->operation.quantityLow = static_cast<unsigned>(count);
    self->operation.quantityHigh = static_cast<unsigned>(count >> 31);
    self->operation.offsetLow = static_cast<unsigned>(position);
    self->operation.offsetHigh = static_cast<unsigned>(position >> 31);
    self->operation.vtable = ConcreteOperationTable(ConcreteOperation::Read);
    self->operation.storage = buffer;
    self->operation.Enqueue();
    return self;
}
FileTransferOperation* NFS_THISCALL FileTransferOperation::ConstructRead64(void* storage,
    FileHandleRecord* file, unsigned countLow, unsigned countHigh,
    unsigned positionLow, unsigned positionHigh, void* buffer,
    unsigned priority, unsigned user, FileDeviceWorker* device) {
    auto* const self = static_cast<FileTransferOperation*>(storage);
    FileOperation::Construct(storage, static_cast<unsigned char>(priority), user, device);
    self->transferredLow = 0;
    self->transferredHigh = 0;
    self->operation.file = file;
    self->operation.quantityLow = countLow;
    self->operation.quantityHigh = countHigh;
    self->operation.offsetLow = positionLow;
    self->operation.offsetHigh = positionHigh;
    self->operation.vtable = ConcreteOperationTable(ConcreteOperation::Read64);
    self->operation.storage = buffer;
    self->operation.Enqueue();
    return self;
}
FileTransferOperation* NFS_THISCALL FileTransferOperation::ConstructWrite(void* storage,
    FileHandleRecord* file, int count, int position, void* buffer,
    unsigned priority, unsigned user, FileDeviceWorker* device) {
    auto* const self = static_cast<FileTransferOperation*>(storage);
    FileOperation::Construct(storage, static_cast<unsigned char>(priority), user, device);
    self->operation.file = file;
    self->operation.quantityLow = static_cast<unsigned>(count);
    self->operation.quantityHigh = static_cast<unsigned>(count >> 31);
    self->operation.offsetLow = static_cast<unsigned>(position);
    self->operation.offsetHigh = static_cast<unsigned>(position >> 31);
    self->operation.vtable = ConcreteOperationTable(ConcreteOperation::Write);
    self->operation.storage = buffer;
    self->operation.Enqueue();
    return self;
}
unsigned NFS_THISCALL FileTransferOperation::ReadStep(FileTransferOperation* self, FileDeviceWorker* source) {
    auto& operation = self->operation;
    FileHandleRecord* file = operation.file;
    auto* state = static_cast<FileHandleRecord*>(file->state);
    auto* driver = static_cast<FileDriver*>(source->driver);
    const auto position = driver->Seek(file->handle,
        operation.offsetLow, operation.offsetHigh, 0, state->device->driver, state->handle);
    state = static_cast<FileHandleRecord*>(operation.file->state);
    state->positionLow = static_cast<unsigned>(position);
    state->positionHigh = static_cast<unsigned>(position >> 32);
    driver = static_cast<FileDriver*>(source->driver);
    unsigned step = operation.quantityLow;
    const unsigned limit = driver->ReadLimit();
    if (limit != 0 && step > limit) step = limit;
    file = operation.file;
    state = static_cast<FileHandleRecord*>(file->state);
    driver = static_cast<FileDriver*>(source->driver);
    const unsigned moved = driver->Read(file->handle,
        operation.storage, step, state->device->driver, state->handle);
    // Arithmetic wraps at 64 bits; the continuation test interprets that same
    // remainder as signed, as the device operation did before the refactor.
    StorePair(operation.quantityLow, operation.quantityHigh,
              Pair(operation.quantityLow, operation.quantityHigh) - moved);
    StorePair(operation.offsetLow, operation.offsetHigh,
              Pair(operation.offsetLow, operation.offsetHigh) + moved);
    StorePair(self->transferredLow, self->transferredHigh,
              Pair(self->transferredLow, self->transferredHigh) + moved);
    operation.storage = reinterpret_cast<void*>(reinterpret_cast<unsigned>(operation.storage) + moved);
    const auto remaining = static_cast<long long>(Pair(operation.quantityLow, operation.quantityHigh));
    if (remaining > 0 && moved == step) return static_cast<unsigned>(operation.Enqueue());
    operation.finished = 1;
    return moved;
}
FileHandleRecord* NFS_THISCALL FileTransferOperation::Write(FileTransferOperation* self, FileDeviceWorker* source) {
    auto& operation = self->operation;
    FileHandleRecord* file = operation.file;
    const unsigned low = operation.offsetLow;
    const unsigned high = operation.offsetHigh;
    auto* state = static_cast<FileHandleRecord*>(file->state);
    if (low != state->positionLow || high != state->positionHigh) {
        auto* const driver = static_cast<FileDriver*>(source->driver);
        const auto position = driver->Seek(file->handle, low, high, 0, 0, 0);
        state = static_cast<FileHandleRecord*>(operation.file->state);
        state->positionLow = static_cast<unsigned>(position);
        state->positionHigh = static_cast<unsigned>(position >> 32);
    }
    auto* const driver = static_cast<FileDriver*>(source->driver);
    file = operation.file;
    operation.quantityLow = driver->Write(file->handle,
        operation.storage, operation.quantityLow, 0, 0);
    operation.quantityHigh = 0;
    state = static_cast<FileHandleRecord*>(operation.file->state);
    const unsigned moved = operation.quantityLow;
    const unsigned before = state->positionLow;
    state->positionLow = before + moved;
    state->positionHigh += operation.quantityHigh + (before + moved < before ? 1u : 0u);
    operation.finished = 1;
    return state;
}
unsigned long long NFS_THISCALL FileTransferOperation::Transferred(const FileTransferOperation* self) {
    return Pair(self->transferredLow, self->transferredHigh);
}
unsigned long long NFS_THISCALL FileTransferOperation::Written(const FileTransferOperation* self) {
    return Pair(self->operation.quantityLow, self->operation.quantityHigh);
}
unsigned NFS_THISCALL FileTransferOperation::ReadChunkStep(FileTransferOperation* self, FileDeviceWorker* source) {
    // The native step holds both pointers across driver callbacks. Private
    // snapshots keep later accesses independent of the incoming stack cells.
    FileTransferOperation* volatile heldSelf = self;
    auto& fields = *static_cast<volatile FileTransferOperation*>(heldSelf);
    volatile FileHandleRecord* file = fields.operation.file;
    auto* state = static_cast<volatile FileHandleRecord*>(file->state);
    const int seekContext = state->handle;
    auto* remote = static_cast<volatile FileDeviceWorker*>(state->device);
    void* const seekSource = remote->driver;
    FileDeviceWorker* volatile heldWorker = source;
    auto* const worker = static_cast<volatile FileDeviceWorker*>(heldWorker);
    auto* driver = static_cast<FileDriver*>(worker->driver);
    const unsigned high = fields.operation.offsetHigh;
    const unsigned low = fields.operation.offsetLow;
    const int seekHandle = file->handle;
    const auto position = driver->Seek(seekHandle, low, high, 0, seekSource, seekContext);

    file = fields.operation.file;
    state = static_cast<volatile FileHandleRecord*>(file->state);
    state->positionLow = static_cast<unsigned>(position);
    state->positionHigh = static_cast<unsigned>(position >> 32);
    const unsigned left = fields.operation.quantityLow;
    const volatile auto& settings = FileSettings();
    const unsigned chunk = settings.transferChunkBytes;
    unsigned step = left < chunk ? left : chunk;
    driver = static_cast<FileDriver*>(worker->driver);
    const unsigned limit = driver->ReadLimit();
    if (limit != 0 && step > limit) step = limit;

    file = fields.operation.file;
    state = static_cast<volatile FileHandleRecord*>(file->state);
    const int readContext = state->handle;
    remote = static_cast<volatile FileDeviceWorker*>(state->device);
    void* const readSource = remote->driver;
    driver = static_cast<FileDriver*>(worker->driver);
    void* const buffer = fields.operation.storage;
    const int readHandle = file->handle;
    const unsigned moved = driver->Read(readHandle, buffer, step, readSource, readContext);

    // Each low store precedes its fresh high read, including when the fields
    // alias a driver's state. All arithmetic keeps the original 32-bit wrap.
    const unsigned remainingLow = fields.operation.quantityLow;
    fields.operation.quantityLow = remainingLow - moved;
    fields.operation.quantityHigh = fields.operation.quantityHigh - (remainingLow < moved ? 1u : 0u);
    const unsigned offsetLow = fields.operation.offsetLow;
    fields.operation.offsetLow = offsetLow + moved;
    fields.operation.offsetHigh = fields.operation.offsetHigh + (offsetLow + moved < offsetLow ? 1u : 0u);
    const unsigned transferred = fields.transferredLow;
    fields.transferredLow = transferred + moved;
    fields.transferredHigh = fields.transferredHigh + (transferred + moved < transferred ? 1u : 0u);
    fields.operation.storage = reinterpret_cast<void*>(reinterpret_cast<unsigned>(fields.operation.storage) + moved);

    const unsigned remainingHigh = fields.operation.quantityHigh;
    const bool positive = (remainingHigh & 0x80000000u) == 0 &&
        (remainingHigh != 0 || fields.operation.quantityLow != 0);
    if (positive && moved == step) {
        return static_cast<unsigned>(const_cast<FileTransferOperation*>(&fields)->operation.Enqueue());
    }
    fields.operation.finished = 1;
    return moved;
}
}  // namespace nfs::file

NFS_BIND_CODE(0x007ee912, nfs::file::FileTransferOperation::ConstructRead);
NFS_DIAGNOSTIC_CODE(0x007ee912, nfs::file::FileTransferOperation::ConstructRead);
NFS_BIND_CODE(0x007eeb7d, nfs::file::FileTransferOperation::ConstructWrite);
NFS_DIAGNOSTIC_CODE(0x007eeb7d, nfs::file::FileTransferOperation::ConstructWrite);
NFS_BIND_CODE(0x007eea3f, nfs::file::FileTransferOperation::ConstructRead64);
NFS_DIAGNOSTIC_CODE(0x007eea3f, nfs::file::FileTransferOperation::ConstructRead64);
NFS_BIND_CODE(0x007eebc5, nfs::file::FileTransferOperation::Write);
NFS_DIAGNOSTIC_CODE(0x007eebc5, nfs::file::FileTransferOperation::Write);
NFS_BIND_CODE(0x007ee989, nfs::file::FileTransferOperation::ReadStep);
NFS_DIAGNOSTIC_CODE(0x007ee989, nfs::file::FileTransferOperation::ReadStep);
NFS_BIND_CODE(0x007ee962, nfs::file::FileTransferOperation::Transferred);
NFS_DIAGNOSTIC_CODE(0x007ee962, nfs::file::FileTransferOperation::Transferred);
NFS_BIND_CODE(0x007eea93, nfs::file::FileTransferOperation::Transferred);
NFS_DIAGNOSTIC_CODE(0x007eea93, nfs::file::FileTransferOperation::Transferred);
NFS_BIND_CODE(0x007eec49, nfs::file::FileTransferOperation::Written);
NFS_DIAGNOSTIC_CODE(0x007eec49, nfs::file::FileTransferOperation::Written);
NFS_BIND_CODE(0x007eeaba, nfs::file::FileTransferOperation::ReadChunkStep);
NFS_DIAGNOSTIC_CODE(0x007eeaba, nfs::file::FileTransferOperation::ReadChunkStep);
