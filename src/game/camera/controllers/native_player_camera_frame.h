#pragma once
namespace nfs::camera {
// Player/vehicle/body acquisition remains borrowed from the simulation owner.
struct PlayerCameraFrameServices {
    virtual unsigned PlayerCount() = 0;
    virtual void* Source() = 0;
    virtual void* Vehicle(void* source) = 0;
    virtual void* Body(void* vehicle) = 0;
    virtual void BodyMatrix(void* body, float* output) = 0;
    virtual const float* BodyPosition(void* body) = 0;
    virtual ~PlayerCameraFrameServices() = default;
};
void CaptureNativePlayerCameraFrame(float* result, PlayerCameraFrameServices&);
}  // namespace nfs::camera
