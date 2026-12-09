#pragma once
#if defined(__x86_64__)
#include "game/audio/vehicle/wheel_sound_computation.h"
namespace nfs::audio {
struct WheelSoundController : WheelSoundRuntime {
    void UpdateSurfaceCollections();
    void UpdateTireParameters();
    void UpdateEmitterPositions();
    const float* GetWheelPosition(int first,int selector);
    const WheelSoundTelemetry* Records() const;
};
}
#else

#include "core/original.h"

#include <cstddef>
#include "game/audio/controllers/sound_controller.h"
#include "game/attrib/collections/collection_handle.h"

namespace nfs::audio {
struct VehicleSoundState;

// Observed prefix of the 0x100-byte allocation (0x004c4a70).
// Surface pairs use records 0/3 and 1/2; the saved pair follows the current pair.
struct WheelSoundController {
    SoundController base;
    unsigned char unk_20[4];
    unsigned unk_24;
    struct TireForce { float longitudinal; float lateral; } forces[4];
    float middlePairTotals[2];
    float endPairTotals[2];
    float magnitudes[4];
    float levels[4];
    attrib::CollectionHandle surfaces[4];
    unsigned char unk_c8[8];
    float leadPoint[3];
    unsigned char unk_dc[4];
    float trailPoint[3];
    unsigned char unk_ec[4];
    unsigned char endPairActive;
    unsigned char middlePairActive;

    // Semantic deletion borrows the flags cell through the destructor call.
    static WheelSoundController* Delete(WheelSoundController* self, const volatile unsigned& flags)
        __attribute__((force_align_arg_pointer, noipa));
    static void ReleaseOwned(WheelSoundController* self) __attribute__((noipa));
    static WheelSoundController* NFS_THISCALL DeleteNative(WheelSoundController* self, unsigned flags)
        __attribute__((force_align_arg_pointer, noipa,
                       optimize("no-optimize-sibling-calls")));

    WheelSoundController* Construct();
    void Destroy();
    void InitializeEffects();
    void UpdateSurfaceCollections();
    void UpdateTireParameters();
    void UpdateEmitterPositions();
    void* GetWheelPosition(int wheel, int selector);
    VehicleSoundState* Records() const;
};
static_assert(offsetof(WheelSoundController, base) == 0);
static_assert(offsetof(WheelSoundController, unk_24) == 0x24);
static_assert(offsetof(WheelSoundController, forces) == 0x28);
static_assert(offsetof(WheelSoundController, middlePairTotals) == 0x48);
static_assert(offsetof(WheelSoundController, endPairTotals) == 0x50);
static_assert(offsetof(WheelSoundController, magnitudes) == 0x58);
static_assert(offsetof(WheelSoundController, levels) == 0x68);
static_assert(offsetof(WheelSoundController, surfaces) == 0x78);
static_assert(offsetof(WheelSoundController, surfaces[1]) == 0x8c);
static_assert(offsetof(WheelSoundController, surfaces[2]) == 0xa0);
static_assert(offsetof(WheelSoundController, surfaces[3]) == 0xb4);
static_assert(offsetof(WheelSoundController, leadPoint) == 0xd0);
static_assert(offsetof(WheelSoundController, trailPoint) == 0xe0);
static_assert(offsetof(WheelSoundController, endPairActive) == 0xf0);
static_assert(offsetof(WheelSoundController, middlePairActive) == 0xf1);
static_assert(sizeof(WheelSoundController) == 0xf4);
}  // namespace nfs::audio
#endif
