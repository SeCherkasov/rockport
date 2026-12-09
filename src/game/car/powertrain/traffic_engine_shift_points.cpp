#include "game/car/powertrain/enginetraffic.h"
#include "game/car/powertrain/drivetrain_shift_points.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
struct Bind_68b0f0;
struct Copy_68a6d0;
template<class T> CollectionHandle* NFS_THISCALL HandleBind(CollectionHandle*, void*, unsigned, void*);
template<class T> CollectionHandle* NFS_THISCALL HandleBindCopy(CollectionHandle*, const CollectionHandle*);
}
namespace nfs::car {
float Physics_Info_MaxInductedTorque(void*, void*, void*);
float PeakHorsepower_66bfa0(void*, void*);
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// The accepted provider returns physical ST0. Do not round it to its declared
// float type before the native multiplication and final F32 publication.
long double InductedTorqueWide(attrib::CollectionHandle& vehicle, volatile float& ceiling) {
    long double value;
    asm volatile("" : "=t"(value)
                 : "0"(Physics_Info_MaxInductedTorque(
                       &vehicle, const_cast<float*>(&ceiling), nullptr))
                 : "memory");
    return value;
}
struct ShiftPointRefresh {
    EngineTraffic& engine;
    attrib::CollectionHandle induction;
    attrib::CollectionHandle vehicle;
    int credit = -1;

    static void Refresh(void* payload) {
        auto& state = *static_cast<ShiftPointRefresh*>(payload);
        EngineTraffic& engine = state.engine;
        attrib::CollectionHandle* const context =
            attrib::HandleBind<attrib::Bind_68b0f0>(
                &state.induction, nullptr, 0u, nullptr);
        state.credit = 0;
        DrivetrainShiftPoints::Compute(
            &engine.transmissionCollection, &engine.engineCollection,
            context, engine.downshiftRpm, engine.upshiftRpm, 10u);
        state.credit = -1;
        state.induction.Release();
        TrafficConstructionOwner* const owner = engine.constructionOwner;
        attrib::CollectionHandle* const heldVehicle = owner->VehicleCollection();
        attrib::HandleBindCopy<attrib::Copy_68a6d0>(
            &state.vehicle, heldVehicle);
        state.credit = 1;
        engine.maxInductedTorque = static_cast<float>(
            InductedTorqueWide(state.vehicle, engine.boostCeilingRpm) * NFS_OBJ(rdata_008A938C));
        engine.maxInductedPower = PeakHorsepower_66bfa0(&state.vehicle, nullptr);
        state.credit = -1;
        state.vehicle.Release();
    }
    static void Release(void* payload) {
        auto& state = *static_cast<ShiftPointRefresh*>(payload);
        const int credit = state.credit;
        state.credit = -1;
        if (credit == 0) {
            state.induction.Release();
        } else if (credit == 1) {
            state.vehicle.Release();
        }
    }
};
}  // namespace
void EngineTraffic::RefreshShiftPoints() {
    ShiftPointRefresh refresh{*this, {}, {}};
    platform::RunWithRuntimeCleanup(&ShiftPointRefresh::Refresh,
                                   &ShiftPointRefresh::Release, &refresh);
}
void NFS_THISCALL EngineTraffic::RefreshShiftPointsEntry(void* self) {
    static_cast<EngineTraffic*>(self)->RefreshShiftPoints();
}

namespace {
const EngineTraffic& TrafficShiftOwner(const sim::RegisteredInterface* face) {
    return *reinterpret_cast<const EngineTraffic*>(
        reinterpret_cast<const unsigned char*>(face) - offsetof(EngineTraffic, shiftListener));
}
}  // namespace

unsigned NFS_THISCALL EngineTrafficSelectedGearEntry(const void* face) {
    static_assert(offsetof(EngineTraffic, selectedGear) - offsetof(EngineTraffic, shiftListener) == 0x18);
    return static_cast<unsigned>(
        TrafficShiftOwner(static_cast<const sim::RegisteredInterface*>(face)).selectedGear);
}

__attribute__((naked, noipa)) unsigned NFS_THISCALL TrafficShiftDefaultSlot11(
    const sim::RegisteredInterface*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

unsigned NFS_THISCALL TrafficSelectedGearIsZero(const sim::RegisteredInterface* face) {
    return TrafficShiftOwner(face).selectedGear == 0;
}
}  // namespace nfs::car
NFS_BIND_CODE(0x00693430, nfs::car::EngineTraffic::RefreshShiftPointsEntry);
NFS_DIAGNOSTIC_CODE(0x00693430, nfs::car::EngineTraffic::RefreshShiftPointsEntry);

NFS_BIND_CODE(0x006a2ca0, nfs::car::EngineTrafficSelectedGearEntry);
NFS_DIAGNOSTIC_CODE(0x006a2ca0, nfs::car::EngineTrafficSelectedGearEntry);

NFS_BIND_CODE(0x006a2c40, nfs::car::TrafficSelectedGearIsZero);
NFS_DIAGNOSTIC_CODE(0x006a2c40, nfs::car::TrafficSelectedGearIsZero);

NFS_BIND_CODE(0x006a2cf0, nfs::car::TrafficShiftDefaultSlot11);
NFS_DIAGNOSTIC_CODE(0x006a2cf0, nfs::car::TrafficShiftDefaultSlot11);
