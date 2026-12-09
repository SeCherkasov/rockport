#pragma once
#include "game/math/calculation.h"
#include "game/world/collision/world_queries.h"
namespace nfs::car {
struct RigidBody;
}
namespace nfs::ai {
// Query/lifetime adapters retain the AI vehicle's real owners. The numerical
// consumer below writes the actual rigid-body state and world-position cache.
struct SimpleVehiclePhysicsQueries {
    virtual int PhysicsMode() = 0;
    virtual math::Calculation SpeedFactor() = 0;
    virtual math::Calculation Acceleration(unsigned currentSpeedWord) = 0;
    virtual math::Calculation SpeedLimitScale() = 0;
    virtual bool Reversing() = 0;
    virtual bool Airborne() = 0;
    virtual bool SurfaceHeight(float& height) = 0;
    virtual bool HasCornerHeights() = 0;
    virtual math::Calculation CornerHeight(unsigned corner) = 0;
    virtual ~SimpleVehiclePhysicsQueries() = default;
};
struct SimpleVehiclePhysicsState {
    const volatile unsigned& targetSpeed;
    const volatile unsigned* destination;
    car::RigidBody& body;
    world::WWorldPos& worldPosition;
    const world::WorldQueryScene& scene;
    SimpleVehiclePhysicsQueries& queries;
};
// 422780: typed native consumer of the original simple-physics update.
void UpdateSimpleVehiclePhysics(SimpleVehiclePhysicsState&, float elapsed);
} // namespace nfs::ai
