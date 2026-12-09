#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::camera {
struct NISVectorChannel;
struct NISScalarChannel;

// Constructor 0x004846C0 installs 0x00894F70: scalar destructor 0x0047B290
// at +4, update 0x00482EC0 at +8. The native tail extends through +0x12C.
struct __attribute__((may_alias)) NISCameraMover {
    unsigned volatile table;
    unsigned char unk_04[0x18];
    void* volatile renderer;
    unsigned char unk_20[0x60];
    void* volatile carFrame;
    NISVectorChannel* volatile eyeChannel;
    NISVectorChannel* volatile aimChannel;
    NISScalarChannel* volatile rollChannel;
    union { NISScalarChannel* volatile unk_90; NISScalarChannel* volatile integerChannel; };
    NISScalarChannel* volatile lensChannel;
    NISScalarChannel* volatile shakeAmplitude;
    NISScalarChannel* volatile shakeFrequency;
    NISScalarChannel* volatile focusChannel;
    NISScalarChannel* volatile apertureChannel;
    NISScalarChannel* volatile depthChannel;
    NISScalarChannel* volatile scaleChannel;
    NISVectorChannel* volatile smoothingChannel;
    float volatile spanStart;
    float volatile spanEnd;
    int volatile eyeMode;
    int volatile aimMode;
    void* volatile cut;
    unsigned char volatile obstructed;
    unsigned char unk_c9[7];
    float cachedFrame[16];
    float cachedPosition[4];
    float cachedAxis[4];

    static NISCameraMover* ConstructArgument(NISCameraMover*, void*,
        const volatile unsigned& actualFrameCell);
    void InitializeChannels(volatile int& baseCredit);
    void SnapshotFrameAndPrepare(const void*);
    void Destroy();
    void ReleaseChannelsAndResetRenderer();
    static NISCameraMover* NFS_THISCALL DeleteFromStack(NISCameraMover*, unsigned);
    static NISCameraMover* DeleteArgument(NISCameraMover*,
        const volatile unsigned& actualFlags);
    void UpdateArgument(volatile float& actualStep);
    void PrepareCut(const volatile unsigned& actualForce);
    int EvaluateIntegerCurve(const volatile float& actualTime);
    static int NFS_THISCALL EvaluateIntegerCurveEntry(NISCameraMover*, float)
        __attribute__((naked, noipa));

private:
    static int EvaluateIntegerCurveBorrowed(NISCameraMover*, const volatile float&)
        __attribute__((noipa));
    static int EvaluateCubicInteger(NISCameraMover*, const volatile float&)
        __attribute__((naked, noipa));
    static int EvaluateLinearInteger(NISCameraMover*, const volatile float&)
        __attribute__((naked, noipa));
    struct CutTransition;
    bool SelectCut(CutTransition&, const volatile unsigned& actualForce);
    bool SnapshotCutTransition(CutTransition&);
    void LoadCutChannels(CutTransition&);
    void RebaseCutChannels(CutTransition&);
    void SolveCutChannels(CutTransition&);
    void UpdateCutOverlay(CutTransition&);
    struct Frame;
    bool SampleShot(Frame&, volatile float&);
    void BuildCarFrame(Frame&);
    void ApplyPointModes(Frame&, volatile float&);
    void SmoothPoints(Frame&, volatile float&);
    void BuildView(Frame&, volatile float&);
    void ApplyShake(Frame&);
    void KeepEyeClear(Frame&);
    void PublishFocus(Frame&);
    void PublishFrame(Frame&, volatile float&);
};
static_assert(sizeof(NISCameraMover) == 0x130);
static_assert(offsetof(NISCameraMover, renderer) == 0x1c);
static_assert(offsetof(NISCameraMover, carFrame) == 0x80);
static_assert(offsetof(NISCameraMover, eyeChannel) == 0x84);
static_assert(offsetof(NISCameraMover, rollChannel) == 0x8c);
static_assert(offsetof(NISCameraMover, integerChannel) == 0x90);
static_assert(offsetof(NISCameraMover, scaleChannel) == 0xac);
static_assert(offsetof(NISCameraMover, smoothingChannel) == 0xb0);
static_assert(offsetof(NISCameraMover, spanStart) == 0xb4);
static_assert(offsetof(NISCameraMover, eyeMode) == 0xbc);
static_assert(offsetof(NISCameraMover, cut) == 0xc4);
static_assert(offsetof(NISCameraMover, obstructed) == 0xc8);
static_assert(offsetof(NISCameraMover, cachedFrame) == 0xd0);
static_assert(offsetof(NISCameraMover, cachedPosition) == 0x110);
static_assert(offsetof(NISCameraMover, cachedAxis) == 0x120);
void NFS_THISCALL PrepareNISCameraCut(NISCameraMover*, unsigned, unsigned);
}  // namespace nfs::camera
