#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int ValidateHandle_81f7cb(int handle);
}  // namespace nfs::audio



namespace nfs::audio {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0081F7CB ValidateHandle_81f7cb: cdecl, one word, the slot index of the
// handle or a negative error.
using Validate862eb8Fn = int(int handle);

// `fld dword; fistp dword` on the spilled float: rounding in the current
// mode, not the truncation a cast would do.
inline int RoundInCurrentMode(float value) {
    int result;
    __asm__ volatile("fistpl %0" : "=m"(result) : "t"(value) : "st");
    return result;
}
}  // namespace

// 0x00862EB8, 72 bytes. The level of a voice on the 0..127 scale: -10
// while the driver is down (byte 0x009C2188 clear), -8 when the handle does
// not validate (0x0081F7CB answers negative), otherwise the float at +0x38
// of the 0x90-byte record in the table at 0x009C21F4 times the float at
// 0x00896AB4 (127.0), spilled through a float and rounded with `fistp` in
// the current mode. cdecl, one word, bare `ret`.
int Level_862eb8(int handle) {
    if (Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.ready)) == 0) {
        return -10;
    }
    const int slot = ::nfs::Named<Validate862eb8Fn>(&::nfs::audio::ValidateHandle_81f7cb)(handle);
    if (slot < 0) {
        return -8;
    }
    unsigned char* const record =
        Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())) + slot * 0x90;
    volatile float scaled = static_cast<float>(
        static_cast<long double>(*reinterpret_cast<float*>(record + 0x38)) *
        static_cast<long double>(Global<const float>(NFS_AT(sharedSignedByteMaximum))));
    return RoundInCurrentMode(scaled);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00862eb8, nfs::audio::Level_862eb8);
NFS_DIAGNOSTIC_CODE(0x00862eb8, nfs::audio::Level_862eb8);
