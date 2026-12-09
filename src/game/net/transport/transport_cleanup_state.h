#pragma once

#include "game/net/transport/session_lock.h"

#include <cstddef>

namespace nfs::net {

struct __attribute__((may_alias)) CleanupRegistration {
    unsigned callback;
    unsigned context;
};
static_assert(sizeof(CleanupRegistration) == 8);
static_assert(offsetof(CleanupRegistration, context) == 4);

struct TransportCleanupLockStorage {
    SessionLock prefix;
    alignas(4) std::byte section[0x18];
};
static_assert(offsetof(TransportCleanupLockStorage, section) == 0xc);
static_assert(sizeof(TransportCleanupLockStorage) == 0x24);

// Keep the two critical sections and the callback table in one allocation.
// In particular, the default section's last word lies eight bytes before
// entries: the same base the native compaction loop uses with its count.
struct TransportCleanupState {
    TransportCleanupLockStorage defaultLock;
    unsigned reservedBeforeEntries;
    CleanupRegistration entries[32];
    TransportCleanupLockStorage listLock;
    volatile unsigned count;
    volatile unsigned workerHandle;
    unsigned reservedAfterHandle[2];
};
static_assert(offsetof(TransportCleanupState, entries) == 0x28);
static_assert(offsetof(TransportCleanupState, listLock) == 0x128);
static_assert(offsetof(TransportCleanupState, count) == 0x14c);
static_assert(offsetof(TransportCleanupState, workerHandle) == 0x150);
static_assert(sizeof(TransportCleanupState) == 0x15c);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern TransportCleanupState transportCleanupState;
#endif

inline unsigned DefaultTransportLockAddress() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<unsigned>(&transportCleanupState.defaultLock.prefix);
#else
    return 0x009c3718u;
#endif
}

}  // namespace nfs::net
