#pragma once

#include "game/attrib/collections/collection_handle.h"
#include "game/sim/activity.h"
#include "game/sim/model_object.h"

namespace nfs::car {

struct SmackableTrigger;

struct __attribute__((may_alias)) WorldUpdateActivity {
    static void ClearCurrent();
    sim::SimActivity base;
    void* volatile task;

    static WorldUpdateActivity* NFS_THISCALL Construct(WorldUpdateActivity*, unsigned taskWord)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL DestroyEntry(WorldUpdateActivity*)
        __attribute__((force_align_arg_pointer));
    static WorldUpdateActivity* NFS_THISCALL DeleteEntry(WorldUpdateActivity*, unsigned)
        __attribute__((naked, noipa));

private:
    void InstallTables();
    static void ClearAndDestroyBase(void*);
    static WorldUpdateActivity* DeleteIncoming(WorldUpdateActivity*, const volatile unsigned char*)
        __attribute__((force_align_arg_pointer, noipa));
};

struct __attribute__((may_alias)) PhysicsModel {
    sim::ModelObject model;
    sim::RegisteredInterface membership;
    sim::RegisteredInterface secondaryRegistration;
    attrib::CollectionHandle attributes;
    unsigned char unknownB8[0x18];
    SmackableTrigger* volatile trigger;
    unsigned char unknownD4[6];
    unsigned char volatile registrationFlags;
    unsigned char unknownDB[5];
    void* volatile avoidable;

    static attrib::CollectionHandle* NFS_THISCALL AttributesEntry(IModel*)
        __attribute__((naked, noipa));
    static attrib::CollectionHandle* NFS_THISCALL AttributesFromMembershipEntry(sim::RegisteredInterface*)
        __attribute__((naked, noipa));
    void Destroy();
    static void NFS_THISCALL DestroyEntry(PhysicsModel*)
        __attribute__((force_align_arg_pointer, noipa));
    static PhysicsModel* NFS_THISCALL DeleteEntry(PhysicsModel*, unsigned)
        __attribute__((naked, noipa));

private:
    static PhysicsModel* DeleteIncoming(PhysicsModel*, const volatile unsigned char*)
        __attribute__((force_align_arg_pointer, noipa));
};

struct __attribute__((may_alias)) PlaceableSceneryModel {
    PhysicsModel base;
    sim::RegisteredInterface sceneryRegistration;

    static PlaceableSceneryModel* NFS_THISCALL Construct(
        PlaceableSceneryModel*, unsigned key, void* entry, unsigned attributesWord, void* scenery)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL DestroyEntry(PlaceableSceneryModel*)
        __attribute__((force_align_arg_pointer));
    static PlaceableSceneryModel* NFS_THISCALL DeleteEntry(PlaceableSceneryModel*, unsigned)
        __attribute__((naked, noipa));

private:
    static void DestroyBase(void*);
    static PlaceableSceneryModel* DeleteIncoming(PlaceableSceneryModel*, const volatile unsigned char*)
        __attribute__((force_align_arg_pointer, noipa));
};

static_assert(sizeof(WorldUpdateActivity) == 0x4c);
static_assert(offsetof(WorldUpdateActivity, task) == 0x48);
static_assert(sizeof(PhysicsModel) == 0xe4);
static_assert(offsetof(PhysicsModel, membership) == 0x94);
static_assert(offsetof(PhysicsModel, secondaryRegistration) == 0x9c);
static_assert(offsetof(PhysicsModel, attributes) == 0xa4);
static_assert(offsetof(PhysicsModel, trigger) == 0xd0);
static_assert(offsetof(PhysicsModel, registrationFlags) == 0xda);
static_assert(offsetof(PhysicsModel, avoidable) == 0xe0);
static_assert(sizeof(PlaceableSceneryModel) == 0xec);
static_assert(offsetof(PlaceableSceneryModel, sceneryRegistration) == 0xe4);

}  // namespace nfs::car
