#pragma once
#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {
// Account creation's final screen; the login manager owns the request values.
struct __attribute__((may_alias)) OnlineNewScreen {
    BaseScreen base;
    unsigned char unk2C[0xf8];
    volatile unsigned char advancePending;
    unsigned char unk125[3];
    void* volatile firstToggle;
    void* volatile secondToggle;
    volatile unsigned char creating;
    unsigned char unk131[3];
    void* volatile waitDialog;

    static OnlineNewScreen* NFS_THISCALL Initialize(OnlineNewScreen*, void*);
    static void NFS_THISCALL Destroy(OnlineNewScreen*);
    static void __attribute__((naked, noipa)) NFS_THISCALL SetTexts(OnlineNewScreen*);
    static void NFS_THISCALL RequestCreate(OnlineNewScreen*);
    static void __attribute__((naked, noipa)) NFS_THISCALL Notify(OnlineNewScreen*, unsigned, unsigned, unsigned, unsigned);
    static OnlineNewScreen* __attribute__((naked, noipa)) NFS_THISCALL Delete(OnlineNewScreen*, unsigned);
    static OnlineNewScreen* __attribute__((naked, noipa)) Create(void*);
private:
    struct Construction;
    struct Lifetime;
    struct Creation;
    struct TailDispatch;
    static void ConstructStorage(void*);
    static void ReleaseConstruction(void*);
    static void DestroyStorage(void*);
    static void ReleaseBase(void*);
    static void BuildToggle(Construction&, unsigned);
    static void __attribute__((naked, noipa)) BeginRows(Construction*);
    static void* __attribute__((naked, noipa)) AttachToggle(Construction*, void*);
    static int __attribute__((naked, noipa)) SubmitRequest(OnlineNewScreen*, void*);
    static void __attribute__((naked, noipa)) PublishRequestResult(OnlineNewScreen*, int);
    static void RouteMessage(OnlineNewScreen*, volatile unsigned*, TailDispatch*);
    static void StoreCredentials();
    static void Settle();
    static OnlineNewScreen* DeleteArguments(OnlineNewScreen*, const volatile unsigned char*);
    static OnlineNewScreen* CreateArguments(const volatile unsigned*);
    static void CreateStorage(void*);
    static void ReleaseCreation(void*);
};
static_assert(offsetof(OnlineNewScreen, advancePending) == 0x124);
static_assert(offsetof(OnlineNewScreen, firstToggle) == 0x128);
static_assert(offsetof(OnlineNewScreen, secondToggle) == 0x12c);
static_assert(offsetof(OnlineNewScreen, creating) == 0x130);
static_assert(offsetof(OnlineNewScreen, waitDialog) == 0x134);
static_assert(sizeof(OnlineNewScreen) == 0x138);
}  // namespace nfs::frontend
