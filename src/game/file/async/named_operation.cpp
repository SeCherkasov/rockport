#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/memory/pools/platform_block_transfers.h"
#include "game/file/file_allocator.h"
#include "game/file/async/concrete_operations.h"
#include "core/opaque.h"
#include "core/fill.h"
#include "game/file/filesystem/device_files.h"
#include "game/file/filesystem/file_driver.h"

namespace nfs::file {
namespace {
using AllocationNote = FileAllocationNote;
void FreeName(void* name) { FileAllocator::Release(name); }
unsigned NameAllocationSource() {
    static constexpr char source[] = "d:\\packages\\realcore\\6.24.00\\source\\file\\cmn\\filesys.cpp";
    return reinterpret_cast<unsigned>(source);
}
}

void* NFS_THISCALL NamedFileOperation::KeepName(NamedFileOperation* self, const char* name) {
    if (name == nullptr) name = OpaqueAt<const char>(NFS_AT_INT(sharedZeroSentinel));
    const unsigned bytes = TextLength(name) + 1;
    AllocationNote notes[4];
    notes[0] = {6, 0x1b0, &notes[1]};
    notes[1] = {5, NameAllocationSource(), &notes[2]};
    notes[2] = {1, reinterpret_cast<unsigned>(name), &notes[3]};
    notes[3] = {4, 1, nullptr};
    void* const copy = FileAllocator::Allocate(bytes, notes);
    self->operation.storage = copy;
    return ::nfs::memory::PlatformBlockTransfers::Copy(copy, name, bytes);
}
NamedFileOperation* NamedFileOperation::Construct(void* storage, const char* name,
    unsigned table, unsigned priority, unsigned user, FileDeviceWorker* device) {
    auto* const self = static_cast<NamedFileOperation*>(storage);
    FileOperation::Construct(storage, static_cast<unsigned char>(priority), user, device);
    self->operation.vtable = table;
    KeepName(self, name);
    self->operation.Enqueue();
    return self;
}
NamedFileOperation* NFS_THISCALL NamedFileOperation::ConstructExists(void* storage,
    const char* name, unsigned priority, unsigned user, FileDeviceWorker* device) {
    return Construct(storage, name, ConcreteOperationTable(ConcreteOperation::Exists), priority, user, device);
}
NamedFileOperation* NFS_THISCALL NamedFileOperation::ConstructRemove(void* storage,
    const char* name, unsigned priority, unsigned user, FileDeviceWorker* device) {
    return Construct(storage, name, ConcreteOperationTable(ConcreteOperation::Remove), priority, user, device);
}
NamedFileOperation* NFS_THISCALL NamedFileOperation::ConstructOpen(void* storage, const char* name,
    unsigned mode, unsigned priority, unsigned user, FileDeviceWorker* device) {
    auto* const self = static_cast<NamedFileOperation*>(storage);
    FileOperation::Construct(storage, static_cast<unsigned char>(priority), user, device);
    self->operation.vtable = ConcreteOperationTable(ConcreteOperation::Open);
    KeepName(self, name);
    self->operation.offsetHigh = 0;
    self->operation.offsetLow = mode;
    self->operation.Enqueue();
    return self;
}
int NFS_THISCALL NamedFileOperation::CheckExists(NamedFileOperation* self, FileDeviceWorker* device) {
    auto& operation = self->operation;
    const int exists = DeviceFiles::Open(device, static_cast<const char*>(operation.storage), 0x30001) != -1;
    operation.offsetLow = exists;
    operation.offsetHigh = 0;
    operation.finished = 1;
    return exists;
}
unsigned NFS_THISCALL NamedFileOperation::Open(NamedFileOperation* self, FileDeviceWorker* device) {
    auto& operation = self->operation;
    const int handle = DeviceFiles::Open(device, static_cast<const char*>(operation.storage), operation.offsetLow);
    operation.result = handle;
    const unsigned char state = handle == -1 ? 0xfe : 1;
    operation.finished = static_cast<signed char>(state);
    return (static_cast<unsigned>(handle) & 0xffffff00u) | state;
}
unsigned long long NFS_THISCALL NamedFileOperation::FinishExists(NamedFileOperation* self) {
    auto& operation = self->operation;
    FreeName(operation.storage);
    return operation.offsetLow | (static_cast<unsigned long long>(operation.offsetHigh) << 32);
}
unsigned long long NFS_THISCALL NamedFileOperation::FinishRemove(NamedFileOperation* self) {
    auto& operation = self->operation;
    FreeName(operation.storage);
    return operation.finished == 1 ? 1 : 0;
}
long long NFS_THISCALL NamedFileOperation::FinishOpen(NamedFileOperation* self) {
    auto& operation = self->operation;
    FreeName(operation.storage);
    if (FileOperation::HasFailed(&operation) != 0u && operation.result != -1) {
        DeviceFiles::Close(operation.file);
        return 0;
    }
    return operation.result == -1 ? 0 : operation.result;
}
unsigned NFS_THISCALL NamedFileOperation::Remove(NamedFileOperation* self, FileDeviceWorker* device) {
    auto& operation = self->operation;
    auto* const driver = static_cast<FileDriver*>(device->driver);
    const unsigned reply = FileDriver::RemoveReply(driver, static_cast<const char*>(operation.storage));
    const unsigned state = static_cast<unsigned char>(reply) != 0 ? 1u : 0xfeu;
    operation.finished = static_cast<signed char>(state);
    return (reply & 0xffffff00u) | state;
}
}  // namespace nfs::file

