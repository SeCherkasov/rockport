#include "game/sim/registered_interface.h"
#include "game/math/vectors/vector_constants.h"
#include "game/sim/physics/collision_map.h"
#include "game/car/physics/collision_geometry.h"
#include "game/attrib/legacy/behavior.h"
#include "game/car/physics/spike_strip.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {

namespace {
using Word = unsigned __attribute__((may_alias));

struct __attribute__((may_alias)) BindingOwner {
    unsigned unk_00;
    void* volatile bindings;
};
struct __attribute__((may_alias)) CollisionControllerTable {
    unsigned unk_00;
    void NFS_THISCALL (*SetFlags)(void*, unsigned, unsigned);
    unsigned char unk_08[0xc];
    void* NFS_THISCALL (*CollisionMap)(void*);
};
struct __attribute__((may_alias)) CollisionController {
    const CollisionControllerTable* volatile table;
};
struct __attribute__((may_alias)) BehaviorOwnerTable {
    unsigned char unk_00[8];
    void NFS_THISCALL (*Refresh)(void*);
    unsigned char unk_0c[0x58];
    void NFS_THISCALL (*Transform)(void*, float*);
    unsigned char unk_68[0x18];
    void* NFS_THISCALL (*Body)(void*);
};
struct __attribute__((may_alias)) BehaviorOwner {
    const BehaviorOwnerTable* volatile table;
};
struct __attribute__((may_alias)) CollisionBodyTable {
    unsigned char unk_00[0x3c];
    void NFS_THISCALL (*Transform)(void*, float*);
    void* NFS_THISCALL (*Bounds)(void*);
};
struct __attribute__((may_alias)) CollisionBody {
    const CollisionBodyTable* volatile table;
};
struct __attribute__((may_alias)) PlacementRecordTable {
    unsigned unk_00;
    void NFS_THISCALL (*Apply)(void*, float*, int);
};
struct __attribute__((may_alias)) PlacementRecord {
    const PlacementRecordTable* volatile table;
};
static_assert(offsetof(BindingOwner, bindings) == 4);
static_assert(offsetof(CollisionControllerTable, SetFlags) == 4);
static_assert(offsetof(CollisionControllerTable, CollisionMap) == 0x14);
static_assert(offsetof(BehaviorOwnerTable, Refresh) == 8);
static_assert(offsetof(BehaviorOwnerTable, Transform) == 0x64);
static_assert(offsetof(BehaviorOwnerTable, Body) == 0x80);
static_assert(offsetof(CollisionBodyTable, Transform) == 0x3c);
static_assert(offsetof(CollisionBodyTable, Bounds) == 0x40);
static_assert(offsetof(PlacementRecordTable, Apply) == 4);

volatile Word& RawWord(void* address) {
    return *reinterpret_cast<volatile Word*>(address);
}
Word ReadWord(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}

struct StripProbe {
    float transform[16];
    float centre[3];
    float halfExtents[3];
    alignas(4) unsigned char geometry[0xb0];

    void Build(void* body, void* bounds) {
        auto* const source = static_cast<CollisionBody*>(body);
        source->table->Transform(body, transform);
        // Native6A4E34..76 copies position and replaces the final matrix row
        // as raw DWORDs, including the original interleaved read/store order.
        const Word x = RawWord(&transform[12]);
        const Word y = RawWord(&transform[13]);
        const Word z = RawWord(&transform[14]);
        RawWord(&centre[0]) = x;
        const Word rowX = ::nfs::math::vectorConstants.ReadIdentityQuaternionWord(0);
        RawWord(&centre[1]) = y;
        const Word rowY = ::nfs::math::vectorConstants.ReadIdentityQuaternionWord(1);
        RawWord(&transform[12]) = rowX;
        const Word rowW = ::nfs::math::vectorConstants.ReadIdentityQuaternionWord(3);
        RawWord(&transform[13]) = rowY;
        RawWord(&centre[2]) = z;
        const Word rowZ = ::nfs::math::vectorConstants.ReadIdentityQuaternionWord(2);
        RawWord(&transform[15]) = rowW;
        RawWord(&transform[14]) = rowZ;
        using HalfExtents = void NFS_THISCALL(void*, float*);
        CodeAt<HalfExtents>(0x00668520u)(bounds, halfExtents);
        DynamicsCollisionGeometry::ConstructEntry(geometry, transform, centre, halfExtents, 1,
                        ::nfs::math::vectorConstants.zeroVector);
    }
};

}  // namespace

struct SpikeStrip::Construction {
    SpikeStrip* const strip;
    void* const parameters;
    volatile bool baseCredit = false;

