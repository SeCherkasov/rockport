#include "game/audio/device/sound_settings_page.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int MapError_81b1e7(int code);

namespace {
template<class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
} // namespace

int SoundSettingsPage::ReadLayoutActive(int index, unsigned char* active) {
    unsigned char page[ByteCount];
    unsigned char* const layouts = ::nfs::OpaqueAt<unsigned char>(NFS_AT(bss_009C1AFC));
    *active = 0;
    const int status = PrepareLayout(page, layouts);
    if (status < 0) {
        return MapError_81b1e7(status);
    }
    if (layouts[index] == 1) {
        *active = 1;
    }
    return 0;
}

int SoundSettingsPage::ClampToRange(int reserved, int value, int* result) {
    unsigned char page[ByteCount];
    Snapshot(page);
    if (reserved != 0) {
        return -5;
    }
    const int low = At<unsigned short>(page, 0x0);
    if (value < low) {
        *result = low;
        return 0;
    }
    const int high = At<unsigned short>(page, 0x2);
    if (value > high) {
        *result = high;
        return 0;
    }
    *result = value;
    return 0;
}

int SoundSettingsPage::UpdateWord24(unsigned short value) {
    unsigned char page[ByteCount];
    Snapshot(page);
    At<unsigned short>(page, 0x24) = value;
    Adopt(page);
    return 0;
}

int SoundSettingsPage::ReadByte2a(int reserved, int* result) {
    unsigned char page[ByteCount];
    Snapshot(page);
    if (reserved != 0) {
        return -5;
    }
    *result = At<unsigned char>(page, 0x2a);
    return 0;
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0081b3c8, nfs::audio::SoundSettingsPage::ReadLayoutActive);
NFS_DIAGNOSTIC_CODE(0x0081b3c8, nfs::audio::SoundSettingsPage::ReadLayoutActive);
NFS_BIND_CODE(0x0081b500, nfs::audio::SoundSettingsPage::ClampToRange);
NFS_DIAGNOSTIC_CODE(0x0081b500, nfs::audio::SoundSettingsPage::ClampToRange);
NFS_BIND_CODE(0x0081b269, nfs::audio::SoundSettingsPage::UpdateWord24);
NFS_DIAGNOSTIC_CODE(0x0081b269, nfs::audio::SoundSettingsPage::UpdateWord24);
NFS_BIND_CODE(0x0081b662, nfs::audio::SoundSettingsPage::ReadByte2a);
NFS_DIAGNOSTIC_CODE(0x0081b662, nfs::audio::SoundSettingsPage::ReadByte2a);
