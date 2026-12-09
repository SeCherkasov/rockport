#include "game/audio/nis/sound_channel_flags.h"
#include "game/audio/device/audio_settings_page_storage.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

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

inline char* Bytes(void* self, unsigned offset) {
    return reinterpret_cast<char*>(self) + offset;
}

}  // namespace detail

// 0x0081C131. A table of words at 0x009C1B68 whose length is the BYTE at
// 0x009C205E. The bound is a signed compare against a zero-extended byte, so
// a negative index is caught by the second test, not the first.
unsigned TableWord_81c131(int index) {
    const int count =
        static_cast<int>(detail::Global<const unsigned char>(static_cast<int>(NFS_ADDR(AudioSettingsState().page.format.streamSlotLimit))));
    if (index >= count || index < 0) {
        return 0u;
    }
    return reinterpret_cast<const unsigned*>(NFS_AT(bss_009C1B68))[index];
}

// 0x004AE8B0. Two masks over the word at 0x00911FE8; the original answers in
// al alone and leaves the loaded word in the upper three bytes of eax, so
// only the byte can be relied on -- and only the byte is what its callers
// test.
unsigned char g_EAXIsPaused() {
    const unsigned flags = SoundChannelFlags::Masks().requested;
    if ((flags & 0x3bu) != 0u) {
        return 1u;
    }
    if ((flags & 0x34800u) != 0u) {
        return 1u;
    }
    return 0u;
}

// 0x004AE980. One word into 0x008EE560. Ends on ret 4 with one stack
// argument, so stdcall; the original also leaves the value in eax.
unsigned NFS_THISCALL EAXSound_SetCsisName(void* /*self*/, unsigned value) {
    detail::Global<unsigned>(NFS_AT_INT(data_008EE560)) = value;
    return value;
}

// 0x0048EB40. A binary search over eight-byte records that start at +0x4;
// the count is the word at +0x0 and the key is the leading SIXTEEN bits of
// the record, compared unsigned. The answer is the address of the record, or
// null. The halving is a signed shift over a non-negative sum, so plain
// division stands in for it.
void* NFS_THISCALL FindKey_48eb40(void* self, unsigned key) {
    const unsigned short wanted = static_cast<unsigned short>(key);
    int low = 0;
    int high = static_cast<int>(detail::At<unsigned>(self, 0)) - 1;
    while (low <= high) {
        const int middle = (low + high) / 2;
        char* const record = detail::Bytes(self, 4 + static_cast<unsigned>(
                                                        middle) * 8u);
        const unsigned short here = *reinterpret_cast<unsigned short*>(record);
        if (wanted > here) {
            low = middle + 1;
        } else if (wanted < here) {
            high = middle - 1;
        } else {
            return record;
        }
    }
    return nullptr;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081c131, nfs::audio::TableWord_81c131);
NFS_DIAGNOSTIC_CODE(0x0081c131, nfs::audio::TableWord_81c131);
NFS_BIND_CODE(0x004ae8b0, nfs::audio::g_EAXIsPaused);
NFS_DIAGNOSTIC_CODE(0x004ae8b0, nfs::audio::g_EAXIsPaused);
NFS_BIND_CODE(0x004ae980, nfs::audio::EAXSound_SetCsisName);
NFS_DIAGNOSTIC_CODE(0x004ae980, nfs::audio::EAXSound_SetCsisName);
NFS_BIND_CODE(0x0048eb40, nfs::audio::FindKey_48eb40);
NFS_DIAGNOSTIC_CODE(0x0048eb40, nfs::audio::FindKey_48eb40);