    static void Initialize(void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        attrib::Behavior::ConstructEntry(state.strip, state.parameters, 0);
        void* owner = state.strip->behaviorOwner;
        // Native6A4BC9 holds the owner before planting the two final tables.
        asm volatile("" : "+r"(owner) :: "memory");
        state.strip->primaryTable = NFS_AT(rdata_008ABA10, 0x84);
        state.strip->secondaryTable = NFS_AT(rdata_008ABA10, 0x7c);
        void* bindings = static_cast<BindingOwner*>(owner)->bindings;
        // Native6A4BD9 reads bindings before arming its one completed-base credit.
        asm volatile("" : "+r"(bindings) :: "memory");
        state.baseCredit = true;
        state.strip->BindCollisionController(bindings);
        state.baseCredit = false;
    }
    static void ReleaseBase(void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        if (state.baseCredit) {
            state.baseCredit = false;
            // Native87CA50 releases Behavior through its accepted entry410500.
            ::nfs::attrib::Behavior::ReleaseBaseEntry(state.strip);
        }
    }
};

void SpikeStrip::BindCollisionController(void* bindings) {
    void* const found = stl::SortedFindValue8(bindings, CodeAddress(0x00668400u));
    collisionController = found;
    if (found != nullptr) {
        static_cast<CollisionController*>(found)->table->SetFlags(found, 0x20b, 0x8001);
    }
}

void* NFS_THISCALL SpikeStrip::ConstructEntry(void* self, void* parameters) {
    auto* const strip = static_cast<SpikeStrip*>(self);
    Construction construction{strip, parameters};
    platform::RunWithRuntimeCleanup(&Construction::Initialize,
                                   &Construction::ReleaseBase, &construction);
    return self;
}

void NFS_THISCALL SpikeStrip::BehaviorChangedEntry(void* self, const void* message) {
    Word identifier = *static_cast<const volatile Word*>(message);
    asm volatile("" : "+r"(identifier) :: "memory");
    if (identifier == ReadWord(NFS_AT(bss_0092C5E0))) {
        auto* const strip = static_cast<SpikeStrip*>(self);
        void* const owner = strip->behaviorOwner;
        strip->BindCollisionController(static_cast<BindingOwner*>(owner)->bindings);
    }
}

void SpikeStrip::RefreshPlacement(void* body) {
    void* record;
    if (static_cast<::nfs::sim::RegisteredInterface*>(body)->FindAndPublishKey(
        ::nfs::CodeAddress(0x00667d30u), &record) == 0) {
        return;
    }
    float transform[16];
    void* owner = behaviorOwner;
    static_cast<BehaviorOwner*>(owner)->table->Transform(owner, transform);
    static_cast<PlacementRecord*>(record)->table->Apply(record, transform, 1);
    owner = behaviorOwner;
    static_cast<BehaviorOwner*>(owner)->table->Refresh(owner);
}

void SpikeStrip::ProbeContacts(void* body, void* bounds, void* map,
                              const volatile unsigned* originalStep) {
    StripProbe probe;
    probe.Build(body, bounds);
    // Native6A4EA1 captures original S+4 only after the geometry callback.
    // That held word is then forwarded unchanged to every selected contact.
    const unsigned step = *originalStep;
    for (unsigned order = 0; order < 0xa0; ++order) {
        if (static_cast<const sim::CollisionMap*>(map)->Contains(order) == 0) {
            continue;
        }
        void* const other = sim::CollisionMap::BodyAt(order);
        if (other != nullptr) {
            CollideEntry(this, probe.geometry, other, step);
        }
    }
}

void SpikeStrip::SimulateIncoming(SpikeStrip* strip,
                                const volatile unsigned* originalStep) {
    if (strip->collisionController == nullptr) {
        return;
    }
    void* const owner = strip->behaviorOwner;
    void* const body = static_cast<BehaviorOwner*>(owner)->table->Body(owner);
    if (body == nullptr) {
        return;
    }
    void* const bounds = static_cast<CollisionBody*>(body)->table->Bounds(body);
    if (bounds == nullptr) {
        return;
    }
    void* const holder = strip->collisionController;
    if (holder == nullptr) {
        return;
    }
    void* const map = static_cast<CollisionController*>(holder)->table->CollisionMap(holder);
    if (map != nullptr && static_cast<const sim::CollisionMap*>(map)->HasContacts()) {
        strip->ProbeContacts(body, bounds, map, originalStep);
    } else {
        strip->RefreshPlacement(body);
    }
}

// Borrow the original step word; ordinary value formals could be copied before
// callbacks that precede the native late read. The public thiscall pops one word.
__attribute__((naked, noipa)) void NFS_THISCALL SpikeStrip::SimulateEntry(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SpikeStrip::SimulateIncoming) : "memory");
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006a4ba0, nfs::car::SpikeStrip::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006a4ba0, nfs::car::SpikeStrip::ConstructEntry);
NFS_BIND_CODE(0x006a4c40, nfs::car::SpikeStrip::BehaviorChangedEntry);
NFS_DIAGNOSTIC_CODE(0x006a4c40, nfs::car::SpikeStrip::BehaviorChangedEntry);
NFS_BIND_CODE(0x006a4dc0, nfs::car::SpikeStrip::SimulateEntry);
NFS_DIAGNOSTIC_CODE(0x006a4dc0, nfs::car::SpikeStrip::SimulateEntry);
