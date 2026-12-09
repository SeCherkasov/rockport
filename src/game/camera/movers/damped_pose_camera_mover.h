#pragma once

#include <cstddef>
#include "core/original.h"
#if defined(__x86_64__)
#include "game/camera/views/frame_publication.h"
#endif

namespace nfs::camera {

// Native pose channels use raw word copies during construction. Their x87
// interpretation and rounding belong to the update kernels, not these copies.
struct DampedCameraPoseWords {
    volatile unsigned unk_00;
    volatile unsigned heading;
    volatile unsigned rigValue;
    volatile unsigned roll;
    volatile unsigned lensAngle;
};
struct DampedCameraEyeWords { volatile unsigned x, y, z; };
struct DampedCameraEndpoint {
    DampedCameraPoseWords pose;
    unsigned char unk_14[0xc];
    DampedCameraEyeWords eye;
    unsigned char unk_2c[4];
};

// Descriptive owner name. Table894E90, ctor476870/update4769E0,
// dtor4769D0/scalar47AF00. Only the proven prefix is modeled.
#if defined(__i386__)
struct __attribute__((may_alias)) DampedPoseCameraMover {
    enum class Mode : unsigned { Transition = 0, Spin = 1, Complete = 2 };
    volatile unsigned table;
    unsigned char unk_04[0x18];
    void* volatile renderer;
    unsigned char unk_20[0x60];
    volatile Mode mode;
    unsigned char unk_84[4];
    volatile unsigned unk_88;
    unsigned char unk_8c[4];
    DampedCameraPoseWords pose;
    unsigned char unk_a4[0xc];
    DampedCameraEyeWords eye;
    unsigned char unk_bc[4];
    DampedCameraEndpoint from;
    DampedCameraEndpoint to;
    volatile float rigValueRate;
    volatile float firstChannelRate;
    volatile float headingRate;
    volatile float damping;
    volatile int oscillations;
    volatile float elapsed;
    volatile float duration;

    DampedPoseCameraMover* Construct(unsigned recordIndex);
    void Destroy();
    static DampedPoseCameraMover* DeleteArgument(DampedPoseCameraMover*,
        const volatile unsigned& actualFlags);
    void UpdateArgument(const volatile unsigned& actualStep);

private:
    struct FrameState;
    void CopyInitialEndpoint(DampedCameraEndpoint&);
    void AdvanceTransition(const volatile unsigned&, FrameState&);
    long double DampingWeight(FrameState&) const;
    long double IntegrateSpin(const volatile unsigned&, long double);
    long double BlendSecondaryPose(long double);
    long double BlendPose(long double);
    void BlendEye(FrameState&, long double);
    static void WrapAngle(volatile unsigned&);
    void FinishTransition(const FrameState&);
    unsigned BuildFrameAndReadQuiet(FrameState&);
    void PublishLens();
    void SubmitFrame(FrameState&, const volatile unsigned&);
};

static_assert(sizeof(DampedCameraPoseWords) == 0x14);
static_assert(sizeof(DampedCameraEndpoint) == 0x30);
static_assert(offsetof(DampedPoseCameraMover, renderer) == 0x1c);
static_assert(offsetof(DampedPoseCameraMover, mode) == 0x80);
static_assert(offsetof(DampedPoseCameraMover, unk_88) == 0x88);
static_assert(offsetof(DampedPoseCameraMover, pose) == 0x90);
static_assert(offsetof(DampedPoseCameraMover, eye) == 0xb0);
static_assert(offsetof(DampedPoseCameraMover, from) == 0xc0);
static_assert(offsetof(DampedPoseCameraMover, to) == 0xf0);
static_assert(offsetof(DampedPoseCameraMover, rigValueRate) == 0x120);
static_assert(offsetof(DampedPoseCameraMover, firstChannelRate) == 0x124);
static_assert(offsetof(DampedPoseCameraMover, headingRate) == 0x128);
static_assert(offsetof(DampedPoseCameraMover, damping) == 0x12c);
static_assert(offsetof(DampedPoseCameraMover, oscillations) == 0x130);
static_assert(offsetof(DampedPoseCameraMover, elapsed) == 0x134);
static_assert(offsetof(DampedPoseCameraMover, duration) == 0x138);

void* NFS_THISCALL ConstructDampedPoseCameraMover(void*, unsigned recordIndex);
#else
struct DampedPoseCameraMover {
    enum class Mode : unsigned { Transition = 0, Spin = 1, Complete = 2 };
    CameraFrame* volatile renderer;
    FramePublicationEnvironment& publication;
    const volatile unsigned char& limitsDisabled;
    volatile Mode mode = Mode::Spin;
    volatile unsigned unk_88 = 0;
    DampedCameraPoseWords pose{};
    DampedCameraEyeWords eye{};
    DampedCameraEndpoint from{}, to{};
    volatile float rigValueRate = 0;
    volatile float firstChannelRate = 0;
    volatile float headingRate = 0;
    volatile float damping = 10;
    volatile int oscillations = 2;
    volatile float elapsed = 0;
    volatile float duration = 1;

    DampedPoseCameraMover(CameraFrame& frame, FramePublicationEnvironment& environment,
                          const volatile unsigned char& disableLimits)
        : renderer(&frame), publication(environment), limitsDisabled(disableLimits) {}
    void UpdateArgument(const volatile unsigned& actualStep);
};
#endif

}  // namespace nfs::camera
