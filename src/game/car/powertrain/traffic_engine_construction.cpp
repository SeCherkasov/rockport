#include "game/attrib/keys/reference_key.h"
#include "core/original_data/shared/pure_virtual_dispatch.h"
#include "game/attrib/behavior_component.h"
#include "game/car/powertrain/enginetraffic.h"
#include "game/sim/behavior_interface_change.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstdint>

namespace nfs::stl {
void* NFS_THISCALL SortedInsert8(void*, unsigned, const void*);
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}
namespace nfs::attrib {
struct Lookup_696690;
struct Attrib_Gen_transmission_transmission;
struct Lookup_696480;
template<class T> CollectionHandle* NFS_THISCALL HandleBindByKeyOrDefault(CollectionHandle*, unsigned);
}

namespace nfs::car {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
struct __attribute__((may_alias)) ConstructionWord { volatile unsigned bits; };
void Store(volatile float& destination, unsigned bits) {
    reinterpret_cast<volatile ConstructionWord*>(&destination)->bits = bits;
}
void Register(sim::RegisteredInterface& listener, void* registry,
              unsigned key, unsigned completedTable) {
    listener.table = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    listener.registry = registry;
    stl::SortedInsert8(registry, key, &listener);
    listener.table = completedTable;
}
}  // namespace

struct TrafficConstruction {
    EngineTraffic& engine;
    TrafficConstructionSource* const source;
    int credit = -1;

    static void Construct(void* payload) {
        auto& state = *static_cast<TrafficConstruction*>(payload);
        EngineTraffic& engine = state.engine;
        ::nfs::attrib::BehaviorComponent::ConstructEntry(&engine, state.source, nullptr);
        void* const firstRegistry = state.source->ListenerRegistry();
        state.credit = 0;
        Register(engine.shiftListener, firstRegistry, CodeAddress(0x00404010u),
                 NFS_AT(rdata_008AAE98, 0x44));
        void* const secondRegistry = state.source->ListenerRegistry();
        state.credit = 1;
        Register(engine.torqueListener, secondRegistry, CodeAddress(0x00404020u),
                 NFS_AT(rdata_008AAE98, 0x98));
        engine.unk_5cTable = NFS_AT(sharedPureVirtualDispatch);
        // Native6B43D5 holds this owner before derived tables and zero stores.
        TrafficConstructionOwner* const firstOwner = engine.constructionOwner;
        engine.torqueListener.table = NFS_AT(rdata_008AB8F8);
        state.credit = 2;
        engine.PublishTrafficTables();
        engine.InitializeTrafficState();
        const unsigned engineKey = attrib::RefKey<attrib::ReferenceKey::Engine>(firstOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Lookup_696690>(
            &engine.engineCollection, engineKey);
        TrafficConstructionOwner* const secondOwner = engine.constructionOwner;
        state.credit = 3;
        const unsigned transmissionKey = attrib::RefKey<attrib::ReferenceKey::Transmission>(secondOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Attrib_Gen_transmission_transmission>(
            &engine.transmissionCollection, transmissionKey);
        TrafficConstructionOwner* const thirdOwner = engine.constructionOwner;
        state.credit = 4;
        const unsigned inductionKey = attrib::RefKey<attrib::ReferenceKey::Tires>(thirdOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Lookup_696480>(
            &engine.inductionCollection, inductionKey);
        TrafficConstructionOwner* const heldOwner = engine.constructionOwner;
        Store(engine.displayRpm, 0u);
        Store(engine.maxInductedTorque, 0u);
        Store(engine.boostCeilingRpm, 0u);
        Store(engine.maxInductedPower, 0u);
        engine.field_44 = 0;
        void* const registry = heldOwner->registry;
        state.credit = 5;
        engine.simulationSource = static_cast<TrafficEngineSource*>(
            stl::SortedFindValue8(
                registry, CodeAddress(0x00403f90u)));
        TrafficConstructionOwner* const freshOwner = engine.constructionOwner;
        engine.simulationOwner = static_cast<TrafficEngineOwner*>(
            stl::SortedFindValue8(
                freshOwner->registry, CodeAddress(0x00404040u)));
        engine.Reset();
        engine.RefreshShiftPoints();
        state.credit = -1;
    }
    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<TrafficConstruction*>(payload);
        const int credit = state.credit;
        --state.credit;
        if (credit == 5) {
            state.engine.inductionCollection.Release();
        } else if (credit == 4) {
            state.engine.transmissionCollection.Release();
        } else if (credit == 3) {
            state.engine.engineCollection.Release();
        } else if (credit == 2) {
            state.engine.torqueListener.Release();
        } else if (credit == 1) {
            state.engine.shiftListener.Release();
        } else if (credit == 0) {
            ::nfs::attrib::Behavior::ReleaseBaseEntry(&state.engine);
        }
    }
    static void Release(void* payload) {
        auto& state = *static_cast<TrafficConstruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &Release, &state);
        }
    }
};

