#pragma once

#include "game/camera/controllers/camera_word_vector.h"

namespace nfs::camera {

struct __attribute__((may_alias)) CameraMembershipList {
    unsigned unk_00;
    void* volatile sentinel;
    unsigned unk_08;
};
static_assert(sizeof(CameraMembershipList) == 0x0c);
static_assert(offsetof(CameraMembershipList, sentinel) == 4);

struct CameraDirectorRegistryStorage {
    CameraWordVector words;
    unsigned inlineEntries[2];
};
static_assert(sizeof(CameraDirectorRegistryStorage) == 0x18);
static_assert(offsetof(CameraDirectorRegistryStorage, inlineEntries) == 0x10);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern CameraMembershipList* cameraMembershipList __asm__("cameraMembershipList");
extern CameraDirectorRegistryStorage cameraDirectorRegistry __asm__("cameraDirectorRegistry");
#endif

[[gnu::always_inline]] inline CameraMembershipList*& CameraMembershipListSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return cameraMembershipList;
#else
    return *reinterpret_cast<CameraMembershipList**>(0x00911050u);
#endif
}
[[gnu::always_inline]] inline unsigned CameraMembershipListAddress() {
    return reinterpret_cast<unsigned>(&CameraMembershipListSlot());
}

[[gnu::always_inline]] inline CameraDirectorRegistryStorage& CameraDirectorRegistry() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return cameraDirectorRegistry;
#else
    return *reinterpret_cast<CameraDirectorRegistryStorage*>(0x009112fcu);
#endif
}
[[gnu::always_inline]] inline unsigned CameraDirectorRegistryAddress() {
    return reinterpret_cast<unsigned>(&CameraDirectorRegistry());
}
[[gnu::always_inline]] inline unsigned CameraDirectorRegistryDataAddress() {
    return reinterpret_cast<unsigned>(&CameraDirectorRegistry().words.data);
}
[[gnu::always_inline]] inline unsigned CameraDirectorRegistryCountAddress() {
    return reinterpret_cast<unsigned>(&CameraDirectorRegistry().words.count);
}

struct CameraDirectorRegistryLocation {
    [[gnu::always_inline]] static inline unsigned Address() { return CameraDirectorRegistryAddress(); }
};
inline constexpr CameraDirectorRegistryLocation kCameraDirectorRegistry;

}  // namespace nfs::camera
