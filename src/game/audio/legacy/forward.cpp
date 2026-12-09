#include "game/audio/speech/pursuit_speech_catalog.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::nis {
}  // namespace nfs::nis



namespace nfs::audio {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// 0x00717530
unsigned NFS_THISCALL Forward_717530(void* self) {
    unsigned value = At<unsigned>(self, 0xc);
    return (static_cast<void>(value), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x4, reinterpret_cast<const void*>(&value),
        static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_DispTimeExpired))), static_cast<unsigned>(NFS_AT_INT(bss_009925CC)), reinterpret_cast<void*>(self))));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00717530, nfs::audio::Forward_717530);
NFS_DIAGNOSTIC_CODE(0x00717530, nfs::audio::Forward_717530);
