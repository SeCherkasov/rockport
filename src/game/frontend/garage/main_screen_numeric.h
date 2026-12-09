#pragma once
#include "game/camera/controllers/camera_transition_state.h"
#include "game/frontend/garage/car_display_pose.h"
#include <cstddef>
namespace nfs::frontend {
// The attribute base is an external numeric record, with no runtime pointers.
struct GarageCameraRecord {
    unsigned char unk_00[0x1c];
    volatile unsigned before;
    volatile float countdown;
    volatile unsigned second;
    unsigned unk_28;
    volatile float auxiliary[3];
    unsigned unk_38;
    volatile unsigned positionX;
    unsigned unk_40;
    volatile unsigned first;
    volatile unsigned after;
    unsigned unk_4c;
    volatile float positionY;
    volatile float positionZ;
    unsigned short unk_58;
    volatile unsigned char inputEnabled;
    unsigned char unk_5b;
};
static_assert(sizeof(GarageCameraRecord)==0x5c);
static_assert(offsetof(GarageCameraRecord,positionY)==0x50);
struct GarageCameraLease {
    void* owner[5]{};
    const volatile GarageCameraRecord* record=nullptr;
};
// Acquired collections must remain live until Release; every successful
// acquisition owns one credit, including a missing/default attribute base.
struct GarageMainRuntime {
    virtual ~GarageMainRuntime() = default;
    virtual void RefreshPendingCar(void* screen) = 0;
    virtual void DrainInputAxes(void* screen) = 0;
    virtual bool CollectionKeys(int variant, unsigned& selected, unsigned& base) = 0;
    virtual void Acquire(unsigned key, GarageCameraLease&) = 0;
    virtual void Release(GarageCameraLease&) = 0;
    virtual void NotifyPreviewFrame() = 0;
    virtual void ReloadResources(void* screen) = 0;
};
struct GarageMainPose {
    CarDisplayPoseRig rig;
    const volatile unsigned& blocked;
    CarDisplayPoseRuntime& runtime;
    CarDisplayPoseGlobals globals;
};
struct GarageMainNumeric {
    void* screen;
    const volatile unsigned& firstAxis;
    const volatile unsigned& secondAxis;
    const volatile unsigned& pairedAxis;
    volatile int& countdown;
    const volatile unsigned char& paused;
    volatile unsigned char& inputEnabled;
    volatile unsigned char& presetPending;
    volatile unsigned char& transitionPending;
    const volatile unsigned& presetKey;
    const volatile unsigned char& posesPending;
    volatile unsigned& collectionKey;
    const volatile int& variant;
    camera::CameraTransitionState& camera;
    GarageMainPose pose;
    GarageMainRuntime& runtime;
    bool UpdateIdleCountdown();
    void RefreshCameraCollection(bool fresh);
    void Update();
};
} // namespace nfs::frontend
#if defined(__i386__)
namespace nfs::frontend { GarageMainRuntime& LegacyGarageMainRuntime(); }
#endif
