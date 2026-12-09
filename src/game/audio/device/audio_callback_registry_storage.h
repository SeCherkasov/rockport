#pragma once

#include <cstddef>

namespace nfs::audio {

struct AudioLibraryState {
    unsigned char ready;
    unsigned char lockDepth;
    unsigned char voiceServiceHookCount;
    unsigned char deviceCallbackCount;
    short voiceCount;
    unsigned char listenerCount;
    unsigned char deviceFeatureFlags;
    unsigned serviceTicks;
};
static_assert(offsetof(AudioLibraryState, ready) == 0);
static_assert(offsetof(AudioLibraryState, lockDepth) == 1);
static_assert(offsetof(AudioLibraryState, voiceServiceHookCount) == 2);
static_assert(offsetof(AudioLibraryState, deviceCallbackCount) == 3);
static_assert(offsetof(AudioLibraryState, voiceCount) == 4);
static_assert(offsetof(AudioLibraryState, listenerCount) == 6);
static_assert(offsetof(AudioLibraryState, deviceFeatureFlags) == 7);
static_assert(offsetof(AudioLibraryState, serviceTicks) == 8);
static_assert(sizeof(AudioLibraryState) == 0x0c);

// The middleware indexes the callback tables using signed byte counts.
// Keep the flags and all three tables in the same physical object.
struct AudioCallbackRegistryStorage {
    AudioLibraryState library;
    void (*voiceServiceHooks[6])();
    void (*deviceCallbacks[6])();
    void (*eventListeners[4])(int*);
};
static_assert(offsetof(AudioCallbackRegistryStorage, library) == 0);
static_assert(offsetof(AudioCallbackRegistryStorage, voiceServiceHooks) == 0x0c);
static_assert(offsetof(AudioCallbackRegistryStorage, deviceCallbacks) == 0x24);
static_assert(offsetof(AudioCallbackRegistryStorage, eventListeners) == 0x3c);
static_assert(sizeof(AudioCallbackRegistryStorage) == 0x4c);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern AudioCallbackRegistryStorage audioCallbackRegistryStorage;
#else
inline constexpr unsigned kComparisonAudioCallbackState = 0x009C2188u;
#endif

[[gnu::always_inline]] inline AudioCallbackRegistryStorage& AudioCallbackState() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return audioCallbackRegistryStorage;
#else
    return *reinterpret_cast<AudioCallbackRegistryStorage*>(kComparisonAudioCallbackState);
#endif
}

}  // namespace nfs::audio
