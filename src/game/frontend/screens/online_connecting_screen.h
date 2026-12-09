#pragma once
#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {
// Allocation 570910 proves this 44h screen. Destruction uses the shared base
// slot 5202F0; this owner introduces no derived teardown or extra ownership.
struct __attribute__((may_alias)) OnlineConnectingScreen {
    BaseScreen base;
    volatile unsigned loginResult;
    void* volatile dialog;
    volatile unsigned char canCancel;
    volatile unsigned char handedOff;
    unsigned char unk36[2];
    volatile unsigned phase;
    volatile unsigned char loginAnswered;
    volatile unsigned char broadcastSent;
    unsigned char unk3E[2];
    volatile unsigned countdown;

    static OnlineConnectingScreen* NFS_THISCALL Initialize(OnlineConnectingScreen*, void*);
    static void NFS_THISCALL Notify(OnlineConnectingScreen*, unsigned, unsigned, unsigned, unsigned);
    static OnlineConnectingScreen* __attribute__((naked, noipa)) Create(void*);
private:
    struct Construction;
    struct Creation;
    static void ConstructStorage(void*);
    static void ReleaseConstruction(void*);
    static unsigned __attribute__((naked, noipa)) SetStatusAndReadSession(OnlineConnectingScreen*, unsigned);
    static void __attribute__((naked, noipa)) StartSession();
    static void __attribute__((naked, noipa)) ShowUpdateRequired(OnlineConnectingScreen*);
    void BroadcastCancel();
    void Cancel();
    static unsigned __attribute__((naked, noipa)) CompleteLogin(OnlineConnectingScreen*);
    static OnlineConnectingScreen* CreateArguments(const volatile unsigned*);
    static void CreateStorage(void*);
    static void ReleaseCreation(void*);
};
static_assert(offsetof(OnlineConnectingScreen, loginResult) == 0x2c);
static_assert(offsetof(OnlineConnectingScreen, dialog) == 0x30);
static_assert(offsetof(OnlineConnectingScreen, canCancel) == 0x34);
static_assert(offsetof(OnlineConnectingScreen, handedOff) == 0x35);
static_assert(offsetof(OnlineConnectingScreen, phase) == 0x38);
static_assert(offsetof(OnlineConnectingScreen, loginAnswered) == 0x3c);
static_assert(offsetof(OnlineConnectingScreen, broadcastSent) == 0x3d);
static_assert(offsetof(OnlineConnectingScreen, countdown) == 0x40);
static_assert(sizeof(OnlineConnectingScreen) == 0x44);
}  // namespace nfs::frontend
