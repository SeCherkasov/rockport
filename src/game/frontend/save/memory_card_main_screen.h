#pragma once

#include "game/frontend/screens/base_screen.h"
#include <cstddef>

namespace nfs::frontend {
struct MemcardListScreen;
struct MemoryCardMainLink {
    MemoryCardMainLink* next;
    MemoryCardMainLink* previous;
};

// Established pane prefix through +0x84, table 89EDD0. The allocation size
// and factory are not established by these six owned entries.
struct __attribute__((may_alias)) MemoryCardMainScreen {
    BaseScreen base;
    unsigned char unk_2c[0x14];
    char selectedName[0x20];
    unsigned phase;
    unsigned unk_64;
    unsigned char dialogVisible;
    unsigned char unk_69[3];
    unsigned unk_6c;
    unsigned unk_70;
    unsigned char initializationPublished;
    unsigned char unk_75;
    unsigned char unk_76;
    unsigned char unk_77;
    MemcardListScreen* fileList;
    MemoryCardMainLink pendingGroups;
    unsigned char unk_84;

    MemoryCardMainScreen* Initialize(void* setup);
    void Destroy();
    MemoryCardMainScreen* Delete(const volatile unsigned char* flags);
    void AcceptName(const char* text);
    void ChooseOperation();
    void Notify(unsigned message, void* second, unsigned third, unsigned fourth);

private:
    void InitializePaneState();
    void OpenOnlyProfile();
    void OpenProfileNameEntry();
    void UseCurrentProfile();
    static void ResetPendingOperation();
    void CompleteOperation(unsigned message, unsigned heldMode);
    void HandleLeave(unsigned message);
    static void BroadcastEnter();
};
static_assert(offsetof(MemoryCardMainScreen, selectedName) == 0x40);
static_assert(offsetof(MemoryCardMainScreen, phase) == 0x60);
static_assert(offsetof(MemoryCardMainScreen, dialogVisible) == 0x68);
static_assert(offsetof(MemoryCardMainScreen, initializationPublished) == 0x74);
static_assert(offsetof(MemoryCardMainScreen, fileList) == 0x78);
static_assert(offsetof(MemoryCardMainScreen, pendingGroups) == 0x7c);
static_assert(offsetof(MemoryCardMainScreen, unk_84) == 0x84);
}  // namespace nfs::frontend
