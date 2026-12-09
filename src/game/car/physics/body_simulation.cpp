#include "game/car/physics/articulation_binding.h"
#include "game/car/physics/body_registry.h"
#include "game/car/physics/simple_body_contact_table.h"
#include "game/car/physics/rigidbody.h"
#include "game/car/physics/simplerigidbody.h"
#include "game/car/physics/simple_body_frame.h"
#include "game/car/physics/object_collision.h"
#include "game/physics/broadphase/sweep.h"

#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {

constinit SimpleBodyContactRow SimpleBodyContactTable::rows_[capacity]{};

void SimpleBodyContactTable::Seed() {
    auto* const seed = Row(0)->words;
    // The native forward copy repeats the first two words into the remaining rows.
    CopyWords(seed + seedWords, seed, tailWords);
}

void SimpleBodyContactTable::Clear() {
    auto* const seed = Row(0)->words;
    seed[0] = 0u;
    seed[1] = 0u;
    FillWords(Opaque(seed + seedWords), 0u, tailWords);
}

namespace {
struct RigidBodyCallbacks {
    void* unknown[11];
    using Step = void NFS_THISCALL(RigidBody*, unsigned);
    Step* beginFrame;
    Step* endFrame;
};
struct SimpleCollisionCallbacks {
    void* unknown[2];
    using Ask = unsigned char NFS_THISCALL(void*);
    Ask* active;
    Ask* collideWithWorld;
};
static_assert(offsetof(RigidBodyCallbacks, beginFrame) == 0x2c);
static_assert(offsetof(RigidBodyCallbacks, endFrame) == 0x30);
static_assert(offsetof(SimpleCollisionCallbacks, active) == 8);
static_assert(offsetof(SimpleCollisionCallbacks, collideWithWorld) == 12);

template<class Body, unsigned LinkOffset> Body* BodyFromLink(void* link) {
    const unsigned address = reinterpret_cast<unsigned>(link);
    return reinterpret_cast<Body*>(address != 0u ? address - LinkOffset : 0u);
}
RigidBody* FirstRigidBody() {
    return BodyFromLink<RigidBody, 0x70>(
        static_cast<const volatile containers::RingLinks&>(PhysicsBodyRings::Rigid()).next);
}
RigidBody* NextRigidBody(RigidBody* body) {
    return BodyFromLink<RigidBody, 0x70>(
        static_cast<const volatile RigidBody*>(Opaque(body))->next);
}
SimpleRigidBody* NextSimpleBody(SimpleRigidBody* body) {
    return BodyFromLink<SimpleRigidBody, 0x58>(Opaque(body)->next);
}
const RigidBodyCallbacks* Callbacks(RigidBody* body) {
    return reinterpret_cast<const RigidBodyCallbacks*>(
        static_cast<const volatile RigidBody*>(Opaque(body))->table);
}
const SimpleCollisionCallbacks* Callbacks(SimpleRigidBody* body) {
    return reinterpret_cast<const SimpleCollisionCallbacks*>(
        Opaque(body)->secondInterfaceTable);
}
void* CollisionInterface(SimpleRigidBody* body) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(body) + 0x50u);
}
unsigned ReadStep(const unsigned& stepBits) {
    return static_cast<const volatile unsigned&>(stepBits);
}
}  // namespace

void RigidBody::SimulateAllEncoded(unsigned stepBits) {
    SimulateAllArgument(stepBits);
}

void RigidBody::SimulateAllArgument(const unsigned& stepArgument) {
    int first = 0;
    int second = 0;
    RigidBody* body = FirstRigidBody();
    // 6b93e6 captures the step once, after reading the first link.
    const unsigned stepBits = ReadStep(stepArgument);
    auto* const end = reinterpret_cast<RigidBody*>(reinterpret_cast<unsigned>(&PhysicsBodyRings::Rigid()) - 0x70u);
    for (; body != end; body = NextRigidBody(body)) {
        Callbacks(body)->beginFrame(body, stepBits);
        body->UpdateBroadphase(&first, &second);
    }
    physics::SweepSpace::Vehicles().Sort();
    physics::SweepSpace::Vehicles().ForEachOverlap(
        first < second, &ObjectCollisionPass::Visit,
        reinterpret_cast<void*>(stepBits));
    // The collision pass can change the list. The second pass starts afresh.
    for (body = FirstRigidBody(); body != end; body = NextRigidBody(body)) {
        Callbacks(body)->endFrame(body, stepBits);
    }
    ArticulationRegistry::Visit();
}

void SimpleRigidBody::SimulateAllEncoded(unsigned stepBits) {
    SimulateAllArgument(stepBits);
}

void SimpleRigidBody::SimulateAllArgument(const unsigned& stepBits) {
    auto* const first = BodyFromLink<SimpleRigidBody, 0x58>(
        static_cast<const volatile containers::RingLinks&>(PhysicsBodyRings::Simple()).next);
    auto* const end = reinterpret_cast<SimpleRigidBody*>(reinterpret_cast<unsigned>(&PhysicsBodyRings::Simple()) - 0x58u);
    for (auto* body = first; body != end; body = NextSimpleBody(body)) {
        SimpleRigidBodyFrameCycle(*body).Integrate(
            __builtin_bit_cast(float, ReadStep(stepBits)));
    }
    SimpleBodyContactTable::Clear();

    // Unlike RigidBody, native 6a7540 holds this first body across both phases.
    for (auto* body = first; body != end; body = NextSimpleBody(body)) {
        void* const collision = CollisionInterface(body);
        if (Callbacks(body)->collideWithWorld(collision) != 0u) {
            SimpleRigidBody::MarkSweptContactsEntry(body, ReadStep(stepBits));
        }
        if (Callbacks(body)->active(collision) == 0u) continue;
        for (auto* other = NextSimpleBody(body); other != end;
             other = NextSimpleBody(other)) {
            if (Callbacks(other)->active(CollisionInterface(other)) != 0u) {
                SimpleRigidBody::MarkPairContactsEntry(body, other);
            }
        }
    }
}

struct BodySimulationEntries {
    static void Rigid(const unsigned& stepBits) {
        RigidBody::SimulateAllArgument(stepBits);
    }
    static void Simple(const unsigned& stepBits) {
        SimpleRigidBody::SimulateAllArgument(stepBits);
    }
};

// Retain the physical argument cell. The simple-body pass reloads this word
// before each integration/world collision; the rigid pass captures it once.
__attribute__((naked)) void Step_6b93c0(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&BodySimulationEntries::Rigid));
}
__attribute__((naked)) void UpdateSimpleBodies_6a7540(unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&BodySimulationEntries::Simple));
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006b93c0, nfs::car::Step_6b93c0);
NFS_DIAGNOSTIC_CODE(0x006b93c0, nfs::car::Step_6b93c0);
NFS_BIND_CODE(0x006a7540, nfs::car::UpdateSimpleBodies_6a7540);
NFS_DIAGNOSTIC_CODE(0x006a7540, nfs::car::UpdateSimpleBodies_6a7540);

NFS_BIND_CODE(0x00887f20, nfs::car::SimpleBodyContactTable::Seed);
NFS_DIAGNOSTIC_CODE(0x00887f20, nfs::car::SimpleBodyContactTable::Seed);
