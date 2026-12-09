#pragma once

#include "game/race/objects/gameplay_object.h"
#include "game/sim/interface_registry.h"

#include <cstddef>

namespace nfs::race {

// A registered character owns its COM interface list and notification object.
struct __attribute__((may_alias)) GameplayCharacter {
    static constexpr GameplayObjectKind kKind = GameplayObjectKind::Character;
    static GameplayObjectKind NFS_THISCALL KindEntry(GameplayObject*);
    struct Interface {
        unsigned vtable;
        sim::InterfaceRegistry* owner;
    };
    struct Notification {
        unsigned vtable;
        unsigned unk_04;
        void* head;
        unsigned count;
        Interface* interface;
    };
    struct Words {
        unsigned word0;
        unsigned word1;
        unsigned word2;
    };

    GameplayObject object;
    Interface interface;
    sim::InterfaceRegistry interfaces;
    Words unk_40;
    unsigned char state;
    unsigned char flags;
    unsigned short unk_4e;
    Words unk_50;
    unsigned unk_5c;
    Words unk_60;
    void* attachedObject;
    Words unk_70;
    Notification* notification;

    GameplayCharacter* Initialize(const unsigned* description);
    void Destroy();
    void Unspawn();
    void ReleaseVehicle(volatile unsigned& argument);
    void Retire();
    bool IsNoLongerUseful();
    bool AdvanceSpawn();
    void PlaceAndRegister(const void* origin, const void* heading,
                          void* source, float scale);
    void* SpawnedVehicle() const { return attachedObject; }
    static GameplayCharacter* FromInterface(Interface* interface);

private:
    static void CancelVehicleNavigation(void* vehicle);
    void ReturnVehicleToCache(void* vehicle, volatile unsigned& key);
    void RequestSpawnVehicle();
    void PollSpawnVehicle();
    void PlaceSpawnVehicle();

    struct Lifetime {
        GameplayCharacter* character;
        volatile int stage;
        Notification* volatile allocation;
    };
    static void ConstructMembers(void* payload);
    static void DestroyMembers(void* payload);
    static void ReleaseNextMember(void* payload);
    static void UnwindMembers(void* payload);
};

static_assert(sizeof(GameplayCharacter::Interface) == 8);
static_assert(offsetof(GameplayCharacter::Notification, head) == 8);
static_assert(offsetof(GameplayCharacter::Notification, interface) == 0x10);
static_assert(sizeof(GameplayCharacter::Notification) == 0x14);
static_assert(offsetof(GameplayCharacter, object) == 0);
static_assert(offsetof(GameplayCharacter, interface) == 0x28);
static_assert(offsetof(GameplayCharacter, interfaces) == 0x30);
static_assert(offsetof(GameplayCharacter, unk_40) == 0x40);
static_assert(offsetof(GameplayCharacter, state) == 0x4c);
static_assert(offsetof(GameplayCharacter, flags) == 0x4d);
static_assert(offsetof(GameplayCharacter, unk_4e) == 0x4e);
static_assert(offsetof(GameplayCharacter, unk_50) == 0x50);
static_assert(offsetof(GameplayCharacter, unk_5c) == 0x5c);
static_assert(offsetof(GameplayCharacter, unk_60) == 0x60);
static_assert(offsetof(GameplayCharacter, attachedObject) == 0x6c);
static_assert(offsetof(GameplayCharacter, unk_70) == 0x70);
static_assert(offsetof(GameplayCharacter, notification) == 0x7c);
static_assert(sizeof(GameplayCharacter) == 0x80);

}  // namespace nfs::race
