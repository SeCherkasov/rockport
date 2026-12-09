#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/device/sound_settings_page.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}
} // namespace

// Conversion remains before Snapshot, including its float assignment.
int SoundSettingsPage::UpdateRate30(float rate) {
    if (rate >= Constant(NFS_AT_INT(sharedFloatZero))) {
        rate = Constant(NFS_AT_INT(sharedMillisecondsPerSecond)) / rate;
    }
    unsigned char page[ByteCount];
    Snapshot(page);
    At<float>(page, 0x30) = rate;
    Adopt(page);
    return 0;
}

// Refuse before Snapshot; the product truncates to int, then narrows to BYTE.
int SoundSettingsPage::UpdateFraction43(int reserved, float fraction) {
    unsigned char page[ByteCount];
    if (reserved != 0) {
        return -5;
    }
    Snapshot(page);
    At<unsigned char>(page, 0x43) = static_cast<unsigned char>(
        static_cast<int>(fraction * Constant(NFS_AT_INT(earlySharedFloatHundred))));
    Adopt(page);
    return 0;
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0081b341, nfs::audio::SoundSettingsPage::UpdateRate30);
NFS_DIAGNOSTIC_CODE(0x0081b341, nfs::audio::SoundSettingsPage::UpdateRate30);
NFS_BIND_CODE(0x0081b9a6, nfs::audio::SoundSettingsPage::UpdateFraction43);
NFS_DIAGNOSTIC_CODE(0x0081b9a6, nfs::audio::SoundSettingsPage::UpdateFraction43);
