#include "game/car/suspension/chassis_response_graphs.h"
#include "core/hook.h"

namespace nfs::car {
namespace {

constexpr float collisionSteeringFadePoints[] = {
    0.0f, 0x1.99999ap-3f,
    0x1.99999ap-3f, 0.5f,
    0.5f, 0x1.666666p-1f,
    0x1.666666p-1f, 1.0f,
};
static_assert(sizeof(collisionSteeringFadePoints) == 0x20);

constexpr float jumpStabilizerGainPoints[] = {
    0.0f, 0.0f,
    0x1.99999ap-2f, 0x1.333334p-3f,
    2.0f, 5.0f,
};
static_assert(sizeof(jumpStabilizerGainPoints) == 0x18);

void SetPoints(volatile ChassisResponseGraph& graph, const float* points, int count) {
    graph.points = points;
    graph.count = count;
}

}  // namespace

#if defined(__x86_64__)
constinit ChassisResponseGraph ChassisResponseGraphs::collisionSteeringFade_{collisionSteeringFadePoints, 4};
constinit ChassisResponseGraph ChassisResponseGraphs::jumpStabilizerGain_{jumpStabilizerGainPoints, 3};
#else
constinit ChassisResponseGraph ChassisResponseGraphs::collisionSteeringFade_{};
constinit ChassisResponseGraph ChassisResponseGraphs::jumpStabilizerGain_{};
#endif

void ChassisResponseGraphs::InitializeCollisionSteeringFade() {
    SetPoints(*CollisionSteeringFade(), collisionSteeringFadePoints, 4);
}

void ChassisResponseGraphs::InitializeJumpStabilizerGain() {
    SetPoints(*JumpStabilizerGain(), jumpStabilizerGainPoints, 3);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x008884a0, nfs::car::ChassisResponseGraphs::InitializeJumpStabilizerGain);
NFS_DIAGNOSTIC_CODE(0x008884a0, nfs::car::ChassisResponseGraphs::InitializeJumpStabilizerGain);
NFS_BIND_CODE(0x00888510, nfs::car::ChassisResponseGraphs::InitializeCollisionSteeringFade);
NFS_DIAGNOSTIC_CODE(0x00888510, nfs::car::ChassisResponseGraphs::InitializeCollisionSteeringFade);
