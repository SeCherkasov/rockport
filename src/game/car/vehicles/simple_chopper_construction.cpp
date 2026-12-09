#include "game/attrib/keys/reference_key.h"
#include "game/attrib/behavior_component.h"
#include "platform/debug_break.h"
#include "game/car/vehicles/simplechopper.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/registered_interface.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {
unsigned* EngineParams_TypeName(unsigned*);
}
namespace nfs::attrib {
struct Attrib_Gen_chopperspecs_chopperspecs;
struct Lookup_4e4ea0;
template<class T> CollectionHandle* NFS_THISCALL HandleBindByKeyOrDefault(
    CollectionHandle*, unsigned);
}

namespace nfs::car {
struct __attribute__((may_alias)) ChopperConstructionSource {
    unsigned char unk_00[4];
    void* volatile host;
};
static_assert(offsetof(ChopperConstructionSource, host) == 4);

namespace {
struct __attribute__((may_alias)) ChopperOwner {
    unsigned char unk_00[4];
    void* volatile registry;
};
static_assert(offsetof(ChopperOwner, registry) == 4);

// This borrowed view adds no automatic member destruction to simulation data.
struct __attribute__((may_alias)) ChopperConstructionResources {
    volatile unsigned primaryTable;
    unsigned char unk_04[4];
    volatile unsigned secondaryTable;
    unsigned char unk_0c[0x28];
    ChopperOwner* volatile owner;
    unsigned char unk_38[0xc];
    void* volatile unk_44;
    unsigned char unk_48[4];
    sim::RegisteredInterface listener;
    volatile unsigned initialState[18];
    attrib::CollectionHandle specifications;
    attrib::CollectionHandle secondaryAttributes;
    volatile unsigned unk_c4;
    void* volatile cachedInterfaces[3];
};
static_assert(offsetof(ChopperConstructionResources, owner) == 0x34);
static_assert(offsetof(ChopperConstructionResources, unk_44) == 0x44);
static_assert(offsetof(ChopperConstructionResources, listener) == 0x4c);
static_assert(offsetof(ChopperConstructionResources, initialState) == 0x54);
static_assert(offsetof(ChopperConstructionResources, specifications) == 0x9c);
static_assert(offsetof(ChopperConstructionResources, secondaryAttributes) == 0xb0);
static_assert(offsetof(ChopperConstructionResources, unk_c4) == 0xc4);
static_assert(offsetof(ChopperConstructionResources, cachedInterfaces) == 0xc8);
static_assert(sizeof(ChopperConstructionResources) == sizeof(SimpleChopper));

struct ChopperConstruction {
    SimpleChopper& chopper;
    ChopperConstructionSource* const source;
    volatile int credit = -1;

    ChopperConstructionResources& Resources() const {
        return *reinterpret_cast<ChopperConstructionResources*>(&chopper);
    }

    void CacheInterfaces(void* firstRegistry) {
        auto& resources = Resources();
        resources.cachedInterfaces[0] = stl::SortedFindValue8(
            firstRegistry, CodeAddress(0x004039f0u));
        resources.cachedInterfaces[1] = stl::SortedFindValue8(
            resources.owner->registry, CodeAddress(0x004039c0u));
        resources.cachedInterfaces[2] = stl::SortedFindValue8(
            resources.owner->registry, CodeAddress(0x00405000u));
    }

