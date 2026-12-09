#pragma once
#include <cstddef>
#include "core/original.h"
#include "platform/win32/original_data/objects.h"

namespace nfs::thread {
struct SystemMutex {
    unsigned unk_00;
    copy::NfsCriticalSection32 section;

    static SystemMutex& At(void* storage) { return *static_cast<SystemMutex*>(storage); }
    static void* NFS_THISCALL ClearStorage(void* storage);
    void Initialize();
    void Destroy();
    void Lock();
    void Unlock();
    // Native import entries retain the physical EAX from void OS callbacks.
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) InitializeNative(SystemMutex*);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) DestroyNative(SystemMutex*);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) LockNative(SystemMutex*);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) UnlockNative(SystemMutex*);
    static void Initialize(void* storage) { At(storage).Initialize(); }
    static void Destroy(void* storage) { At(storage).Destroy(); }
    static void Lock(void* storage) { At(storage).Lock(); }
    static void Unlock(void* storage) { At(storage).Unlock(); }
};
static_assert(sizeof(SystemMutex) == 0x1c);
static_assert(offsetof(SystemMutex, section) == 4);
}
