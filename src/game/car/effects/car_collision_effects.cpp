#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "game/car/effects/car_collision_effects.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"

namespace nfs::car {
namespace {
using AliasWord = unsigned __attribute__((may_alias));
using AliasFloat = float __attribute__((may_alias));
// Native FMUL/FST32, not a sign-bit toggle: preserve NaN and rounding behavior.
void ReversePoint(unsigned (&point)[3]) {
    const auto& multiplier = *reinterpret_cast<const volatile float*>(NFS_AT(sharedVehicleAndMathNegativeOne));
    for (unsigned i = 0; i != 3; ++i) {
        auto& value = *reinterpret_cast<volatile AliasFloat*>(&point[i]);
        value = static_cast<long double>(value) * multiplier;
    }
}
__attribute__((noipa)) void DispatchIncoming(CarCollisionEffects* owner,
                                             volatile CollisionInput* incoming) {
    owner->HandleIncoming(*incoming);
}
}
struct CarCollisionEffects::Contact {
    CarCollisionEffects* owner;
    EffectCollision* event;
    volatile CollisionInput* incoming;
    Contact* parent;
    attrib::CollectionHandle surface;
    unsigned point[3];
    bool rigid;
    bool scrape;
    volatile bool owned = false;
};
void CarCollisionEffects::ReleaseSurface(void* payload) {
    auto& contact = *static_cast<Contact*>(payload);
    if (!contact.owned) return;
    contact.owned = false; // Native credit is removed before the destructor.
    contact.surface.Release();
}
void CarCollisionEffects::DispatchSurface(void* payload) {
    auto& contact = *static_cast<Contact*>(payload);
    auto* owner = contact.owner;
    auto* event = contact.event;
    asm volatile("" : "+r"(owner), "+r"(event) : : "memory");
    attrib::CollectionHandle::BindSurfaceOrFallback(&contact.surface, reinterpret_cast<attrib::Collection*>(event->surfaceKey));
    if (!contact.scrape) {
        const unsigned key = event->otherKey;
        auto* table = owner->table;
        auto* callback = contact.rigid ? table->rigidImpact : table->worldImpact;
        contact.owned = true;
        callback(owner, &contact.surface, key, event, event->normal, event->pointWords);
    } else {
        auto* table = owner->table;
        auto* callback = contact.rigid ? table->rigidScrape : table->worldScrape;
        contact.owned = true;
        callback(owner, &contact.surface, event, event->extra, event->pointWords);
    }
}
void CarCollisionEffects::DispatchPair(EffectCollision* event, bool rigid) {
    auto* owner = this;
    asm volatile("" : "+r"(owner), "+r"(event) : : "memory");
    Contact contact;
    contact.owner = owner;
    contact.event = event;
    contact.rigid = rigid;
    contact.scrape = false;
    platform::RunWithRuntimeCleanup(DispatchSurface, ReleaseSurface, &contact);
    Contact second;
    auto* scrape = rigid ? &second : &contact;
    scrape->owner = owner;
    scrape->event = event;
    scrape->rigid = rigid;
    scrape->scrape = true;
    // Rigid contacts use a separate second handle; world contacts reuse one.
    platform::RunWithRuntimeCleanup(DispatchSurface, ReleaseSurface, scrape);
}
void CarCollisionEffects::ReverseSurface(void* payload) {
    auto& contact = *static_cast<Contact*>(payload);
    auto* outer = contact.parent;
    auto* event = contact.event;
    asm volatile("" : "+r"(outer), "+r"(event) : : "memory");
    attrib::CollectionHandle::BindSurfaceOrFallback(&contact.surface, reinterpret_cast<attrib::Collection*>(event->reverseSurfaceKey));
    auto* collection = contact.surface.collection;
    contact.owned = true;
    outer->surface.SetCollection(collection);
}
void CarCollisionEffects::DispatchObject(void* payload) {
    auto& contact = *static_cast<Contact*>(payload);
    auto* owner = contact.owner;
    auto* event = contact.event;
    auto* incoming = contact.incoming;
    asm volatile("" : "+r"(owner), "+r"(event), "+r"(incoming) : : "memory");
    // Snapshot the three raw words before constructing a surface/callback.
    const auto* source = reinterpret_cast<const volatile AliasWord*>(event->pointWords);
    contact.point[0] = source[0];
    contact.point[1] = source[1];
    contact.point[2] = source[2];
    attrib::CollectionHandle::BindSurfaceOrFallback(&contact.surface, reinterpret_cast<attrib::Collection*>(event->surfaceKey));
    auto* ownerLink = owner->ownerLink;
    void* other = event->otherObject;
    const bool reverse = other == ownerLink->object;
    unsigned key = event->otherKey;
    // 69BBE8 changes the original event formal after ESI retained the event.
    incoming->eventOrKey = key;
    contact.owned = true;
    if (reverse) {
        ReversePoint(contact.point);
        Contact reversed;
        reversed.event = event;
        reversed.parent = &contact;
        platform::RunWithRuntimeCleanup(ReverseSurface, ReleaseSurface, &reversed);
        key = event->reverseKey;
        other = event->reverseObject;
        incoming->eventOrKey = key;
    }
    asm volatile("" : "+r"(other) : : "memory");
    auto* table = owner->table;
    key = incoming->eventOrKey;
    table->objectImpact(owner, &contact.surface, key, event,
                        event->normal, contact.point, other);
    table = owner->table;
    table->objectScrape(owner, &contact.surface, event,
                        event->extra, contact.point, other);
}
void CarCollisionEffects::DispatchObjects(EffectCollision* event,
                                         volatile CollisionInput& incoming) {
    Contact contact;
    contact.owner = this;
    contact.event = event;
    contact.incoming = &incoming;
    platform::RunWithRuntimeCleanup(DispatchObject, ReleaseSurface, &contact);
}
void CarCollisionEffects::HandleIncoming(volatile CollisionInput& incoming) {
    auto* owner = this;
    asm volatile("" : "+r"(owner) : : "memory");
    if (owner->collisionDisabled) return;
    auto* event = reinterpret_cast<EffectCollision*>(incoming.eventOrKey);
    asm volatile("" : "+r"(event) : : "memory");
    // These are successive fresh tests: preceding handlers may change kind.
    if ((event->kind & 7u) == 2u) owner->DispatchPair(event, false);
    if ((event->kind & 7u) == 1u) owner->DispatchObjects(event, incoming);
    if ((event->kind & 7u) == 3u) owner->DispatchPair(event, true);
}
__attribute__((naked, noipa)) void NFS_THISCALL HandleCarEffectCollision(
    CollisionListener*, EffectCollision*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tsubl $0x48,%%ecx\n\t"
        "pushl %%eax\n\tpushl %%ecx\n\tcall %P[dispatch]\n\taddl $8,%%esp\n\t"
        "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $4\n\t"
        : : [dispatch] "i"(&DispatchIncoming) : "eax", "ecx", "edx", "cc", "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x0069baf0, nfs::car::HandleCarEffectCollision);
NFS_DIAGNOSTIC_CODE(0x0069baf0, nfs::car::HandleCarEffectCollision);
