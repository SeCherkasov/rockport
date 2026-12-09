#include "game/car/physics/physics_object_contacts.h"
#include "game/math/transforms/identity_transform.h"
#include "game/math/vectors/vector_constants.h"
#include "game/sim/registered_interface.h"
#include "game/car/physics/collision_geometry.h"
#include "game/sim/physics/collision_map.h"
#include "game/sim/interface_registry.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include <bit>
#include <cstddef>

namespace nfs::car {
namespace {
template <class T> T& At(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(object) + offset);
}
template <class Fn> Fn* Slot(void* object, unsigned offset) {
    return reinterpret_cast<Fn*>((*static_cast<void***>(object))[offset / 4]);
}
using Radius = long double NFS_THISCALL(void*);
using Position = const float* NFS_THISCALL(void*);
using Fill = void NFS_THISCALL(void*, float*);
using Body = void* NFS_THISCALL(void*);
using Map = const sim::CollisionMap* NFS_THISCALL(void*);
using Owner = unsigned NFS_THISCALL(void*);
using Hit = void NFS_THISCALL(void*, void*, void*, unsigned, void*);
using Fire = void NFS_THISCALL(void*);
using Set = void NFS_THISCALL(void*, unsigned);
struct __attribute__((may_alias)) FloatWord { volatile unsigned bits; };
unsigned Bits(const volatile float& value) {
    return reinterpret_cast<const volatile FloatWord*>(&value)->bits;
}

template <sim::RegisteredInterface::Kind Kind>
void* FindInterface(void* body) {
    return At<sim::InterfaceRegistry*>(body, 4)->Find(sim::RegisteredInterface::Key<Kind>());
}
}

struct __attribute__((may_alias)) PhysicsObjectContacts::ContactArguments {
    void* other;
    unsigned tag;
    unsigned margin;
    float* geometry;
};

void PhysicsObjectContacts::Collide(volatile ContactArguments& incoming) {
    void* const other = incoming.other;
    void* const found = FindInterface<sim::RegisteredInterface::Kind::PhysicsObject>(other);
    if (found == nullptr) return;
    const long double radius = Slot<Radius>(other, 0x14)(other);
    volatile float reach = radius + std::bit_cast<float>(incoming.margin);
    const float* const position = Slot<Position>(other, 0x20)(other);
    float* const geometry = incoming.geometry;
    const long double dz = static_cast<long double>(position[2]) - geometry[2];
    const long double dy = static_cast<long double>(position[1]) - geometry[1];
    const long double dx = static_cast<long double>(position[0]) - geometry[0];
    const long double distance = dx * dx + dy * dy + dz * dz;
    const float roundedReach = reach;
    if (!(static_cast<long double>(roundedReach) * reach > distance)) return;
    float extents[3];
    Slot<Fill>(other, 0x4c)(other, extents);
    float matrix[16];
    Slot<Fill>(other, 0x40)(other, matrix);
    alignas(4) unsigned char box[0xb0];
    DynamicsCollisionGeometry::ConstructEntry(
        box, matrix, Slot<Position>(other, 0x20)(other), extents, 1,
        ::nfs::math::vectorConstants.zeroVector);
    if (DynamicsCollisionGeometry::FindIntersection(box, geometry, box) == 0) return;
    void* const source = object_ == nullptr ? nullptr
        : static_cast<unsigned char*>(object_) + 0xac;
    const unsigned tag = incoming.tag;
    Slot<Hit>(found, 4)(found, box + 0x80, box + 0x70, tag, source);
}

