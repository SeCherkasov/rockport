#pragma once
#include "game/ai/racing/native_race_driver.h"
#include "game/ai/racing/native_race_performance.h"
#include "game/attrib/images/native_attribute_access.h"
#include <memory>
#include <span>
namespace nfs::car {class NativeDrivingVehicle;struct DrivingWorld;}
namespace nfs::world {struct WRoadNav;}
namespace nfs::ai {
class NativePlayerRoadNavigation;
// Native owner of the interfaces borrowed by AIActionRam427C40. Each cop
// retains its limiter and offset; nearby cars supply actual capsule geometry.
class NativeCopApproach {
public:
    NativeCopApproach();
    ~NativeCopApproach();
    bool Initialize(const car::NativeDrivingVehicle&,std::string&);
    void ObservePaths(const car::NativeDrivingVehicle&,const car::NativeDrivingVehicle&,
                      const world::WRoadNav&,const car::DrivingWorld&);
    void SetSpawnElapsed(float elapsed);
    void PrepareGoalContext(car::NativeDrivingVehicle&, const car::NativeDrivingVehicle&,
                            const NativeRacePerformance&);
    void Place(const float* offset);
    void ActivateCircleGoal();
    void ResetChaseGoal();
    void SetInPositionOffset(const float* offset);
    void SetChaseOffset(const float* offset);
    void SetInFormation(bool value);
    bool InFormation() const;
    bool DirectAvailable() const;
    void Clear();
    bool Assigned() const;
    bool UpdateOffroad(float,const car::NativeDrivingVehicle& own,const car::NativeDrivingVehicle& target,
                const NativeRacePerformance& targetPerformance,world::WRoadNav&,NativePlayerRoadNavigation&,
                float heat,float reactionDelay,const car::DrivingWorld&,
                std::span<car::NativeDrivingVehicle* const>,NativeRaceDriverTarget&,float& maximumSpeed,bool enabled=true);
    bool Update(float,car::NativeDrivingVehicle& own,const car::NativeDrivingVehicle& target,
                const NativeRacePerformance& targetPerformance,float pullWeight,
                std::span<car::NativeDrivingVehicle* const> neighbours,NativeRaceDriverTarget&,
                float& maximumSpeed,bool& brake,bool available=true);
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
struct NativeCircleParticipant {NativeCopApproach* approach;const car::NativeDrivingVehicle* vehicle;};
class NativePursuitCircles {
public:
    bool Initialize(const std::filesystem::path&,std::string&);
    bool ReadLevel(unsigned levelKey, std::string&);
    bool Update(unsigned levelKey,const car::NativeDrivingVehicle& target,bool supported,
                std::span<NativeCircleParticipant>,std::string&,const world::WRoadNav* targetRoad=nullptr);
    float PullWeight() const {return pullWeight_;}
    float ReactionDelay() const {return reactionDelay_;}
private:
    attrib::NativeAttributeAccess attributes_;
    float pullWeight_=0,reactionDelay_=0;
    bool circleAssigned_=false;
};
}
