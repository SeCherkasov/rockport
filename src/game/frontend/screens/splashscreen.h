#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {

// Startup screen storage, allocated by the 0x5a4710 factory.
struct __attribute__((may_alias)) SplashScreen {
    BaseScreen base;
    unsigned char canContinue;
    unsigned char unk_2d[3];
    unsigned initialTime;
    unsigned attractBaseline;

    static SplashScreen* __attribute__((naked, noipa)) NFS_THISCALL Initialize(void*, void*);
    static void NFS_THISCALL Destroy(SplashScreen*);
    static void __attribute__((naked, noipa)) NFS_THISCALL Notify(
        SplashScreen*, unsigned message, unsigned, unsigned, unsigned);
    static int NFS_THISCALL SelectResponse(SplashScreen*, int, int response);
    static int* __attribute__((naked, noipa)) NFS_THISCALL CalculateLastJoyEventTime(
        SplashScreen*, int* output);
    static SplashScreen* __attribute__((naked, noipa)) Create(void* setup);
    static SplashScreen* __attribute__((naked, noipa)) NFS_THISCALL Delete(SplashScreen*, unsigned flags);

private:
    struct Lifetime;
    struct Creation;
    static SplashScreen* InitializeArguments(SplashScreen*, const volatile unsigned*);
    static void ConstructStorage(void*);
    static void DestroyStorage(void*);
    static void ReleaseBase(void*);
    static SplashScreen* CreateArguments(const volatile unsigned*);
    static void CreateStorage(void*);
    static void ReleaseCreation(void*);
    static SplashScreen* DeleteArguments(SplashScreen*, const volatile unsigned char*);
    static void NotifyArguments(SplashScreen*, volatile unsigned*);
    static int* LastEventArguments(SplashScreen*, const volatile unsigned*);
    static void PublishGarageRecord();
};

static_assert(offsetof(SplashScreen, base) == 0);
static_assert(offsetof(SplashScreen, canContinue) == 0x2c);
static_assert(offsetof(SplashScreen, initialTime) == 0x30);
static_assert(offsetof(SplashScreen, attractBaseline) == 0x34);
static_assert(sizeof(SplashScreen) == 0x38);

}  // namespace nfs::frontend