    static void ConstructMembers(void* payload) {
        auto& state = *static_cast<ChopperConstruction*>(payload);
        auto& resources = state.Resources();
        ::nfs::attrib::BehaviorComponent::ConstructEntry(&state.chopper, state.source, nullptr);
        void* const host = state.source->host;
        state.credit = 0;
        void* const registry = host != nullptr
            ? static_cast<unsigned char*>(host) + 0x10 : nullptr;
        resources.listener.table = NFS_AT(sharedUnitAndBaseInterface, 0x4);
        resources.listener.registry = registry;
        stl::SortedInsert8(registry, CodeAddress(0x00404050u), &resources.listener);
        resources.listener.table = NFS_AT(rdata_008AAF88, 0x8c);
        ChopperOwner* const specificationsOwner = resources.owner;
        resources.listener.table = NFS_AT(rdata_008AB6A0, 0x1cc);
        state.credit = 1;
        resources.primaryTable = NFS_AT(rdata_008AB890);
        resources.secondaryTable = NFS_AT(rdata_008AB6A0, 0x1e4);
        unsigned key = attrib::RefKey<attrib::ReferenceKey::Chopper>(specificationsOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Attrib_Gen_chopperspecs_chopperspecs>(
            &resources.specifications, key);
        ChopperOwner* const secondaryOwner = resources.owner;
        state.credit = 2;
        key = attrib::RefKey<attrib::ReferenceKey::Vehicle>(secondaryOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Lookup_4e4ea0>(
            &resources.secondaryAttributes, key);
        ChopperOwner* const interfaceOwner = resources.owner;
        resources.cachedInterfaces[0] = nullptr;
        resources.cachedInterfaces[1] = nullptr;
        resources.cachedInterfaces[2] = nullptr;
        resources.unk_44 = nullptr;
        void* const firstRegistry = interfaceOwner->registry;
        state.credit = 3;
        state.CacheInterfaces(firstRegistry);
        for (unsigned index = 0; index < 18; ++index) {
            resources.initialState[index] = 0;
        }
        state.credit = -1;
    }

    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<ChopperConstruction*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        switch (credit) {
        case 3: state.Resources().secondaryAttributes.Release(); break;
        case 2: state.Resources().specifications.Release(); break;
        case 1: sim::RegisteredInterface::ReleaseStorage(&state.Resources().listener); break;
        case 0: ::nfs::attrib::Behavior::ReleaseBaseEntry(&state.chopper); break;
        default: break;
        }
    }
    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<ChopperConstruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};

struct __attribute__((may_alias)) ChopperCreationRecord {
    void* volatile name;
    volatile unsigned type;
};
static_assert(offsetof(ChopperCreationRecord, type) == 4);

struct ChopperCreation {
    volatile unsigned* const originalWord;
    void** const heldSource;
    void* result = nullptr;
    volatile bool allocationCredit = false;

    static void Build(void* payload) {
        auto& state = *static_cast<ChopperCreation*>(payload);
        auto* const record = static_cast<ChopperCreationRecord*>(
            *reinterpret_cast<void* volatile*>(state.heldSource));
        message::EngineParams_TypeName(const_cast<unsigned*>(state.originalWord));
        if (record->type == 0xa6b47facu) {
            void* recordName = record->name;
            asm volatile("" : "+r"(recordName) :: "memory");
            if (recordName != reinterpret_cast<void*>(*state.originalWord)) {
                ::nfs::platform::BreakIntoDebugger();
            }
        }
        void* const allocation = memory::FastMemAlloc(
            memory::kFastMem, sizeof(SimpleChopper), nullptr);
        *state.originalWord = reinterpret_cast<unsigned>(allocation);
        state.allocationCredit = true;
        if (allocation != nullptr) {
            unsigned scratch[4];
            state.result = SimpleChopper::ConstructEntry(
                allocation, state.heldSource, scratch);
        }
        state.allocationCredit = false;
    }
    static void ReleaseAllocation(void* payload) {
        auto& state = *static_cast<ChopperCreation*>(payload);
        if (state.allocationCredit) {
            state.allocationCredit = false;
            void* const allocation = reinterpret_cast<void*>(*state.originalWord);
            memory::FastMem::ReleaseBlock(allocation, sizeof(SimpleChopper));
        }
    }
};
}  // namespace

SimpleChopper* SimpleChopper::Construct(ChopperConstructionSource* source) {
    ChopperConstruction construction{*this, source};
    platform::RunWithRuntimeCleanup(&ChopperConstruction::ConstructMembers,
                                   &ChopperConstruction::ReleaseRemaining, &construction);
    return this;
}
void* NFS_THISCALL SimpleChopper::ConstructEntry(void* self, void* source, void*) {
    return static_cast<SimpleChopper*>(self)->Construct(
        static_cast<ChopperConstructionSource*>(source));
}
void* SimpleChopper::CreateIncoming(volatile unsigned* originalWord) {
    void** const source = reinterpret_cast<void**>(*originalWord);
    ChopperCreation creation{originalWord, source};
    platform::RunWithRuntimeCleanup(&ChopperCreation::Build,
                                   &ChopperCreation::ReleaseAllocation, &creation);
    return creation.result;
}
__attribute__((naked, noipa)) void* SimpleChopper::CreateEntry(void**) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&SimpleChopper::CreateIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006b41d0, nfs::car::SimpleChopper::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b41d0, nfs::car::SimpleChopper::ConstructEntry);
NFS_BIND_CODE(0x006b6e10, nfs::car::SimpleChopper::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006b6e10, nfs::car::SimpleChopper::CreateEntry);
