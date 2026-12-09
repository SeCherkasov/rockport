#include "game/audio/device/sound_device_settings.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
unsigned IdFlagChanges_8251a0();

namespace {
struct HostVersion {
    unsigned size;
    unsigned major;
    unsigned minor;
    unsigned build;
    unsigned platform;
    char servicePack[128];
};

// All three probes share the original scratch lifetime and early exits.
int ProbeCapabilities(bool oldest) {
    int flags = 1;
    if (::nfs::Named<unsigned()>(&IdFlagChanges_8251a0)() == 0) {
        return flags;
    }
    unsigned char probe[16];
    ::nfs::CodeAt<void(void*, unsigned)>(0x008251bdu)(probe, 0u);
    if (*reinterpret_cast<unsigned*>(probe) < 1u) {
        return flags;
    }
    ::nfs::CodeAt<void(void*, unsigned)>(0x008251bdu)(probe, 1u);
    if ((probe[15] & 0x02u) != 0u && !oldest) {
        flags = 3;
    }
    ::nfs::CodeAt<void(void*, unsigned)>(0x008251bdu)(probe, 0x80000001u);
    if ((probe[15] & 0x80u) != 0u) {
        flags |= 4;
    }
    return flags;
}
} // namespace

int SoundDeviceSettings::PlatformCapabilities() {
    HostVersion version;
    version.size = 0x94u;
    ::nfs::platform::ReadHostVersion(&version);
    const bool oldest = version.platform == 1u && version.minor == 0u;
    return ProbeCapabilities(oldest);
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0082261b, nfs::audio::SoundDeviceSettings::PlatformCapabilities);
NFS_DIAGNOSTIC_CODE(0x0082261b, nfs::audio::SoundDeviceSettings::PlatformCapabilities);
