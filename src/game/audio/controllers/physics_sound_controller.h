#pragma once
#if defined(__x86_64__)
#include "game/audio/controllers/physics_sound_computation.h"
namespace nfs::audio {
struct PhysicsSoundController : PhysicsSoundRuntime {
    void Update(volatile unsigned& stepWord);
    int PackMeasures();
    math::Calculation SmoothedSlip() const;
    void StepScript(float placed, float step);
};
}
#else

#include "game/audio/controllers/sound_controller.h"
#include "game/math/sampling/average.h"
#include <cstddef>

namespace nfs::audio {
// Native table 0x896cf0; factory 0x4c8620 allocates exactly 0xd0 bytes.
struct __attribute__((may_alias)) PhysicsSoundController {
    SoundController base;
    unsigned unk_20;
    unsigned unk_24;
    unsigned unk_28;
    float torqueLevel;
    float configurationRatio;
    unsigned unk_34;
    unsigned unk_38;
    float configurationHead;
    float followedSlip;
    unsigned unk_44;
    float slip;
    float previousSlip;
    float previousWheelSample;
    math::Average wheelAverage;
    float slipTimer;
    unsigned char sliding;
    unsigned char unk_81[3];
    unsigned slideStoppedAt;
    unsigned slideStartedAt;
    unsigned surface;
    unsigned previousSurface;
    void* torqueSpline;
    unsigned startMessage;
    unsigned resetMessage;
    unsigned char scriptRequested;
    unsigned char unk_a1[3];
    unsigned scriptCountdown;
    int scriptIndex;
    unsigned char unk_ac;
    unsigned char unk_ad[3];
    unsigned unk_b0;
    unsigned char unk_b4;
    unsigned char unk_b5[3];
    unsigned scriptState;
    float scriptPosition;
    int scriptCount;
    const void* scriptTable;
    float scriptDuration;
    unsigned scriptCursor;

    PhysicsSoundController* Construct();
    void Destroy();
    PhysicsSoundController* Delete(const volatile unsigned& flags);
    unsigned AttachSource(unsigned* source);
    void* Configure();
    long double SmoothedSlip() const;
    void Update(volatile unsigned& stepWord);
    int PackMeasures();

    // Constructor operations retain separate native base/Average EH credits.
    void InitializeOwnedState();
    void DestroyAverageAndBase();

private:
    void CapturePhysicalState();
    void UpdateSlip(const volatile unsigned& stepWord);
    void UpdateSlidingLatch();
    void FollowSlip();
    void UpdateTorque();
    bool DispatchScript(const volatile unsigned& stepWord);
    void PublishSound(volatile unsigned& stepWord);
};
static_assert(sizeof(PhysicsSoundController) == 0xd0);
static_assert(offsetof(PhysicsSoundController, torqueLevel) == 0x2c);
static_assert(offsetof(PhysicsSoundController, followedSlip) == 0x40);
static_assert(offsetof(PhysicsSoundController, slip) == 0x48);
static_assert(offsetof(PhysicsSoundController, wheelAverage) == 0x54);
static_assert(offsetof(PhysicsSoundController, slipTimer) == 0x7c);
static_assert(offsetof(PhysicsSoundController, sliding) == 0x80);
static_assert(offsetof(PhysicsSoundController, surface) == 0x8c);
static_assert(offsetof(PhysicsSoundController, torqueSpline) == 0x94);
static_assert(offsetof(PhysicsSoundController, startMessage) == 0x98);
static_assert(offsetof(PhysicsSoundController, scriptState) == 0xb8);
static_assert(offsetof(PhysicsSoundController, scriptTable) == 0xc4);
}  // namespace nfs::audio
#endif
