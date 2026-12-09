#include "game/ai/pursuit/cop_placement.h"
#include "game/math/calculation.h"
#include <cstring>

namespace nfs::ai::cop {
void OffsetBehindTarget(float* position, const float* direction) {
    math::WithPrecision([&]<class Real>() {
        for (unsigned i = 0; i < 3; ++i) {
            volatile float placed = Real(direction[i]) * -15.0f + position[i];
            position[i] = placed;
        }
    });
}
void SpawnBehindTarget(BehindTargetRuntime& runtime, BehindTargetRequest& request, unsigned& activeCars) {
    PlacementVehicle& vehicle = *request.vehicle;
    vehicle.Reset();
    float pose[6];
    const float* source = runtime.PlayerPosition();
    for (unsigned i = 0; i < 3; ++i) {
        unsigned word;
        std::memcpy(&word, source + i, 4);
        std::memcpy(pose + i, &word, 4);
    }
    runtime.PlayerDirection(pose + 3);
    OffsetBehindTarget(pose, pose + 3);
    vehicle.Place(pose, pose + 3);
    vehicle.Activate();
    void* target = request.target;
    if (target)
        runtime.Attach(target, vehicle);
    else
        vehicle.Patrol();
    ++activeCars;
}
} // namespace nfs::ai::cop
