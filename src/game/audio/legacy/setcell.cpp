#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/mixer/mixer_lifecycle.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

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

}  // namespace

// 0x00822EA5, 42 bytes. Stores a float into row `row`, column `column` of
// the 0x5C-byte records of the table the pointer 0x009C2520 holds (floats
// from +0x1C, fld/fstp so the word goes through the FPU) and marks the row
// dirty with byte +1. The pointer is read again for the mark. cdecl, ret.
void SetCell_822ea5(int row, int column, float value) {
    const volatile float wide = value;
    unsigned char* const table = Global<unsigned char*>(NFS_ADDR(MixerWorkingSetState().recordTable));
    At<float>(table, row * 0x5c + column * 4 + 0x1c) = wide;
    unsigned char* const again =
        const_cast<unsigned char* const volatile&>(
            Global<unsigned char*>(NFS_ADDR(MixerWorkingSetState().recordTable)));
    At<unsigned char>(again, row * 0x5c + 1) = 1;
}
// 0x008237B9, 75 bytes. Picks the next stamp byte at 0x009C2538 (zero
// skipped, becomes 1) that no active record uses: records of 0x90 bytes
// from [0x009C21F4] + 0x26, count the signed halfword at 0x009C218C; a
// record is active when byte +0x47 is set and its byte +0x00 holds the
// stamp. A clash starts over with the next stamp. cdecl, `ret`; answers
// the stamp zero-extended.
unsigned NextStamp_8237b9() {
    unsigned char* const first = Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())) + 0x26;
    const int count = Global<short>(NFS_ADDR(AudioCallbackState().library.voiceCount));
    unsigned char& stamp = NFS_OBJ(bss_009C2538, .field_00);
    for (;;) {
        stamp = static_cast<unsigned char>(stamp + 1u);
        if (stamp == 0u) {
            stamp = 1u;
        }
        bool clash = false;
        unsigned char* record = first;
        for (int index = 0; index < count; ++index, record += 0x90) {
            if (record[0x47] != 0u && record[0] == stamp) {
                clash = true;
                break;
            }
        }
        if (!clash) {
            return stamp;
        }
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00822ea5, nfs::audio::SetCell_822ea5);
NFS_DIAGNOSTIC_CODE(0x00822ea5, nfs::audio::SetCell_822ea5);
NFS_BIND_CODE(0x008237b9, nfs::audio::NextStamp_8237b9);
NFS_DIAGNOSTIC_CODE(0x008237b9, nfs::audio::NextStamp_8237b9);
