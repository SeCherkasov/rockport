#pragma once

#include "game/race/objects/gameplay_object.h"
#include "game/containers/word_vector.h"

namespace nfs::render { struct EmitterGroup; }

namespace nfs::race {
struct WorldIcon;

struct __attribute__((may_alias)) GameplayTrigger {
    struct Words { unsigned x, y, z; };

    // The world registration member has its own native constructor/destructor.
    struct __attribute__((may_alias)) Placement {
        unsigned unk_00, unk_04, unk_08, unk_0c;
        unsigned flags;
        unsigned unk_14;
        void* metadata;
        unsigned short unk_1c, unk_1e;
        unsigned unk_20, unk_24, unk_28, unk_2c;
        Words position;
        unsigned unk_3c;
        Words direction;
        unsigned unk_4c;
    };
    struct __attribute__((may_alias)) Metadata {
        unsigned unk_00;
        unsigned char unk_04[0xc];
        unsigned unk_10, unk_14, unk_18;
        unsigned char unk_1c[8];
        unsigned collectionKey;
        unsigned char unk_28[8];
    };

    static constexpr unsigned kArenaStride = 0xd0;
    GameplayObject object;
    Placement placement;
    stl::Vector references;
    Metadata metadata;
    void* emitterGroups[2];
    WorldIcon* icon;
    unsigned char active;
    unsigned char unk_c5[3];
    unsigned activationReferences;

    GameplayTrigger* Initialize(const unsigned* description);
    void Destroy();
    void ReleaseEmitters();
    void PlaceEmitters();
    render::EmitterGroup* SpawnEmitter(const char* name, const float* position);
    static render::EmitterGroup* NFS_THISCALL SpawnEmitterEntry(
        GameplayTrigger*, const char*, const float*) __attribute__((naked, noipa));
    static GameplayTrigger* OnEmitterReleased(GameplayTrigger*, unsigned group);
    void EnableEmitters(unsigned char enable);
    void RefreshEmitters();
    void SetEnabled(unsigned char enable);
    void AddActivationReference();
    void RemoveActivationReference();
    void Deactivate();
    void ShowIcon();
    void HideIcon();
    void MarkAsInside(unsigned vehicle);
    void MarkAsOutside(unsigned vehicle);
    void NotifySimable(void* simable, unsigned kind);

private:
    struct EmitterSpawnArguments;
    static render::EmitterGroup* SpawnEmitterIncoming(
        GameplayTrigger*, const EmitterSpawnArguments*)
        __attribute__((noipa, force_align_arg_pointer));
    struct Lifetime {
        GameplayTrigger* trigger;
        const unsigned* description;
        volatile int stage;
    };
    void InitializePlacement();
    void ConfigureIcon(const unsigned* position);
    void ReleaseReferences(unsigned* first);
    static void ConstructMembers(void* payload);
    static void DestroyMembers(void* payload);
    static void ReleaseNextMember(void* payload);
    static void UnwindMembers(void* payload);
};
static_assert(sizeof(GameplayTrigger::Placement) == 0x50);
static_assert(offsetof(GameplayTrigger::Placement, flags) == 0x10);
static_assert(offsetof(GameplayTrigger::Placement, metadata) == 0x18);
static_assert(offsetof(GameplayTrigger::Placement, unk_1e) == 0x1e);
static_assert(offsetof(GameplayTrigger::Placement, position) == 0x30);
static_assert(offsetof(GameplayTrigger::Placement, direction) == 0x40);
static_assert(sizeof(GameplayTrigger::Metadata) == 0x30);
static_assert(offsetof(GameplayTrigger::Metadata, collectionKey) == 0x24);
static_assert(offsetof(GameplayTrigger, object) == 0);
static_assert(offsetof(GameplayTrigger, placement) == 0x28);
static_assert(offsetof(GameplayTrigger, references) == 0x78);
static_assert(offsetof(GameplayTrigger, metadata) == 0x88);
static_assert(offsetof(GameplayTrigger, emitterGroups) == 0xb8);
static_assert(offsetof(GameplayTrigger, icon) == 0xc0);
static_assert(offsetof(GameplayTrigger, active) == 0xc4);
static_assert(offsetof(GameplayTrigger, activationReferences) == 0xc8);
static_assert(sizeof(GameplayTrigger) == 0xcc);

}  // namespace nfs::race
