#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int Level_862eb8(int handle);
}  // namespace nfs::audio



// The level of a stream's voice with a fallback, next to
// audio/voicelevelquery.cpp (Level_862eb8), whose answer it prefers.

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// `fld dword; fistp dword` on the spilled float: rounding in the current
// mode, not the truncation a cast would do.
inline int RoundInCurrentMode(float value) {
    int result;
    __asm__ volatile("fistpl %0" : "=m"(result) : "t"(value) : "st");
    return result;
}

}  // namespace

// 0x0081C131: the record of a handle out of the table at 0x009C1B68, or
// null when the handle is out of range. Cdecl, one word.
using Record863077Fn = void*(int handle);
// 0x00862EB8, Level_862eb8 (audio/voicelevelquery.cpp): cdecl, one word,
// the level or a negative failure.
using Level863077Fn = int(int voice);

// 0x00863077, 80 bytes. -10 while the driver is down (byte 0x009C2188
// clear), -8 when the handle has no record (0x0081C131 answers null);
// otherwise the level of the record's voice (the word at +4, 0x00862EB8)
// when that is non-negative (`jge`), and when it is not, the float at
// +0x144 of the record times the float at 0x00896AB4 (127.0), spilled
// through a float and rounded with `fistp` in the current mode. Called
// from 0x0082B090. Cdecl, bare `ret`.
int LevelOrStored_863077(int handle) {
    if (Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.ready)) == 0) {
        return -10;
    }
    void* const record = ::nfs::CodeAt<Record863077Fn>(0x0081c131u)(handle);
    if (record == nullptr) {
        return -8;
    }
    const int level =
        ::nfs::Named<Level863077Fn>(&::nfs::audio::Level_862eb8)(At<int>(record, 0x4));
    if (level >= 0) {
        return level;
    }
    volatile float scaled = static_cast<float>(
        static_cast<long double>(At<float>(record, 0x144)) *
        static_cast<long double>(Global<const float>(NFS_AT(sharedSignedByteMaximum))));
    return RoundInCurrentMode(scaled);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00863077, nfs::audio::LevelOrStored_863077);
NFS_DIAGNOSTIC_CODE(0x00863077, nfs::audio::LevelOrStored_863077);
