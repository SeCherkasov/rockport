#pragma once

#include <cstddef>
#include "game/world/collision/world_connection_reference.h"
#include "game/attrib/collections/collection_handle.h"

namespace nfs::world {

// The 0x4c-byte pooled connection owns an emitter and a sound handle.
// The attribute instance occupies +0x18..+0x2b; its layout stays with attrib.
struct __attribute__((may_alias)) WorldEffectConnection {
    unsigned volatile table;
    unsigned char unknown04[0xc];
    void* volatile next;
    void* volatile previous;
    attrib::CollectionHandle attributes;
    WorldConnectionReference reference;
    void* volatile emitter;
    unsigned char volatile serviceUnavailable;
    unsigned char volatile soundUnavailable;
    unsigned char unknown42[2];
    void* volatile sound;
    unsigned volatile soundFlags;

    static WorldEffectConnection* Initialize(void* storage, const void* source, void* description);
    void Destroy();
    void Update(unsigned stepBits);
    static void FetchData(unsigned stepBits);

private:
    friend struct WorldEffectConnectionEntries;
    friend struct WorldEffectUpdateEntries;
    friend struct WorldEffectRegistryEntries;
    struct Construction;
    struct Destruction;
    static WorldEffectConnection* InitializeArguments(void* storage,
        const void* const volatile& source, void* const volatile& description);
    static void ConstructMembers(void* payload);
    static void ReleaseConstructionCredit(void* payload);
    static void UnwindConstruction(void* payload);
    static void DestroyMembers(void* payload);
    static void ReleaseDestructionCredit(void* payload);
    static void UnwindDestruction(void* payload);
    struct UpdateFrame;
    static void UpdateMembers(void* payload);
    static void RunUpdate(void* payload);
    static void ReleaseUpdateCredit(void* payload);
    static void UnwindUpdate(void* payload);
    void UpdateArgument(const volatile unsigned& stepBits);
    static void FetchArgument(const volatile unsigned& stepBits);
    void LinkAtTail();
    void ReleaseSound();
};
static_assert(offsetof(WorldEffectConnection, next) == 0x10);
static_assert(offsetof(WorldEffectConnection, previous) == 0x14);
static_assert(offsetof(WorldEffectConnection, attributes) == 0x18);
static_assert(offsetof(WorldEffectConnection, reference) == 0x2c);
static_assert(offsetof(WorldEffectConnection, emitter) == 0x3c);
static_assert(offsetof(WorldEffectConnection, serviceUnavailable) == 0x40);
static_assert(offsetof(WorldEffectConnection, soundUnavailable) == 0x41);
static_assert(offsetof(WorldEffectConnection, sound) == 0x44);
static_assert(offsetof(WorldEffectConnection, soundFlags) == 0x48);
static_assert(sizeof(WorldEffectConnection) == 0x4c);

}  // namespace nfs::world
