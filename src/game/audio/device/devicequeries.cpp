#include "core/hook.h"
#include "core/original.h"
#include "game/audio/voices/voice_description.h"

// Two slots of the sound device tables (0x008C5DE8, 0x008C5E98, 0x008C5F30,
// 0x008C60B0), whose other slots are audio/devices.cpp and its neighbours.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x0082B810, 6 bytes (slot 23 of 0x008C5DE8, slot 15 of the other
// three). Answers the word at +0xC; the stack word is not read.
// Thiscall, one word, `ret 0x4`.
unsigned NFS_THISCALL Field_82b810(void* self, unsigned /*unused*/) {
    auto* const voice = static_cast<::nfs::audio::VoiceDescription*>(self);
    return voice->configuration;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082b810, nfs::audio::Field_82b810);
NFS_DIAGNOSTIC_CODE(0x0082b810, nfs::audio::Field_82b810);
