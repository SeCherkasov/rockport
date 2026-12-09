#include "game/file/filesystem/platform_settings.h"
#include "game/memory/pools/platform_block_transfers.h"
#include "game/thread/thread_handle.h"
#include "game/thread/event.h"
#include "game/thread/system_mutex.h"
#include "game/file/filesystem/device_files.h"
#include "game/file/filesystem/file_driver.h"
#include "game/file/file_allocator.h"
#include "game/file/filesystem/system.h"
#include "game/file/filesystem/search_paths.h"
#include "game/file/filesystem/data_location.h"
#include "game/runtime/library_shutdown_registry.h"
#include "core/opaque.h"
#include "platform/files.h"
#include "platform/threads.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {
unsigned THREAD_yield(unsigned milliseconds);
void Shutdown_7eded4();

unsigned char FileSystem::Start(void* storage, unsigned bytes) {
    if (storage == nullptr) {
        const unsigned required = RequiredArenaBytes();
        FileAllocationNote label{1, NFS_AT(rdata_008C20AC), nullptr};
        bytes = required;
        storage = FileAllocator::Allocate(required, &label);
        *OpaqueAt<void*>(::nfs::file::kFileSystemAllocation.Address()) = storage;
    }
    ::nfs::memory::PlatformBlockTransfers::Clear(storage, bytes);
    FileSystem* system = storage != nullptr ? Construct(storage) : nullptr;
    system = ::nfs::Opaque(system);
    unsigned cursor = reinterpret_cast<unsigned>(system) + sizeof(FileSystem);
    system->searchPaths = reinterpret_cast<const char**>(cursor);
    cursor += static_cast<unsigned>(FileSettings().searchPathCount) * 4u;
    system->pathStorage = reinterpret_cast<unsigned char*>(cursor);
    cursor = (cursor + static_cast<unsigned>(static_cast<int>(FileSettings().searchPathBytes)) + 7u) & ~7u;
    system->operationStorage = reinterpret_cast<FileOperation*>(cursor);
    cursor = ((static_cast<unsigned>(FileSettings().operationCount) << 6) + cursor + 7u) & ~7u;
    system->handleStorage = reinterpret_cast<FileHandleRecord*>(cursor);
    *OpaqueAt<FileSystem*>(::nfs::file::kCurrentFileSystem.Address()) = system;
    system->devices = reinterpret_cast<FileDeviceWorker*>(
        (static_cast<unsigned>(FileSettings().handleCount) << 5) + cursor);
    ::nfs::thread::SystemMutex::Initialize(system->operationLock);
    ::nfs::thread::SystemMutex::Initialize(Current()->handleLock);
    FileSystem* const owner = Current();
    unsigned char* element = reinterpret_cast<unsigned char*>(owner->operationStorage);
    for (int index = 0; index < FileSettings().operationCount; ++index) {
        owner->freeOperations.PushBack(reinterpret_cast<FileOperation*>(element));
        element += 0x40;
    }
    element = reinterpret_cast<unsigned char*>(owner->handleStorage);
    for (int index = 0; index < FileSettings().handleCount; ++index) {
        owner->freeHandles.PushBack(reinterpret_cast<FileHandleRecord*>(element));
        element += sizeof(FileHandleRecord);
    }
    element = reinterpret_cast<unsigned char*>(owner->devices);
    for (int index = 0; index < FileSettings().deviceCount; ++index) {
        owner->freeDevices.PushBack(reinterpret_cast<FileDeviceWorker*>(element));
        element += sizeof(FileDeviceWorker);
    }
    owner->nextSerial = 1;
    ::nfs::thread::SystemMutex::Initialize(owner->serialLock);
    const int count = GameDataLocation::ListDrivers();
    MountDevice(reinterpret_cast<unsigned>(StaticFileDrivers::Root()));
    for (int index = 0; index < count; ++index) {
        MountDevice(reinterpret_cast<unsigned>(StaticFileDrivers::Selected(index)));
    }
    char directory[0x200];
    ::nfs::platform::files::WorkingDirectory(sizeof(directory), directory);
    SearchPaths::Set(directory);
    auto* const device = DeviceFiles::DeviceForPath(*Current()->searchPaths);
    device->Start();
    runtime::LibraryShutdownRegistry::Register(&Shutdown_7eded4);
    *OpaqueAt<unsigned char>(::nfs::file::kFileSystemInitialized.Address()) = 1;
    return 1;
}
void FileSystem::CloseDevice(int index) {
    FileSystem* const system = Current();
    auto* const device = reinterpret_cast<FileDeviceWorker*>(
        reinterpret_cast<unsigned>(system->devices) + static_cast<unsigned>(index) * 0x84u);
    if (!system->mountedDevices.Erase(device)) return;
    if (device->running != 0) {
        device->stop = 1;
        ::nfs::thread::Event::Signal(device->workEvent);
        while (device->running != 0) THREAD_yield(0);
        ::nfs::thread::Event::Close(device->workEvent);
        ::nfs::platform::SetEvent(device->completionEvent);
        ::nfs::platform::CloseHandle(device->completionEvent);
        ::nfs::thread::ThreadHandle::TerminateAndClose(device->threadRecord);
        ::nfs::thread::SystemMutex::Destroy(device->queueLock);
        ::nfs::thread::SystemMutex::Destroy(device->completionLock);
        void* const driver = device->driver;
        using StopDriver = void NFS_THISCALL(void*);
        auto** const slots = *static_cast<StopDriver***>(driver);
        slots[2](driver);
    }
    ::nfs::memory::PlatformBlockTransfers::Clear(device, 4);
    Current()->freeDevices.PushBack(device);
}
void FileSystem::Shutdown() {
    for (int index = 0; index < FileSettings().deviceCount; ++index) {
        CloseDevice(index);
    }
    ::nfs::thread::SystemMutex::Destroy(Current()->serialLock);
    ::nfs::thread::SystemMutex::Destroy(Current()->handleLock);
    ::nfs::thread::SystemMutex::Destroy(Current()->operationLock);
    Current()->ClearQueues();
    void* const storage = *OpaqueAt<void*>(::nfs::file::kFileSystemAllocation.Address());
    *OpaqueAt<FileSystem*>(::nfs::file::kCurrentFileSystem.Address()) = nullptr;
    if (storage != nullptr) {
        FileAllocator::Release(storage);
        *OpaqueAt<void*>(::nfs::file::kFileSystemAllocation.Address()) = nullptr;
    }
    *OpaqueAt<unsigned char>(::nfs::file::kFileSystemInitialized.Address()) = 0;
}
}  // namespace nfs::file