EngineTraffic* EngineTraffic::Construct(TrafficConstructionSource* source) {
    TrafficConstruction construction{*this, source};
    platform::RunWithRuntimeCleanup(&TrafficConstruction::Construct,
                                   &TrafficConstruction::Release, &construction);
    return this;
}
void NFS_THISCALL EngineTraffic::BehaviorChangedEntry(EngineTraffic* self, const void* message) {
    using Kind = sim::RegisteredInterface::Kind;
    const sim::BehaviorInterfaceChange change(message);
    if (change.MatchesTypeSlot(NFS_AT(bss_009261B8))) {
        self->simulationSource = static_cast<TrafficEngineSource*>(
            change.Find<Kind::Input>(self->constructionOwner));
    }
    if (change.MatchesTypeSlot(NFS_AT(bss_0092C658))) {
        self->simulationOwner = static_cast<TrafficEngineOwner*>(
            change.Find<Kind::Suspension>(self->constructionOwner));
    }
}

void EngineTraffic::PublishTrafficTables() {
    primaryTable = NFS_AT(rdata_008AB8F8, 0x78);
    secondaryTable = NFS_AT(rdata_008AB8F8, 0x70);
    shiftListener.table = NFS_AT(rdata_008AB8F8, 0x40);
    unk_5cTable = NFS_AT(rdata_008AB8EC, 0x4);
}
void EngineTraffic::InitializeTrafficState() {
    Store(driveTorque, 0u);
    selectedGear = 1;
    Store(shiftHold, 0u);
    throttleBits = 0u;
    angularVelocityBits = 0u;
    Store(targetAngularVelocity, 0u);
    rpmLimited = 0;
    simulationSource = nullptr;
    simulationOwner = nullptr;
}
void EngineTraffic::ResetInitialRpm() {
    TrafficEngineRecord* const record = simulationRecord;
    Store(driveTorque, 0u);
    angularVelocity = static_cast<float>(
        static_cast<long double>(record->idleRpm) * NFS_OBJ(rdata_008A9398));
    // This raw read follows the angular-velocity store, including aliases.
    Store(displayRpm, reinterpret_cast<volatile ConstructionWord*>(&record->idleRpm)->bits);
    Store(targetAngularVelocity, 0u);
    Store(shiftHold, 0u);
    selectedGear = 2;
    throttleBits = 0u;
}
void* NFS_THISCALL EngineTraffic::ConstructEntry(void* self, unsigned source) {
    return static_cast<EngineTraffic*>(self)->Construct(
        reinterpret_cast<TrafficConstructionSource*>(static_cast<std::uintptr_t>(source)));
}
}  // namespace nfs::car
NFS_BIND_CODE(0x006b4340, nfs::car::EngineTraffic::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b4340, nfs::car::EngineTraffic::ConstructEntry);
NFS_BIND_CODE(0x006a2da0, nfs::car::EngineTraffic::BehaviorChangedEntry);
NFS_DIAGNOSTIC_CODE(0x006a2da0, nfs::car::EngineTraffic::BehaviorChangedEntry);
