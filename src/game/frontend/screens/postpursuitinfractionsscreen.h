#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {

// The factory allocates 0x48 bytes; the texture callback receives this
// complete owner, rather than an interior listener view.
struct __attribute__((may_alias)) PostPursuitInfractionsScreen {
    BaseScreen base;
    void* record;
    unsigned char limitReached;
    unsigned char unk_31[3];
    unsigned total;
    int heldLimit;
    unsigned char hasWanted;
    unsigned char unk_3d[3];
    unsigned textureKey;
    unsigned char seededWanted;
    unsigned char unk_45[3];

    static PostPursuitInfractionsScreen* __attribute__((naked, noipa)) NFS_THISCALL Initialize(
        void* storage, void* setup);
    static void NFS_THISCALL Destroy(PostPursuitInfractionsScreen* self);
    static void __attribute__((naked, noipa)) NFS_THISCALL Notify(
        PostPursuitInfractionsScreen* self, unsigned key, void* message,
        unsigned third, unsigned fourth);
    static void __attribute__((naked, noipa)) TextureLoadedCallback(void* subject);
    static PostPursuitInfractionsScreen* __attribute__((naked, noipa)) Create(void* setup);
    static PostPursuitInfractionsScreen* __attribute__((naked, noipa)) NFS_THISCALL Delete(
        PostPursuitInfractionsScreen* self, unsigned flags);

private:
    struct Lifetime {
        PostPursuitInfractionsScreen* owner;
        volatile unsigned* setup;
        volatile int stage = -1;
    };
    struct Creation;
    struct MessageRoute;
    static PostPursuitInfractionsScreen* InitializeArguments(
        PostPursuitInfractionsScreen* self, volatile unsigned* setup);
    static void ConstructStorage(void* payload);
    static void DestroyStorage(void* payload);
    static void ReleaseBase(void* payload);
    static PostPursuitInfractionsScreen* CreateArguments(volatile unsigned* setup);
    static void CreateStorage(void* payload);
    static void ReleaseCreation(void* payload);
    static PostPursuitInfractionsScreen* DeleteArguments(
        PostPursuitInfractionsScreen* self, volatile unsigned* flags);
    static void NotifyArguments(PostPursuitInfractionsScreen* self,
                                volatile unsigned* packet, MessageRoute* route);
    static void* SelectTextureSubject(void* subject);
    static void __attribute__((naked, noipa)) NFS_THISCALL SetCounterBits(void*, unsigned);
    static void __attribute__((naked, noipa)) NFS_THISCALL WaiveRecord(void*, unsigned);
    static void __attribute__((naked, noipa)) CleanupAllocation(void*, unsigned, unsigned);
};

static_assert(offsetof(PostPursuitInfractionsScreen, base) == 0);
static_assert(offsetof(PostPursuitInfractionsScreen, record) == 0x2c);
static_assert(offsetof(PostPursuitInfractionsScreen, limitReached) == 0x30);
static_assert(offsetof(PostPursuitInfractionsScreen, total) == 0x34);
static_assert(offsetof(PostPursuitInfractionsScreen, heldLimit) == 0x38);
static_assert(offsetof(PostPursuitInfractionsScreen, hasWanted) == 0x3c);
static_assert(offsetof(PostPursuitInfractionsScreen, textureKey) == 0x40);
static_assert(offsetof(PostPursuitInfractionsScreen, seededWanted) == 0x44);
static_assert(sizeof(PostPursuitInfractionsScreen) == 0x48);

}  // namespace nfs::frontend
