#pragma once

#include "game/file/async/operation.h"
#include <cstddef>

namespace nfs::file {

struct FileHandleRecord {
    FileHandleRecord* next;
    void* state;
    int handle;
    FileDeviceWorker* device;
    unsigned sizeLow;
    unsigned sizeHigh;
    unsigned positionLow;
    unsigned positionHigh;
};
static_assert(sizeof(FileHandleRecord) == 0x20);
static_assert(offsetof(FileHandleRecord, next) == 0);
static_assert(offsetof(FileHandleRecord, handle) == 8);
static_assert(offsetof(FileHandleRecord, device) == 0xc);
static_assert(offsetof(FileHandleRecord, positionLow) == 0x18);

struct FileHandleQueue {
    FileHandleRecord* head;
    FileHandleRecord* tail;
    unsigned count;

    FileHandleRecord* PopFront();
    void PushFront(FileHandleRecord* record);
    void PushBack(FileHandleRecord* record);
    void Clear();
};

// A device's first word is a queue link while the slot is free or mounted.
// The active driver keeps its own vtable at FileDeviceWorker::driver.
struct FileDeviceQueue {
    FileDeviceWorker* head;
    FileDeviceWorker* tail;
    unsigned count;

    FileDeviceWorker* PopFront();
    void PushBack(FileDeviceWorker* device);
    bool Erase(FileDeviceWorker* device);
    void Clear();
};
static_assert(sizeof(FileHandleQueue) == 0xc);
static_assert(sizeof(FileDeviceQueue) == 0xc);
static_assert(offsetof(FileHandleQueue, head) == 0);
static_assert(offsetof(FileHandleQueue, tail) == 4);
static_assert(offsetof(FileHandleQueue, count) == 8);
static_assert(offsetof(FileDeviceQueue, head) == 0);
static_assert(offsetof(FileDeviceQueue, tail) == 4);
static_assert(offsetof(FileDeviceQueue, count) == 8);
static_assert(offsetof(FileDeviceWorker, nextSlot) == 0);

// The queues and their backing arenas belong to one file-system instance.
// Locks and device records retain their binary layout for existing drivers.
struct FileSystem {
    FileOperationQueue freeOperations;
    unsigned char operationLock[0x1c];
    FileHandleQueue freeHandles;
    unsigned char handleLock[0x1c];
    unsigned nextSerial;
    unsigned char serialLock[0x1c];
    FileDeviceQueue freeDevices;
    FileDeviceQueue mountedDevices;
    const char** searchPaths;
    unsigned char* pathStorage;
    FileOperation* operationStorage;
    FileHandleRecord* handleStorage;
    FileDeviceWorker* devices;

    static FileSystem* Current();
    static FileSystem* Construct(void* storage);
    static unsigned RequiredArenaBytes();
    static unsigned char Start(void* storage, unsigned bytes);
    static void Shutdown();
    static FileOperation* AcquireOperation();
    static FileHandleRecord* AcquireHandle();
    static void ReleaseHandle(FileHandleRecord* record);
    static unsigned NewOperationHandle(FileDeviceWorker* device);
    static FileDeviceWorker* DeviceForHandle(unsigned handle);
    static int MountDevice(unsigned driver);
    static void CloseDevice(int index);
    void ClearQueues();
};
static_assert(sizeof(FileSystem) == 0x9c);
static_assert(offsetof(FileSystem, operationLock) == 0xc);
static_assert(offsetof(FileSystem, freeHandles) == 0x28);
static_assert(offsetof(FileSystem, handleLock) == 0x34);
static_assert(offsetof(FileSystem, nextSerial) == 0x50);
static_assert(offsetof(FileSystem, serialLock) == 0x54);
static_assert(offsetof(FileSystem, freeDevices) == 0x70);
static_assert(offsetof(FileSystem, mountedDevices) == 0x7c);
static_assert(offsetof(FileSystem, searchPaths) == 0x88);
static_assert(offsetof(FileSystem, pathStorage) == 0x8c);
static_assert(offsetof(FileSystem, operationStorage) == 0x90);
static_assert(offsetof(FileSystem, handleStorage) == 0x94);
static_assert(offsetof(FileSystem, devices) == 0x98);

}  // namespace nfs::file
