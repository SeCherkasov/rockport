#pragma once
#if defined(__x86_64__)
#include "game/audio/controllers/position_sound_native.h"
#else
#include "game/audio/controllers/object_position_sound_controller.h"

namespace nfs::audio {
struct RearPositionFrame;

// Factory4D97A0 allocates 0x70 bytes and publishes table8985D0. Its slot9
// refreshes this rear point before running the inherited position update.
struct __attribute__((may_alias)) RearPositionSoundController {
    ObjectPositionSoundController base;
    unsigned unk_5c;
    float rearPoint[3];
    unsigned unk_6c;

    __attribute__((naked, noipa))
    static unsigned NFS_THISCALL Update(RearPositionSoundController*, unsigned);

private:
    // Low EAX carries the held planar Y word; high EDX requests Distance3.
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned long long PrepareRearPoint(RearPositionSoundController*,
                                               RearPositionFrame*);
    __attribute__((noipa, force_align_arg_pointer))
    static void PublishRearPoint(RearPositionSoundController*,
                                 RearPositionFrame*, long double step);
};
static_assert(sizeof(RearPositionSoundController) == 0x70);
static_assert(offsetof(RearPositionSoundController, rearPoint) == 0x60);
}  // namespace nfs::audio

#endif
