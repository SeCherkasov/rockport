#pragma once

#include "core/original.h"
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {

struct __attribute__((may_alias)) RoomHostLink {
    RoomHostLink* volatile next;
    RoomHostLink* volatile previous;
};
struct __attribute__((may_alias)) RoomHostRow {
    unsigned volatile table;
    unsigned char unk_04[8];
    RoomHostLink links;
    unsigned volatile unk_14;
    unsigned volatile message;
    unsigned volatile unk_1c, unk_20, unk_24;
    unsigned char volatile enabled;
    unsigned char unk_29[3];
};
// Borrowed subobjects: the existing list/slider/panel implementations own their
// internals. Only the fields read by this screen have names here.
struct __attribute__((may_alias)) RoomHostMenu {
    unsigned char unk_00[0x24];
    RoomHostRow* volatile selectedEntry;
    unsigned unk_28;
    RoomHostRow* volatile currentRow;
    unsigned char unk_30[0x84];
};
struct __attribute__((may_alias)) RoomHostSlider {
    unsigned char unk_00[0x5c];
};
struct __attribute__((may_alias)) RoomHostPanel {
    unsigned volatile table;
    unsigned char unk_04[0x40];
};

// Native factory 0x556250 allocates 0x21c; table 0x89df94 has three screen slots.
// The preceding table word 0x89df90 belongs to the optional caption row.
struct __attribute__((may_alias)) RoomHostScreen {
    BaseScreen base;
    RoomHostMenu menu;
    RoomHostSlider slider;
    char roomName[0x10];
    unsigned char volatile roomInvalid;
    unsigned char unk_14d[3];
    RoomHostPanel firstPanel, secondPanel, thirdPanel;

    static RoomHostScreen* __attribute__((naked, noipa)) NFS_THISCALL
    Initialize(RoomHostScreen* screen, void* setup);
    static void NFS_THISCALL Destroy(RoomHostScreen* screen);
    static RoomHostScreen* __attribute__((naked, noipa)) NFS_THISCALL
    Delete(RoomHostScreen* screen, unsigned flags);
    static RoomHostScreen* __attribute__((naked, noipa)) Create(void* setup);
    static void __attribute__((naked, noipa)) NFS_THISCALL
    Notify(RoomHostScreen* screen, unsigned message, unsigned second,
           unsigned third, unsigned fourth);
    static void NFS_THISCALL BuildRows(RoomHostScreen* screen);

private:
    struct Lifetime;
    struct Creation;
    static RoomHostScreen* ConstructArguments(RoomHostScreen* screen,
                                              const volatile unsigned* args);
    static void ConstructStorage(void* payload);
    static void DestroyStorage(void* payload);
    static void ReleaseLifetime(void* payload);
    static void ContinueCleanup(void* payload);
    static void CleanupOne(void* payload);
    static void BeginMenu(Lifetime* lifetime);
    static void BeginSlider(Lifetime* lifetime);
    static RoomHostScreen* DeleteArguments(RoomHostScreen* screen,
                                           const volatile unsigned char* flags);
    static RoomHostScreen* CreateArguments(const volatile unsigned* args);
    static void CreateStorage(void* payload);
    static void ReleaseCreation(void* payload);
    static void Route(RoomHostScreen* screen, const volatile unsigned* args);
};
static_assert(sizeof(RoomHostLink) == 8);
static_assert(sizeof(RoomHostRow) == 0x2c);
static_assert(offsetof(RoomHostRow, message) == 0x18);
static_assert(offsetof(RoomHostMenu, selectedEntry) == 0x24);
static_assert(offsetof(RoomHostMenu, currentRow) == 0x2c);
static_assert(sizeof(RoomHostMenu) == 0xb4);
static_assert(sizeof(RoomHostPanel) == 0x44);
static_assert(offsetof(RoomHostScreen, menu) == 0x2c);
static_assert(offsetof(RoomHostScreen, slider) == 0xe0);
static_assert(offsetof(RoomHostScreen, roomName) == 0x13c);
static_assert(offsetof(RoomHostScreen, roomInvalid) == 0x14c);
static_assert(offsetof(RoomHostScreen, firstPanel) == 0x150);
static_assert(offsetof(RoomHostScreen, secondPanel) == 0x194);
static_assert(offsetof(RoomHostScreen, thirdPanel) == 0x1d8);
static_assert(sizeof(RoomHostScreen) == 0x21c);

}  // namespace nfs::frontend
