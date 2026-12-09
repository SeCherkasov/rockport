#include "game/audio/vehicle/wheel_sound_record.h"

#include "platform/runtime_cleanup.h"

namespace nfs::audio {
namespace {
struct WheelLifetime {
    WheelSoundRecord* wheel;
    volatile unsigned completed;
};

void ReleaseMember(void* payload) {
    auto& lifetime = *static_cast<WheelLifetime*>(payload);
    const unsigned member = lifetime.completed;
    lifetime.completed = member - 1;
    if (member == 2) lifetime.wheel->previous.Release();
    else lifetime.wheel->current.Release();
}

void UnwindMembers(void* payload) {
    if (static_cast<WheelLifetime*>(payload)->completed != 0) {
        platform::RunWithRuntimeCleanup(ReleaseMember, UnwindMembers, payload);
    }
}

void ConstructWheel(void* payload) {
    auto& lifetime = *static_cast<WheelLifetime*>(payload);
    lifetime.wheel->current.InitializeDefaultSurface();
    lifetime.completed = 1;
    lifetime.wheel->previous.InitializeDefaultSurface();
    lifetime.completed = 2;
    lifetime.wheel->Reset();
    lifetime.completed = 0;
}
}  // namespace

WheelSoundRecord* WheelSoundRecord::Initialize() {
    WheelLifetime lifetime{this, 0};
    platform::RunWithRuntimeCleanup(ConstructWheel, UnwindMembers, &lifetime);
    return this;
}

void WheelSoundRecord::Reset() {
    static_cast<volatile WheelSoundRecord*>(this)->grounded = 1;
    static_cast<volatile WheelSoundRecord*>(this)->field_8 = 0;
    static_cast<volatile WheelSoundRecord*>(this)->field_0 = 0;
    static_cast<volatile WheelSoundRecord*>(this)->field_4 = 0;
    current.SetCollection(static_cast<const volatile attrib::CollectionHandle&>(
        attrib::CollectionHandle::SharedSurface()).collection);
    static_cast<volatile WheelSoundRecord*>(this)->field_c = 0;
    static_cast<volatile WheelSoundRecord*>(this)->field_3c = 0;
    static_cast<volatile WheelSoundRecord*>(this)->field_40 = 0;
    static_cast<volatile WheelSoundRecord*>(this)->field_41 = 0;
}

void WheelSoundRecord::Destroy() {
    WheelLifetime lifetime{this, 2};
    UnwindMembers(&lifetime);
}
}  // namespace nfs::audio
