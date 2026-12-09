#pragma once
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include "game/ai/pursuit/native_pursuit_policy.h"
#include <memory>
#include <vector>
namespace nfs::camera {struct CameraFrame;}
namespace nfs::audio {struct NativePoliceDispatchInput;}
namespace nfs::attrib {struct NativeAttributeAccess;}
namespace nfs::world {class NativeRoadNetwork;}
namespace nfs::ai {
class NativeTrafficPopulation;
struct NativePoliceHelicopterState;
struct NativePoliceSpawn {std::string vehicleName;car::DrivingPose pose;};
struct NativeRoadblockProp {
    unsigned identity=0,collectionKey=0;
    std::string resource;
    car::DrivingMatrix pose{};
    bool spikes=false;
};
class NativePolicePopulation final {
public:
    NativePolicePopulation();
    ~NativePolicePopulation();
    // Initialized road callbacks may be borrowed until this population is reset.
    world::NativeRoadNetwork& RoadNetwork();
    bool Initialize(const std::filesystem::path&,const frontend::native::NativePlayerCarRide&,std::string& error,unsigned careerBin=14,float maximumHeat=5,bool raceLevels=false);
    bool StartAuthoredPursuit(const car::DrivingWorld&,std::span<const NativePoliceSpawn>,
        const car::NativeDrivingVehicle& player,std::string& error);
    // Queued authored requests retain their inactive physical acquisition until
    // its actual scene preparation completes. Admission runs on the manager task.
    bool BeginAuthoredPursuit(std::span<const NativePoliceSpawn>,std::string& error);
    bool AuthoredPursuitPending() const;
    bool StepAuthoredPursuit(float dt,float unscaledStep,const car::DrivingWorld&,
        const car::NativeDrivingVehicle& player,std::string& error);
    const frontend::native::NativePlayerCarRide* PendingAuthoredPursuitRide() const;
    // Completes the instance returned by PendingAuthoredPursuitRide, including
    // a later acquisition of the same model. It is not a model-wide readiness bit.
    void CompleteAuthoredPursuitVehicle();
    // QuickGame's load gate requests heat0, preserving the player's heat,
    // and starts a real attached ground unit before consuming the request.
    void RequestPursuit();
    void SetEpicPursuit(bool);
    bool LeaveRace(std::string& error);
    bool GroundRoster(std::vector<frontend::native::NativePlayerCarRide>& rides,std::string& error) const;
    bool GroundModelEligible(unsigned physicsKey) const;
    bool Step(float,const car::DrivingWorld&,const car::NativeDrivingVehicle& player,
              const NativeTrafficPopulation&,std::string& error,
              bool newRenderedFrame, float unscaledStep, bool kindFourCinematic);
    void ObserveView(const float eye[3],const camera::CameraFrame* frame=nullptr,bool tunnelStrict=false);
    void ObserveVisibility(unsigned,bool);
    void AppendVehicles(std::vector<car::NativeDrivingVehicle*>&);
    unsigned Count() const;
    void ResolveHelicopterContacts(std::span<car::NativeDrivingVehicle* const>,const car::NativeDrivingVehicle* player);
    // Separate aircraft owner; never indexed as a road vehicle or siren.
    const NativePoliceHelicopterState& Helicopter() const;
    unsigned Revision() const;
    bool PursuitActive() const;
    // AttachTargetVehicle invokes471BF0 synchronously before pursuit resets.
    void SetPursuitCameraRequest(void* context,void(*request)(void*));
    const car::NativeDrivingVehicle* PursuitTarget(unsigned index) const;
    int PursuitSoundPhase() const;
    audio::NativePoliceDispatchInput DispatchSpeechInput(const car::DrivingState&);
    bool DispatchSpeechStatus(unsigned id);
    void AdvancePerpSpeechClock(float scaledStep, float unscaledStep);
    float Perp911CallTime() const;
    const attrib::NativeAttributeAccess& DispatchSpeechAttributes() const;
    float Heat() const;
    int SirenMarker(unsigned index) const;
    float SirenLevel(unsigned index) const;
    bool IsPursuing(unsigned index) const;
    const NativePursuitSnapshot& Pursuit() const;
    bool TakeOutcome(NativePursuitSnapshot&);
    void EnterSafehouse();
    void SetInfractionReporting(bool allowed);
    void ReportInfraction(unsigned kind);
    // MBreakerStopCops: capture the authored centre/radius and simulation deadline.
    void QueueBreakerZone(const float* centre,float radius,float duration);
    void ReportPropertyDamage(int amount,bool sourceOwnerMissing,bool directPlayerContact);
    // AIPerpVehicle4299B0: damage each real cop once, beyond normal speed4.
    void ReportPlayerCollisions(const car::NativeDrivingVehicle& player,
                                std::span<car::NativeDrivingVehicle* const> traffic);
    const frontend::native::NativePlayerCarRide& Ride(unsigned) const;
    const car::DrivingState& State(unsigned) const;
    std::vector<NativeRoadblockProp> TakeRoadblockProps();
    std::vector<unsigned> TakeRemovedRoadblockProps();
    void ReportSpikeHit(unsigned identity);
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    void* pursuitCameraContext_=nullptr;
    void(*pursuitCameraRequest_)(void*)=nullptr;
};
}
