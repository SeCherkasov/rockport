#pragma once
#include "game/car/vehicles/driving_sound_wheels.h"

#include <array>
#include <optional>
#include "game/car/vehicles/driving_sound_engine.h"
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <span>
#include <vector>

namespace nfs::world { struct WorldQueryScene; class NativeTrackCollision; }
namespace nfs::attrib { class NativeDrivingAttributes; }
namespace nfs::render { struct VehicleFlareHistory; }
namespace nfs::ai { struct SimpleVehiclePhysicsQueries; }
namespace nfs::input::native { struct DrivingFrame; }
namespace nfs::car {
struct WorldCollisionEvent;
struct ShiftEventPayload;
struct NativeCollisionBody;

using DrivingMatrix = std::array<float, 16>;
// Physics frame: X right, Y up, Z forward. Matrices are row-major with
// translation in elements 12..14, matching RigidBodyState::basis.
struct DrivingPose {
    DrivingMatrix transform{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    std::array<float, 3> velocity{};
};
// Live IBody inputs used by road avoidables (775BE0), before published render state.
struct DrivingAvoidanceSnapshot {
    DrivingMatrix matrix{};
    std::array<float,3> velocity{},extent{};
    float speed=0;
};
struct DrivingControls {
    float throttle = 0;
    float brake = 0;
    float steering = 0; // -1 left, +1 right
    float handbrake = 0;
    bool nitrous = false;
    int shift = 0;
};
class DrivingControlTask {
public:
    virtual bool Drive(float seconds, DrivingControls& controls, std::string& error)=0;
protected:
    ~DrivingControlTask()=default;
};
struct DrivingWorld {
    const world::WorldQueryScene* scene = nullptr;
    world::NativeTrackCollision* collision = nullptr;
    // PVehicle680840's real HeightAtPoint gate, before safety CARP extras.
    bool HasDetailedGround(const float position[3]) const;
};
enum class DrivingSuspension { Racer, Simple };
struct DrivingParameters { float maxSpeed=0,minGrip=0,maxGrip=0,steeringPeriod=0; };
// CDActionDrive472D53..472F33: read-only live camera shake inputs.
struct DrivingCameraShakeInputs {
    std::array<float,2> surface{};
    bool nitrous=false, braking=false, nearRedline=false;
    bool groundContact=false;
    float lean=0;
};
struct DrivingSkidWheel {
    bool grounded=false;
    float lateral=0,forward=0,width=0;
};
struct DrivingState {
    DrivingMatrix body{};
    // Physical wheel centres, steer and spin. Mesh width, diameter, camber and
    // the model-to-physics basis remain the geometry owner's responsibility.
    std::array<DrivingMatrix, 4> wheels{};
    std::array<DrivingMatrix, 4> brakes{};
    std::array<std::array<float,3>,4> wheelAnchors{};
    // Authored collision-root pivot, in the physics basis (6684D0).
    std::array<float,3> modelPivot{};
    std::array<float, 3> velocity{};
    std::array<float, 3> angularVelocity{};
    float speed = 0;
    float speedometer = 0;
    float nitrousCharge = 0;
    bool nitrousActive = false;
    float heading = 0;
    float rpm = 0;
    int gear = 0;
    unsigned loadedWheels = 0;
    bool airborne = true;
    unsigned lightFlags = 0;
    // SoundCar694160 / ISuspension28 and24, in native FL FR RL RR order.
    // Keep these publications after the existing render/debug fields.
    std::array<float,4> soundCompression{};
    std::array<bool,4> soundGrounded{};
};
class NativeDrivingVehicle {
public:
    NativeDrivingVehicle();
    ~NativeDrivingVehicle();
    NativeDrivingVehicle(const NativeDrivingVehicle&) = delete;
    NativeDrivingVehicle& operator=(const NativeDrivingVehicle&) = delete;
    bool Initialize(const std::filesystem::path& root, std::uint32_t carCollectionKey,
                    const DrivingPose& spawn, std::string& error,std::string_view modelName={},
                    std::span<const unsigned> upgrades={}, bool traffic=false,
                    DrivingSuspension suspension=DrivingSuspension::Racer);
    bool Initialize(const std::filesystem::path&,std::uint32_t,const DrivingPose&,std::string&,
                    std::string_view,std::span<const unsigned>,bool,DrivingSuspension,std::span<const float> startupShares);
    void Step(float dt, const DrivingControls&, const DrivingWorld&);
    bool StepWithDriver(float dt, DrivingControls&, const DrivingWorld&, DrivingControlTask&, std::string& error);
    // AIVehicle422780: offscreen mode2 updates the same physical body through
    // navigation. The next ordinary Step resumes detailed physics in place.
    void StepSimplePhysics(float dt,unsigned targetSpeedWord,std::span<const unsigned,3> destination,
                           ai::SimpleVehiclePhysicsQueries&,const DrivingWorld&);
    bool SimplePhysicsActive() const;
    float SuspensionRideHeight(unsigned wheel) const;
    // SuspensionSpline's live collision/vertical step, before 691110 placement.
    void StepScripted(float dt,const DrivingWorld&);
    // SetAnimating686410(false): retain the body/input and resume its owner.
    void StepUnanimated(float dt,const DrivingWorld&);
    void SetPlayerSettings(bool manualTransmission,bool stabilityControl);
    void SetHumanDriver(bool human);
    // PVehicle688110/669050: ordinary race staging, independent of wheel contact.
    void SetStaging(bool enabled);
    // SimSystem dynamics precede ordinary driving controls and wheel forces.
    bool BeginDrivingStep(float seconds,const DrivingWorld&);
    // Human4291C0 / EEnableAIPhysics638040: change the live suspension only.
    void SetPlayerAIControl(bool enabled);
    bool PlayerAIControlled() const;
    // PVehicle670210: match physical velocity, wheel speed, and racer RPM.
    void SetSpeed(float metresPerSecond);
    void SetDriveGear(unsigned originalGear);
    void FetchPlayerControls(const input::native::DrivingFrame&,DrivingControls&,bool afterDynamics=false);
    bool IsReversing() const;
    unsigned DriveGear() const;
    bool SabotageEngine(float delay);
    bool EngineBlown() const;
    bool HasInduction() const;
    bool VisualNitrousActive() const;
    float InductionPressure() const;
    void EnableDragster(bool enabled,bool human=true);
    void SetTunings(std::span<const float,7> values);
    void ClearTunings();
    void StepDragLaunch(float dt,const DrivingControls&,const DrivingWorld&);
    bool DragsterEnabled() const;
    float DragsterHeat() const;
    float DragsterRpmFraction() const;
    unsigned DragsterShiftGrade() const;
    unsigned DragsterLastShiftGrade() const;
    std::span<const ShiftEventPayload> ShiftEvents() const;
    bool DragsterTotalled() const;
    bool EnableCopDamage(std::string& error);
    void SetDamageObserver(const float* cameraPosition);
    float MechanicalDamage() const;
    // DamageRacer68CD40 gates both player and AI; base traffic/cop visuals do not.
    void SetVisualDamageEnabled(bool);
    unsigned RawZoneDamage() const;
    unsigned ZoneDamage() const;
    // Damageable.slot1C (69C540): explicit gameplay destruction.
    void TotalCopDamage();
    bool IsDestroyed() const;
    // SpikeStrip6A4C80 tests individual grounded wheels before Puncture69C730.
    bool WheelGrounded(unsigned) const;
    // DrawCarRenderService's real detailed-racer wheel telemetry.
    DrivingSkidWheel SkidWheel(unsigned) const;
    std::optional<DrivingSoundWheels> SoundWheels(const world::NativeTrackCollision*) const;
    float WheelRadius(unsigned) const;
    unsigned WheelDamage(unsigned) const;
    bool PunctureWheel(unsigned);
    bool GameBreakerRejected(unsigned query)const;
    void SetGameBreaker(bool enabled);
    void BindGameBreakerCharge(void* owner,void(*charge)(void*,float));
    const std::array<float,3>& HalfExtents() const;
    DrivingAvoidanceSnapshot AvoidanceSnapshot() const;
    bool Reset(const DrivingPose&,std::string& error);
    unsigned PenetrationSourceWord() const;
    void CompleteManualReset();
    bool PlaceOnGround(const DrivingWorld&,std::string& error);
    // RaceStartPositions60AA50 -> RacerInfo5E96D0: restore the saved
    // position/heading and scalar speed on the existing physical owner.
    bool RestoreStartPosition(const DrivingPose&,float speed,const DrivingWorld&,std::string& error);
    // NisCarControl 691110: snap through ground placement once, then retain
    // the live vertical motion while the animation supplies X/Z and yaw.
    bool SetScriptedPose(const DrivingMatrix&,bool snap,float seconds,
                         const DrivingWorld&,std::string& error);
    static unsigned ResolveContacts(std::span<NativeDrivingVehicle* const>,
                                    std::vector<NativeDrivingVehicle*>* firstCarContacts=nullptr);
    NativeCollisionBody ContactBody();
    bool ResolveContact(NativeCollisionBody);
    std::span<const WorldCollisionEvent> CollisionEvents() const;
    std::uintptr_t CollisionIdentity() const;
    const DrivingState& State() const;
    // Per-instance visual history survives shared traffic model renderers.
    render::VehicleFlareHistory& FlareHistory() const;
    DrivingMatrix CameraAnchorFrame() const;
    DrivingCameraShakeInputs CameraShakeInputs(const world::NativeTrackCollision*) const;
    // CDActionIce retains every component of the rigid body's centre offset.
    DrivingMatrix CinematicAnchorFrame() const;
    const DrivingParameters& Parameters() const;
    const attrib::NativeDrivingAttributes& Attributes() const;
    std::optional<DrivingSoundEngine> SoundEngine() const;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace nfs::car
