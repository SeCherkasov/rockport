#include "game/attrib/keys/reference_key.h"
#include "game/math/transforms/identity_transform.h"
#include "game/car/suspension/suspensionspline.h"
#include "platform/debug_break.h"
#include "game/car/suspension/suspension_base.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"

namespace nfs::attrib {
struct Lookup_696480;
struct Lookup_696530;
struct Attrib_Gen_transmission_transmission;
template<class T> CollectionHandle* NFS_THISCALL HandleBindByKeyOrDefault(
    CollectionHandle*, unsigned);
}
namespace nfs::message {
unsigned* SuspensionParams_TypeName(unsigned*);
}
namespace nfs::car {
namespace {
// Borrow the existing simulation layout without introducing member destructors.
struct __attribute__((may_alias)) SplineConstructionResources {
    SuspensionBase base;
    sim::RegisteredInterface listener;
    attrib::CollectionHandle tireAttributes;
    attrib::CollectionHandle suspensionAttributes;
    attrib::CollectionHandle transmissionAttributes;
    void* volatile cachedInterfaces[4];
    volatile unsigned unk_e4;
    volatile unsigned unk_e8;
    volatile unsigned unk_ec;
    volatile unsigned unk_f0;
    volatile unsigned unk_f4;
    volatile unsigned unk_f8;
    volatile unsigned unk_fc;
    volatile unsigned char unk_100;
    volatile unsigned char unk_101;
    unsigned char unk_102[2];
    volatile unsigned unk_104;
    volatile unsigned initialState[16];
    volatile unsigned unk_148[14];
    void* volatile wheels[4];
};
static_assert(offsetof(SplineConstructionResources, listener) == 0x90);
static_assert(offsetof(SplineConstructionResources, tireAttributes) == 0x98);
static_assert(offsetof(SplineConstructionResources, suspensionAttributes) == 0xac);
static_assert(offsetof(SplineConstructionResources, transmissionAttributes) == 0xc0);
static_assert(offsetof(SplineConstructionResources, cachedInterfaces) == 0xd4);
static_assert(offsetof(SplineConstructionResources, unk_e8) == 0xe8);
static_assert(offsetof(SplineConstructionResources, unk_100) == 0x100);
static_assert(offsetof(SplineConstructionResources, initialState) == 0x108);
static_assert(offsetof(SplineConstructionResources, unk_148) == 0x148);
static_assert(offsetof(SplineConstructionResources, wheels) == 0x180);
static_assert(sizeof(SplineConstructionResources) == sizeof(SuspensionSpline));

struct SplineConstruction {
    SuspensionSpline& suspension;
    SuspensionConstructionSource* const source;
    volatile int credit = -1;
    void* pendingWheel = nullptr;

    SplineConstructionResources& Resources() const {
        return *reinterpret_cast<SplineConstructionResources*>(&suspension);
    }

    void InitializeState() {
        auto& resources = Resources();
        resources.cachedInterfaces[0] = nullptr;
        resources.cachedInterfaces[1] = nullptr;
        resources.cachedInterfaces[2] = nullptr;
        resources.unk_e4 = 0;
        resources.unk_e8 = 0x3e000000u;
        resources.unk_ec = 0;
        resources.unk_f0 = 0;
        resources.unk_f4 = 0;
        resources.unk_f8 = 0;
        resources.unk_fc = 0;
        resources.unk_100 = 0;
        resources.unk_101 = 0;
        resources.unk_104 = 0x42700000u;
        const volatile auto* const initial = ::nfs::math::IdentityTransformWords();
        for (unsigned index = 0; index < 16; ++index) {
            resources.initialState[index] = initial[index];
        }
        for (unsigned index = 0; index < 14; ++index) {
            resources.unk_148[index] = 0;
        }
        *reinterpret_cast<volatile int*>(&suspension.field_44) = 0;
    }

    void CacheInterfaces(void* firstRegistry) {
        auto& resources = Resources();
        resources.cachedInterfaces[0] = stl::SortedFindValue8(
            firstRegistry, CodeAddress(0x004039f0u));
        resources.cachedInterfaces[1] = stl::SortedFindValue8(
            resources.base.owner->registry, CodeAddress(0x004039c0u));
        resources.cachedInterfaces[2] = stl::SortedFindValue8(
            resources.base.owner->registry, CodeAddress(0x00403f90u));
        resources.cachedInterfaces[3] = stl::SortedFindValue8(
            resources.base.owner->registry, CodeAddress(0x00404020u));
    }

    static void WheelAllocationChanged(void* payload, void* wheel, bool published) {
        auto& state = *static_cast<SplineConstruction*>(payload);
        if (published) {
            state.credit = 4;
        } else {
            state.pendingWheel = wheel;
            state.credit = 5;
        }
    }

