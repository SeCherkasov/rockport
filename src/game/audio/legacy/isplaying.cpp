#include "game/audio/streams/sound_stream_channel.h"
#include "game/audio/speech/speech_module_slots.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"


// IsPlaying, zSpeech.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

bool IsPlaying_6ff2f0(int index) {
    void* const module = ReadSpeechModuleSlot(index);
    if (module == nullptr) {
        return false;
    }
    unsigned char* const stream = At<unsigned char*>(module, 0x2c);
    if (stream == nullptr) {
        return false;
    }
    return reinterpret_cast<::nfs::audio::SoundStreamBuffer*>(stream + 0x4)->IsPlaying();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x006ff2f0, nfs::audio::IsPlaying_6ff2f0);
NFS_DIAGNOSTIC_CODE(0x006ff2f0, nfs::audio::IsPlaying_6ff2f0);
