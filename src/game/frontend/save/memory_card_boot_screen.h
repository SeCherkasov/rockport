#pragma once

#include "game/frontend/screens/base_screen.h"
#include <cstddef>

namespace nfs::frontend {
struct MemoryCardBootLink {
    MemoryCardBootLink* next;
    MemoryCardBootLink* previous;
};

// Complete 0x88-byte allocation at 559C38; own table 89EDA0.
struct __attribute__((may_alias)) MemoryCardBootScreen {
    BaseScreen base;
    unsigned char unk_2c[0x34];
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
    unsigned unk_78;
    MemoryCardBootLink pendingGroups;
    unsigned char unk_84;
    unsigned char unk_85[3];

    MemoryCardBootScreen* Initialize(void* setup);
    void Destroy();
    MemoryCardBootScreen* Delete(const volatile unsigned char* flags);
    static MemoryCardBootScreen* Create(const volatile unsigned& setup);
    void Notify(unsigned message, void* second, unsigned third, unsigned fourth);

private:
    struct Allocation;
    static void AllocateBody(void* payload);
    static void ReleaseAllocation(void* payload);
    void InitializePaneState();
    void EnterStorageFlow();
    void ResetStorageFlow();
    void PublishInitialization();
    static void ReturnToPreviousScreen();
};
static_assert(offsetof(MemoryCardBootScreen, phase) == 0x60);
static_assert(offsetof(MemoryCardBootScreen, dialogVisible) == 0x68);
static_assert(offsetof(MemoryCardBootScreen, initializationPublished) == 0x74);
static_assert(offsetof(MemoryCardBootScreen, pendingGroups) == 0x7c);
static_assert(offsetof(MemoryCardBootScreen, unk_84) == 0x84);
static_assert(sizeof(MemoryCardBootScreen) == 0x88);
}  // namespace nfs::frontend
