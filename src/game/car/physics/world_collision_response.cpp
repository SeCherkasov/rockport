#include "game/car/physics/object_collision.h"
#include "game/car/physics/world_collision_response.h"

#include "game/car/physics/rigidbody.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/message/events/arena.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"


namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
union Component { Word bits; float value; };
struct CollisionEventFrame { unsigned words[32]; };
static_assert(sizeof(CollisionEventFrame) == 0x80);
using BuildEvent = void NFS_THISCALL(void*, CollisionEventFrame);
using DiscardEvent = void(void*, unsigned);
using Ask = long double NFS_THISCALL(void*, unsigned*, void*, CollisionEventFrame*,
                                    void*, attrib::CollectionHandle*, unsigned*);
struct __attribute__((may_alias)) ResponseTable {
    unsigned char unknown_00[0x44];
    Ask* respond;
};
struct __attribute__((may_alias)) CollisionOwner {
    unsigned char unknown_00[0x48];
    void* eventOwner;
};
static_assert(offsetof(ResponseTable, respond) == 0x44);
static_assert(offsetof(CollisionOwner, eventOwner) == 0x48);
float Zero() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
}
}

struct WorldCollisionResponse::Operation {
    RigidBody* body;
    WorldCollisionContact* contact;
    void* const* messageCell;
    void* const* ownerCell;
    attrib::CollectionHandle surface;
    CollisionEventFrame event;
    void* volatile allocation;
    volatile int stage;
};

void WorldCollisionResponse::ReleaseCredit(void* payload) {
    auto& state = *static_cast<Operation*>(payload);
    const int credit = state.stage;
    state.stage = credit - 1;
    if (credit == 1) {
        CodeAt<DiscardEvent>(0x00627420u)(state.allocation, 0x88u);
    } else {
        state.surface.Release();
    }
}

void WorldCollisionResponse::ReleaseRemaining(void* payload) {
    if (static_cast<Operation*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
}

void WorldCollisionResponse::Respond(void* payload) {
    auto& state = *static_cast<Operation*>(payload);
    auto* const body = static_cast<volatile RigidBody*>(state.body);
    auto* const holder = body->state;
    auto* const record = static_cast<volatile RigidBodyState*>(
        *static_cast<RigidBodyState* volatile*>(holder));
    record->collisionFlags = record->collisionFlags | 4u;
    const auto* const contact = static_cast<const volatile WorldCollisionContact*>(state.contact);
    attrib::CollectionHandle::BindSurfaceOrFallback(
        &state.surface, static_cast<attrib::Collection*>(contact->surface));
    const volatile bool apply = contact->scale > Zero();
    state.stage = 0;
    unsigned cleared[3]{0, 0, 0};
    if (apply) {
        const long double x = contact->point[0];
        const Component gain{contact->scaleWord};
        const long double y = contact->point[1];
        const Component z{contact->pointWords[2]};
        volatile float first = x * gain.value;
        const long double second = y * gain.value;
        const long double third = static_cast<long double>(z.value) * gain.value;
        record->position[0] = static_cast<long double>(first) + record->position[0];
        record->position[1] = second + record->position[1];
        record->position[2] = third + record->position[2];
    }
    ObjectCollisionInfo::Initialize(&state.event);
    unsigned vector[3];
    vector[0] = contact->pointWords[0];
    const auto* const owner = static_cast<const volatile CollisionOwner*>(
        *static_cast<void* const volatile*>(state.ownerCell));
    void* const eventOwner = owner->eventOwner;
    vector[1] = contact->pointWords[1];
    vector[2] = contact->pointWords[2];
    void* const messageValue = *static_cast<void* const volatile*>(state.messageCell);
    const auto* const table =
        *reinterpret_cast<const volatile ResponseTable* const volatile*>(state.body);
    const long double answer = table->respond(state.body, vector, messageValue,
        &state.event, eventOwner, &state.surface, cleared);
    if (answer > Zero()) {
        state.allocation = message::EventArena::Allocate(0x88u);
        state.stage = 1;
        if (state.allocation != nullptr)
            CodeAt<BuildEvent>(0x006211d0u)(state.allocation, state.event);
    }
    state.stage = -1;
    state.surface.Release();
}

unsigned char WorldCollisionResponse::HandleArguments(WorldCollisionContact* contact,
    void* const& message, void* const& owner) {
    Operation state;
    state.body = &body_;
    state.contact = contact;
    state.messageCell = &message;
    state.ownerCell = &owner;
    state.stage = -1;
    platform::RunWithRuntimeCleanup(Respond, ReleaseRemaining, &state);
    return 1;
}

unsigned char WorldCollisionResponse::Handle(WorldCollisionContact* contact,
                                             void* message, void* owner) {
    return HandleArguments(contact, message, owner);
}
}  // namespace nfs::car
