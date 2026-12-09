#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>

namespace nfs::car {struct DrivingCameraShakeInputs;class NativeDrivingVehicle;}
namespace nfs::ai {class NativePolicePopulation;}
namespace nfs::world { struct WorldQueryScene; }
namespace nfs::nis {struct NativeActivityCameraFrame;}
namespace nfs::camera {
struct CameraFrame;
struct NativePursuitCameraAdmission;

// Native simulation body: row vectors, X right / Y up / Z forward.
// Output matrices use the renderer's row-vector convention, with no scene
// axis conversion left to the car or scenery renderer.
class NativeDrivingCamera final {
public:
    NativeDrivingCamera();
    ~NativeDrivingCamera();
    bool Load(const std::filesystem::path& dataRoot, std::uint32_t vehicleKey,
              unsigned mode, std::string& error);
    bool Select(unsigned mode, std::string& error);
    bool Available(unsigned mode) const;
    bool Cycle(std::string& error);
    void LookBack(bool enabled);
    bool LookingBack() const;
    void Reset();
    void ReturnFromScene();
    // Transmission speedometer at redline in top gear, in metres/second.
    void SetSpeedRange(float metresPerSecond);
    void SetTunnel(bool inTunnel);
    void StartDrivePulse();
    void SetSimulationTimeScale(float scale);
    void SetShakeSource(const car::DrivingCameraShakeInputs&);
    bool PrimaryBlendActive() const;
    bool RequestPursuitCamera(const NativePursuitCameraAdmission&,void*,void(*)(void*));
    void AdvancePursuitDirector(float cameraSeconds,bool gameBreaker,bool driveActive);
    void SuspendPursuitCamera();
    bool PursuitCameraActive() const;
    bool PursuitCameraHudHidden() const;
    unsigned PursuitMoverKind() const;
    bool UpdatePursuitCamera(float cameraSeconds,const float body[16],
        const car::NativeDrivingVehicle&,const ai::NativePolicePopulation&,
        unsigned width,unsigned height,const world::WorldQueryScene&);
    float AdvanceSimulationTimeScale(float cameraSeconds);
    void Update(float seconds, const float body[16], const float velocity[3],
                unsigned width, unsigned height,
                const world::WorldQueryScene* collision = nullptr);
    void PublishSceneCamera(const nis::NativeActivityCameraFrame&,float seconds,
                            unsigned width,unsigned height);
    const std::array<float,16>& View() const;
    const std::array<float,16>& ViewProjection() const;
    const std::array<float,3>& Eye() const;
    float ProjectionScale() const;
    const CameraFrame& Frame() const;
    bool RenderCar() const;
    unsigned Mode() const;
    unsigned AudioTargetPointOfView() const;
private:
    struct State;
    std::unique_ptr<State> state_;
};
}
