#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::thread {

// A descriptor has an initial count, one options byte and a variable name.
struct __attribute__((may_alias)) SemaphoreDescription {
    volatile int initialCount;
    volatile unsigned char options;
    char name[1];
};
static_assert(offsetof(SemaphoreDescription, name) == 5);

// Existing eight-byte game storage. Closing does not clear the native handle.
struct __attribute__((may_alias)) Semaphore {
    void* volatile handle;
    volatile int count;

    static Semaphore* NFS_THISCALL Initialize(Semaphore*);
    static Semaphore* CreateDefault(Semaphore*);
    static Semaphore* DestroyOnly(Semaphore*);
    // The null path retains the incoming EAX; this flat native entry needs
    // a bridge rather than a C++ null return.
    static unsigned __attribute__((naked, noipa)) DeleteAllocated(Semaphore*);
    static bool NFS_THISCALL Open(Semaphore*, const SemaphoreDescription*);
    static int NFS_THISCALL WaitUntil(Semaphore*, const volatile unsigned* deadline);
    static int NFS_THISCALL Release(Semaphore*, int amount);
    static int NFS_THISCALL Close(Semaphore*);
    static Semaphore* NFS_THISCALL __attribute__((naked, noipa))
        Construct(Semaphore*, const SemaphoreDescription*, int createUnnamed);
    static Semaphore* NFS_THISCALL __attribute__((naked, noipa))
        Delete(Semaphore*, unsigned flags);
};
static_assert(sizeof(Semaphore) == 8);
static_assert(offsetof(Semaphore, count) == 4);

}  // namespace nfs::thread
