#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/world/collision/world_connection_reference.h"

namespace nfs::camera {
struct DebugWatchAnchor;

// Factory485990 and deleting destructor484690 agree on the 58h extent.
// The reference owns the four words30..3F, including the cached frame views.
struct __attribute__((may_alias)) CDActionDebugWatchCar {
    unsigned volatile table;
    unsigned char comList[0x14];
    unsigned volatile holderTable;
    void* volatile holderList;
    unsigned volatile listener;
    unsigned volatile pairTable;
    void* volatile director;
    DebugWatchAnchor* volatile anchor;
    world::WorldConnectionReference reference;
    unsigned volatile settings[4];
    unsigned volatile watchedKey;
    unsigned unk_54;

    static CDActionDebugWatchCar* ConstructArgument(CDActionDebugWatchCar*,
        volatile unsigned& actualParameterCell);
    static CDActionDebugWatchCar* CreateArgument(volatile unsigned& actualParameterCell);
    void Destroy();
    static CDActionDebugWatchCar* DeleteArgument(CDActionDebugWatchCar*, const volatile unsigned& actualFlags);
    void AcquireTarget();
    void ReleaseTarget();
    void UpdateArgument(const volatile unsigned& actualStep);
    void* GetMover() const;
    void Reset();
};
static_assert(sizeof(CDActionDebugWatchCar) == 0x58);
static_assert(offsetof(CDActionDebugWatchCar, holderTable) == 0x18);
static_assert(offsetof(CDActionDebugWatchCar, holderList) == 0x1c);
static_assert(offsetof(CDActionDebugWatchCar, listener) == 0x20);
static_assert(offsetof(CDActionDebugWatchCar, pairTable) == 0x24);
static_assert(offsetof(CDActionDebugWatchCar, director) == 0x28);
static_assert(offsetof(CDActionDebugWatchCar, anchor) == 0x2c);
static_assert(offsetof(CDActionDebugWatchCar, reference) == 0x30);
static_assert(offsetof(CDActionDebugWatchCar, settings) == 0x40);
static_assert(offsetof(CDActionDebugWatchCar, watchedKey) == 0x50);
CDActionDebugWatchCar* __attribute__((noipa)) NFS_THISCALL ConstructDebugWatchCar(CDActionDebugWatchCar*, unsigned);
}  // namespace nfs::camera
