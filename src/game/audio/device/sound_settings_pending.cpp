#include "game/audio/device/audio_callback_registry_storage.h"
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

template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

bool LibraryUp() {
    return Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.ready)) != 0;
}

void ApplyPendingOutputMode() {
    // This flag accepts exactly one, unlike the page-field flags.
    if (Global<int>(NFS_AT(bss_009C1B2C)) == 1) {
        Global<int>(NFS_AT(data_0090BCE4)) = Global<int>(NFS_AT(bss_009C1B28));
        Global<int>(NFS_AT(bss_009C1B2C)) = 0;
    }
}

void ApplyPendingFields(void* page) {
    if (Global<int>(NFS_AT(bss_009C1B0C)) != 0) {
        At<unsigned char>(page, 0x2a) = Global<unsigned char>(NFS_AT(bss_009C1B08));
        Global<int>(NFS_AT(bss_009C1B0C)) = 0;
    }
    if (Global<int>(NFS_AT(bss_009C1B34)) != 0) {
        At<unsigned short>(page, 0x26) = Global<unsigned short>(NFS_AT(bss_009C1B30));
        Global<int>(NFS_AT(bss_009C1B34)) = 0;
    }
}
} // namespace

int SoundSettingsPage::UpdateWord26(int reserved, int value) {
    unsigned char page[ByteCount];
    Snapshot(page);
    int held = value;
    if (held > 0xffff) {
        held = 0xffff;
    }
    if (reserved != 0) {
        return -5;
    }
    if (LibraryUp()) {
        Global<unsigned short>(NFS_AT(bss_009C1B30)) = static_cast<unsigned short>(held);
        Global<int>(NFS_AT(bss_009C1B34)) = 1;
        return 0;
    }
    At<unsigned short>(page, 0x26) = static_cast<unsigned short>(held);
    Adopt(page);
    return 0;
}

int SoundSettingsPage::UpdateByte2a(int reserved, unsigned char value) {
    unsigned char page[ByteCount];
    Snapshot(page);
    if (reserved != 0) {
        return -5;
    }
    if (LibraryUp()) {
        Global<unsigned char>(NFS_AT(bss_009C1B08)) = value;
        Global<int>(NFS_AT(bss_009C1B0C)) = 1;
        return 0;
    }
    At<unsigned char>(page, 0x2a) = value;
    Adopt(page);
    return 0;
}

int SoundSettingsPage::ApplyPending(void* page) {
    ApplyPendingOutputMode();
    ApplyPendingFields(page);
    return -5;
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0081b546, nfs::audio::SoundSettingsPage::UpdateWord26);
NFS_DIAGNOSTIC_CODE(0x0081b546, nfs::audio::SoundSettingsPage::UpdateWord26);
NFS_BIND_CODE(0x0081b611, nfs::audio::SoundSettingsPage::UpdateByte2a);
NFS_DIAGNOSTIC_CODE(0x0081b611, nfs::audio::SoundSettingsPage::UpdateByte2a);
NFS_BIND_CODE(0x0081e816, nfs::audio::SoundSettingsPage::ApplyPending);
NFS_DIAGNOSTIC_CODE(0x0081e816, nfs::audio::SoundSettingsPage::ApplyPending);
