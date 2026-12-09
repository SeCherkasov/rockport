#include "game/attrib/keys/reference_key.h"
#include "core/original_data/shared/pure_virtual_dispatch.h"
#include "game/car/powertrain/drivetrain_shift_points.h"
#include "game/attrib/behavior_component.h"
#include "game/car/powertrain/enginespline.h"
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
struct Lookup_6967f0;
struct Lookup_6968a0;
struct Copy_68a6d0;
template<class T> CollectionHandle* NFS_THISCALL HandleBindByKeyOrDefault(CollectionHandle*, unsigned);
template<class T> CollectionHandle* NFS_THISCALL HandleBindCopy(CollectionHandle*, const CollectionHandle*);
}

namespace nfs::car {
float Physics_Info_MaxInductedTorque(void*, void*, void*);
float PeakHorsepower_66bfa0(void*, void*);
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
// Preserve physical ST0 until the original scale multiplication and F32 store.
long double InductedTorqueWide(attrib::CollectionHandle& vehicle, volatile float& ceiling) {
    long double value;
    asm volatile("" : "=t"(value)
                 : "0"(Physics_Info_MaxInductedTorque(
                       &vehicle, const_cast<float*>(&ceiling), nullptr))
                 : "memory");
    return value;
}
}  // namespace

struct SplineConstruction {
    EngineSpline& engine;
    SplineConstructionSource* const source;
    attrib::CollectionHandle vehicle;
    int credit = -1;

