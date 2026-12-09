#pragma once
#include "game/world/roads/wroadnav.h"

namespace nfs::ai::spawn {
struct AdmissionRuntime;
struct CandidateRuntime;
struct NavigatorOwner;
} // namespace nfs::ai::spawn
namespace nfs::ai::cop {
// Runtime objects implement their real placement and activation operations;
// the numerical transaction never encodes these pointers as legacy DWORDs.
struct PlacementVehicle {
    virtual void Reset() = 0;
    virtual bool Place(const float* position, const float* heading) = 0;
    virtual void Activate() = 0;
    virtual void Patrol() = 0;
    virtual ~PlacementVehicle() = default;
};
struct BehindTargetRuntime {
    virtual const float* PlayerPosition() = 0;
    virtual void PlayerDirection(float* output) = 0;
    virtual void Attach(void* target, PlacementVehicle& vehicle) = 0;
    virtual ~BehindTargetRuntime() = default;
};
struct BehindTargetRequest {
    void* target;
    PlacementVehicle* vehicle;
};
void SpawnBehindTarget(BehindTargetRuntime& runtime, BehindTargetRequest& request, unsigned& activeCars);
void OffsetBehindTarget(float* position, const float* direction);

struct PlacementPursuit;
struct PlacementDriver {
    virtual PlacementPursuit* Pursuit() = 0;
    virtual const float* Position() = 0;
    virtual world::WRoadNav* Road() = 0;
    virtual ~PlacementDriver() = default;
};
struct PlacementSubject {
    virtual const float* Position() = 0;
    virtual PlacementDriver& Driver() = 0;
    // Null means no steering body. FillSteering returns false when that
    // distinct interface lookup fails; its result is never synthesized.
    virtual const float* BodyDirection() = 0;
    virtual bool FillSteering(float* output) = 0;
    // -1: absent permission interface, 0: denied, 1: permitted.
    virtual int SpawnPermission() = 0;
    virtual ~PlacementSubject() = default;
};
struct PlacementPursuit {
    virtual int Kind() = 0;
    virtual PlacementSubject* Subject() = 0;
    virtual void Attach(PlacementVehicle& vehicle) = 0;
    virtual ~PlacementPursuit() = default;
};
struct PlacementMover {
    virtual bool HasPatrolInterface() = 0;
    virtual void PlaceOnRoad(unsigned segment, unsigned direction, unsigned progress) = 0;
    virtual bool PlaceAtPoint(const float* position, const float* heading) = 0;
    virtual bool PlaceAtNavigator(world::WRoadNav& navigator) = 0;
    virtual void Activate() = 0;
    virtual ~PlacementMover() = default;
};
struct PursuitPlacementVehicle : PlacementVehicle {
    virtual PlacementMover& Mover() = 0;
};
struct CopPlacementSettings {
    volatile unsigned mode;
    volatile unsigned char skipRoute;
    volatile unsigned char unboundedSpawns;
    volatile unsigned char shortcutPermission;
    volatile float baseSpawnDistance;
};
struct CopPlacementContext {
    CopPlacementSettings& settings;
    const spawn::AdmissionRuntime& admission;
    const spawn::CandidateRuntime& candidates;
    const spawn::NavigatorOwner& navigator;
    unsigned& activeCars;
};
struct PursuitPlacementRequest {
    PlacementPursuit* pursuit;
    PursuitPlacementVehicle* vehicle;
};
struct SpawnPositionRequest {
    PlacementPursuit* pursuit;
    float* spot;
    float* heading;
    float distance;
};
bool FindPursuitSpawnPosition(CopPlacementContext& context, SpawnPositionRequest& request);
bool PlaceVehicleInPursuit(CopPlacementContext& context, PursuitPlacementRequest& request);
} // namespace nfs::ai::cop
