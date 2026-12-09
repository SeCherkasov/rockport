#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/voices/voice_description_table.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void SetSlot_822ecf(int row, int column, float value);
}  // namespace nfs::audio



// More of the sound library's device tables (unit 19/20), next to
// audio/devicetables.cpp: the record table at 0x009C21F4 (0x90-byte
// entries, a float array behind +0x64, a factor at +0x48, a member count
// at +0x23 and member shorts from +0x04) and the arena at 0x009C21FC.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline unsigned char* Record(int index) {
    return Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())) +
           static_cast<unsigned>(index) * 0x90u;
}

}  // namespace

// 0x0081F264, StoreScaled_81f264 (audio/devicetables.cpp): cdecl, two
// words; its answer is what 0x0081A10A leaves in eax.

// 0x0081A10A, 92 bytes. The level `value`, clamped to 0..0x7FFF, goes to
// the byte +0x60 of record `index` as its top eight bits; that byte, read
// back sign-extended, times the float at 0x00890BF0 (1/127) is stored
// through the float pointer at +0x64 (one `fstp DWORD`), and the record is
// pushed out through 0x0081F264 with slot 0, whose answer is the answer.
// The table word is read again after the byte store, as the original
// does. No caller or reference in the image. Cdecl, bare `ret`.
int SetByteLevel_81a10a(int index, int value) {
    if (value < 0) {
        value = 0;
    } else if (value > 0x7fff) {
        value = 0x7fff;
    }
    Record(index)[0x60] = static_cast<unsigned char>(value >> 8);
    unsigned char* const record = Record(index);
    const int level = static_cast<signed char>(record[0x60]);
    *At<float*>(record, 0x64) =
        static_cast<float>(level) * NFS_OBJ(earlySharedFloatOneOver127);
    return VoiceDescriptionTable::PushScaledSlot(index, 0);
}

// 0x008225F7, 36 bytes. With the library down (byte 0x009C2188 clear) the
// answer is -10; otherwise the share of the arena at 0x009C21FC that is
// in use, in percent: (size +0x08 - free mark +0x10) * 100 / size, `imul`
// then a signed `idiv`. Reached through the jump at 0x0081E9E2
// (audio/arenarelays.cpp). Cdecl, no words, bare `ret`.
int ArenaPercentUsed_8225f7() {
    if (Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.ready)) == 0) {
        return -10;
    }
    void* const arena = NFS_OBJ(bss_009C21FC, .field_00);
    const unsigned size = At<unsigned>(arena, 0x8);
    const unsigned used = (size - At<unsigned>(arena, 0x10)) * 100u;
    return static_cast<int>(used) / static_cast<int>(size);
}

// 0x00822ECF, SetSlot_822ecf (audio/lib20helpers.cpp): cdecl, three
// words (row, column, value).
using SetSlot823587Fn = void(int row, int column, float value);

// 0x00823587, 82 bytes. The record named by the short at +0x04 of
// `handle`: `value` times its factor +0x48 is rounded to float once
// (`fstp DWORD` at 0x008235AA), then every member short from +0x04 of the
// record, as many as the byte +0x23 counts (re-read after each call), is
// given it in column `column` through 0x00822ECF. No caller or reference
// in the image. Cdecl, three words, bare `ret`.
void ScaleMembers_823587(void* handle, float value, int column) {
    unsigned char* const record = Record(At<short>(handle, 0x4));
    volatile float scaled = value * At<float>(record, 0x48);
    if (record[0x23] != 0) {
        const short* member = reinterpret_cast<short*>(record + 0x4);
        int done = 0;
        do {
            ::nfs::Named<SetSlot823587Fn>(&::nfs::audio::SetSlot_822ecf)(*member, column,
                                                        scaled);
            ++done;
            ++member;
        } while (done < record[0x23]);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081a10a, nfs::audio::SetByteLevel_81a10a);
NFS_DIAGNOSTIC_CODE(0x0081a10a, nfs::audio::SetByteLevel_81a10a);
NFS_BIND_CODE(0x008225f7, nfs::audio::ArenaPercentUsed_8225f7);
NFS_DIAGNOSTIC_CODE(0x008225f7, nfs::audio::ArenaPercentUsed_8225f7);
NFS_BIND_CODE(0x00823587, nfs::audio::ScaleMembers_823587);
NFS_DIAGNOSTIC_CODE(0x00823587, nfs::audio::ScaleMembers_823587);
