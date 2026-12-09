#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
struct __attribute__((may_alias)) MixerThreadFlags {
    unsigned char busy;
    unsigned char running;
    unsigned char exitRegistered;
};
static_assert(sizeof(MixerThreadFlags) == 3);
struct __attribute__((may_alias)) MixerThreadHandle {
    void* handle;
    unsigned identifier;
};
static_assert(sizeof(MixerThreadHandle) == 8);

// Device startup/reset and the timed mixer worker share these state flags.
// The existing device stop path clears running and waits for busy to clear.
class MixerThreadService final {
public:
    static int LockedStep();
    static unsigned NFS_STDCALL Run(void* context);
    static void Launch();
    static int StartDevice(int owner);
    static int ResetDevice(int owner);
private:
    static int StartDeviceIncoming(const volatile unsigned* input);
    static int ResetDeviceIncoming(const volatile unsigned* input);
};
} // namespace nfs::audio