    static void ConstructMembers(void* payload) {
        auto& state = *static_cast<SplineConstruction*>(payload);
        auto& resources = state.Resources();
        SuspensionBase::ConstructEntry(&state.suspension, state.source);
        void* const host = state.source->host;
        state.credit = 0;
        void* const registry = host != nullptr
            ? static_cast<unsigned char*>(host) + 0x10 : nullptr;
        resources.listener.table = NFS_AT(sharedUnitAndBaseInterface, 0x4);
        resources.listener.registry = registry;
        stl::SortedInsert8(registry, CodeAddress(0x00445650u), &resources.listener);
        resources.listener.table = NFS_AT(rdata_008AB1C8, 0x18);
        SuspensionConstructionOwner* const tireOwner = resources.base.owner;
        resources.listener.table = NFS_AT(rdata_008ABCE0, 0xa8);
        state.credit = 1;
        resources.base.primaryTable = NFS_AT(rdata_008ABCE0, 0x160);
        resources.base.secondaryTable = NFS_AT(rdata_008ABCE0, 0x158);
        resources.base.suspensionInterface.table = NFS_AT(rdata_008ABCE0, 0xe0);
        unsigned key = attrib::RefKey<attrib::ReferenceKey::Tires>(tireOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Lookup_696480>(
            &resources.tireAttributes, key);
        SuspensionConstructionOwner* const suspensionOwner = resources.base.owner;
        state.credit = 2;
        key = attrib::RefKey<attrib::ReferenceKey::Chassis>(suspensionOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Lookup_696530>(
            &resources.suspensionAttributes, key);
        SuspensionConstructionOwner* const transmissionOwner = resources.base.owner;
        state.credit = 3;
        key = attrib::RefKey<attrib::ReferenceKey::Transmission>(transmissionOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Attrib_Gen_transmission_transmission>(
            &resources.transmissionAttributes, key);
        SuspensionConstructionOwner* const interfaceOwner = resources.base.owner;
        state.InitializeState();
        void* const firstRegistry = interfaceOwner->registry;
        state.credit = 4;
        state.CacheInterfaces(firstRegistry);
        state.suspension.CreateWheels(&state, &WheelAllocationChanged);
        state.credit = -1;
    }

    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<SplineConstruction*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        switch (credit) {
        case 5: memory::FastMem::ReleaseBlock(state.pendingWheel, 0xe8u); break;
        case 4: state.Resources().transmissionAttributes.Release(); break;
        case 3: state.Resources().suspensionAttributes.Release(); break;
        case 2: state.Resources().tireAttributes.Release(); break;
        case 1: sim::RegisteredInterface::ReleaseStorage(&state.Resources().listener); break;
        case 0: SuspensionBase::DestroyEntry(&state.suspension); break;
        default: break;
        }
    }
    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<SplineConstruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};

struct __attribute__((may_alias)) SuspensionCreationRecord {
    void* volatile name;
    volatile unsigned type;
};
static_assert(offsetof(SuspensionCreationRecord, type) == 4);

struct SplineCreation {
    volatile unsigned* const originalWord;
    void** const heldSource;
    void* result = nullptr;
    volatile bool allocationCredit = false;

    static void Build(void* payload) {
        auto& state = *static_cast<SplineCreation*>(payload);
        // Hold the initial record before TypeName overwrites the caller word.
        void* const initialRecord = *reinterpret_cast<void* volatile*>(state.heldSource);
        auto* const record = static_cast<SuspensionCreationRecord*>(initialRecord);
        message::SuspensionParams_TypeName(const_cast<unsigned*>(state.originalWord));
        if (record->type == 0xa6b47facu) {
            void* recordName = record->name;
            asm volatile("" : "+r"(recordName) :: "memory");
            if (recordName != reinterpret_cast<void*>(*state.originalWord)) {
                ::nfs::platform::BreakIntoDebugger();
            }
        }
        void* const allocation = memory::FastMemAlloc(
            memory::kFastMem, sizeof(SuspensionSpline), nullptr);
        *state.originalWord = reinterpret_cast<unsigned>(allocation);
        state.allocationCredit = true;
        if (allocation != nullptr) {
            unsigned scratch[4];
            state.result = SuspensionSpline::ConstructEntry(
                allocation, state.heldSource, scratch);
        }
        state.allocationCredit = false;
    }
    static void ReleaseAllocation(void* payload) {
        auto& state = *static_cast<SplineCreation*>(payload);
        if (state.allocationCredit) {
            state.allocationCredit = false;
            void* const allocation = reinterpret_cast<void*>(*state.originalWord);
            memory::FastMem::ReleaseBlock(allocation, sizeof(SuspensionSpline));
        }
    }
};
}  // namespace

SuspensionSpline* SuspensionSpline::Construct(SuspensionConstructionSource* source) {
    SplineConstruction construction{*this, source};
    platform::RunWithRuntimeCleanup(&SplineConstruction::ConstructMembers,
                                   &SplineConstruction::ReleaseRemaining, &construction);
    return this;
}
void* NFS_THISCALL SuspensionSpline::ConstructEntry(void* self, void** source, void*) {
    return static_cast<SuspensionSpline*>(self)->Construct(
        reinterpret_cast<SuspensionConstructionSource*>(source));
}
void* SuspensionSpline::CreateIncoming(volatile unsigned* originalWord) {
    void** const source = reinterpret_cast<void**>(*originalWord);
    SplineCreation creation{originalWord, source};
    platform::RunWithRuntimeCleanup(&SplineCreation::Build,
                                   &SplineCreation::ReleaseAllocation, &creation);
    return creation.result;
}
__attribute__((naked, noipa)) void* SuspensionSpline::CreateEntry(void**) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&SuspensionSpline::CreateIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006b30c0, nfs::car::SuspensionSpline::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b30c0, nfs::car::SuspensionSpline::ConstructEntry);
NFS_BIND_CODE(0x006b6c90, nfs::car::SuspensionSpline::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006b6c90, nfs::car::SuspensionSpline::CreateEntry);
