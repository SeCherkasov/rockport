#pragma once
#include "game/car/powertrain/native_racer.h"
#include "game/car/powertrain/native_dragster.h"
#include "game/car/powertrain/native_traffic.h"
#include "game/car/physics/vehicle_grid.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include <array>
#include <vector>

namespace nfs::car {
// Owns the ordinary racer engine and its real runtime interfaces. Attribute
// storage and tyre records belong to the enclosing vehicle for its whole life.
class NativeDrivingEngine {
public:
    struct Collections {
        PowertrainCollection vehicle{}, engine{}, transmission{}, tires{}, induction{}, nitrous{};
    };
    NativeDrivingEngine(RigidBodyState&, std::array<std::array<unsigned, 0x60>, 4>&, const volatile unsigned& loadedWheels);
    void Initialize(const Collections&, unsigned ownerKey, bool traffic = false, bool simpleWheels = false);
    void Step(float dt, const DrivingControls&,bool launchLocked=false);
    void SetStaging(bool enabled) { staging_=enabled; }
    float MaximumSpeed();
    bool HasInduction() const;
    float InductionPressure() const { return engine_.inductionPressure; }
    float ReadSpeedometer(float previous) {
        if(!traffic_ && engine_.shiftTimer>0.0f) return previous;
        return float(traffic_ ? trafficEngine_.ReadSpeedometer() : engine_.ReadSpeedometer());
    }
    void SetManualTransmission(bool value) { manual_=dragster_&&dragHuman_?true:value; }
    void EnableDragster(bool enabled,bool human);
    bool DragsterEnabled() const {return dragster_;}
    bool DragsterHuman() const {return dragHuman_;}
    float DragsterHeat() const {return dragster_?float(engine_.torquePenalty):0.f;}
    float DragsterRpmFraction() const {return dragster_?float(engine_.normalizedRpm):0.f;}
    unsigned DragsterShiftGrade() const {return dragster_?unsigned(engine_.shiftState):0u;}
    unsigned DragsterLastShiftGrade() const {return dragster_?unsigned(engine_.pendingRatio):0u;}
    void SetSimpleWheels(bool enabled) { simpleWheels_=enabled; }
    void SetTunings(const float* values) {tunings_=values;}
    EngineRacer& Engine() { return engine_; }
    float DriveTorque() const { return traffic_ ? trafficEngine_.driveTorque : engine_.driveTorque; }
    std::optional<DrivingSoundEngine> SoundPublication() const;
    float AngularVelocity() const { return traffic_ ? trafficEngine_.angularVelocity : engine_.angularVelocity; }
    float NitrousCharge() const { return traffic_ ? 0.f : float(engine_.nitrousCharge); }
    // IEngine.slot20 (6A0410), true only at the actual NOS-use mark.
    bool VisualNitrousActive() const { return !traffic_ && engine_.nitrousRecovery >= 1.f; }
    int Gear() const { return traffic_ ? trafficEngine_.selectedGear : engine_.selectedGear; }
    void MatchRoadSpeed(float metresPerSecond);
    void SelectGear(int gear);
    void PreparePlayerShift(int direction,bool afterDynamics=false);
    void PublishPlayerControls(const DrivingControls& controls);
    void ShiftPlayerGear(int gear);
    bool Sabotage(float delay);
    bool EngineBlown() const {return !traffic_&&engine_.blown!=0;}
    const std::vector<ShiftEventPayload>& Events() const { return events_; }
private:
    template<class Face> struct Port : Face { NativeDrivingEngine* owner; };
    RigidBodyState& body_;
    std::array<std::array<unsigned, 0x60>, 4>& wheels_;
    const volatile unsigned& loadedWheels_;
    EngineDragster engine_{};
    bool dragster_=false,dragHuman_=true;
    bool dragLaunchLocked_=false;
    bool staging_=false;
    bool traffic_ = false;
    bool simpleWheels_ = false;
    EngineTraffic trafficEngine_{};
    Port<TrafficEngineSource> trafficSource_{};
    Port<TrafficEngineOwner> trafficWheels_{};
    Port<TrafficEngineVehicle> trafficVehicle_{};
    Port<TrafficEngineBody> trafficBody_{};
    TrafficThrottleRecord trafficInput_{};
    std::array<void*, 21> trafficWheelTable_{};
    Collections collections_{};
    bool manual_=false;
    bool playerInputPrepared_=false;
    const float* tunings_=nullptr;
    Port<RacerSimulationOwner> owner_{};
    Port<RacerControlSource> controls_{};
    Port<RacerWheelSet> wheelSet_{};
    EngineShiftDriver driver_{};
    RacerControlRecord input_{};
    PowertrainRatingServices ratings_{};
    ShiftEventSink shifts_{};
    std::vector<ShiftEventPayload> events_;
    static RacerSimulationOwnerTable ownerTable_;
    static RacerControlSourceTable controlTable_;
    static RacerWheelSetTable wheelTable_;
    static EngineShiftDriverTable driverTable_;
};
} // namespace nfs::car
