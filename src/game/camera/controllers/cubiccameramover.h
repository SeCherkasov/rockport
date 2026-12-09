#pragma once

#include "core/original.h"
#include <cstddef>
#include <cstdint>

namespace nfs::camera {

struct CameraMotionCurve;
struct CameraMotionCurves3;
struct CameraReceiverRecord;
struct CameraReceiverTuning;
struct CameraReceiverFrame;
struct CubicCameraReceiverRuntime;
struct CubicCameraFrameRuntime;
struct CubicCameraConstructionArguments;
struct CubicCameraConstructionFrame;

// CubicCameraMover prefix used by the accepted frame owner and receiver
// preparation. The constructor at 481BD0 also fills this prefix; derived
// allocation size is not asserted here.
// Further fields are from the bodies at 0x004741E0, 0x00481BD0, 0x0047CDD0,
// 0x0047CF00.
struct __attribute__((may_alias)) CubicCameraMover {
    unsigned char pad_0[0x10];
    int field_10;
    unsigned char pad_14[8];
    void* field_1c;
    unsigned char pad_20[0x60];
    union { void* field_80; void* volatile receiverAnchor; };
    union { void* field_84; CameraMotionCurve* volatile rollReceiver; };
    union { void* field_88; CameraMotionCurves3* volatile eyeReceiver; };
    union { void* field_8c; CameraMotionCurves3* volatile lookReceiver; };
    union { void* field_90; CameraMotionCurves3* volatile aimReceiver; };
    union { void* field_94; CameraMotionCurves3* volatile upReceiver; };
    union { unsigned field_98; volatile unsigned requestedPov; };
    union { unsigned field_9c; volatile unsigned currentPov; };
    unsigned char field_a0;
    union { unsigned char field_a1; volatile unsigned char settledPov; };
    union { unsigned char field_a2; volatile unsigned char povTransitionPending; };
    unsigned char field_a3;
    unsigned char field_a4;
    unsigned char pad_a5[3];
    volatile unsigned requestStamp;
    union { int field_ac; volatile unsigned enclosureStamp; };
    int field_b0;
    float field_b4;
    unsigned char pad_b8[0x18];
    float field_d0;
    float field_d4;
    float field_d8;
    float field_dc;
    void* field_e0;
#if defined(__x86_64__)
    CubicCameraReceiverRuntime* receiverRuntime;
    CubicCameraFrameRuntime* frameRuntime;
#endif

    CubicCameraMover* Construct(const CubicCameraConstructionArguments& incoming);
    void Destroy();

    unsigned OutsidePov() const;
    unsigned RenderCarPov() const;
    unsigned InCarPov() const;
    unsigned RequestPovType(unsigned next);
    static unsigned NFS_THISCALL OutsidePovEntry(CubicCameraMover*);
    static unsigned NFS_THISCALL RenderCarPovEntry(CubicCameraMover*);
    static unsigned NFS_THISCALL InCarPovEntry(CubicCameraMover*);
    static unsigned NFS_THISCALL RequestPovTypeEntry(CubicCameraMover*, unsigned)
#if defined(__i386__)
        __attribute__((naked, noipa))
#endif
        ;

    void SetDisableLag(unsigned char disable);
    unsigned LookbackAngle() const;
    void SampleAcceleration(float* result);

    // The ordinary call supplies the physical reply seed explicitly.
    std::uintptr_t ScaleByCurve(float* vector, std::uintptr_t incomingReply = 0);
    static std::uintptr_t NFS_THISCALL ScaleByCurveEntry(CubicCameraMover*, float*)
#if defined(__i386__)
        __attribute__((naked, noipa))
#endif
        ;
    void UpdateFrameArguments(const volatile unsigned& deltaCell);

    void BlendAimRequest(const CameraReceiverRecord* request,
                         const volatile unsigned& actualFinish);
    void BuildReceiverTransform(float* const volatile& actualMatrix);
    void RefreshReceivers(float* const volatile& actualMatrix,
                           const CameraReceiverRecord* record,
                           const CameraReceiverTuning* const volatile& actualTuning,
                           const volatile unsigned& actualFinish);

private:
    static unsigned RequestPovTypeBorrowed(CubicCameraMover*,
        const volatile unsigned& actualNext) __attribute__((noipa));

    static std::uintptr_t ScaleByCurveBorrowed(CubicCameraMover*,
        float* const volatile& actualVector, std::uintptr_t incomingReply)
        __attribute__((noipa, force_align_arg_pointer));

    void InitializeConstructionState(const CubicCameraConstructionArguments&);
    CameraMotionCurves3* AllocateConstructionReceivers(CubicCameraConstructionFrame&);
    void SeedConstructionPose(CubicCameraConstructionFrame&);
    void FinishConstructionPlacement(CubicCameraConstructionFrame&,
                                      const volatile unsigned& actualSettled);
    static void ConstructOperation(void*);
    static void CleanupConstruction(void*);
    static void DestroyOperation(void*);
    static void CleanupDestruction(void*);

