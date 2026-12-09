#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/attrib/keys/reference_key.h"
#include "core/original_data/shared/pure_virtual_dispatch.h"
#include "game/car/lifecycle/interface_deletion.h"
#include "game/sim/physics/collision_events.h"
#include "game/car/suspension/suspensionracer.h"
#include "game/car/suspension/suspensionracer_steering.h"
#include "game/math/sampling/average_window.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
struct Lookup_696480;
struct Lookup_696530;
struct Attrib_Gen_brakes_brakes;
struct Attrib_Gen_transmission_transmission;
template<class T> CollectionHandle* NFS_THISCALL HandleBindByKeyOrDefault(
    CollectionHandle*, unsigned);
}
namespace nfs::car {
void NFS_THISCALL Destroy_68e490(void*);
void NFS_THISCALL SuspensionRacer_CreateTires(void*);
void RemoveListener_6f8180(unsigned);

namespace {
struct __attribute__((may_alias)) RacerWheelAllocation {
    unsigned char unk_00[0x9c];
    attrib::CollectionHandle attributes;
    unsigned char unk_b0[0x90];
};
static_assert(offsetof(RacerWheelAllocation, attributes) == 0x9c);
static_assert(sizeof(RacerWheelAllocation) == 0x140);

// The constructor/cleanup helper owns this exact embedded steering record.
SuspensionRacer_Steering& Steering(SuspensionRacer& suspension) {
    return *reinterpret_cast<SuspensionRacer_Steering*>(
        const_cast<unsigned*>(&suspension.steeringFirstWord));
}

void PublishTables(SuspensionRacer& suspension) {
    suspension.primaryTable = NFS_AT(rdata_008ABAC0, 0x88);
    suspension.secondaryTable = NFS_AT(rdata_008ABAC0, 0x80);
    suspension.suspensionTable = NFS_AT(rdata_008ABAC0, 0x8);
    suspension.collisionListenerTable = NFS_AT(rdata_008ABAC0, 0x4);
    suspension.listenerTypeTable = NFS_AT(rdata_008ABAC0);
}

struct RacerConstruction {
    SuspensionRacer& suspension;
    SuspensionConstructionSource* const source;
    volatile int credit = -1;

    static void ConstructMembers(void* payload) {
        auto& state = *static_cast<RacerConstruction*>(payload);
        SuspensionRacer& suspension = state.suspension;
        SuspensionBase::ConstructEntry(&suspension, state.source);
        suspension.collisionListenerTable = NFS_AT(sharedBaseCollisionListenerTable);
        suspension.listenerTypeTable = NFS_AT(sharedPureVirtualDispatch);
        SuspensionConstructionOwner* const tireOwner = suspension.owner;
        state.credit = 0;
        PublishTables(suspension);
        unsigned key = attrib::RefKey<attrib::ReferenceKey::Tires>(tireOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Lookup_696480>(
            &suspension.tireAttributes, key);
        SuspensionConstructionOwner* const brakeOwner = suspension.owner;
        state.credit = 1;
        key = attrib::RefKey<attrib::ReferenceKey::Brakes>(brakeOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Attrib_Gen_brakes_brakes>(
            &suspension.brakeAttributes, key);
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
        suspension.unkInterface_e8 = nullptr;
        suspension.unkInterface_ec = nullptr;
        suspension.unk_f8 = 0;
        suspension.unk_fc = 0;
        suspension.unk_100 = 0;
        suspension.unk_104 = 0;
        suspension.unk_108 = 0;
        state.credit = 4;
        suspension.unk_10c = 0;
        suspension.unk_110 = 0;
        suspension.unk_114 = 0x3f800000u;
        suspension.unk_118 = 0;
        Steering(suspension).Initialize();
        SuspensionConstructionOwner* const firstOwner = suspension.owner;
        state.credit = 5;
        suspension.unk_44 = 0;
        suspension.unkInterface_e8 = stl::SortedFindValue8(
            firstOwner->registry, CodeAddress(0x004039f0u));
        suspension.unkInterface_ec = stl::SortedFindValue8(
            suspension.owner->registry, CodeAddress(0x004039c0u));
        suspension.unkInterface_f0 = stl::SortedFindValue8(
            suspension.owner->registry, CodeAddress(0x00404010u));
        suspension.unkInterface_f4 = stl::SortedFindValue8(
            suspension.owner->registry, CodeAddress(0x00403770u));
        void* const listenerOwner = suspension.owner;
        sim::CollisionEvents::AddListener(
            const_cast<unsigned*>(&suspension.collisionListenerTable),
            listenerOwner, reinterpret_cast<const char*>(NFS_AT(rdata_008ABF20)));
        suspension.wheels[0] = nullptr;
        suspension.wheels[1] = nullptr;
        suspension.wheels[2] = nullptr;
        suspension.wheels[3] = nullptr;
        SuspensionRacer_CreateTires(&suspension);
        state.credit = -1;
    }

    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<RacerConstruction*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        switch (credit) {
        case 5: Destroy_68e490(&Steering(state.suspension)); break;
        case 4: state.suspension.transmissionAttributes.Release(); break;
        case 3: state.suspension.suspensionAttributes.Release(); break;
        case 2: state.suspension.brakeAttributes.Release(); break;
        case 1: state.suspension.tireAttributes.Release(); break;
        case 0: SuspensionBase::DestroyEntry(&state.suspension); break;
        default: break;
        }
    }
    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<RacerConstruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};

struct RacerDestruction {
    SuspensionRacer& suspension;
    volatile int credit = -1;

