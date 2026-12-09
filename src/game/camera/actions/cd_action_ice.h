#pragma once

#include "core/original.h"
#include "game/message/queues/actionqueue.h"
#include "game/world/collision/world_connection_reference.h"
#include <cstddef>

namespace nfs::camera {

struct IceConstructionArguments {
    void* parameters;
    void* target;
};

// Allocation 47A850 releases 2F0h bytes. Cached reference views at 2CC..2D4
// belong to the same four words as WorldConnectionReference at 2C8.
struct __attribute__((may_alias)) CDActionIce {
    unsigned table;
    unsigned char comList[0x14];
    unsigned holderTable;
    void* holderList;
    message::ActionQueue queue;
    unsigned unk_2AC;
    unsigned keyLow;
    unsigned keyHigh;
    unsigned key;
    const char* keyText;
    void* camera;
    void* director;
    world::WorldConnectionReference reference;
    void* target;
    void* attachments;
    void* car;
    unsigned unk_2E4;
    unsigned char keyEnabled;
    unsigned char unk_2E9[7];

    static CDActionIce* ConstructArguments(CDActionIce* self,
        const volatile IceConstructionArguments& arguments);
    void Destroy();
    static void* NFS_THISCALL Delete(void* storage, unsigned flags)
        __attribute__((force_align_arg_pointer));
    void UpdateArgument(const volatile unsigned& stepCell);
    void AcquireCar();
    // A non-null result requests the entry front's physical Rebind(0) tail.
    world::WorldConnectionReference* DropBindings(void* candidate);
    void* GetMover() const;
};

static_assert(sizeof(IceConstructionArguments) == 8);
static_assert(sizeof(CDActionIce) == 0x2f0);
static_assert(alignof(CDActionIce) == 4);
#define ICE_OFFSET(member, value) static_assert(offsetof(CDActionIce, member) == value)
ICE_OFFSET(table, 0);
ICE_OFFSET(comList, 4);
ICE_OFFSET(holderTable, 0x18);
ICE_OFFSET(holderList, 0x1c);
ICE_OFFSET(queue, 0x20);
ICE_OFFSET(unk_2AC, 0x2ac);
ICE_OFFSET(keyLow, 0x2b0);
ICE_OFFSET(keyHigh, 0x2b4);
ICE_OFFSET(key, 0x2b8);
ICE_OFFSET(keyText, 0x2bc);
ICE_OFFSET(camera, 0x2c0);
ICE_OFFSET(director, 0x2c4);
ICE_OFFSET(reference, 0x2c8);
ICE_OFFSET(target, 0x2d8);
ICE_OFFSET(attachments, 0x2dc);
ICE_OFFSET(car, 0x2e0);
ICE_OFFSET(unk_2E4, 0x2e4);
ICE_OFFSET(keyEnabled, 0x2e8);
#undef ICE_OFFSET

extern "C" CDActionIce* NFS_THISCALL IceConstructArguments(CDActionIce*,
    const volatile IceConstructionArguments&);
extern "C" void NFS_THISCALL IceUpdateArgument(CDActionIce*, const volatile unsigned&);
extern "C" world::WorldConnectionReference* NFS_THISCALL IceDropBindings(CDActionIce*, void*);

}  // namespace nfs::camera
