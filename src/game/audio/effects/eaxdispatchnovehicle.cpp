#include "game/audio/speech/pursuit_speech_catalog.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/effects/eaxdispatch.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::nis {
}  // namespace nfs::nis



// EAXDispatch_NoVehicleDescription, zSpeech.obj.

namespace nfs::audio {
namespace {
}  // namespace

// 0x00717A10
unsigned NFS_THISCALL EAXDispatch_NoVehicleDescription(void* self) {
    auto* const eaxdispatch = static_cast<::nfs::audio::EAXDispatch*>(self);
    unsigned value = eaxdispatch->field_c;
    return (static_cast<void>(value), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x4, reinterpret_cast<const void*>(&value),
        static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Setup_DispNoVehDescrip))), static_cast<unsigned>(NFS_AT_INT(bss_009924CC)), reinterpret_cast<void*>(self))));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00717a10, nfs::audio::EAXDispatch_NoVehicleDescription);
NFS_DIAGNOSTIC_CODE(0x00717a10, nfs::audio::EAXDispatch_NoVehicleDescription);
