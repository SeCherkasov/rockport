#include "game/file/filesystem/platform_settings.h"
#include "game/memory/pools/platform_block_transfers.h"
#include "game/thread/system_mutex.h"
#include "game/file/filesystem/system.h"
#include "core/opaque.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <new>

namespace nfs::file {

FileSystem* FileSystem::Current() {
    return *OpaqueAt<FileSystem*>(::nfs::file::kCurrentFileSystem.Address());
}
FileSystem* FileSystem::Construct(void* storage) {
    auto* const system = ::new (storage) FileSystem;
    system->freeOperations.tail = nullptr;
    system->freeOperations.head = nullptr;
    system->freeOperations.count = 0;
    ::nfs::memory::PlatformBlockTransfers::Clear(system->operationLock, sizeof(system->operationLock));
    system->freeHandles.tail = nullptr;
    system->freeHandles.head = nullptr;
    system->freeHandles.count = 0;
    ::nfs::memory::PlatformBlockTransfers::Clear(system->handleLock, sizeof(system->handleLock));
    ::nfs::memory::PlatformBlockTransfers::Clear(system->serialLock, sizeof(system->serialLock));
    system->freeDevices.tail = nullptr;
    system->freeDevices.head = nullptr;
    system->freeDevices.count = 0;
    system->mountedDevices.tail = nullptr;
    system->mountedDevices.head = nullptr;
    system->mountedDevices.count = 0;
    return system;
}
unsigned FileSystem::RequiredArenaBytes() {
    const unsigned first = static_cast<unsigned>(FileSettings().handleCount) +
        static_cast<unsigned>(FileSettings().operationCount) * 2u;
    const unsigned second = static_cast<unsigned>(FileSettings().searchPathCount) + first * 8u;
    const unsigned third = FileSettings().searchPathBytes +
        static_cast<unsigned>(FileSettings().deviceCount) * 0x85u;
    return third + second * 4u + 0xb4u;
}
FileOperation* FileSystem::AcquireOperation() {
    ::nfs::thread::SystemMutex::Lock(Current()->operationLock);
    FileSystem* const system = Current();
    FileOperation* const operation = system->freeOperations.PopFront();
    ::nfs::thread::SystemMutex::Unlock(system->operationLock);
    return operation;
}
FileHandleRecord* FileSystem::AcquireHandle() {
    ::nfs::thread::SystemMutex::Lock(Current()->handleLock);
    FileSystem* const system = Current();
    FileHandleRecord* const record = system->freeHandles.PopFront();
    ::nfs::thread::SystemMutex::Unlock(system->handleLock);
    record->handle = -1;
    return record;
}
void FileSystem::ReleaseHandle(FileHandleRecord* record) {
    ::nfs::memory::PlatformBlockTransfers::Clear(record, sizeof(FileHandleRecord));
    ::nfs::thread::SystemMutex::Lock(Current()->handleLock);
    FileSystem* const system = Current();
    system->freeHandles.PushFront(record);
    ::nfs::thread::SystemMutex::Unlock(system->handleLock);
}
FileDeviceWorker* FileSystem::DeviceForHandle(unsigned handle) {
    return Current()->devices + (handle & 0xffu);
}
unsigned FileSystem::NewOperationHandle(FileDeviceWorker* device) {
    ::nfs::thread::SystemMutex::Lock(Current()->serialLock);
    FileSystem* const system = Current();
    const unsigned serial = system->nextSerial;
    const unsigned next = serial + 1u;
    system->nextSerial = next;
    if (next == 0x10000u) system->nextSerial = 1;
    ::nfs::thread::SystemMutex::Unlock(system->serialLock);
    const unsigned distance = reinterpret_cast<unsigned>(device) -
                              reinterpret_cast<unsigned>(Current()->devices);
    const int index = static_cast<int>(distance) / 0x84;
    return static_cast<unsigned>(index) | (serial << 8);
}
int FileSystem::MountDevice(unsigned driver) {
    FileSystem* const system = Current();
    FileDeviceWorker* const device = system->freeDevices.PopFront();
    device->driver = reinterpret_cast<void*>(driver);
    system->mountedDevices.PushBack(device);
    const unsigned distance = reinterpret_cast<unsigned>(device) -
                              reinterpret_cast<unsigned>(system->devices);
    return static_cast<int>(distance) / 0x84;
}
void FileSystem::ClearQueues() {
    mountedDevices.Clear();
    freeDevices.Clear();
    freeHandles.Clear();
    FileOperation* const first = freeOperations.head;
    void** hook = first != nullptr ? &first->nextHook : nullptr;
    if (hook != nullptr) {
        void* next = *hook;
        while (next != nullptr) {
            *hook = nullptr;
            hook = static_cast<void**>(next);
            next = *hook;
        }
    }
    freeOperations.tail = nullptr;
    freeOperations.head = nullptr;
    freeOperations.count = 0;
}
}  // namespace nfs::file
