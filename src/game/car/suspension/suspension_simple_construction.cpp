#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/car/vehicles/vehicle_runtime_names.h"
#include "core/original_data/shared/pure_virtual_dispatch.h"
#include "game/attrib/keys/reference_key.h"
#include "game/sim/physics/collision_events.h"
#include "platform/debug_break.h"
#include "game/car/suspension/suspensionsimple.h"
#include "game/car/suspension/suspension_base.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"

namespace nfs::attrib {
struct Lookup_696480;
struct Lookup_696530;
struct Attrib_Gen_brakes_brakes;
struct Attrib_Gen_transmission_transmission;
template<class T> CollectionHandle* NFS_THISCALL HandleBindByKeyOrDefault(
    CollectionHandle*, unsigned);
}
namespace nfs::message {
unsigned* SuspensionParams_TypeName(unsigned*);
}
namespace nfs::car {
void NFS_THISCALL SuspensionSimple_CreateTires(void*);

namespace {
struct SimpleConstruction {
    SuspensionSimple& suspension;
    SuspensionConstructionSource* const source;
    volatile int credit = -1;

    void InitializeState() {
        suspension.unkInterface_e8 = nullptr;
        suspension.unkInterface_ec = nullptr;
        suspension.unkInterface_f0 = nullptr;
        suspension.field_fc = 1.0f;
        suspension.field_100 = 1.0f;
        suspension.field_104 = 0;
        suspension.field_110 = 1.0f;
        suspension.unk_114 = 0;
        suspension.field_118 = 0.0f;
        suspension.field_11c = 45.0f;
        suspension.field_120 = 0;
        suspension.field_124 = 0;
        suspension.field_128 = 0;
        suspension.field_44 = 0;
        suspension.field_10c = 0;
        suspension.field_108 = 0;
    }

    void CacheInterfaces() {
        suspension.unkInterface_e8 = stl::SortedFindValue8(
            suspension.owner->registry, CodeAddress(0x004039f0u));
        suspension.unkInterface_ec = stl::SortedFindValue8(
            suspension.owner->registry, CodeAddress(0x004039c0u));
        suspension.unkInterface_f0 = stl::SortedFindValue8(
            suspension.owner->registry, CodeAddress(0x00403f90u));
        suspension.unkInterface_f4 = stl::SortedFindValue8(
            suspension.owner->registry, CodeAddress(0x00404010u));
        suspension.unkInterface_f8 = stl::SortedFindValue8(
            suspension.owner->registry, CodeAddress(0x00405240u));
    }

