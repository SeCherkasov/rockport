#pragma once

#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"
#include <cstddef>

namespace nfs::car {
struct CarCollisionEffects;
struct CollisionListener { unsigned table; };
struct __attribute__((may_alias)) CollisionInput { unsigned eventOrKey; };
struct __attribute__((may_alias)) EffectCollision {
    unsigned char unk_00[0x0c];
    volatile unsigned reverseSurfaceKey;
    unsigned pointWords[3];
    volatile unsigned kind;
    unsigned char normal[0x1c];
    void* volatile reverseObject;
    unsigned char unk_40[0x0c];
    void* volatile otherObject;
    unsigned char unk_50[0x0c];
    volatile unsigned otherKey;
    unsigned char unk_60[0x0c];
    volatile unsigned reverseKey;
    unsigned char extra[0x0c];
    volatile unsigned surfaceKey;
};
static_assert(offsetof(EffectCollision, pointWords) == 0x10);
static_assert(offsetof(EffectCollision, kind) == 0x1c);
static_assert(offsetof(EffectCollision, normal) == 0x20);
static_assert(offsetof(EffectCollision, reverseObject) == 0x3c);
static_assert(offsetof(EffectCollision, otherObject) == 0x4c);
static_assert(offsetof(EffectCollision, otherKey) == 0x5c);
static_assert(offsetof(EffectCollision, reverseKey) == 0x6c);
static_assert(offsetof(EffectCollision, extra) == 0x70);
static_assert(offsetof(EffectCollision, surfaceKey) == 0x7c);
struct EffectOwnerLink { unsigned char unk_00[8]; void* volatile object; };
struct CollisionEffectTable {
    using Impact = void NFS_THISCALL(CarCollisionEffects*, attrib::CollectionHandle*,
        unsigned, EffectCollision*, void*, void*);
    using Scrape = void NFS_THISCALL(CarCollisionEffects*, attrib::CollectionHandle*,
        EffectCollision*, void*, void*);
    using ObjectImpact = void NFS_THISCALL(CarCollisionEffects*, attrib::CollectionHandle*,
        unsigned, EffectCollision*, void*, void*, void*);
    using ObjectScrape = void NFS_THISCALL(CarCollisionEffects*, attrib::CollectionHandle*,
        EffectCollision*, void*, void*, void*);
    unsigned unk_00[10];
    Impact* worldImpact;
    Scrape* worldScrape;
    ObjectImpact* objectImpact;
    ObjectScrape* objectScrape;
    Impact* rigidImpact;
    Scrape* rigidScrape;
};
static_assert(offsetof(CollisionEffectTable, worldImpact) == 0x28);
static_assert(offsetof(CollisionEffectTable, rigidScrape) == 0x3c);
// Collision-facing prefix only. Other Effects responsibilities keep their views.
struct __attribute__((may_alias)) CarCollisionEffects {
    CollisionEffectTable* volatile table;
    unsigned char unk_04[0x29];
    volatile unsigned char collisionDisabled;
    unsigned char unk_2e[6];
    EffectOwnerLink* volatile ownerLink;
    unsigned char unk_38[0x10];
    CollisionListener listener;

    void HandleIncoming(volatile CollisionInput& incoming);
private:
    struct Contact;
    static void DispatchSurface(void*);
    static void DispatchObject(void*);
    static void ReverseSurface(void*);
    static void ReleaseSurface(void*);
    void DispatchPair(EffectCollision*, bool rigid);
    void DispatchObjects(EffectCollision*, volatile CollisionInput&);
};
static_assert(offsetof(CarCollisionEffects, collisionDisabled) == 0x2d);
static_assert(offsetof(CarCollisionEffects, ownerLink) == 0x34);
static_assert(offsetof(CarCollisionEffects, listener) == 0x48);
void NFS_THISCALL HandleCarEffectCollision(CollisionListener*, EffectCollision*);
}  // namespace nfs::car
