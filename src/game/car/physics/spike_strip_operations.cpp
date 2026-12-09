#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/car/physics/collision_geometry.h"
#include "game/car/physics/spike_strip.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/algorithms/sortedmap.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"

namespace nfs::sim {
void* NFS_THISCALL Sim_Object_Destruct(void*);
}
namespace nfs::sweep21 {
}
namespace nfs::car {

namespace {
using Word = unsigned __attribute__((may_alias));

struct __attribute__((may_alias)) CollisionBodyTable {
    unsigned char unk_00[0x24];
    const float* NFS_THISCALL (*Velocity)(void*);
    unsigned char unk_28[0x18];
    void NFS_THISCALL (*Transform)(void*, float*);
};
struct __attribute__((may_alias)) CollisionBody {
    const CollisionBodyTable* volatile table;
    void* volatile interfaces;
};
struct __attribute__((may_alias)) TireTable {
    unsigned unk_00;
    unsigned NFS_THISCALL (*State)(void*, unsigned);
    unsigned unk_08;
    void NFS_THISCALL (*Burst)(void*, unsigned);
};
struct __attribute__((may_alias)) Tires {
    const TireTable* volatile table;
};
struct __attribute__((may_alias)) WheelTable {
    unsigned char unk_00[8];
    unsigned NFS_THISCALL (*Count)(void*);
    unsigned char unk_0c[8];
    void NFS_THISCALL (*Position)(void*, float*, unsigned);
    unsigned char unk_18[0xc];
    unsigned char NFS_THISCALL (*Grounded)(void*, unsigned);
    unsigned char unk_28[0x40];
    long double NFS_THISCALL (*Radius)(void*, unsigned);
};
struct __attribute__((may_alias)) Wheels {
    const WheelTable* volatile table;
};
static_assert(offsetof(CollisionBody, interfaces) == 4);
static_assert(offsetof(CollisionBodyTable, Velocity) == 0x24);
static_assert(offsetof(CollisionBodyTable, Transform) == 0x40);
static_assert(offsetof(TireTable, State) == 4);
static_assert(offsetof(TireTable, Burst) == 0xc);
static_assert(offsetof(WheelTable, Count) == 8);
static_assert(offsetof(WheelTable, Position) == 0x14);
static_assert(offsetof(WheelTable, Grounded) == 0x24);
static_assert(offsetof(WheelTable, Radius) == 0x68);

struct WheelProbe {
    float transform[16];
    float position[3];
    float extents[3];
    float motion[3];
    alignas(4) unsigned char geometry[0xb0];

    void CaptureMotion(const volatile unsigned* originalStep, const float* velocity) {
        // Native6A4CFC..6A4D2A reloads the actual step for every component.
        // Each product is rounded to F32 before the next body callback.
        asm volatile("flds (%0)\n\tfmuls (%1)\n\tfstps (%2)\n\t"
                     "flds (%0)\n\tfmuls 4(%1)\n\tfstps 4(%2)\n\t"
                     "flds (%0)\n\tfmuls 8(%1)\n\tfstps 8(%2)"
                     :: "r"(originalStep), "r"(velocity), "r"(motion)
                     : "st", "memory");
    }

    void Build(CollisionBody* body, Wheels* wheels, unsigned index,
               const volatile unsigned* originalStep) {
        const float* const velocity = body->table->Velocity(body);
        CaptureMotion(originalStep, velocity);
        body->table->Transform(body, transform);
        wheels->table->Position(wheels, position, index);
        const long double radius = wheels->table->Radius(wheels, index);
        // Native6A4D46/4E writes the same ST0 twice, without a F32 reload.
        asm volatile("fsts %0\n\tfstps %1"
                     : "=m"(extents[1]), "=m"(extents[2])
                     : "t"(radius) : "st", "memory");
        *reinterpret_cast<volatile Word*>(&extents[0]) = 0x3e19999au;
        DynamicsCollisionGeometry::ConstructEntry(geometry, transform, position, extents, 1, motion);
    }
};
}  // namespace

struct __attribute__((may_alias)) SpikeStrip::CollisionArguments {
    void* volatile geometry;
    void* volatile body;
    volatile unsigned step;
};
static_assert(sizeof(SpikeStrip) == 0x4c);

struct SpikeStrip::WheelContacts {
    CollisionBody* const body;
    Tires* const tires;
    Wheels* const wheels;

