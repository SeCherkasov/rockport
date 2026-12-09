#pragma once

#include <cstddef>

namespace nfs::race {

// The launch inputs shared by startup, quick game, and replay synchronization.
// Keep the untouched words and the float's exact bit representation.
struct __attribute__((may_alias)) RuntimeLaunchOptions {
    int trackNumber;
    const char* playerCarName;
    const char* rivalCarName;
    const char* aiPresetName;
    const char* unk_10;
    unsigned entryCount;
    unsigned lapCount;
    unsigned disableCops;
    unsigned frontendMappingOption;
    unsigned startupScaleBits;
    unsigned catchUp;
    unsigned startupMarker;
    int firstOverride;
    unsigned secondOverride;
    const char* unk_38;

    static RuntimeLaunchOptions& Current();
};
static_assert(offsetof(RuntimeLaunchOptions, trackNumber) == 0x0);
static_assert(offsetof(RuntimeLaunchOptions, playerCarName) == 0x4);
static_assert(offsetof(RuntimeLaunchOptions, rivalCarName) == 0x8);
static_assert(offsetof(RuntimeLaunchOptions, aiPresetName) == 0xc);
static_assert(offsetof(RuntimeLaunchOptions, unk_10) == 0x10);
static_assert(offsetof(RuntimeLaunchOptions, entryCount) == 0x14);
static_assert(offsetof(RuntimeLaunchOptions, lapCount) == 0x18);
static_assert(offsetof(RuntimeLaunchOptions, disableCops) == 0x1c);
static_assert(offsetof(RuntimeLaunchOptions, frontendMappingOption) == 0x20);
static_assert(offsetof(RuntimeLaunchOptions, startupScaleBits) == 0x24);
static_assert(offsetof(RuntimeLaunchOptions, catchUp) == 0x28);
static_assert(offsetof(RuntimeLaunchOptions, startupMarker) == 0x2c);
static_assert(offsetof(RuntimeLaunchOptions, firstOverride) == 0x30);
static_assert(offsetof(RuntimeLaunchOptions, secondOverride) == 0x34);
static_assert(offsetof(RuntimeLaunchOptions, unk_38) == 0x38);
static_assert(sizeof(RuntimeLaunchOptions) == 0x3c);
static_assert(alignof(RuntimeLaunchOptions) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern RuntimeLaunchOptions runtimeLaunchOptions;
}
#endif

inline RuntimeLaunchOptions& RuntimeLaunchOptions::Current() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::runtimeLaunchOptions;
#else
    return *reinterpret_cast<RuntimeLaunchOptions*>(0x008f86a4u);
#endif
}

}  // namespace nfs::race
