#pragma once
#include "core/original.h"
namespace nfs::ai {
struct AIVehicle;
struct RoadWalker;
// One refresh borrows both embedded road navigators; no vehicle lifetime is owned.
class VehicleRoadNavigation {
public:
    explicit VehicleRoadNavigation(AIVehicle& vehicle) : vehicle_(vehicle) {}
    void Update();
private:
    struct Context {
        void* body;
        volatile float offset[3];
        alignas(4) float velocity[4];
        volatile float speed;
        unsigned char near;
        unsigned char agreed;
    };
    struct Publication;
    bool Gather(Context& state);
    void FollowExisting(Context& state);
    void FindRoad(Context& state);
    void PublishRoad(Context& state, RoadWalker& walker);
    static void PublishFarSpot(void* payload);
    static void ReleaseFarSpot(void* payload);
    AIVehicle& vehicle_;
};
void NFS_THISCALL UpdateVehicleRoadNavigation(AIVehicle* vehicle);
} // namespace nfs::ai
