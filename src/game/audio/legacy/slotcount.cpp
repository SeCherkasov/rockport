#include "game/audio/voices/audio_voice_lane_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// The slot count getter of the sound device layer: the word at 0x0090BD18
// that VoiceDescriptionTable::PublishSlots walks. Belongs next to audio/sndsetup.cpp.

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0081D8BA, 15 bytes. Stores the slot count (0x0090BD18) at `out` and
// answers 0. No guard on `out`. No call site in the image. cdecl, one
// word, bare `ret`.
int SlotCount_81d8ba(int* out) {
    *out = Global<int>(NFS_ADDR(AudioVoiceLaneState().channelCount));
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081d8ba, nfs::audio::SlotCount_81d8ba);
NFS_DIAGNOSTIC_CODE(0x0081d8ba, nfs::audio::SlotCount_81d8ba);
