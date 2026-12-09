#pragma once
#include "core/original.h"
#include "game/world/collision/world_connection_reference.h"
#include <cstddef>

namespace nfs::camera {
struct TrackCameraMover;
struct TrackActionArguments { void* parameters; void* target; };
// Descriptive owner for the 4Ch action allocation at 485D40. The registered
// interface at +20 and holder at +18 have different adjusted receivers.
struct __attribute__((may_alias)) TrackCameraAction {
    unsigned table;
    unsigned char comList[0x14];
    unsigned holderTable;
    void* holderList;
    unsigned registeredTable;
    TrackCameraMover* mover;
    void* anchor;
    world::WorldConnectionReference reference;
    void* target;
    void* attachments;
    void* car;
    void* savedRecord;

    static TrackCameraAction* ConstructArguments(TrackCameraAction*,
        const volatile TrackActionArguments&);
    static __attribute__((noipa)) TrackCameraAction* MakeForRegistered(void* parameters);
    static TrackCameraAction* DeleteArgument(TrackCameraAction*,
        const volatile unsigned& flags);
    void Destroy();
    void AcquireCar();
    void UpdateArgument(const volatile unsigned& step);
    void DropBindings(void* candidate);
};
static_assert(sizeof(TrackActionArguments)==8);
static_assert(sizeof(TrackCameraAction)==0x4c);
static_assert(alignof(TrackCameraAction)==4);
#define TRACK_ACTION_FIELD(name,offset) static_assert(offsetof(TrackCameraAction,name)==offset)
TRACK_ACTION_FIELD(table,0);
TRACK_ACTION_FIELD(comList,4);
TRACK_ACTION_FIELD(holderTable,0x18);
TRACK_ACTION_FIELD(holderList,0x1c);
TRACK_ACTION_FIELD(registeredTable,0x20);
TRACK_ACTION_FIELD(mover,0x24);
TRACK_ACTION_FIELD(anchor,0x28);
TRACK_ACTION_FIELD(reference,0x2c);
TRACK_ACTION_FIELD(target,0x3c);
TRACK_ACTION_FIELD(attachments,0x40);
TRACK_ACTION_FIELD(car,0x44);
TRACK_ACTION_FIELD(savedRecord,0x48);
#undef TRACK_ACTION_FIELD
void* __attribute__((noipa)) NFS_THISCALL ConstructTrackCameraAction(void*,void*,void*);
void* __attribute__((noipa)) NFS_THISCALL DeleteTrackCameraAction(void*,unsigned);
} // namespace nfs::camera
