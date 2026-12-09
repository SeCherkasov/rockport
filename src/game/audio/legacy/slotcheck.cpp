#include "game/audio/device/audio_settings_page_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// The check in front of the slot registry at 0x009C21F8 (eight bytes to
// the entry: a pointer, then a taken byte at +0x4; the count is the word at
// 0x009C2044), used by UnloadSlot_81f86b (audio/slotunload.cpp).

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00823E53, 48 bytes. -8 for an index that is negative, not below the
// count, or whose entry holds no pointer; otherwise -0x12 when the taken
// byte is nonzero (`neg al; sbb; and 0xFFFFFFEE`), and 0 when it is zero.
// Cdecl, bare `ret`.
int CheckSlot_823e53(int index) {
    if (index < 0 ||
        index >= static_cast<int>(Global<uint16_t>(NFS_ADDR(AudioSettingsState().page.format.entryCount)))) {
        return -8;
    }
    const unsigned char* const entry =
        Global<const unsigned char*>(NFS_AT(bss_009C21F8)) + index * 8;
    if (*reinterpret_cast<void* const*>(entry) == nullptr) {
        return -8;
    }
    return entry[0x4] != 0u ? -0x12 : 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00823e53, nfs::audio::CheckSlot_823e53);
NFS_DIAGNOSTIC_CODE(0x00823e53, nfs::audio::CheckSlot_823e53);
