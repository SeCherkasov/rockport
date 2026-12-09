#pragma once
#include "game/camera/controllers/cubiccameramover.h"
#include "game/camera/controllers/camera_collision.h"
#include "game/camera/views/frame_publication.h"

namespace nfs::camera {
// The selected records and authored curves are borrowed from the camera owner.
// Effects are mandatory: their implementation owns the actual shake request,
// oscillator and attribute services, rather than a default empty callback.
struct CubicCameraFrameEffects {
    virtual bool Ready() = 0;
    virtual const CameraReceiverRecord* SelectPov(void* anchor, unsigned mode) = 0;
    virtual void PushAcceleration(void* receiver, const float* acceleration) = 0;
    virtual void Impact(int kind, float* frame) = 0;
    virtual void Scaled(CubicCameraMover&, float* frame, float scale, unsigned clock) = 0;
    virtual bool InTunnel(int kind) = 0;
    virtual void Radial(CubicCameraMover&, float* frame, float amount, bool enabled) = 0;
    virtual void Prepare(CubicCameraMover&, float* frame, void* anchor, unsigned firstScale,
                         unsigned tailScale) = 0;
    virtual ~CubicCameraFrameEffects() = default;
};
struct CubicCameraFrameRuntime {
    CubicCameraFrameEffects& effects;
    const CubicCameraSampleTable* poses;
    const float* sideCurve;
    const float* verticalCurve;
    const float* swayCurve;
    const float* scaledShake;
    const float* radialShake;
    const unsigned* firstShake;
    const unsigned* tailShake;
    const volatile unsigned char& race41;
    const volatile int& raceOverride;
    const volatile unsigned char& race42;
    const volatile int& basisOverride;
    const volatile float& accelerationThreshold;
    const volatile unsigned& clock;
    FramePublicationEnvironment& publication;
    // Required when the selected POV follows the subject (kinds 2..6).
    EyePlacementContext* eye;
    GroundSettlementHistory* groundHistory;
    ClearanceScene* const volatile* clearanceScene;
};
unsigned short CubicCameraProjectionAngle(unsigned short receiverAngle);
void NFS_THISCALL Update_47d3c0(void*, float);
} // namespace nfs::camera
