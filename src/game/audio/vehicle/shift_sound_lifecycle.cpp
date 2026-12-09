#if defined(__i386__)
#include "game/audio/vehicle/shift_sound_controller.h"
#include "game/audio/vehicle/shift_sound_fields.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

namespace nfs::stl {
unsigned* NFS_THISCALL StoreTwo(unsigned*, unsigned, unsigned);
}

namespace nfs::audio {
using namespace shift;
namespace {
struct ShiftLifetime {
    ShiftSoundController* controller;
    volatile bool completed;
};

void UnwindShift(void* payload) {
    auto& lifetime = *static_cast<ShiftLifetime*>(payload);
    if (lifetime.completed) {
        lifetime.completed = false;
        Word(lifetime.controller->base.vtable) = NFS_AT(rdata_00896AF0);
        lifetime.controller->base.Destroy();
    }
}

void ConstructShift(void* payload) {
    auto& lifetime = *static_cast<ShiftLifetime*>(payload);
    auto& controller = *lifetime.controller;
    volatile ShiftSoundController& output = controller;
    controller.base.Initialize();

    output.channel = 0;
    output.base.vtable = NFS_AT_INT(rdata_00896B5C);

    Word(controller.levelRamp.value) = 0;
    Word(controller.levelRamp.elapsed) = 0;
    Word(controller.levelRamp.from) = 0;
    Word(controller.levelRamp.to) = 0;
    Word(controller.levelRamp.duration) = 0;
    Word(controller.levelRamp.shape) = 0;
    output.levelRamp.complete = 1;

    Word(controller.rpmRamp.value) = 0;
    Word(controller.rpmRamp.elapsed) = 0;
    Word(controller.rpmRamp.from) = 0;
    Word(controller.rpmRamp.to) = 0;
    Word(controller.rpmRamp.duration) = 0;
    Word(controller.rpmRamp.shape) = 0;
    output.rpmRamp.complete = 1;

    lifetime.completed = true;
    Word(controller.engageRamp.value) = 0;
    Word(controller.engageRamp.elapsed) = 0;
    Word(controller.engageRamp.from) = 0;
    Word(controller.engageRamp.to) = 0;
    Word(controller.engageRamp.duration) = 0;
    Word(controller.engageRamp.shape) = 0;
    output.engageRamp.complete = 1;

    // The graph stores its point buffer and seven-pair count through the shared provider.
    ::nfs::stl::StoreTwo(reinterpret_cast<unsigned*>(&controller.graph),
                         reinterpret_cast<unsigned>(controller.graphPoints), 7);

    // Native leaves channelParity (0x10C) untouched.
    output.lastThrottleTick = 0;
    Word(controller.postLevelRamp.value) = 0;
    Word(controller.postLevelRamp.elapsed) = 0;
    Word(controller.postLevelRamp.from) = 0;
    Word(controller.postLevelRamp.to) = 0;
    Word(controller.postLevelRamp.duration) = 0;
    Word(controller.postLevelRamp.shape) = 0;
    output.postLevelRamp.complete = 1;

    Word(controller.postPitchRamp.value) = 0;
    Word(controller.postPitchRamp.elapsed) = 0;
    Word(controller.postPitchRamp.from) = 0;
    Word(controller.postPitchRamp.to) = 0;
    Word(controller.postPitchRamp.duration) = 0;
    Word(controller.postPitchRamp.shape) = 0;
    output.postPitchRamp.complete = 1;

    Word(controller.rpmFallRamp.value) = 0;
    Word(controller.rpmFallRamp.elapsed) = 0;
    Word(controller.rpmFallRamp.from) = 0;
    Word(controller.rpmFallRamp.to) = 0;
    Word(controller.rpmFallRamp.duration) = 0;
    Word(controller.rpmFallRamp.shape) = 0;
    output.rpmFallRamp.complete = 1;

    Word(controller.pattern) = 0;
    lifetime.completed = false;
}
}  // namespace

ShiftSoundController* ShiftSoundController::Construct() {
    ShiftLifetime lifetime{this, false};
    platform::RunWithRuntimeCleanup(ConstructShift, UnwindShift, &lifetime);
    return this;
}

void ShiftSoundController::Destroy() {
    Word(base.vtable) = NFS_AT(rdata_00896AF0);
    base.Destroy();
}
}  // namespace nfs::audio

#endif