    void ReleaseWheels() {
        // Native has four fixed reads, with no per-wheel cleanup credit.
        for (unsigned index = 0; index < 4; ++index) {
            auto* const wheel = static_cast<RacerWheelAllocation*>(suspension.wheels[index]);
            if (wheel != nullptr) {
                wheel->attributes.Release();
                memory::FastMemFree(memory::kFastMem, wheel, sizeof(*wheel), nullptr);
            }
        }
    }
    static void DestroyMembers(void* payload) {
        auto& state = *static_cast<RacerDestruction*>(payload);
        PublishTables(state.suspension);
        state.credit = 5;
        RemoveListener_6f8180(reinterpret_cast<unsigned>(
            const_cast<unsigned*>(&state.suspension.collisionListenerTable)));
        state.ReleaseWheels();
        // Native state6 unwinds only the first window, then resumes state4.
        state.credit = 6;
        Steering(state.suspension).second.Destroy();
        state.credit = 4;
        Steering(state.suspension).first.Destroy();
        state.credit = 3;
        state.suspension.transmissionAttributes.Release();
        state.credit = 2;
        state.suspension.suspensionAttributes.Release();
        state.credit = 1;
        state.suspension.brakeAttributes.Release();
        state.credit = 0;
        state.suspension.tireAttributes.Release();
        state.credit = -1;
        SuspensionBase::DestroyEntry(&state.suspension);
    }
    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<RacerDestruction*>(payload);
        const int credit = state.credit;
        state.credit = credit == 6 ? 4 : credit - 1;
        switch (credit) {
        case 6: Steering(state.suspension).first.Destroy(); break;
        case 5: Destroy_68e490(&Steering(state.suspension)); break;
        case 4: state.suspension.transmissionAttributes.Release(); break;
        case 3: state.suspension.suspensionAttributes.Release(); break;
        case 2: state.suspension.brakeAttributes.Release(); break;
        case 1: state.suspension.tireAttributes.Release(); break;
        case 0: SuspensionBase::DestroyEntry(&state.suspension); break;
        default: break;
        }
    }
    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<RacerDestruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};
}  // namespace

void* SuspensionRacer::Construct(SuspensionConstructionSource* source) {
    RacerConstruction construction{*this, source};
    platform::RunWithRuntimeCleanup(&RacerConstruction::ConstructMembers,
                                   &RacerConstruction::ReleaseRemaining, &construction);
    return this;
}
void* NFS_THISCALL SuspensionRacer::ConstructEntry(void* self, void** source, void*) {
    return static_cast<SuspensionRacer*>(self)->Construct(
        reinterpret_cast<SuspensionConstructionSource*>(source));
}
void SuspensionRacer::Destroy() {
    RacerDestruction destruction{*this};
    platform::RunWithRuntimeCleanup(&RacerDestruction::DestroyMembers,
                                   &RacerDestruction::ReleaseRemaining, &destruction);
}
void NFS_THISCALL SuspensionRacer::DestroyEntry(void* self) {
    static_cast<SuspensionRacer*>(self)->Destroy();
}
void* SuspensionRacer::DeleteIncoming(SuspensionRacer* suspension,
                                      const volatile unsigned char* originalFlags) {
    DestroyEntry(suspension);
    const unsigned char flags = *originalFlags;
    if ((flags & 1u) != 0 && suspension != nullptr) {
        memory::FastMemFree(memory::kFastMem, suspension, sizeof(*suspension), nullptr);
    }
    return suspension;
}
__attribute__((naked, noipa)) void* NFS_THISCALL SuspensionRacer::DeleteEntry(void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SuspensionRacer::DeleteIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006b1bb0, nfs::car::SuspensionRacer::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b1bb0, nfs::car::SuspensionRacer::ConstructEntry);
NFS_BIND_CODE(0x006a9390, nfs::car::SuspensionRacer::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006a9390, nfs::car::SuspensionRacer::DestroyEntry);
NFS_BIND_CODE(0x006b1da0, nfs::car::SuspensionRacer::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b1da0, nfs::car::SuspensionRacer::DeleteEntry);

NFS_BIND_CODE(0x006a9730, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionRacer, 0x08u>);
NFS_DIAGNOSTIC_CODE(0x006a9730, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionRacer, 0x08u>);
NFS_BIND_CODE(0x006a9740, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionRacer, 0x4cu>);
NFS_DIAGNOSTIC_CODE(0x006a9740, nfs::car::DeleteFromBorrowedInterface<nfs::car::SuspensionRacer, 0x4cu>);

namespace nfs::car {
unsigned NFS_THISCALL SuspensionRacer::WheelCount(void*) {
    return sizeof(wheels) / sizeof(wheels[0]);
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006a9590, nfs::car::SuspensionRacer::WheelCount);
NFS_DIAGNOSTIC_CODE(0x006a9590, nfs::car::SuspensionRacer::WheelCount);