    static void ConstructMembers(void* payload) {
        auto& state = *static_cast<SimpleConstruction*>(payload);
        SuspensionSimple& suspension = state.suspension;
        SuspensionBase::ConstructEntry(&suspension, state.source);
        suspension.collisionListenerTable = NFS_AT(sharedBaseCollisionListenerTable);
        suspension.listenerTypeTable = NFS_AT(sharedPureVirtualDispatch);
        SuspensionConstructionOwner* const brakeOwner = suspension.owner;
        unsigned* const listener =
            const_cast<unsigned*>(&suspension.collisionListenerTable);
        state.credit = 0;
        suspension.primaryTable = NFS_AT(rdata_008ABB80, 0x130);
        suspension.secondaryTable = NFS_AT(rdata_008ABB80, 0x128);
        suspension.suspensionTable = NFS_AT(rdata_008ABB80, 0xb0);
        suspension.collisionListenerTable = NFS_AT(rdata_008ABB80, 0xac);
        suspension.listenerTypeTable = NFS_AT(rdata_008ABB80, 0xa8);
        unsigned key = attrib::RefKey<attrib::ReferenceKey::Brakes>(brakeOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Attrib_Gen_brakes_brakes>(
            &suspension.brakeAttributes, key);
        SuspensionConstructionOwner* const tireOwner = suspension.owner;
        state.credit = 1;
        key = attrib::RefKey<attrib::ReferenceKey::Tires>(tireOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Lookup_696480>(
            &suspension.tireAttributes, key);
        SuspensionConstructionOwner* const suspensionOwner = suspension.owner;
        state.credit = 2;
        key = attrib::RefKey<attrib::ReferenceKey::Chassis>(suspensionOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Lookup_696530>(
            &suspension.suspensionAttributes, key);
        SuspensionConstructionOwner* const transmissionOwner = suspension.owner;
        state.credit = 3;
        key = attrib::RefKey<attrib::ReferenceKey::Transmission>(transmissionOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Attrib_Gen_transmission_transmission>(
            &suspension.transmissionAttributes, key);
        state.credit = 4;
        state.InitializeState();
        state.CacheInterfaces();
        void* const listenerOwner = suspension.owner;
        sim::CollisionEvents::AddListener(
            listener, listenerOwner, reinterpret_cast<const char*>(NFS_AT(suspensionSimpleFactoryName)));
        suspension.wheels[0] = nullptr;
        suspension.wheels[1] = nullptr;
        suspension.wheels[2] = nullptr;
        suspension.wheels[3] = nullptr;
        SuspensionSimple_CreateTires(&suspension);
        state.credit = -1;
    }

    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<SimpleConstruction*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        switch (credit) {
        case 4: state.suspension.transmissionAttributes.Release(); break;
        case 3: state.suspension.suspensionAttributes.Release(); break;
        case 2: state.suspension.tireAttributes.Release(); break;
        case 1: state.suspension.brakeAttributes.Release(); break;
        case 0: SuspensionBase::DestroyEntry(&state.suspension); break;
        default: break;
        }
    }
    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<SimpleConstruction*>(payload);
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

struct SimpleCreation {
    volatile unsigned* const originalWord;
    void** const heldSource;
    void* result = nullptr;
    volatile bool allocationCredit = false;

    static void Build(void* payload) {
        auto& state = *static_cast<SimpleCreation*>(payload);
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
            memory::kFastMem, sizeof(SuspensionSimple), nullptr);
        *state.originalWord = reinterpret_cast<unsigned>(allocation);
        state.allocationCredit = true;
        if (allocation != nullptr) {
            unsigned scratch[4];
            state.result = SuspensionSimple::ConstructEntry(
                allocation, state.heldSource, scratch);
        }
        state.allocationCredit = false;
    }
    static void ReleaseAllocation(void* payload) {
        auto& state = *static_cast<SimpleCreation*>(payload);
        if (state.allocationCredit) {
            state.allocationCredit = false;
            void* const allocation = reinterpret_cast<void*>(*state.originalWord);
            memory::FastMem::ReleaseBlock(allocation, sizeof(SuspensionSimple));
        }
    }
};
}  // namespace

SuspensionSimple* SuspensionSimple::Construct(SuspensionConstructionSource* source) {
    SimpleConstruction construction{*this, source};
    platform::RunWithRuntimeCleanup(&SimpleConstruction::ConstructMembers,
                                   &SimpleConstruction::ReleaseRemaining, &construction);
    return this;
}
void* NFS_THISCALL SuspensionSimple::ConstructEntry(void* self, void** source, void*) {
    return static_cast<SuspensionSimple*>(self)->Construct(
        reinterpret_cast<SuspensionConstructionSource*>(source));
}
void* SuspensionSimple::CreateIncoming(volatile unsigned* originalWord) {
    void** const source = reinterpret_cast<void**>(*originalWord);
    SimpleCreation creation{originalWord, source};
    platform::RunWithRuntimeCleanup(&SimpleCreation::Build,
                                   &SimpleCreation::ReleaseAllocation, &creation);
    return creation.result;
}
__attribute__((naked, noipa)) void* SuspensionSimple::CreateEntry(void**) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&SuspensionSimple::CreateIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006b2630, nfs::car::SuspensionSimple::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b2630, nfs::car::SuspensionSimple::ConstructEntry);
NFS_BIND_CODE(0x006b6b50, nfs::car::SuspensionSimple::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006b6b50, nfs::car::SuspensionSimple::CreateEntry);
