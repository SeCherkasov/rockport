#pragma once

#include "game/sim/object.h"
#include "game/sim/activity_interface.h"

namespace nfs::sim {
struct ActivitySubscription;
struct __attribute__((may_alias)) ActivitySubscriptionTable {
    using DeleteEntry = void NFS_THISCALL(ActivitySubscription*, unsigned);
    DeleteEntry* volatile destroy;
};
struct __attribute__((may_alias)) ActivitySubscription {
    const ActivitySubscriptionTable* volatile table;
    unsigned unknown04;
    void* volatile entries;
    unsigned volatile count;
    RegisteredInterface* volatile listener;

    void Initialize(RegisteredInterface* target);
};
// The activity owns its subscription and registers two borrowed interfaces.
struct __attribute__((may_alias)) SimActivity {
    SimObject object;
    ActivityInterface activityInterface;
    RegisteredInterface listener;
    unsigned char volatile retirementRequested;
    unsigned char unknown41[3];
    ActivitySubscription* volatile subscription;

    static SimActivity* Initialize(void* storage, unsigned kind);
    void Destroy();
    // Native scalar deletion: by-value flags, full storage pointer result.
    static void* NFS_THISCALL Delete(void* storage, unsigned flags);
    static void NFS_THISCALL ReleaseStorage(void* storage);
};
static_assert(sizeof(ActivityInterface) == 12);
static_assert(sizeof(ActivitySubscription) == 20);
static_assert(offsetof(ActivitySubscription, entries) == 8);
static_assert(offsetof(ActivitySubscription, listener) == 0x10);
static_assert(offsetof(SimActivity, activityInterface) == 0x2c);
static_assert(offsetof(SimActivity, listener) == 0x38);
static_assert(offsetof(SimActivity, retirementRequested) == 0x40);
static_assert(offsetof(SimActivity, subscription) == 0x44);
static_assert(sizeof(SimActivity) == 0x48);
}  // namespace nfs::sim
