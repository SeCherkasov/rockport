#include "game/car/powertrain/engineracer.h"
#include "game/car/powertrain/enginedragster.h"
#include "game/car/powertrain/drivetrain_shift_points.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
struct Copy_68a6d0;
template<class T> CollectionHandle* NFS_THISCALL HandleBindCopy(
    CollectionHandle*, const CollectionHandle*);
}
namespace nfs::car {
float Physics_Info_MaxInductedTorque(void*, void*, void*);
float PeakHorsepower_66bfa0(void*, void*);
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// The existing float declaration carries physical ST0. Native691F40..51
// multiplies it wide before its first F32 publication to +18C.
long double RatingTorqueWide(attrib::CollectionHandle& vehicle,
                            volatile float& ceiling) {
    long double value;
    asm volatile("" : "=t"(value)
                 : "0"(Physics_Info_MaxInductedTorque(
                       &vehicle, const_cast<float*>(&ceiling), nullptr))
                 : "memory");
    return value;
}
}  // namespace

struct RacerRatingSample {
    EngineRacer& engine;
    attrib::CollectionHandle vehicle;
    bool credited = false;

    static void Sample(void* payload) {
        auto& state = *static_cast<RacerRatingSample*>(payload);
        RacerConstructionOwner* const owner = state.engine.constructionOwner;
        attrib::CollectionHandle* const source = owner->VehicleCollection();
        attrib::HandleBindCopy<attrib::Copy_68a6d0>(&state.vehicle, source);
        state.credited = true;
        state.engine.SampleVehicleRatings(state.vehicle);
        // Native691F6A disarms before normal Release, including if it throws.
        state.credited = false;
        state.vehicle.Release();
    }
    static void Release(void* payload) {
        auto& state = *static_cast<RacerRatingSample*>(payload);
        if (state.credited) {
            state.credited = false;
            state.vehicle.Release();
        }
    }
};

void EngineRacer::RefreshRatings() {
    ResolveRatingShiftPoints();
    RacerRatingSample sample{*this, {}};
    platform::RunWithRuntimeCleanup(&RacerRatingSample::Sample,
                                   &RacerRatingSample::Release, &sample);
}
void EngineRacer::ResolveRatingShiftPoints() {
    DrivetrainShiftPoints::Compute(
        &transmissionCollection, &engineCollection, &nosCollection,
        upshiftRpm, downshiftRpm, 10u);
}
void EngineRacer::SampleVehicleRatings(attrib::CollectionHandle& vehicle) {
    coastTorque = static_cast<float>(
        RatingTorqueWide(vehicle, boostCeilingRpm) * NFS_OBJ(rdata_008A938C));
    maxInductedPower = PeakHorsepower_66bfa0(&vehicle, nullptr);
}
void NFS_THISCALL EngineRacer::RefreshRatingsEntry(void* self) {
    static_cast<EngineRacer*>(self)->RefreshRatings();
}

// The racer torque face and the dragster RPM face occupy the same base
// offset. The dragster uses EngineRacer's rating storage.
__attribute__((naked, noipa))
float NFS_THISCALL ReadMaximumHorsepower(const void*) {
    constexpr auto face = offsetof(EngineRacer, torqueListener);
    static_assert(offsetof(EngineDragster, rpmTrack) == face);
    asm volatile("flds %c0(%%ecx)\n\tret"
                 :: "i"(offsetof(EngineRacer, maxInductedPower) - face)
                 : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x00691ed0, nfs::car::EngineRacer::RefreshRatingsEntry);
NFS_DIAGNOSTIC_CODE(0x00691ed0, nfs::car::EngineRacer::RefreshRatingsEntry);
NFS_BIND_CODE(0x006a0360, nfs::car::ReadMaximumHorsepower);
NFS_DIAGNOSTIC_CODE(0x006a0360, nfs::car::ReadMaximumHorsepower);
