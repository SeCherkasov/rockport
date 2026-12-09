#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

// The legacy records retain positional code slots. The names below identify
// the address points published by constructors and restored by teardown.
struct CameraAnchorAndObserverDispatch {
    char cameraAnchorTag[13];
    std::uint8_t unk_0d[3];
    NfsCodePtr attachmentObserverBaseDispatch;
};
static_assert(offsetof(CameraAnchorAndObserverDispatch, cameraAnchorTag) == 0x0);
static_assert(offsetof(CameraAnchorAndObserverDispatch, unk_0d) == 0xd);
static_assert(offsetof(CameraAnchorAndObserverDispatch, attachmentObserverBaseDispatch) == 0x10);
static_assert(sizeof(CameraAnchorAndObserverDispatch) == 0x14);

struct AnimationExtendedKindDispatch {
    NfsCodePtr slots[19];
    std::uint8_t unk_4c[4];
};
static_assert(offsetof(AnimationExtendedKindDispatch, slots) == 0x0);
static_assert(offsetof(AnimationExtendedKindDispatch, unk_4c) == 0x4c);
static_assert(sizeof(AnimationExtendedKindDispatch) == 0x50);

struct AnimationKind8And17Dispatch {
    NfsCodePtr animationKind08Dispatch[16];
    NfsCodePtr animationKind17Dispatch[19];
    std::uint8_t unk_8c[4];
};
static_assert(offsetof(AnimationKind8And17Dispatch, animationKind08Dispatch) == 0x0);
static_assert(offsetof(AnimationKind8And17Dispatch, animationKind17Dispatch) == 0x40);
static_assert(offsetof(AnimationKind8And17Dispatch, unk_8c) == 0x8c);
static_assert(sizeof(AnimationKind8And17Dispatch) == 0x90);

using CyclicPosePairDispatch = NfsCodePtr[16];
static_assert(sizeof(CyclicPosePairDispatch) == 0x40);

struct AnimationChannelKindDispatch {
    NfsCodePtr animationKind05Dispatch[16];
    NfsCodePtr animationKind07Dispatch[16];
    NfsCodePtr animationKind03Dispatch[16];
    NfsCodePtr animationKind10Dispatch[19];
};
static_assert(offsetof(AnimationChannelKindDispatch, animationKind05Dispatch) == 0x0);
static_assert(offsetof(AnimationChannelKindDispatch, animationKind07Dispatch) == 0x40);
static_assert(offsetof(AnimationChannelKindDispatch, animationKind03Dispatch) == 0x80);
static_assert(offsetof(AnimationChannelKindDispatch, animationKind10Dispatch) == 0xc0);
static_assert(sizeof(AnimationChannelKindDispatch) == 0x10c);

struct PacketAndSoundObjectDispatch {
    NfsCodePtr simulationPacketBaseDispatch[6];
    NfsCodePtr soundObjectBaseDispatch;
};
static_assert(offsetof(PacketAndSoundObjectDispatch, simulationPacketBaseDispatch) == 0x0);
static_assert(offsetof(PacketAndSoundObjectDispatch, soundObjectBaseDispatch) == 0x18);
static_assert(sizeof(PacketAndSoundObjectDispatch) == 0x1c);

namespace raw {
extern unsigned char cameraAnchorTag[] __asm__("cameraAnchorTag");
extern unsigned char attachmentObserverBaseDispatch[] __asm__("attachmentObserverBaseDispatch");
extern unsigned char animationKind15Dispatch[] __asm__("animationKind15Dispatch");
extern unsigned char animationKind14Dispatch[] __asm__("animationKind14Dispatch");
extern unsigned char animationKind08Dispatch[] __asm__("animationKind08Dispatch");
extern unsigned char animationKind17Dispatch[] __asm__("animationKind17Dispatch");
extern unsigned char cyclicPosePairDispatch[] __asm__("cyclicPosePairDispatch");
extern unsigned char animationKind05Dispatch[] __asm__("animationKind05Dispatch");
extern unsigned char animationKind07Dispatch[] __asm__("animationKind07Dispatch");
extern unsigned char animationKind03Dispatch[] __asm__("animationKind03Dispatch");
extern unsigned char animationKind10Dispatch[] __asm__("animationKind10Dispatch");
extern unsigned char simulationPacketBaseDispatch[] __asm__("simulationPacketBaseDispatch");
extern unsigned char soundObjectBaseDispatch[] __asm__("soundObjectBaseDispatch");
}  // namespace raw

namespace at {
inline constexpr unsigned cameraAnchorTag = 0x008952e0u;
inline constexpr unsigned attachmentObserverBaseDispatch = 0x008952f0u;
inline constexpr unsigned animationKind15Dispatch = 0x008957c8u;
inline constexpr unsigned animationKind14Dispatch = 0x00895818u;
inline constexpr unsigned animationKind08Dispatch = 0x00895b20u;
inline constexpr unsigned animationKind17Dispatch = 0x00895b60u;
inline constexpr unsigned cyclicPosePairDispatch = 0x00895c00u;
inline constexpr unsigned animationKind05Dispatch = 0x00895c98u;
inline constexpr unsigned animationKind07Dispatch = 0x00895cd8u;
inline constexpr unsigned animationKind03Dispatch = 0x00895d18u;
inline constexpr unsigned animationKind10Dispatch = 0x00895d58u;
inline constexpr unsigned simulationPacketBaseDispatch = 0x008967e4u;
inline constexpr unsigned soundObjectBaseDispatch = 0x008967fcu;
}  // namespace at

}  // namespace nfs::copy
