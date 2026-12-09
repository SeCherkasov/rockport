#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/device/sound_settings_page.h"
#include "game/audio/device/sound_playback_device.h"
#include "game/audio/device/sound_device_settings.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void CopyBytes(void* destination, const void* source, unsigned count) {
    void* to = destination;
    const void* from = source;
    unsigned left = count;
    __asm__ volatile("rep movsb"
                     : "+D"(to), "+S"(from), "+c"(left)
                     :
                     : "memory");
}

void FillDwordsZero(void* destination, unsigned count) {
    void* cursor = destination;
    unsigned left = count;
    __asm__ volatile("rep stosl"
                     : "+D"(cursor), "+c"(left)
                     : "a"(0u)
                     : "memory");
}

// Publish initialized before probing, including the original failure path.
int InitializeIdentity(unsigned char* identity) {
    FillDwordsZero(identity, 2);
    Global<int>(NFS_AT(bss_009C2018)) = 1;
    identity[8] = 0;
    return SoundPlaybackDevice::ProbeLayouts(
        reinterpret_cast<unsigned char*>(NFS_ADDR(AudioSettingsState().page.limits.maximumMode)), identity);
}

void PublishDefaults() {
    Global<unsigned char>(NFS_ADDR(AudioSettingsState().page.limits.maximumVoiceChannels)) = 0xff;
    Global<unsigned short>(NFS_ADDR(AudioSettingsState().page)) = 0x2b11;
    Global<uint16_t>(NFS_ADDR(AudioSettingsState().page.limits.maximumRate)) = 0xbb80;
    Global<uint8_t>(NFS_ADDR(AudioSettingsState().page.limits.minimumMode)) = 1;
    Global<uint8_t>(NFS_ADDR(AudioSettingsState().page.format.pendingFlags)) = 1;
    Global<uint8_t>(NFS_ADDR(AudioSettingsState().page.format.markerCount)) = 1;
    Global<uint16_t>(NFS_ADDR(AudioSettingsState().page.format.markers[0])) = 0x24;
    Global<uint8_t>(NFS_ADDR(AudioSettingsState().page.format.voiceChannels)) = 0x20;
    Global<uint8_t>(NFS_ADDR(AudioSettingsState().page.format.streamSlotLimit)) = 0x10;
    Global<uint16_t>(NFS_ADDR(AudioSettingsState().page.format.rate)) = 0xac44;
    Global<uint8_t>(NFS_ADDR(AudioSettingsState().page.format.firstChannels)) = 2;
    Global<uint8_t>(NFS_ADDR(AudioSettingsState().page.format.deviceByte)) = 0x19;
    Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.deviceFeatureFlags)) =
        static_cast<unsigned char>(SoundDeviceSettings::PlatformCapabilities());
}
} // namespace

// 0x0081EC47. The page setup compares the entire state word against 1.
unsigned SoundSettingsPage::ReadIdentityState() {
    return Global<const volatile unsigned>(NFS_AT(bss_009C2018));
}

int SoundSettingsPage::PrepareIdentity(unsigned char* out) {
    unsigned char* const identity =
        ::nfs::OpaqueAt<unsigned char>(NFS_AT(bss_009C2000));
    if (ReadIdentityState() != 0u) {
        CopyBytes(out, identity, 9);
        return 0;
    }
    const int status = InitializeIdentity(identity);
    if (status < 0) {
        return status;
    }
    if (out != nullptr) {
        CopyBytes(out, identity, 9);
    }
    PublishDefaults();
    return 0;
}

void SoundSettingsPage::ReadIndexRange(int, unsigned* first, unsigned* limit) {
    *first = 0;
    *limit = Global<uint8_t>(NFS_ADDR(AudioSettingsState().page.format.voiceChannels));
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0081ec4d, nfs::audio::SoundSettingsPage::PrepareIdentity);
NFS_DIAGNOSTIC_CODE(0x0081ec4d, nfs::audio::SoundSettingsPage::PrepareIdentity);
NFS_BIND_CODE(0x0081ec32, nfs::audio::SoundSettingsPage::ReadIndexRange);
NFS_DIAGNOSTIC_CODE(0x0081ec32, nfs::audio::SoundSettingsPage::ReadIndexRange);
