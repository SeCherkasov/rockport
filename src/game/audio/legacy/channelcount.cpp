#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// The setter of the mixer's channel count at 0x0090BD18 (read by
// audio/voicemix.cpp, audio/rampsettings.cpp, audio/framespread.cpp),
// guarded by the driver's initialised flag at 0x009C2188
// (audio/deviceprops.cpp). No reference to it is left in the image.

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0081D8C9, 21 bytes. Before the driver is initialised stores `count`
// at 0x0090BD18; afterwards leaves it. Answers 0 either way. Cdecl, bare
// `ret`.
int SetChannelCount_81d8c9(int count) {
    if (Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.ready)) == 0) {
        Global<int>(NFS_ADDR(AudioVoiceLaneState().channelCount)) = count;
    }
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081d8c9, nfs::audio::SetChannelCount_81d8c9);
NFS_DIAGNOSTIC_CODE(0x0081d8c9, nfs::audio::SetChannelCount_81d8c9);