    void BindCollections(SplineConstructionOwner* firstOwner) {
        const unsigned engineKey = attrib::RefKey<attrib::ReferenceKey::Engine>(firstOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Lookup_696690>(
            &engine.engineCollection, engineKey);
        SplineConstructionOwner* const secondOwner = engine.constructionOwner;
        credit = 4;
        const unsigned transmissionKey = attrib::RefKey<attrib::ReferenceKey::Transmission>(secondOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Attrib_Gen_transmission_transmission>(
            &engine.transmissionCollection, transmissionKey);
        SplineConstructionOwner* const thirdOwner = engine.constructionOwner;
        credit = 5;
        const unsigned inductionKey = attrib::RefKey<attrib::ReferenceKey::Tires>(thirdOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Lookup_696480>(
            &engine.inductionCollection, inductionKey);
        SplineConstructionOwner* const fourthOwner = engine.constructionOwner;
        credit = 6;
        const unsigned nosKey = attrib::RefKey<attrib::ReferenceKey::Induction>(fourthOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Lookup_6967f0>(
            &engine.nosCollection, nosKey);
        SplineConstructionOwner* const fifthOwner = engine.constructionOwner;
        credit = 7;
        const unsigned tireKey = attrib::RefKey<attrib::ReferenceKey::Nitrous>(fifthOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Lookup_6968a0>(
            &engine.tireCollection, tireKey);
        credit = 8;
    }
    void InitializeRuntimeSources() {
        Store(engine.currentRpm, 0u);
        engine.requestedRpmMode = 0;
        Store(engine.requestedRpm, 0u);
        Store(engine.requestedRpmRate, 0u);
        engine.unk_14c = 0;
        // Native6B40CE captures this owner before clearing +150/+44.
        SplineConstructionOwner* const heldOwner = engine.constructionOwner;
        engine.unk_150 = 0;
        engine.unk_44 = 0;
        engine.throttleSink = static_cast<SplineThrottleSink*>(
            stl::SortedFindValue8(heldOwner->registry, CodeAddress(0x00403f90u)));
        SplineConstructionOwner* const freshOwner = engine.constructionOwner;
        engine.shiftWheels = static_cast<AutomaticShiftWheels*>(
            stl::SortedFindValue8(freshOwner->registry, CodeAddress(0x00404040u)));
    }
    static void Construct(void* payload) {
        auto& state = *static_cast<SplineConstruction*>(payload);
        EngineSpline& engine = state.engine;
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
        void* const thirdRegistry = state.source->ListenerRegistry();
        state.credit = 2;
        Register(engine.unk_60Listener, thirdRegistry, CodeAddress(0x00620460u),
                 NFS_AT(rdata_008AB1C8, 0x50));
        engine.unk_60Listener.table = NFS_AT(rdata_008AB6A0, 0x10c);
        engine.selectedGear = 1;
        engine.unk_6c = 1;
        // Native6B3FCA holds this owner before derived tables and zero stores.
        SplineConstructionOwner* const firstOwner = engine.constructionOwner;
        state.credit = 3;
        engine.PublishSplineTables();
        engine.InitializeSplineState();
        state.BindCollections(firstOwner);
        state.InitializeRuntimeSources();
        engine.InitializeConstructionGear();
        engine.ResolveConstructionShiftPoints();
        SplineConstructionOwner* const owner = engine.constructionOwner;
        attrib::CollectionHandle* const heldVehicle = owner->VehicleCollection();
        attrib::HandleBindCopy<attrib::Copy_68a6d0>(&state.vehicle, heldVehicle);
        state.credit = 9;
        engine.SampleConstructionRatings(state.vehicle);
        engine.ResolveConstructionShiftPoints();
        // A throw from this normal release still owes all nine owner stages.
        state.credit = 8;
        state.vehicle.Release();
        state.credit = -1;
    }
    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<SplineConstruction*>(payload);
        const int credit = state.credit;
        --state.credit;
        if (credit == 9) {
            state.vehicle.Release();
        } else if (credit == 8) {
            state.engine.tireCollection.Release();
        } else if (credit == 7) {
            state.engine.nosCollection.Release();
        } else if (credit == 6) {
            state.engine.inductionCollection.Release();
        } else if (credit == 5) {
            state.engine.transmissionCollection.Release();
        } else if (credit == 4) {
            state.engine.engineCollection.Release();
        } else if (credit == 3) {
            state.engine.unk_60Listener.Release();
        } else if (credit == 2) {
            state.engine.torqueListener.Release();
        } else if (credit == 1) {
            state.engine.shiftListener.Release();
        } else if (credit == 0) {
            ::nfs::attrib::Behavior::ReleaseBaseEntry(&state.engine);
        }
    }
    static void Release(void* payload) {
        auto& state = *static_cast<SplineConstruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &Release, &state);
        }
    }
};

EngineSpline* EngineSpline::Construct(SplineConstructionSource* source) {
    SplineConstruction construction{*this, source, {}};
    platform::RunWithRuntimeCleanup(&SplineConstruction::Construct,
                                   &SplineConstruction::Release, &construction);
    return this;
}
void NFS_THISCALL EngineSpline::BehaviorChangedEntry(EngineSpline* self, const void* message) {
    using Kind = sim::RegisteredInterface::Kind;
    const sim::BehaviorInterfaceChange change(message);
    if (change.MatchesTypeSlot(NFS_AT(bss_009261B8))) {
        self->throttleSink = static_cast<SplineThrottleSink*>(
            change.Find<Kind::Input>(self->constructionOwner));
    }
    if (change.MatchesTypeSlot(NFS_AT(bss_0092C658))) {
        self->shiftWheels = static_cast<AutomaticShiftWheels*>(
            change.Find<Kind::Suspension>(self->constructionOwner));
    }
}

void EngineSpline::PublishSplineTables() {
    primaryTable = NFS_AT(rdata_008AB6A0, 0x198);
    secondaryTable = NFS_AT(rdata_008AB6A0, 0x190);
    shiftListener.table = NFS_AT(rdata_008AB6A0, 0x160);
    torqueListener.table = NFS_AT(rdata_008AB6A0, 0x120);
    unk_5cTable = NFS_AT(rdata_008AB6A0, 0x11c);
}
void EngineSpline::InitializeSplineState() {
    Store(shiftHold, 0u);
    Store(simulationOutput, 0u);
    Store(angularRpm, 0u);
    acceleratingRpm = 0;
    throttleSink = nullptr;
    shiftWheels = nullptr;
}
void EngineSpline::InitializeConstructionGear() {
    unk_6c = 2;
    selectedGear = 2;
    Store(angularRpm, 0u);
    Store(shiftHold, 0u);
    Store(simulationOutput, 0u);
}
void EngineSpline::ResolveConstructionShiftPoints() {
    DrivetrainShiftPoints::Compute(
        &transmissionCollection, &engineCollection, &nosCollection,
        downshiftRpm, upshiftRpm, 10u);
}
void EngineSpline::SampleConstructionRatings(attrib::CollectionHandle& vehicle) {
    maxInductedTorque = static_cast<float>(
        InductedTorqueWide(vehicle, boostCeilingRpm) * NFS_OBJ(rdata_008A938C));
    maxInductedPower = PeakHorsepower_66bfa0(&vehicle, nullptr);
}
void* NFS_THISCALL EngineSpline::ConstructEntry(void* self, unsigned source) {
    return static_cast<EngineSpline*>(self)->Construct(
        reinterpret_cast<SplineConstructionSource*>(static_cast<std::uintptr_t>(source)));
}
}  // namespace nfs::car
NFS_BIND_CODE(0x006b3ef0, nfs::car::EngineSpline::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b3ef0, nfs::car::EngineSpline::ConstructEntry);
NFS_BIND_CODE(0x006a13e0, nfs::car::EngineSpline::BehaviorChangedEntry);
NFS_DIAGNOSTIC_CODE(0x006a13e0, nfs::car::EngineSpline::BehaviorChangedEntry);