    void Probe(unsigned index, volatile CollisionArguments* original) const {
        if (wheels->table->Grounded(wheels, index) == 0) {
            return;
        }
        if (tires->table->State(tires, index) != 0) {
            return;
        }
        WheelProbe probe;
        probe.Build(body, wheels, index, &original->step);
        // Native6A4D78 reloads original S+4 after box construction.
        void* const stripGeometry = original->geometry;
        if (DynamicsCollisionGeometry::FindIntersection(stripGeometry, probe.geometry,
                                     probe.geometry) != 0) {
            tires->table->Burst(tires, index);
        }
    }
};

void SpikeStrip::CollideIncoming(SpikeStrip*, volatile CollisionArguments* original) {
    static_assert(offsetof(CollisionArguments, geometry) == 0);
    static_assert(offsetof(CollisionArguments, body) == 4);
    static_assert(offsetof(CollisionArguments, step) == 8);
    static_assert(sizeof(CollisionArguments) == 12);
    auto* const body = static_cast<CollisionBody*>(original->body);
    auto* const tires = static_cast<Tires*>(
        stl::SortedFindValue8(body->interfaces, CodeAddress(0x0068cc70u)));
    if (tires == nullptr) {
        return;
    }
    // The second interface list is fresh after the first lookup callback.
    auto* const wheels = static_cast<Wheels*>(
        stl::SortedFindValue8(body->interfaces, CodeAddress(0x00404040u)));
    if (wheels == nullptr) {
        return;
    }
    const unsigned count = wheels->table->Count(wheels);
    const WheelContacts contacts{body, tires, wheels};
    for (unsigned index = 0; index < count; ++index) {
        contacts.Probe(index, original);
    }
}

// Native6A4C80 reads initial body once, but geometry and step remain physical
// caller cells across callbacks. This short front only borrows that packet.
__attribute__((naked, noipa)) void NFS_THISCALL SpikeStrip::CollideEntry(
    void*, void*, void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 :: "i"(&SpikeStrip::CollideIncoming) : "memory");
}

void NFS_THISCALL SpikeStrip::ResetEntry(void*) {}

void* NFS_THISCALL SpikeStrip::DestroyEntry(void* self) {
    auto* const strip = static_cast<SpikeStrip*>(self);
    strip->primaryTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorPrimaryTableOffset);
    strip->secondaryTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorSecondaryTableOffset);
    return sim::Sim_Object_Destruct(self);
}

void* SpikeStrip::DeleteIncoming(SpikeStrip* strip,
                               const volatile unsigned char* originalFlags) {
    DestroyEntry(strip);
    // Native6B0AB8 tests the original flag byte only after destruction.
    const unsigned char flags = *originalFlags;
    if ((flags & 1u) != 0 && strip != nullptr) {
        memory::FastMemFree(memory::kFastMem, strip, sizeof(*strip), nullptr);
    }
    return strip;
}

__attribute__((naked, noipa)) void* NFS_THISCALL SpikeStrip::DeleteEntry(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SpikeStrip::DeleteIncoming) : "memory");
}

__attribute__((naked, noipa)) void* NFS_THISCALL SpikeStrip::DeleteFromSecondary(
    void*, unsigned) {
    asm volatile("subl $8,%%ecx\n\tjmp %P0"
                 :: "i"(&SpikeStrip::DeleteEntry) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006a4c20, nfs::car::SpikeStrip::ResetEntry);
NFS_DIAGNOSTIC_CODE(0x006a4c20, nfs::car::SpikeStrip::ResetEntry);
NFS_BIND_CODE(0x006a4c30, nfs::car::SpikeStrip::DeleteFromSecondary);
NFS_DIAGNOSTIC_CODE(0x006a4c30, nfs::car::SpikeStrip::DeleteFromSecondary);
NFS_BIND_CODE(0x006a4c80, nfs::car::SpikeStrip::CollideEntry);
NFS_DIAGNOSTIC_CODE(0x006a4c80, nfs::car::SpikeStrip::CollideEntry);
NFS_BIND_CODE(0x006b0ab0, nfs::car::SpikeStrip::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b0ab0, nfs::car::SpikeStrip::DeleteEntry);
NFS_BIND_CODE(0x006b0ae0, nfs::car::SpikeStrip::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006b0ae0, nfs::car::SpikeStrip::DestroyEntry);
