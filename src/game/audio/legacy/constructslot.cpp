#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/speech/speech_module_slots.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/preserve.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {

namespace detail {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace detail

// 0x006FF2D0. Two module slots. The comparison preserves the original signed
// upper-bound check; the native accessor accepts only supported slots.
void* Slot_6ff2d0(int index) {
    if (index >= 2) {
        return nullptr;
    }
    return ReadSpeechModuleSlot(index);
}

// 0x0081F7CB. Validate a handle against the table behind 0x009C21F4, whose
// entry count is the signed 16-bit word at 0x009C218C and whose entries are
// 0x90 bytes: the low byte of the handle is the index, +0x6D must be
// non-zero and the entry's first word must be the handle itself. The answer
// is that index, or -8. Plain ret, cdecl.
int ValidateHandle_81f7cb(int handle) {
    if (handle < 0) {
        return -8;
    }
    const int count = detail::Global<short>(NFS_ADDR(AudioCallbackState().library.voiceCount));
    const int index = handle & 0xff;
    if (index >= count) {
        return -8;
    }
    const char* const entry = detail::Global<char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())) +
                              static_cast<unsigned>(index) * 0x90u;
    if (entry[0x6d] == 0) {
        return -8;
    }
    if (*reinterpret_cast<const int*>(entry) != handle) {
        return -8;
    }
    return index;
}


}  // namespace nfs::audio

NFS_BIND_CODE(0x006ff2d0, nfs::audio::Slot_6ff2d0);
NFS_DIAGNOSTIC_CODE(0x006ff2d0, nfs::audio::Slot_6ff2d0);
NFS_BIND_CODE(0x0081f7cb, nfs::audio::ValidateHandle_81f7cb);
NFS_DIAGNOSTIC_CODE(0x0081f7cb, nfs::audio::ValidateHandle_81f7cb);