    void UpdateReceiverStamps();
    void ResetAimToTarget();
    void PublishRoll(const CameraReceiverRecord* record, bool linked);
    void RewindReceivers(bool linked);
};

#if defined(__i386__)
static_assert(offsetof(CubicCameraMover, field_10) == 0x10);
static_assert(offsetof(CubicCameraMover, field_1c) == 0x1c);
static_assert(offsetof(CubicCameraMover, field_80) == 0x80);
static_assert(offsetof(CubicCameraMover, field_84) == 0x84);
static_assert(offsetof(CubicCameraMover, field_88) == 0x88);
static_assert(offsetof(CubicCameraMover, field_8c) == 0x8c);
static_assert(offsetof(CubicCameraMover, field_90) == 0x90);
static_assert(offsetof(CubicCameraMover, field_94) == 0x94);
static_assert(offsetof(CubicCameraMover, field_98) == 0x98);
static_assert(offsetof(CubicCameraMover, field_9c) == 0x9c);
static_assert(offsetof(CubicCameraMover, field_a0) == 0xa0);
static_assert(offsetof(CubicCameraMover, field_a1) == 0xa1);
static_assert(offsetof(CubicCameraMover, field_a2) == 0xa2);
static_assert(offsetof(CubicCameraMover, field_a3) == 0xa3);
static_assert(offsetof(CubicCameraMover, field_a4) == 0xa4);
static_assert(offsetof(CubicCameraMover, requestedPov) == 0x98);
static_assert(offsetof(CubicCameraMover, currentPov) == 0x9c);
static_assert(offsetof(CubicCameraMover, settledPov) == 0xa1);
static_assert(offsetof(CubicCameraMover, povTransitionPending) == 0xa2);
static_assert(offsetof(CubicCameraMover, requestStamp) == 0xa8);
static_assert(offsetof(CubicCameraMover, field_ac) == 0xac);
static_assert(offsetof(CubicCameraMover, field_b0) == 0xb0);
static_assert(offsetof(CubicCameraMover, field_b4) == 0xb4);
static_assert(offsetof(CubicCameraMover, field_d0) == 0xd0);
static_assert(offsetof(CubicCameraMover, field_d4) == 0xd4);
static_assert(offsetof(CubicCameraMover, field_d8) == 0xd8);
static_assert(offsetof(CubicCameraMover, field_dc) == 0xdc);
static_assert(offsetof(CubicCameraMover, field_e0) == 0xe0);
#endif

// Construction borrows all seven original words; only record is captured
// before the base callback. The four flag words are consumed as bytes.
__attribute__((noipa))
CubicCameraMover* NFS_THISCALL ConstructCubicCameraMover(CubicCameraMover*,
    unsigned record, void* anchor, unsigned mode, unsigned settled,
    unsigned carried, unsigned mirrored, unsigned tag);
void NFS_THISCALL Destroy_474100(void*);

// Legacy entries retain their native packets, including borrowed original
// matrix/finish cells and the tuning cell read after the first callbacks.
__attribute__((noipa, optimize("no-optimize-sibling-calls")))
void NFS_THISCALL BlendCubicCameraAim(CubicCameraMover*,
                                     const CameraReceiverRecord*, unsigned);
__attribute__((noipa, optimize("no-optimize-sibling-calls")))
void NFS_THISCALL BuildCubicCameraTransform(CubicCameraMover*, float*);
__attribute__((noipa, optimize("no-optimize-sibling-calls")))
void NFS_THISCALL RefreshCubicCameraReceivers(CubicCameraMover*, float*,
    const CameraReceiverRecord*, const CameraReceiverTuning*, unsigned);

// The local five-word curve view used by this owner, not a curve allocation.
struct CameraSampleArguments;
struct CameraSampleLocation;
#if defined(__x86_64__)
struct __attribute__((may_alias)) CameraSampleArguments {
    void* volatile result;
    mutable volatile float time;
};
struct CameraSampleLocation { int frame; unsigned count; };
#endif

struct __attribute__((may_alias)) CubicCameraSampleTable {
    unsigned count;
    float first;
    float last;
    float step;
    const float* data;

    void SampleScalar(const CameraSampleArguments& arguments) const;
    void SampleVector2(const CameraSampleArguments& arguments) const;
    void SampleVector3(const CameraSampleArguments& arguments) const;
    void SampleVector4(const CameraSampleArguments& arguments) const;
    void SamplePose(const CameraSampleArguments& arguments) const;

    // Native thiscall fronts borrow both original stack cells.
    static void NFS_THISCALL ReadVector2(void*, void*, float);
    static void NFS_THISCALL ReadVector3(void*, void*, float);
    static void NFS_THISCALL ReadVector4(void*, void*, float);
    static void NFS_THISCALL ReadPose(void*, void*, float);

private:
    CameraSampleLocation Locate(const CameraSampleArguments& arguments) const;
    const void* Frame(unsigned index, unsigned stride) const;
    bool CopyEndpoint(const CameraSampleArguments& arguments,
                      const CameraSampleLocation& location,
                      unsigned stride, unsigned words) const;
};
#if defined(__i386__)
static_assert(sizeof(CubicCameraSampleTable) == 20);
#endif
static_assert(offsetof(CubicCameraSampleTable, data) == 16);

}  // namespace nfs::camera
