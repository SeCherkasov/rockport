#pragma once
#include <array>
#include "game/world/collision/native_scenery_physics.h"
#include <filesystem>
#include <functional>
#include <memory>
#include <span>
#include "game/render/resources/native_scenery_groups.h"
#include "game/car/render/native_vehicle_draw.h"
#include "game/render/lighting/native_sky_phase.h"
#include <string>
namespace nfs::platform::frontend {class Window;}
namespace nfs::world {class NativeTrackCollision;struct WorldQueryScene;}
namespace nfs::car {class NativeRaceCarRenderer;class NativeHelicopterRenderer;class NativeDrivingVehicle;}
namespace nfs::camera {struct CameraFrame;}
namespace nfs::race::native {struct NativeSafehouseZone;}
namespace nfs::render {
class NativeTrackArchive;
class NativeSunFlare;
struct DrivingShadowCaster {
    car::NativeRaceCarRenderer* renderer;
    const car::NativeDrivingVehicle* vehicle;
    unsigned lightFlags=0;
    float blinkOffset=0;
    car::NativeHelicopterRenderer* helicopter=nullptr;
    const car::NativeVehicleMatrix* aircraftPose=nullptr;
    const std::array<float,3>* aircraftPivot=nullptr;
};
// World coordinates and row-vector matrices are shared with the driving
// camera and vehicle renderer. The caller owns frame begin/end/presentation.
class NativeRaceWorld final {
public:
    NativeRaceWorld();
    ~NativeRaceWorld();
    bool Load(platform::frontend::Window&,const std::filesystem::path& root,const float position[3],std::string& error,
              const std::function<bool()>& loadingFrame = {},bool raceActive=false);
    NativeSkyPhase SkyPhase() const;
    void SetSkyPhase(NativeSkyPhase);
    unsigned AmbienceBankAt(const float drivingPosition[3]) const;
    void SetRainChance(float);
    void AdvanceEnvironment(float frameSeconds,float worldSeconds,bool weatherActive=true);
    bool UpdateVehicleEmitters(std::span<const DrivingShadowCaster>,const float eye[3],
                              bool cinematic,const float view[16],std::string&);
    // Stream once for the main camera before its render targets are bound.
    bool SetSafehouseMarkers(std::span<const race::native::NativeSafehouseZone>,bool visible,unsigned careerBin,std::string& error);
    bool PrepareView(platform::frontend::Window&,const float eye[3],std::string& error);
    bool Render(platform::frontend::Window&,const float view[16],const float viewProjection[16],const float eye[3],float projectionScale,std::string& error);
    // Draw authored transient particles after opaque scenery and vehicles.
    bool RenderEffects(platform::frontend::Window&,const float view[16],const float viewProjection[16],std::string& error);
    bool RenderRain(platform::frontend::Window&,const camera::CameraFrame&,const float body[16],
                    const float viewProjection[16],float seconds,bool paused,std::string& error);
    bool RenderRainLens(platform::frontend::Window&,std::string& error);
    bool RenderEnvironment(platform::frontend::Window&,const camera::CameraFrame&,const float focus[3],std::string& error);
    bool RenderEnvironment(platform::frontend::Window&,const camera::CameraFrame&,const float focus[3],
                           std::span<const DrivingShadowCaster>,std::string& error,NativeSunFlare* sun=nullptr,unsigned requestedCameraMode=1);
    // PC view3, produced before the main view and composited after treatment.
    bool RenderRearView(platform::frontend::Window&,const camera::CameraFrame&,const float anchor[16],
                        std::span<const DrivingShadowCaster> cars,std::string& error);
    bool DrawRearView(platform::frontend::Window&,std::string& error);
    // Xbox CubemapRVM100340D0 samples EnvironmentTexture through car/rvm.
    bool DrawXboxRearView(platform::frontend::Window&,std::string& error);
    unsigned NeighbourhoodName(const float position[3]) const;
    void* EnvironmentTexture() const;
    car::NativeVehicleLighting VehicleLighting(const TextureArchive* sharedTextures=nullptr) const;
    // Global shader resources outlive this world and are not copied per mesh.
    void SetSharedTextures(const TextureArchive&);
    // All active racers, simulation XYZ. Call before their physics steps.
    // Distant participants request collision only, independently of the camera.
    bool UpdateCollisionPositions(std::span<const std::array<float,3>> positions,std::string& error);
    bool SetSceneryGroups(std::span<const NativeSceneryGroupRequest>,std::string& error);
    bool LeaveRace(std::span<const NativeSceneryGroupRequest> binBarriers,std::string& error);
    bool DisableSceneryGroup(std::string_view,std::string& error);
    bool SpawnRoadblockProp(platform::frontend::Window&,unsigned identity,const std::string& resource,
        unsigned collectionKey,const std::array<float,16>& pose,bool spikes,std::string& error);
    void RemoveRoadblockProps(std::span<const unsigned> identities);
    std::span<const unsigned> SpikeHits()const;
    bool StepSceneryPhysics(float,std::span<car::NativeDrivingVehicle* const>,std::string&);
    world::NativeSceneryBodyCounts SceneryBodyCounts() const;
    void UpdateSkidMarks(std::span<car::NativeDrivingVehicle* const>);
    void ObserveSkidRender(const car::NativeDrivingVehicle&,const float eye[3]);
    bool RestoreRaceScenery(platform::frontend::Window&,std::string&);
    std::span<const world::NativeSceneryContact> SceneryContacts() const;
    std::span<const world::NativeSceneryRaceNis> SceneryRaceNisEvents() const;
    float LastGameplayMoment() const;
    std::span<const world::NativeSceneryMomentStream> SceneryMomentStreams() const;
    std::span<const world::NativeSceneryBreakerZone> SceneryBreakerZones() const;
    bool TakeFirstViewAfterLoad();
    bool Loaded() const;
    bool InTunnelStrict() const;
    const float* SunDirection() const;
    const NativeTrackArchive* Archive() const;
    world::NativeTrackCollision* Collision();
    const world::WorldQueryScene* Scene() const;
    void Release();
private:
    bool RenderView(platform::frontend::Window&,const float view[16],const float viewProjection[16],const float eye[3],float projectionScale,bool environment,std::string& error,bool reflectionScenery=true,bool roadReflection=false);
    struct State;
    std::unique_ptr<State> state_;
};
}
