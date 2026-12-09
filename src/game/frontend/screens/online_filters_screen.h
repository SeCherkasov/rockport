#pragma once
#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {
// Factory 54BB10 allocates 0x128 bytes; the menu base owns attached rows.
struct __attribute__((may_alias)) OnlineFiltersScreen {
    BaseScreen base;
    unsigned char unk2C[8];
    void* volatile selectedEntry;
    unsigned char unk38[0xec];
    void* volatile dialog;

    static OnlineFiltersScreen* __attribute__((naked, noipa)) NFS_THISCALL
    Initialize(OnlineFiltersScreen* screen, void* setup);
    static void NFS_THISCALL Destroy(OnlineFiltersScreen* screen);
    static OnlineFiltersScreen* __attribute__((naked, noipa)) NFS_THISCALL
    Delete(OnlineFiltersScreen* screen, unsigned flags);
    static void __attribute__((naked, noipa)) NFS_THISCALL
    Notify(OnlineFiltersScreen* screen, unsigned message, unsigned second,
           unsigned third, unsigned fourth);
    static OnlineFiltersScreen* __attribute__((naked, noipa)) Create(void* setup);

private:
    struct Construction;
    struct Creation;
    struct Destruction;
    struct Tail;
    struct Row;

    static OnlineFiltersScreen* ConstructArguments(OnlineFiltersScreen* screen,
                                                  volatile unsigned* args);
    static void ConstructStorage(void* payload);
    static void ReleaseConstruction(void* payload);
    static void AddRow(Construction& state, const Row& row);
    static void __attribute__((naked, noipa)) AppendRow(Construction* state, void* row);
    static void __attribute__((naked, noipa)) ResetSession();
    static void DestroyStorage(void* payload);
    static void ReleaseDestruction(void* payload);
    static OnlineFiltersScreen* DeleteArguments(OnlineFiltersScreen* screen,
                                               const volatile unsigned char* flags);
    static void Route(OnlineFiltersScreen* screen, volatile unsigned* args, Tail* tail);
    static void __attribute__((naked, noipa)) ReturnToLobby();
    static void ToggleRows(OnlineFiltersScreen* screen);
    static OnlineFiltersScreen* CreateArguments(const volatile unsigned* args);
    static void CreateStorage(void* payload);
    static void ReleaseCreation(void* payload);
};
static_assert(offsetof(OnlineFiltersScreen, selectedEntry) == 0x34);
static_assert(offsetof(OnlineFiltersScreen, dialog) == 0x124);
static_assert(sizeof(OnlineFiltersScreen) == 0x128);
}
