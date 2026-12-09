#pragma once

#include <array>
#include <memory>
#include <string>

namespace nfs::world { struct WRoadNav; }
namespace nfs::car { class NativeDrivingVehicle; }
namespace nfs::ai {
namespace race_avoidance {struct Input;}

struct NativeRaceDriverBody {
    std::array<float,16> matrix{};
    float speed = 0;
    bool airborne = false;
    float signedSpeed = 0;
};
struct NativeRaceDriverTarget {
    std::array<float,3> position{};
    float curvature = 0;
    bool stopped = false;
    bool navigationStopped = false;
};
struct NativeRaceDriverTuning {
    float maximumSpeed, minimumGrip, maximumGrip;
    float skill, strength;
    float potentialAcceleration;
    // Existing steering interface period, in turns at full steering lock.
    float steeringPeriod;
};
struct NativeRaceDriverInput {
    float throttle = 0, brake = 0, handbrake = 0, steer = 0;
};

struct NativeRacePursuitTarget {
    world::WRoadNav* navigation=nullptr;
    std::array<float,3> position{},goal{},leader{},turn{};
    float speed=0;
};
// Human42F140 owns a third navigator, distinct from CurrentRoad/FutureRoad.
void UpdateNativeHumanDrivingNavigation(world::WRoadNav&,const NativeRaceDriverBody&);

// Goal/action decisions use the AI clock; pedals keep the physics step.
struct NativeAiActionClock {
    float progress = 0;
    void SetPhase(float phase);
    float Advance(float physicsStep, unsigned refreshRate = 60);
};

// AIPursuit's separate, rendered-frame task (InitializeTaskStorage).
struct NativeAiFormationClock {
    float progress = 0;
    float accumulated = 0;
    float Advance(float scaledFrameElapsed, float unscaledFrameElapsed);
};

// Owns the original controller histories.
// Actual car motion belongs to the
// same vehicle physics as the player. Targets come from the live road owner.
class NativeRaceDriver final {
public:
    NativeRaceDriver();
    ~NativeRaceDriver();
    NativeRaceDriver(const NativeRaceDriver&) = delete;
    NativeRaceDriver& operator=(const NativeRaceDriver&) = delete;
    // actionElapsed=0 holds the action while the physics controls advance.
    // A negative value retains the caller's single-rate update.
    NativeRaceDriverInput Update(float elapsed, const NativeRaceDriverBody&,
                                const NativeRaceDriverTarget&, const NativeRaceDriverTuning&,
                                car::NativeDrivingVehicle&,float actionElapsed=-1.f);
    // AIActionRace428720 runs while its vehicle is staged. Publish its
    // action target and ordinary PID controls; physical stepping stays with its owner.
    NativeRaceDriverInput PrepareRaceStart(float elapsed,const NativeRaceDriverBody&,
                          const NativeRaceDriverTarget&,const NativeRaceDriverTuning&,
                          car::NativeDrivingVehicle&,float actionElapsed);
    // OnDriving408690 keeps steering/reverse/PID at the detailed physics rate,
    // even while the 30 Hz race action retains its previous target.
    NativeRaceDriverInput DriveHeldAction(float elapsed,const NativeRaceDriverBody&,
                          car::NativeDrivingVehicle&,bool staging);
    NativeRaceDriverInput DriveTarget(float elapsed,const NativeRaceDriverBody&,
                                const NativeRaceDriverTarget&,float desiredSpeed,
                                const NativeRaceDriverTuning&,car::NativeDrivingVehicle&,
                                float actionElapsed=-1.f);
    // Borrows the road owner's native bindings and authored route path.
    bool Navigate(world::WRoadNav&, const NativeRaceDriverBody&,
                         NativeRaceDriverTarget&, std::string& error,
                         const race_avoidance::Input* avoidables=nullptr);
    void ResetRecoveredNavigation(world::WRoadNav&);
    void BeginRoadAction(const NativeRaceDriverBody&);
    bool InitializePursuit(const car::NativeDrivingVehicle&,std::string&);
    void SetPursuitTarget(const NativeRacePursuitTarget*);
    float LookAhead() const;
    float LookAhead(float speed) const;
    float SpeedLimit() const;
    // AIVehicle+84 is also consumed by UpdateSimplePhysics422780.
    unsigned TargetSpeedWord() const;
private:
    struct State;
    std::unique_ptr<State> state_;
};
} // namespace nfs::ai
