#pragma once

#include <cstddef>
#include "game/sim/object.h"

namespace nfs::sim {

struct SingleServiceSlot;
struct __attribute__((may_alias)) ServiceSlotTable {
    void* unknown00[4];
    using ChangedEntry = void NFS_THISCALL(SingleServiceSlot*);
    ChangedEntry* volatile changed;
};

// This observed prefix borrows the common object and holds one pending service.
// The intervening storage belongs to the concrete consumer, not SimObject.
struct __attribute__((may_alias)) SingleServiceSlot {
    SimObject object;
    unsigned char unknown2c[0x54];
    void* volatile pending;

    void PostOnce(unsigned hash, const void* description);

private:
    friend struct ServicePublicationEntries;
    void PostOnceArguments(volatile unsigned* arguments);
};

static_assert(sizeof(SingleServiceSlot) == 0x84);
static_assert(offsetof(SingleServiceSlot, object) == 0);
static_assert(offsetof(SingleServiceSlot, pending) == 0x80);
static_assert(offsetof(ServiceSlotTable, changed) == 0x10);

}  // namespace nfs::sim
