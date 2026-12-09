#include "game/attrib/keys/reference_key.h"
#include "core/original_data/shared/pure_virtual_dispatch.h"
#include "game/attrib/behavior_component.h"
#include "game/car/powertrain/engineracer.h"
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
bool PositiveTireValue(volatile float& value) {
    // Native6B3AF3..3B01 uses FCOMP status, including unordered refusal.
    unsigned short status;
    asm volatile("flds %[value]\n\tfcomps %[zero]\n\tfnstsw %%ax"
                 : "=a"(status)
                 : [value] "m"(value), [zero] "m"(NFS_OBJ(sharedFloatZero))
                 : "st", "memory");
    return (status & 0x4100u) == 0;
}
}  // namespace

struct RacerConstruction {
    EngineRacer& engine;
    RacerConstructionSource* const source;
    int credit = -1;

    void RegisterListeners() {
        void* const firstRegistry = source->ListenerRegistry();
        credit = 0;
        Register(engine.shiftListener, firstRegistry, CodeAddress(0x00404010u),
                 NFS_AT(rdata_008AAE98, 0x44));
        void* const secondRegistry = source->ListenerRegistry();
        credit = 1;
        Register(engine.torqueListener, secondRegistry, CodeAddress(0x00404020u),
                 NFS_AT(rdata_008AAE98, 0x98));
        engine.unk_5cTable = NFS_AT(sharedPureVirtualDispatch);
        void* const thirdRegistry = source->ListenerRegistry();
        credit = 2;
        Register(engine.unk_60Listener, thirdRegistry, CodeAddress(0x0068a910u),
                 NFS_AT(rdata_008AAE98, 0x84));
        void* const fourthRegistry = source->ListenerRegistry();
        credit = 3;
        Register(engine.unk_68Listener, fourthRegistry, CodeAddress(0x0068a8a0u),
                 NFS_AT(rdata_008AAE98, 0x7c));
        void* const fifthRegistry = source->ListenerRegistry();
        credit = 4;
        Register(engine.unk_70Listener, fifthRegistry, CodeAddress(0x00668390u),
                 NFS_AT(rdata_008AAE98, 0xe4));
        void* const sixthRegistry = source->ListenerRegistry();
        credit = 5;
        Register(engine.wobbleListener, sixthRegistry, CodeAddress(0x00604250u),
                 NFS_AT(rdata_008AB1C8));
    }
    void BindCollections(RacerConstructionOwner* firstOwner) {
        const unsigned tireKey = attrib::RefKey<attrib::ReferenceKey::Nitrous>(firstOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Lookup_6968a0>(
            &engine.tireCollection, tireKey);
        RacerConstructionOwner* const secondOwner = engine.constructionOwner;
        credit = 7;
        const unsigned nosKey = attrib::RefKey<attrib::ReferenceKey::Induction>(secondOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Lookup_6967f0>(
            &engine.nosCollection, nosKey);
        RacerConstructionOwner* const thirdOwner = engine.constructionOwner;
        credit = 8;
        const unsigned engineKey = attrib::RefKey<attrib::ReferenceKey::Engine>(thirdOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Lookup_696690>(
            &engine.engineCollection, engineKey);
        RacerConstructionOwner* const fourthOwner = engine.constructionOwner;
        credit = 9;
        const unsigned transmissionKey = attrib::RefKey<attrib::ReferenceKey::Transmission>(fourthOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Attrib_Gen_transmission_transmission>(
            &engine.transmissionCollection, transmissionKey);
        // Native6B3A3B arms transmission cleanup before the fifth owner read.
        credit = 10;
        RacerConstructionOwner* const fifthOwner = engine.constructionOwner;
        const unsigned inductionKey = attrib::RefKey<attrib::ReferenceKey::Tires>(fifthOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Lookup_696480>(
            &engine.inductionCollection, inductionKey);
    }
    void InitializeRuntimeSources() {
        engine.InitializeRacerTail();
        // Native6B3A90 holds this owner before BYTE1A4/DWORD1A8/+44 clears.
        RacerConstructionOwner* const heldOwner = engine.constructionOwner;
        engine.unk_1a4Byte = 0;
        Store(engine.wobbleEndTime, 0u);
        engine.unk_44 = 0;
        void* const registry = heldOwner->registry;
        credit = 11;
        engine.controlSource = static_cast<RacerControlSource*>(
            stl::SortedFindValue8(registry, CodeAddress(0x00403f90u)));
        RacerConstructionOwner* const secondOwner = engine.constructionOwner;
        engine.wheelSet = static_cast<RacerWheelSet*>(
            stl::SortedFindValue8(secondOwner->registry, CodeAddress(0x00404040u)));
        RacerConstructionOwner* const thirdOwner = engine.constructionOwner;
        engine.torqueBoost = static_cast<RacerTorqueBoost*>(
            stl::SortedFindValue8(thirdOwner->registry, CodeAddress(0x00405240u)));
    }
    static void Construct(void* payload) {
        auto& state = *static_cast<RacerConstruction*>(payload);
        EngineRacer& engine = state.engine;
        ::nfs::attrib::BehaviorComponent::ConstructEntry(&engine, state.source, nullptr);
        state.RegisterListeners();
        // Native6B390D holds this owner before any derived table publication.
        RacerConstructionOwner* const firstOwner = engine.constructionOwner;
        engine.wobbleListener.table = NFS_AT(rdata_008AB6A0);
        engine.unk_70Listener.table = NFS_AT(rdata_008AB6A0, 0x18);
        state.credit = 6;
        engine.PublishRacerTables();
        engine.InitializeRacerState();
        state.BindCollections(firstOwner);
        state.InitializeRuntimeSources();
        engine.ResetRuntimeState();
        engine.SelectConstructionTireMode();
        engine.RefreshRatings();
        state.credit = -1;
    }
    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<RacerConstruction*>(payload);
        const int credit = state.credit;
        --state.credit;
        if (credit == 11) {
            state.engine.inductionCollection.Release();
        } else if (credit == 10) {
            state.engine.transmissionCollection.Release();
        } else if (credit == 9) {
            state.engine.engineCollection.Release();
        } else if (credit == 8) {
            state.engine.nosCollection.Release();
        } else if (credit == 7) {
            state.engine.tireCollection.Release();
        } else if (credit == 6) {
            state.engine.wobbleListener.Release();
        } else if (credit == 5) {
            state.engine.unk_70Listener.Release();
        } else if (credit == 4) {
            state.engine.unk_68Listener.Release();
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
        auto& state = *static_cast<RacerConstruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &Release, &state);
        }
    }
};

EngineRacer* EngineRacer::Construct(RacerConstructionSource* source) {
    RacerConstruction construction{*this, source};
    platform::RunWithRuntimeCleanup(&RacerConstruction::Construct,
                                   &RacerConstruction::Release, &construction);
    return this;
}
void EngineRacer::PublishRacerTables() {
    primaryTable = NFS_AT(rdata_008AB6A0, 0xb8);
    secondaryTable = NFS_AT(rdata_008AB6A0, 0xb0);
    shiftListener.table = NFS_AT(rdata_008AB6A0, 0x80);
    torqueListener.table = NFS_AT(rdata_008AB6A0, 0x40);
    unk_5cTable = NFS_AT(rdata_008AB6A0, 0x3c);
    unk_60Listener.table = NFS_AT(rdata_008AB6A0, 0x28);
    unk_68Listener.table = NFS_AT(rdata_008AB6A0, 0x20);
}
void EngineRacer::InitializeRacerState() {
    Store(driveTorque, 0u);
    selectedGear = 1;
    Store(shiftTimer, 0u);
    Store(throttle, 0u);
    unk_90Word = 0u;
    unk_94Word = 0u;
    Store(boostFraction, 0u);
    Store(angularVelocity, 0u);
    Store(angularAcceleration, 0u);
    Store(wheelAngularVelocity, 0u);
    Store(unk_f8, 0x3f800000u);
    Store(nitrousFactor, 0x3f800000u);
    unk_100 = 0u;
    Store(slipError, 0u);
    braking = 0;
    unk_10c = 0u;
    controlSource = nullptr;
    wheelSet = nullptr;
}
void EngineRacer::InitializeRacerTail() {
    displayRpmBits = 0u;
    pendingRatio = 0u;
    shiftState = 0u;
    Store(coastTorque, 0u);
    Store(boostCeilingRpm, 0u);
    unk_194Word = 0u;
    simulationClutch.mode = 0u;
    simulationClutch.remainingTime.bits = 0u;
    simulationClutch.duration.bits = 0u;
}
void EngineRacer::SelectConstructionTireMode() {
    RacerConstructionTireRecord* const record = constructionTireRecord;
    const bool positive = PositiveTireValue(record->unk_10);
    Store(unk_f8, positive ? 0x3f800000u : 0u);
}
void* NFS_THISCALL EngineRacer::ConstructEntry(void* self, unsigned source) {
    return static_cast<EngineRacer*>(self)->Construct(
        reinterpret_cast<RacerConstructionSource*>(static_cast<std::uintptr_t>(source)));
}
}  // namespace nfs::car
NFS_BIND_CODE(0x006b37b0, nfs::car::EngineRacer::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b37b0, nfs::car::EngineRacer::ConstructEntry);
