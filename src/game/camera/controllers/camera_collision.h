#pragma once
#include "game/math/calculation.h"
#include "game/world/collision/collider_refresh_query.h"
#include "game/world/collision/world_queries.h"

namespace nfs::camera {
// Borrowed runtime objects. The scene cell remains live across shape calls.
struct ClearanceShape {
    virtual void WriteTransform(float* output) = 0;
    virtual void WriteExtents(float* output) = 0;
    virtual ~ClearanceShape() = default;
};
struct ClearanceNode {
    ClearanceNode* volatile next;
    ClearanceNode* volatile previous;
    ClearanceShape* volatile shape;
};
struct ClearanceScene { ClearanceNode* volatile head; };
math::Calculation ProbeCameraClearance(ClearanceScene* const volatile& scene,
                                      const float* const volatile& point);
struct GroundSettlementHistory {
    volatile float filteredDrop;
    volatile float previousDrop;
    volatile float previousAxis[3];
};
struct GroundSettlementArguments {
    float* volatile transform;
    const float* volatile point;
    const float* volatile planarMotion;
};
bool SettleCameraGround(GroundSettlementHistory& history,
                       GroundSettlementArguments& incoming,
                       ClearanceScene* const volatile& scene);
struct CameraEyeServices {
    virtual bool InTunnel(const void* subject) = 0;
    virtual ~CameraEyeServices() = default;
};
struct EyePlacementContext {
    volatile float& sweepHistory;
    const volatile unsigned short& sweepCount;
    world::ColliderRefreshContext& collider;
    const world::WorldQueryScene& collisionScene;
    CameraEyeServices& services;
    const void* subject;
};
struct EyePlacementArguments { float* volatile transform; const float* volatile target; };
bool SweepCameraAside(EyePlacementContext& context, const float* from,
                      const float* to, float* answer);
unsigned char PlaceCameraEye(EyePlacementContext& context, EyePlacementArguments& incoming);
// A resident native scene already exposes the complete collision span. It
// needs the same eye solver, without refreshing the legacy streaming lists.
unsigned char PlaceCameraEyeInResidentScene(volatile float& sweepHistory,
        const volatile unsigned short& sweepCount, const world::WorldQueryScene& scene,
        bool inTunnel, EyePlacementArguments& incoming);
math::Calculation CameraGroundHeight(const world::WorldQueryScene& scene,
                                    const volatile int& flowState, const float* point);
math::Calculation CameraHeightAboveReference(const world::WorldQueryScene& scene,
        const volatile int& flowState, const volatile float& reference, const float* point);
struct GroundReferenceServices {
    virtual const void* CinematicWorld() = 0;
    virtual const void* Target(const void* world) = 0;
    virtual bool Ready(const void* target) = 0;
    virtual const float* BodyPosition(const void* target) = 0;
    virtual ~GroundReferenceServices() = default;
};
void SampleCameraReference(volatile float& reference, GroundReferenceServices& services,
                          const world::WorldQueryScene& scene, const volatile int& flowState);
} // namespace nfs::camera
