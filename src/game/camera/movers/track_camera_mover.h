#pragma once
#include <cstddef>
#include <cstdint>
#include "core/original.h"
namespace nfs::camera {
struct TrackCameraPoint { volatile unsigned words[4]; };
// Native 46B6B0 consumes this channel prefix. The range words retain their
// existing raw representation; only the sample pointer and phase are named.
struct TrackCameraChannel {
    TrackCameraPoint* volatile samples;
    unsigned char unk_04[0x0c];
    volatile unsigned ranges[16];
    TrackCameraPoint points[4];
    volatile unsigned phase;
};
#if defined(__i386__)
static_assert(sizeof(TrackCameraChannel) == 0x94);
static_assert(offsetof(TrackCameraChannel, points) == 0x50);
static_assert(offsetof(TrackCameraChannel, phase) == 0x90);
#endif
#if defined(__x86_64__)
// Borrow the actual owner fields used at original +20 and +50.
struct TrackCameraTargetView {
    const float* position;
    const float* matrix;
    const volatile unsigned* anchorId;
    // The target anchor's last CameraAnchor_GetPov4713C0 publication (+C8).
    const volatile unsigned* pointOfView = nullptr;
};
#endif
// Kind7; native table894D60 and Action48543C's allocation290.
struct __attribute__((may_alias)) TrackCameraMover {
    volatile std::uintptr_t table;
#if defined(__x86_64__)
    unsigned char unk_08[8];
    volatile unsigned kind;
    volatile unsigned recordIndex;
    volatile unsigned active;
    unsigned char unk_1c[4];
#else
    unsigned char unk_04[0x18];
#endif
    void* volatile renderer;
    unsigned char unk_20[0x60];
    TrackCameraChannel lens;
    unsigned char unk_114[0x0c];
    TrackCameraChannel eye;
    unsigned char unk_1b4[0x0c];
    TrackCameraChannel aim;
    void* volatile target;
    volatile unsigned roll;
    volatile unsigned unk_25c;
    volatile unsigned rollTarget;
    volatile unsigned rollVelocity;
    volatile unsigned unk_268[5];
    volatile unsigned trackRate;
    volatile unsigned short rollMode;
    volatile unsigned short trackMode;
    volatile unsigned char publishRoll;
    volatile unsigned char enabled;
    unsigned char unk_286[0x0a];

    TrackCameraMover* Construct(unsigned recordIndex, void* const volatile& actualTarget,
        const volatile unsigned char& actualPublishRoll);
    void Destroy();
    static TrackCameraMover* DeleteArgument(TrackCameraMover*, const volatile unsigned& actualFlags);
    void StartTrack();
    void UpdateArgument(const volatile unsigned& actualStep);
    std::uintptr_t TargetWord() const { return reinterpret_cast<std::uintptr_t>(target); }
    unsigned char Enabled() const { return enabled; }
private:
    struct Construction;
    struct StartState;
    struct FrameState;
    static void ConstructBody(void*);
    static void UnwindConstruction(void*);
    void InitializeRanges(Construction&);
    void SeedTrackPoints(StartState&);
    void PlaceTrackEyes(StartState&);
    void ConfigureLensAndRoll(StartState&);
    void FinishTrackStart(StartState&);
    void SampleChannels(FrameState&);
    void PublishLens(FrameState&);
    void BuildViewAndDistance(FrameState&);
    void SettleRollAndSubmit(FrameState&);
};
#if defined(__i386__)
static_assert(sizeof(TrackCameraMover) == 0x290);
static_assert(offsetof(TrackCameraMover, renderer) == 0x1c);
static_assert(offsetof(TrackCameraMover, lens) == 0x80);
static_assert(offsetof(TrackCameraMover, eye) == 0x120);
static_assert(offsetof(TrackCameraMover, aim) == 0x1c0);
static_assert(offsetof(TrackCameraMover, target) == 0x254);
static_assert(offsetof(TrackCameraMover, roll) == 0x258);
static_assert(offsetof(TrackCameraMover, rollTarget) == 0x260);
static_assert(offsetof(TrackCameraMover, rollVelocity) == 0x264);
static_assert(offsetof(TrackCameraMover, trackRate) == 0x27c);
static_assert(offsetof(TrackCameraMover, rollMode) == 0x280);
static_assert(offsetof(TrackCameraMover, enabled) == 0x285);
#endif
void* __attribute__((noipa,optimize("no-optimize-sibling-calls"))) NFS_THISCALL
ConstructTrackCameraMover(void*, unsigned recordIndex, void* target, unsigned publishRoll);
}  // namespace nfs::camera