NFS_BIND_CODE(0x007ed087, nfs::file::NamedFileOperation::KeepName);
NFS_DIAGNOSTIC_CODE(0x007ed087, nfs::file::NamedFileOperation::KeepName);
NFS_BIND_CODE(0x007ee70b, nfs::file::NamedFileOperation::ConstructExists);
NFS_DIAGNOSTIC_CODE(0x007ee70b, nfs::file::NamedFileOperation::ConstructExists);
NFS_BIND_CODE(0x007ee778, nfs::file::NamedFileOperation::ConstructRemove);
NFS_DIAGNOSTIC_CODE(0x007ee778, nfs::file::NamedFileOperation::ConstructRemove);
NFS_BIND_CODE(0x007ee815, nfs::file::NamedFileOperation::ConstructOpen);
NFS_DIAGNOSTIC_CODE(0x007ee815, nfs::file::NamedFileOperation::ConstructOpen);
NFS_BIND_CODE(0x007eecdb, nfs::file::NamedFileOperation::CheckExists);
NFS_DIAGNOSTIC_CODE(0x007eecdb, nfs::file::NamedFileOperation::CheckExists);
NFS_BIND_CODE(0x007eed10, nfs::file::NamedFileOperation::Open);
NFS_DIAGNOSTIC_CODE(0x007eed10, nfs::file::NamedFileOperation::Open);
NFS_BIND_CODE(0x007ee73d, nfs::file::NamedFileOperation::FinishExists);
NFS_DIAGNOSTIC_CODE(0x007ee73d, nfs::file::NamedFileOperation::FinishExists);
NFS_BIND_CODE(0x007ee7d1, nfs::file::NamedFileOperation::FinishRemove);
NFS_DIAGNOSTIC_CODE(0x007ee7d1, nfs::file::NamedFileOperation::FinishRemove);
NFS_BIND_CODE(0x007ee851, nfs::file::NamedFileOperation::FinishOpen);
NFS_DIAGNOSTIC_CODE(0x007ee851, nfs::file::NamedFileOperation::FinishOpen);
NFS_BIND_CODE(0x007ee7aa, nfs::file::NamedFileOperation::Remove);
NFS_DIAGNOSTIC_CODE(0x007ee7aa, nfs::file::NamedFileOperation::Remove);
