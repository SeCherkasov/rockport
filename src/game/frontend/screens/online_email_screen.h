#pragma once
#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {
// The email recovery screen owns its buffer and borrows the menu's text widget.
struct __attribute__((may_alias)) OnlineEmailScreen {
    BaseScreen base;
    unsigned char unk2C[8];
    void* volatile textWidget;
    unsigned char unk38[0xec];
    void* volatile waitDialog;
    void* volatile fieldHandle;
    void* volatile fieldItem;
    char email[0x32];
    volatile unsigned char accepted;
    unsigned char unk163;
    volatile unsigned notice;

    static OnlineEmailScreen* __attribute__((naked, noipa)) NFS_THISCALL Initialize(OnlineEmailScreen*, void*);
    static void NFS_THISCALL Destroy(OnlineEmailScreen*);
    static void __attribute__((naked, noipa)) NFS_THISCALL Notify(OnlineEmailScreen*, unsigned, void*, unsigned, unsigned);
    static OnlineEmailScreen* __attribute__((naked, noipa)) NFS_THISCALL Delete(OnlineEmailScreen*, unsigned);
    static OnlineEmailScreen* __attribute__((naked, noipa)) Create(void*);
private:
    struct Construction;
    struct Lifetime;
    struct Creation;
    static OnlineEmailScreen* ConstructArguments(OnlineEmailScreen*, volatile unsigned*);
    static void ConstructStorage(void*);
    static void ReleaseConstruction(void*);
    static void __attribute__((naked, noipa)) AllocateField(Construction*);
    static void* __attribute__((naked, noipa)) AttachField(Construction*, void*);
    static void DestroyStorage(void*);
    static void ReleaseBase(void*);
    static void RouteMessage(OnlineEmailScreen*, const volatile unsigned*);
    static unsigned __attribute__((naked, noipa)) CaptureEmail(OnlineEmailScreen*);
    static void __attribute__((naked, noipa)) SubmitEmail(const char*);
    static void __attribute__((naked, noipa)) ShowNotice(OnlineEmailScreen*, unsigned, unsigned);
    static void* __attribute__((naked, noipa)) ReturnScreen();
    static void Finish();
    static OnlineEmailScreen* DeleteArguments(OnlineEmailScreen*, const volatile unsigned char*);
    static OnlineEmailScreen* CreateArguments(const volatile unsigned*);
    static void CreateStorage(void*);
    static void ReleaseCreation(void*);
};
static_assert(offsetof(OnlineEmailScreen, textWidget) == 0x34);
static_assert(offsetof(OnlineEmailScreen, waitDialog) == 0x124);
static_assert(offsetof(OnlineEmailScreen, fieldHandle) == 0x128);
static_assert(offsetof(OnlineEmailScreen, fieldItem) == 0x12c);
static_assert(offsetof(OnlineEmailScreen, email) == 0x130);
static_assert(offsetof(OnlineEmailScreen, accepted) == 0x162);
static_assert(offsetof(OnlineEmailScreen, notice) == 0x164);
static_assert(sizeof(OnlineEmailScreen) == 0x168);
}  // namespace nfs::frontend
