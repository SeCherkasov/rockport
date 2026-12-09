#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/device/pan_table_storage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// ScaleLevels, EA library unit 20.

namespace nfs::audio {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0081FE64, 88 bytes. Scales one column of the byte tables into floats:
// for each of the byte count at 0x009C205F (re-read every step) entry `i`
// of the pointer table at 0x009C226C is indexed by bits 8..15 of `packed`,
// and the byte times 1/255 (0x00899DD0) lands in levels[i]. In mode 3 of
// 0x009C1FDC levels[5] is zeroed afterwards. Cdecl, `ret`.
void ScaleLevels_81fe64(unsigned packed, float* levels) {
    const unsigned column = (packed >> 8) & 0xffu;
    for (int index = 0; index < Global<uint8_t>(NFS_ADDR(AudioSettingsState().page.format.firstChannels));
         ++index) {
        const unsigned char* const row = PanRows()[index];
        const int value = row[column];
        levels[index] = static_cast<float>(
            value * static_cast<long double>(NFS_OBJ(sharedUnsignedByteNormalizationScale)));
    }
    if (Global<int>(NFS_AT(bss_009C1FDC)) == 3) {
        levels[5] = 0.0f;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081fe64, nfs::audio::ScaleLevels_81fe64);
NFS_DIAGNOSTIC_CODE(0x0081fe64, nfs::audio::ScaleLevels_81fe64);