void PhysicsObjectContacts::Sweep(const volatile unsigned& tag) {
    void* const owner = At<void*>(object_, 0xc0);
    if (owner == nullptr) return;
    const sim::CollisionMap* const map = Slot<Map>(owner, 0x14)(owner);
    if (map == nullptr || !map->HasContacts()) return;
    void* const member = static_cast<unsigned char*>(object_) + 0x2c;
    void* const body = Slot<Body>(member, 0x54)(member);
    volatile float radius[4];
    const long double wide = Slot<Radius>(body, 0x14)(body);
    // Four native stores from one still-wide ST0, in the native order.
    radius[1] = wide;
    radius[2] = wide;
    radius[0] = wide;
    radius[3] = wide;
    alignas(4) unsigned char box[0xb0];
    DynamicsCollisionGeometry::ConstructEntry(
        box, ::nfs::math::IdentityTransform(),
        Slot<Position>(body, 0x20)(body), const_cast<const float*>(&radius[1]), 2,
        ::nfs::math::vectorConstants.zeroVector);
    for (unsigned order = 0; order < 0xa0u; ++order) {
        if (map->Contains(order) == 0) continue;
        void* const other = sim::CollisionMap::BodyAt(order);
        if (other == nullptr) continue;
        if (At<volatile unsigned char>(object_, 0xc4) == 0) {
            void* const found = FindInterface<sim::RegisteredInterface::Kind::Renderable>(other);
            if (found != nullptr && Slot<Owner>(found, 0xc)(found) ==
                    At<volatile unsigned>(object_, 0xbc)) continue;
        }
        const unsigned margin = Bits(radius[0]);
        const unsigned incomingTag = tag;
        ContactArguments contact{other, incomingTag, margin, reinterpret_cast<float*>(box)};
        Collide(contact);
    }
}

void PhysicsObjectContacts::Advance(volatile unsigned& amount) {
    void* const member = static_cast<unsigned char*>(object_) + 0x2c;
    void* const gauge = Slot<Body>(member, 0x54)(member);
    // Sweep receives a copy made after the first callback. The original amount
    // remains borrowed until after both the sweep and the gauge reading.
    const unsigned tag = amount;
    Sweep(tag);
    const long double reading = Slot<Radius>(gauge, 0x14)(gauge);
    const long double wide = reading +
        static_cast<long double>(std::bit_cast<float>(amount)) *
        At<volatile float>(object_, 0xb4);
    volatile float rounded = wide;
    amount = Bits(rounded);
    if (wide > At<volatile float>(object_, 0xb8)) {
        Slot<Fire>(member, 8)(member);
        return;
    }
    Slot<Set>(gauge, 0x68)(gauge, amount);
}

__attribute__((noipa, force_align_arg_pointer))
void PhysicsObjectContacts::CollideIncoming(void* object, volatile ContactArguments* incoming) {
    static_assert(sizeof(ContactArguments) == 16);
    static_assert(offsetof(ContactArguments, margin) == 8);
    static_assert(offsetof(ContactArguments, geometry) == 12);
    PhysicsObjectContacts(object).Collide(*incoming);
}
__attribute__((noipa, force_align_arg_pointer))
void PhysicsObjectContacts::SweepIncoming(void* object, const volatile unsigned* tag) {
    PhysicsObjectContacts(object).Sweep(*tag);
}
__attribute__((noipa, force_align_arg_pointer))
void PhysicsObjectContacts::AdvanceIncoming(void* object, volatile unsigned* amount) {
    PhysicsObjectContacts(object).Advance(*amount);
}

// Only these native fronts borrow original argument cells. Named operands
// ensure adding a reply operand cannot silently change the called target.
#define CONTACT_ENTRY(Name, Target, Cleanup) \
__attribute__((naked, noipa)) void NFS_THISCALL PhysicsObjectContacts::Name { \
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t" \
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t" \
                 ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t" \
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $" Cleanup \
                 :: [body] "i"(&PhysicsObjectContacts::Target) : "memory"); \
}
CONTACT_ENTRY(CollideEntry(void*, void*, unsigned, float, float*), CollideIncoming, "16")
CONTACT_ENTRY(SweepEntry(void*, unsigned), SweepIncoming, "4")
CONTACT_ENTRY(AdvanceEntry(void*, unsigned), AdvanceIncoming, "4")
#undef CONTACT_ENTRY
}  // namespace nfs::car

NFS_BIND_CODE(0x0066fe00, nfs::car::PhysicsObjectContacts::CollideEntry);
NFS_DIAGNOSTIC_CODE(0x0066fe00, nfs::car::PhysicsObjectContacts::CollideEntry);
NFS_BIND_CODE(0x0066ff10, nfs::car::PhysicsObjectContacts::SweepEntry);
NFS_DIAGNOSTIC_CODE(0x0066ff10, nfs::car::PhysicsObjectContacts::SweepEntry);
NFS_BIND_CODE(0x00670030, nfs::car::PhysicsObjectContacts::AdvanceEntry);
NFS_DIAGNOSTIC_CODE(0x00670030, nfs::car::PhysicsObjectContacts::AdvanceEntry);
