#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
// On-disk prefix used while preparing the two entry payloads. Not an allocation size.
struct AudioModuleInstallHeader {
    unsigned char unk_00[0x14];
    unsigned alignment;
    unsigned imageBytes;
    unsigned unk_1c;
    unsigned firstSourceOffset;
    unsigned firstBytes;
    unsigned secondSourceOffset;
    unsigned secondBytes;
    unsigned fixupsOffset;
    unsigned char unk_34[8];
    unsigned handle;
    int firstSlot;
    int secondSlot;
};
static_assert(offsetof(AudioModuleInstallHeader, imageBytes) == 0x18);
static_assert(offsetof(AudioModuleInstallHeader, firstSourceOffset) == 0x20);
static_assert(offsetof(AudioModuleInstallHeader, fixupsOffset) == 0x30);
static_assert(offsetof(AudioModuleInstallHeader, handle) == 0x3c);
static_assert(offsetof(AudioModuleInstallHeader, secondSlot) == 0x44);

class AudioModuleInstaller {
public:
    using Relocate = int(void* image, int bytes, int alignment);
    using Allocate = void*(int bytes);

    // Cdecl entries borrow the four original words for late callback/name/flags reads.
    static int Prepare(void* source, const char* name, int flags, Relocate* relocate);
    static int Begin(void* source, const char* name, int flags, Allocate* allocate);
    static void Poll();

    static int PrepareIncoming(volatile unsigned* input);
    static int BeginIncoming(volatile unsigned* input);
};
}  // namespace nfs::audio
