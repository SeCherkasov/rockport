#if defined(__x86_64__)
#include "game/car/powertrain/native_traffic.h"
#include "game/car/powertrain/drivetrain_shift_points.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"

namespace nfs::car {
namespace {
struct Refresh {
    EngineTraffic& engine;
    PowertrainCollection induction{}, vehicle{};
    unsigned credit = 0;
    static void Run(void* context) {
        auto& self = *static_cast<Refresh*>(context);
        auto& engine = self.engine;
        const auto& services = *engine.ratingServices;
        services.openDefaultInduction(services.context, &self.induction);
        self.credit = 1;
        DrivetrainShiftPoints::Compute(&engine.transmissionCollection, &engine.engineCollection,
                                       &self.induction, engine.downshiftRpm, engine.upshiftRpm, 10);
        self.credit = 0;
        services.release(services.context, &self.induction);
        services.copyVehicle(services.context, engine.constructionOwner, &self.vehicle);
        self.credit = 2;
        SamplePowertrainRatings(services, &self.vehicle, &engine.boostCeilingRpm,
                               &engine.maxInductedTorque, &engine.maxInductedPower);
        self.credit = 0;
        services.release(services.context, &self.vehicle);
    }
    static void Release(void* context) {
        auto& self = *static_cast<Refresh*>(context);
        const unsigned credit = self.credit;
        self.credit = 0;
        const auto& services = *self.engine.ratingServices;
        if (credit != 0)
            services.release(services.context, credit == 1 ? &self.induction : &self.vehicle);
    }
};
} // namespace
void EngineTraffic::RefreshShiftPoints() {
    Refresh refresh{*this};
    platform::RunWithRuntimeCleanup(Refresh::Run, Refresh::Release, &refresh);
}
void EngineTraffic::RefreshShiftPointsEntry(void* self) {
    static_cast<EngineTraffic*>(self)->RefreshShiftPoints();
}
} // namespace nfs::car
NFS_BIND_CODE(0x00693430, nfs::car::EngineTraffic::RefreshShiftPointsEntry);
#endif
