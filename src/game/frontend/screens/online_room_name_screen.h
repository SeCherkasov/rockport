#pragma once
#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {
// Factory 54AC80 allocates 13Ch. The option-menu base owns its attached field;
// the derived teardown only restores this table before the base destructor.
struct __attribute__((may_alias)) OnlineRoomNameScreen {
    BaseScreen base;
    unsigned char unk2C[8];
    void* volatile selectedEntry;
    unsigned char unk38[0xec];
    void* volatile fieldHandle;
    void* volatile fieldItem;
    volatile unsigned char unk12C;
    char roomName[13];
    unsigned char unk13A[2];

    static OnlineRoomNameScreen* __attribute__((naked, noipa)) NFS_THISCALL Initialize(OnlineRoomNameScreen*, void*);
    static void NFS_THISCALL Destroy(OnlineRoomNameScreen*);
    static OnlineRoomNameScreen* __attribute__((naked, noipa)) NFS_THISCALL Delete(OnlineRoomNameScreen*, unsigned);
    static void __attribute__((naked, noipa)) NFS_THISCALL Notify(OnlineRoomNameScreen*, unsigned, void*, unsigned, unsigned);
    static OnlineRoomNameScreen* __attribute__((naked, noipa)) Create(void*);
private:
    struct Construction;
    struct Creation;
    struct TailDispatch;
    static OnlineRoomNameScreen* ConstructArguments(OnlineRoomNameScreen*, volatile unsigned*);
    static void ConstructStorage(void*);
    static void ReleaseConstruction(void*);
    static void __attribute__((naked, noipa)) AllocateField(Construction*);
    static void* __attribute__((naked, noipa)) AttachField(Construction*, void*);
    static void* __attribute__((naked, noipa)) PublishAndPick(OnlineRoomNameScreen*, void*);
    static void __attribute__((naked, noipa)) LabelField(OnlineRoomNameScreen*, void*);
    static void RouteMessage(OnlineRoomNameScreen*, volatile unsigned*, TailDispatch*);
    static void CaptureName(OnlineRoomNameScreen*);
    static bool AcceptName(OnlineRoomNameScreen*, void*);
    static void __attribute__((naked, noipa)) PublishNameAndPop(void*, void*);
    static void QueueResult(volatile unsigned*, TailDispatch*, unsigned);
    static OnlineRoomNameScreen* DeleteArguments(OnlineRoomNameScreen*, const volatile unsigned char*);
    static OnlineRoomNameScreen* CreateArguments(const volatile unsigned*);
    static void CreateStorage(void*);
    static void ReleaseCreation(void*);
};
static_assert(offsetof(OnlineRoomNameScreen, selectedEntry) == 0x34);
static_assert(offsetof(OnlineRoomNameScreen, fieldHandle) == 0x124);
static_assert(offsetof(OnlineRoomNameScreen, fieldItem) == 0x128);
static_assert(offsetof(OnlineRoomNameScreen, unk12C) == 0x12c);
static_assert(offsetof(OnlineRoomNameScreen, roomName) == 0x12d);
static_assert(sizeof(OnlineRoomNameScreen) == 0x13c);
}  // namespace nfs::frontend
