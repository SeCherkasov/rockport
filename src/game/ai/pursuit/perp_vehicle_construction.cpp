#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/sim/registered_interface.h"
#include "game/ai/vehicles/dispatch_tables.h"
#include "game/ai/pursuit/aiperpvehicle.h"
#include "core/hook.h"
#include "game/ai/pursuit/perp_vehicle_state_internal.h"
#include "game/attrib/database/database.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/unreferenced/objects.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { long double RandomScaled(float); }
namespace nfs::ai {
namespace {
using RawWord = unsigned __attribute__((may_alias));
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
void Store(volatile void* cell, unsigned word) { *static_cast<volatile RawWord*>(cell) = word; }
void Credit(volatile int& credit, int next) { credit = next; asm volatile("" : : : "memory"); }
struct OwnerRegistry { unsigned unk_00; void* volatile holder; };
struct NoticeTable { unsigned char unk_00[0x84]; void NFS_THISCALL (*listen)(void*, unsigned, unsigned); };
static_assert(offsetof(NoticeTable, listen) == 0x84);
void* Registry(void* owner, volatile int& credit, int next) {
    void* holder = static_cast<OwnerRegistry*>(owner)->holder;
    asm volatile("" : "+r"(holder) : : "memory");
    Credit(credit, next);
    return holder == nullptr ? nullptr : reinterpret_cast<void*>(reinterpret_cast<unsigned>(holder) + 0x10u);
}
void Register(sim::RegisteredInterface& link, void* registry, unsigned key, unsigned table) {
    link.table = NFS_AT(sharedUnitAndBaseInterface, 4);
    link.registry = registry;
    stl::SortedInsert8(registry, key, &link);
    link.table = table;
}
void AdvancePhase(volatile int& credit) {
    // FST publishes binary32 while FCOMP still consumes the unrounded sum.
    asm volatile("flds %[phase]\n\tfadds %[step]\n\tmovl $3,%[credit]\n\t"
        "fsts %[phase]\n\tfcomps %[one]\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\t"
        "jne 1f\n\tmovl $0,%[phase]\n\t1:"
        : [phase] "+m"(Global<volatile float>(NFS_AT(data_0090D600))), [credit] "=m"(credit)
        : [step] "m"(Global<const float>(NFS_AT(earlySharedFloatHalf))),
          [one] "m"(Global<const float>(NFS_AT(sharedUnitAndBaseInterface)))
        : "eax", "cc", "memory", "st");
}
// Only the accepted provider boundaries are retained: the cause link, initial
// skill setter and placement-delete no-op are not reimplemented by this owner.
using CauseDestructor = void NFS_THISCALL(void*);
using SkillSetter = void NFS_THISCALL(void*, unsigned);
using PlacementDelete = void(void*, const void*);
}  // namespace

struct AIPerpVehicle::Construction {
    AIPerpVehicle* self;
    volatile unsigned* actualOwner;
    volatile int credit;
    int releasing;
};
AIPerpVehicle* PerpVehicleStateEntry::Build(AIPerpVehicle* self, volatile unsigned* owner) {
    return self->Initialize(*owner);
}
AIPerpVehicle* AIPerpVehicle::Initialize(volatile unsigned& owner) {
    Construction operation{this, &owner, -1, -1};
    platform::RunWithRuntimeCleanup(Build, Unwind, &operation);
    return this;
}
void AIPerpVehicle::Build(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    auto& self = *operation.self;
    unsigned phase = Global<const volatile RawWord>(NFS_AT(data_0090D600));
    asm volatile("" : "+r"(phase) : : "memory");
    void* const owner = reinterpret_cast<void*>(*operation.actualOwner);
    AIVehiclePid::Construct(&self.base, owner, 0x3f000000u, phase, 0);
    self.BindPerpInterfaces(operation, owner);
    self.InitializePerpState();
    AdvancePhase(operation.credit);
    self.CreatePerpAttributes(operation);
    self.CreateCatchUpHistory(operation);
    Credit(operation.credit, -1);
}
void AIPerpVehicle::BindPerpInterfaces(Construction& operation, void* owner) {
    void* registry = Registry(owner, operation.credit, 0);
    Register(racerInterface, registry, CodeAddress(0x004037e0u), NFS_AT(rdata_0089098C, 0x104));
    registry = Registry(owner, operation.credit, 1);
    sim::RegisteredInterface::InitializeCause(
        reinterpret_cast<sim::RegisteredInterface*>(&field_760), registry);
    registry = Registry(owner, operation.credit, 2);
    Register(pursuitInterface, registry, CodeAddress(0x00405240u), NFS_AT(vehicleQueryInterfaceTables, 12));
}
void AIPerpVehicle::InitializePerpState() {
    Store(&base.base.field_0, dispatch::PursuitAndRaceVehicles::At<0x15cu>());
    Store(&base.base.field_8, dispatch::PursuitAndRaceVehicles::At<0x154u>());
    Store(base.base.pad_4c, dispatch::PursuitAndRaceVehicles::At<0x7cu>());
    Store(&base.base.field_54, dispatch::PursuitAndRaceVehicles::At<0x74u>());
    racerInterface.table = dispatch::PursuitAndRaceVehicles::At<0x14u>();
    Store(&field_760, dispatch::PursuitAndRaceVehicles::At<0x08u>());
    pursuitInterface.table = dispatch::PursuitAndRaceVehicles::At<>();
    Store(&field_774, 0); Store(pad_778, 0);
    Store(&field_77c, 0); Store(&field_780, 0);
    static_cast<volatile unsigned char&>(field_784) = 0;
    static_cast<volatile unsigned char&>(field_785) = 0;
    static_cast<volatile unsigned char&>(field_786) = 0;
    Store(&hiddenAmount, 0);
    static_cast<volatile unsigned char&>(field_790) = 0;
    Store(pad_791 + 3, 0); racerInfo = nullptr;
    Store(&field_7a8, 0x3f000000u); Store(pad_7ac, 0);
    Store(&unk_7b8, 0); Store(&field_7bc, 0xbf800000u); Store(pad_7c0, 0);
}
void AIPerpVehicle::CreatePerpAttributes(Construction& operation) {
    memory::AttributeAllocation::AdjustAccountedBytes(0x14, 1);
    memory::Allocator* const allocator = memory::AttributeAllocation::Current();
    const memory::AllocatorVtable* const table = allocator->vtable;
    auto* const block = static_cast<attrib::CollectionHandle*>(table->alloc(allocator, 0x14, nullptr));
    *operation.actualOwner = reinterpret_cast<unsigned>(block);
    Credit(operation.credit, 4);
    if (block != nullptr) {
        attrib::Collection* const collection = attrib::Database::FindCollection(0xd6d4330bu, 0xeec2271au);
        block->Initialize(collection, 0, nullptr);
    }
    Credit(operation.credit, 3);
    ownedAttributes = block;
    Store(&field_798, 0); Store(&field_79c, 0);
    CodeAt<SkillSetter>(0x00409060u)(&racerInterface, 0x3f800000u);
    void* const owner = *static_cast<void* volatile*>(&base.base.field_34);
    const unsigned token = static_cast<volatile unsigned&>(collisionNoticeOwner);
    const auto* const callbacks = *static_cast<const NoticeTable* volatile*>(owner);
    callbacks->listen(owner, token, 0);
}
void AIPerpVehicle::CreateCatchUpHistory(Construction& operation) {
    Store(&hiddenDuration, 0x3d4ccccdu);
    auto* const block = static_cast<PidError*>(memory::PoolAlloc(0x84, nullptr));
    *operation.actualOwner = reinterpret_cast<unsigned>(block);
    Credit(operation.credit, 5);
    PidError* history = nullptr;
    if (block != nullptr) {
        const unsigned derivativeCapacity = 5;
        const unsigned scale = 0x3f800000u;
        history = block->Initialize(10, derivativeCapacity, scale);
    }
    Credit(operation.credit, 3);
    catchUpError = history;
    const long double jitter = math::RandomScaled(1.0f);
    phaseJitter = static_cast<float>(jitter);
}
void AIPerpVehicle::ReleaseConstructionStage(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    AIPerpVehicle& self = *operation.self;
    if (operation.releasing == 5) {
        void* const block = reinterpret_cast<void*>(*operation.actualOwner);
        CodeAt<PlacementDelete>(0x00403e40u)(block, reinterpret_cast<const void*>(NFS_AT(rdata_00892E78)));
    } else if (operation.releasing == 4) {
        memory::AttributeAllocation::FreeAccounted(reinterpret_cast<void*>(*operation.actualOwner), 0x14);
    } else if (operation.releasing == 3) {
        self.pursuitInterface.Release();
    } else if (operation.releasing == 2) {
        CodeAt<CauseDestructor>(0x0042e420u)(&self.field_760);
    } else if (operation.releasing == 1) {
        self.racerInterface.Release();
    } else {
        self.base.Destroy();
    }
}
void AIPerpVehicle::Unwind(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    while (operation.credit >= 0) {
        operation.releasing = operation.credit;
        const int next = operation.credit >= 4 ? 3 : operation.credit - 1;
        Credit(operation.credit, next);
        platform::RunWithRuntimeCleanup(ReleaseConstructionStage, Unwind, &operation);
    }
}
}  // namespace nfs::ai

namespace nfs::ai { void NFS_THISCALL Destroy_4331f0(void* self); }
namespace nfs::ai {
AIPerpVehicle* NFS_THISCALL AIPerpVehicle::Delete(AIPerpVehicle* self, unsigned flags) {
    ::nfs::ai::Destroy_4331f0(self);
    if ((flags & 1) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, 0x7c4, nullptr);
    }
    return self;
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00435260, nfs::ai::AIPerpVehicle::Delete);
NFS_DIAGNOSTIC_CODE(0x00435260, nfs::ai::AIPerpVehicle::Delete);
