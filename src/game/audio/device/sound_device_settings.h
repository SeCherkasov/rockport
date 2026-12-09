#pragma once

namespace nfs::audio {
// Existing middleware settings: settle the working page or restore its backup,
// and select a device-supported output mode without opening the device.
class SoundDeviceSettings final {
public:
    static int PlatformCapabilities();
    static int Settle();
    static int SetOutputMode(int mode);
};
} // namespace nfs::audio
