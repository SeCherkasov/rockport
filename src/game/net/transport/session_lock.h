#pragma once
#include "platform/legacy_abi.h"
#include <cstddef>

namespace nfs::net {
// Borrowed transport-lock prefix. The platform critical section starts at +C;
// its storage extent and lifetime remain the caller's responsibility.
struct __attribute__((may_alias)) SessionLock {
    volatile unsigned ownerThread;
    volatile unsigned recursion;
    volatile unsigned claimed;

    // These three return the physical EAX word from the native boundary;
    // it is not a logical success code. Recursive Release returns the record.
    static unsigned Initialize(void* record);
    static unsigned Destroy(void* record);
    static int TryAcquire(void* record);
    // Physical EAX is the new depth or the waking thread ID, not a bool.
    __attribute__((naked)) static unsigned Acquire(void* record);
    static unsigned Release(void* record);
private:
    friend class TransportCleanupCallbacks;
    using SectionOperation = void NFS_PLATFORM_CALL(void*);
    void InitializeWith(SectionOperation& initialize);
    void DestroyWith(SectionOperation& destroy);
    static unsigned AcquireBorrowed(void* const volatile* recordCell);
    static SessionLock& Choose(void* record);
    void* Section();
    void ClearOwnership();
};
static_assert(sizeof(SessionLock) == 0xc);
static_assert(offsetof(SessionLock, ownerThread) == 0);
static_assert(offsetof(SessionLock, recursion) == 4);
static_assert(offsetof(SessionLock, claimed) == 8);
}  // namespace nfs::net
