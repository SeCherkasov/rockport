#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/menuscreen.h"

namespace nfs::frontend {

// Only the startup/teardown fields are named. The network record and sliders
// retain their witnessed extents, shared with the remaining legacy methods.
struct __attribute__((may_alias)) OnlineLeaderboardScreen {
    MenuScreen base;
    volatile unsigned sessionTable;
    volatile int state;
    volatile unsigned initialSort;
    volatile int selectedRow;
    volatile unsigned page;
    volatile unsigned sortMode;
    volatile int selectedColumn;
    unsigned char networkRecord[0x224];
    void* volatile dialog;
    volatile unsigned char flag270;
    unsigned char unk271[3];
    volatile unsigned columnKeys[3];
    volatile unsigned word280;
    unsigned char verticalSlider[0x5c];
    unsigned char horizontalSlider[0x5c];
    volatile unsigned word33c;
    volatile unsigned word340;
    volatile unsigned char flag344;
    unsigned char unk345[3];
    volatile unsigned word348;
    unsigned char unk34c[4];
    volatile unsigned currentColumn;
    volatile unsigned word354;
    volatile unsigned word358;
    volatile unsigned word35c;

    static OnlineLeaderboardScreen* __attribute__((naked, noipa)) NFS_THISCALL Initialize(void*, void*);
    static void NFS_THISCALL Destroy(OnlineLeaderboardScreen*);
    static OnlineLeaderboardScreen* __attribute__((naked, noipa)) Create(void*);
    static OnlineLeaderboardScreen* __attribute__((naked, noipa)) NFS_THISCALL Delete(OnlineLeaderboardScreen*, unsigned);

private:
    struct Lifetime;
    struct Creation;
    static OnlineLeaderboardScreen* InitializeArguments(OnlineLeaderboardScreen*, const volatile unsigned*);
    static void ConstructStorage(void*);
    static void DestroyStorage(void*);
    static void ReleaseLifetime(void*);
    static void InitializeLayout(OnlineLeaderboardScreen*);
    static void ConfigureColumns(OnlineLeaderboardScreen*);
    static void StopStartupScript(OnlineLeaderboardScreen*);
    static void __attribute__((naked, noipa)) BindScrollbars(OnlineLeaderboardScreen*);
    static void __attribute__((naked, noipa)) PublishSortLabels(OnlineLeaderboardScreen*);
    static int __attribute__((naked, noipa)) RequestPage(OnlineLeaderboardScreen*);
    static void __attribute__((naked, noipa)) ShowFetchFailure(OnlineLeaderboardScreen*);
    static void __attribute__((naked, noipa)) PublishFinalLabels(OnlineLeaderboardScreen*);
    static void __attribute__((naked, noipa)) DisarmCallback(void*);
    static OnlineLeaderboardScreen* CreateArguments(const volatile unsigned*);
    static void CreateStorage(void*);
    static void ReleaseCreation(void*);
    static OnlineLeaderboardScreen* DeleteArguments(OnlineLeaderboardScreen*, const volatile unsigned char*);
};
static_assert(offsetof(OnlineLeaderboardScreen, sessionTable) == 0x2c);
static_assert(offsetof(OnlineLeaderboardScreen, state) == 0x30);
static_assert(offsetof(OnlineLeaderboardScreen, initialSort) == 0x34);
static_assert(offsetof(OnlineLeaderboardScreen, selectedRow) == 0x38);
static_assert(offsetof(OnlineLeaderboardScreen, page) == 0x3c);
static_assert(offsetof(OnlineLeaderboardScreen, sortMode) == 0x40);
static_assert(offsetof(OnlineLeaderboardScreen, selectedColumn) == 0x44);
static_assert(offsetof(OnlineLeaderboardScreen, networkRecord) == 0x48);
static_assert(offsetof(OnlineLeaderboardScreen, dialog) == 0x26c);
static_assert(offsetof(OnlineLeaderboardScreen, flag270) == 0x270);
static_assert(offsetof(OnlineLeaderboardScreen, columnKeys) == 0x274);
static_assert(offsetof(OnlineLeaderboardScreen, word280) == 0x280);
static_assert(offsetof(OnlineLeaderboardScreen, verticalSlider) == 0x284);
static_assert(offsetof(OnlineLeaderboardScreen, horizontalSlider) == 0x2e0);
static_assert(offsetof(OnlineLeaderboardScreen, word33c) == 0x33c);
static_assert(offsetof(OnlineLeaderboardScreen, word340) == 0x340);
static_assert(offsetof(OnlineLeaderboardScreen, flag344) == 0x344);
static_assert(offsetof(OnlineLeaderboardScreen, word348) == 0x348);
static_assert(offsetof(OnlineLeaderboardScreen, unk34c) == 0x34c);
static_assert(offsetof(OnlineLeaderboardScreen, currentColumn) == 0x350);
static_assert(offsetof(OnlineLeaderboardScreen, word354) == 0x354);
static_assert(offsetof(OnlineLeaderboardScreen, word358) == 0x358);
static_assert(offsetof(OnlineLeaderboardScreen, word35c) == 0x35c);
static_assert(sizeof(OnlineLeaderboardScreen) == 0x360);

}  // namespace nfs::frontend
