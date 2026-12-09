#pragma once

#include "game/camera/controllers/cameramover.h"
#include "game/camera/controllers/camera_motion_curves.h"
#include <cstddef>

namespace nfs::camera {

// Native kind 0x10, table 894DA8. The two words at 80/84 are retained
// without assigning meanings not established by the lifecycle/control bodies.
struct __attribute__((may_alias)) CopViewCameraMover {
    union { volatile unsigned table; unsigned field_0; };
    unsigned char unknown04[0x18];
    union { void* volatile camera; void* field_1c; };
    unsigned char unknown20[0x60];
    union { void* volatile unknown80; void* field_80; };
    union { void* volatile unknown84; void* field_84; };
    union { CameraMotionCurve* volatile lens; void* field_88; };
    union { CameraMotionCurves3* volatile eye; void* field_8c; };
    union { CameraMotionCurves3* volatile look; void* field_90; };

    CopViewCameraMover* Construct(const volatile unsigned& recordIndex,
        void* const volatile& actual80, void* const volatile& actual84);
    void Destroy();
    void Update(void* const volatile& actualStep);

    static void ConstructBody(void*);
    static void UnwindConstruction(void*);
private:
    void SeedChannels();
    void RestoreChannelValues();
    void StepChannels(void*);
    struct FrameState;
    void PrepareFrames(FrameState&);
    void BuildAndPublishFrame(void*, FrameState&);
};
static_assert(sizeof(CopViewCameraMover) == 0x94);
static_assert(offsetof(CopViewCameraMover, camera) == 0x1c);
static_assert(offsetof(CopViewCameraMover, unknown80) == 0x80);
static_assert(offsetof(CopViewCameraMover, unknown84) == 0x84);
static_assert(offsetof(CopViewCameraMover, lens) == 0x88);
static_assert(offsetof(CopViewCameraMover, eye) == 0x8c);
static_assert(offsetof(CopViewCameraMover, look) == 0x90);

__attribute__((naked, noipa)) CopViewCameraMover* NFS_THISCALL
ConstructCopViewCameraMover(CopViewCameraMover*, unsigned, void*, void*);
__attribute__((naked, noipa)) void NFS_THISCALL
UpdateCopViewCameraMover(CopViewCameraMover*, void*);
void NFS_THISCALL DestroyCopViewCameraMover(CopViewCameraMover*);
__attribute__((naked, noipa)) CopViewCameraMover* NFS_THISCALL
DeleteCopViewCameraMover(CopViewCameraMover*, unsigned);

}  // namespace nfs::camera
