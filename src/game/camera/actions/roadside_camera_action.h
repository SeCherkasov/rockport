#pragma once
#include "core/original.h"
#include "game/world/collision/world_connection_reference.h"
#include <cstddef>

namespace nfs::camera {
struct RoadsideActionArguments { void* parameters; void* target; };
// Descriptive owner for the 4Ch action allocation at 485C70. The registered
// interface at +20 and holder at +18 have different adjusted receivers.
struct __attribute__((may_alias)) RoadsideCameraAction {
    unsigned table;
    unsigned char comList[0x14];
    unsigned holderTable;
    void* holderList;
    unsigned registeredTable;
    void* mover;
    void* anchor;
    world::WorldConnectionReference reference;
    void* target;
    void* attachments;
    void* car;
    void* savedRecord;

    static RoadsideCameraAction* ConstructArguments(RoadsideCameraAction*,
        const volatile RoadsideActionArguments&);
    static __attribute__((noipa)) RoadsideCameraAction* MakeForRegistered(void* parameters);
    static RoadsideCameraAction* DeleteArgument(RoadsideCameraAction*,
        const volatile unsigned& flags);
    void Destroy();
    void AcquireCar();
    void UpdateArgument(const volatile unsigned& step);
    void DropBindings(void* candidate);
};
static_assert(sizeof(RoadsideActionArguments)==8);
static_assert(sizeof(RoadsideCameraAction)==0x4c);
static_assert(alignof(RoadsideCameraAction)==4);
#define ROADSIDE_ACTION_FIELD(name,offset) static_assert(offsetof(RoadsideCameraAction,name)==offset)
ROADSIDE_ACTION_FIELD(table,0);
ROADSIDE_ACTION_FIELD(comList,4);
ROADSIDE_ACTION_FIELD(holderTable,0x18);
ROADSIDE_ACTION_FIELD(holderList,0x1c);
ROADSIDE_ACTION_FIELD(registeredTable,0x20);
ROADSIDE_ACTION_FIELD(mover,0x24);
ROADSIDE_ACTION_FIELD(anchor,0x28);
ROADSIDE_ACTION_FIELD(reference,0x2c);
ROADSIDE_ACTION_FIELD(target,0x3c);
ROADSIDE_ACTION_FIELD(attachments,0x40);
ROADSIDE_ACTION_FIELD(car,0x44);
ROADSIDE_ACTION_FIELD(savedRecord,0x48);
#undef ROADSIDE_ACTION_FIELD
void* __attribute__((noipa)) NFS_THISCALL ConstructRoadsideCameraAction(void*,void*,void*);
void* __attribute__((noipa)) NFS_THISCALL DeleteRoadsideCameraAction(void*,unsigned);
} // namespace nfs::camera
