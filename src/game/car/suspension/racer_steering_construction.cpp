#include "game/car/suspension/suspensionracer_steering.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"

namespace nfs::car {

namespace {
struct SteeringConstruction {
    SuspensionRacer_Steering& steering;
    volatile int credit = -1;

    static void InitializeWindows(void* payload) {
        auto& state = *static_cast<SteeringConstruction*>(payload);
        // 69d919..69d944: each window owns its storage only after success.
        const unsigned firstDuration = 0x3f0ccccdu;
        state.steering.first.Initialize(firstDuration, 0x42700000u);
        state.credit = 0;
        const unsigned secondDuration = 0x3e19999au;
        state.steering.second.Initialize(secondDuration, 0x42700000u);
        state.credit = 1;
        state.steering.Reset();
        state.credit = -1;
    }

    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<SteeringConstruction*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        if (credit == 1) state.steering.second.Destroy();
        else if (credit == 0) state.steering.first.Destroy();
    }

    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<SteeringConstruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};
}  // namespace

SuspensionRacer_Steering* SuspensionRacer_Steering::Initialize() {
    SteeringConstruction state{*this};
    platform::RunWithRuntimeCleanup(&SteeringConstruction::InitializeWindows,
                                     &SteeringConstruction::ReleaseRemaining, &state);
    return this;
}

__attribute__((force_align_arg_pointer)) SuspensionRacer_Steering* NFS_THISCALL
SuspensionRacer_Steering::ConstructEntry(SuspensionRacer_Steering* steering) {
    return steering->Initialize();
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0069d900, nfs::car::SuspensionRacer_Steering::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x0069d900, nfs::car::SuspensionRacer_Steering::ConstructEntry);
