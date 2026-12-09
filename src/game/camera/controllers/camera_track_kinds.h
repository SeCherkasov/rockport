#pragma once

#include <cstddef>
#include <cstdint>
#include "game/math/calculation.h"

namespace nfs::camera {

using CameraTrackCallback = void (*)();

struct CameraTrackKind {
    const void* name;
    unsigned key;
    const void* replayName;
    unsigned replayKey;
#if defined(__x86_64__)
    math::Calculation (*weight)(void*);
    unsigned char (*flag)(void*);
#else
    CameraTrackCallback weight;
    CameraTrackCallback flag;
#endif
};

#if defined(__i386__)
static_assert(sizeof(CameraTrackKind) == 0x18);
#endif
#if defined(__i386__)
static_assert(offsetof(CameraTrackKind, key) == 0x04);
#endif
#if defined(__i386__)
static_assert(offsetof(CameraTrackKind, replayName) == 0x08);
#endif
#if defined(__i386__)
static_assert(offsetof(CameraTrackKind, replayKey) == 0x0c);
#endif
#if defined(__i386__)
static_assert(offsetof(CameraTrackKind, weight) == 0x10);
#endif
#if defined(__i386__)
static_assert(offsetof(CameraTrackKind, flag) == 0x14);
#endif

using CameraTrackKindTable = CameraTrackKind[6];
using CameraTrackDefaultWords = std::uint32_t[0x21];

#if defined(__i386__)
static_assert(sizeof(CameraTrackKindTable) == 0x90);
#endif
#if defined(__i386__)
static_assert(sizeof(CameraTrackDefaultWords) == 0x84);
#endif

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
alignas(16) extern CameraTrackKindTable cameraTrackKinds;
alignas(16) extern const CameraTrackDefaultWords cameraTrackDefaultWords;
#endif

inline CameraTrackKindTable& CameraTrackKinds() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return cameraTrackKinds;
#else
    return *reinterpret_cast<CameraTrackKindTable*>(0x008ee3a0u);
#endif
}

inline const CameraTrackDefaultWords& CameraTrackDefaults() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return cameraTrackDefaultWords;
#else
    return *reinterpret_cast<const CameraTrackDefaultWords*>(0x008ee430u);
#endif
}

}  // namespace nfs::camera
