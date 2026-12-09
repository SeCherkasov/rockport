#pragma once

#include "game/camera/original_data/objects.h"

namespace nfs::copy {

struct RoadsideCameraEyeStorage {
    float position[3];
    uint8_t unk_0C[4];
};
static_assert(sizeof(RoadsideCameraEyeStorage) == sizeof(Bss_009110B0));
static_assert(offsetof(RoadsideCameraEyeStorage, position) == 0);

extern uint32_t cubicCameraDefaultBasisOverride __asm__("cubicCameraDefaultBasisOverride");
extern RoadsideCameraEyeStorage roadsideCameraLastEye __asm__("roadsideCameraLastEye");
extern float cubicCameraAccelerationThreshold __asm__("cubicCameraAccelerationThreshold");
extern uint32_t cubicCameraDefaultTurnWord __asm__("cubicCameraDefaultTurnWord");

namespace raw {
extern unsigned char cubicCameraDefaultBasisOverride[] __asm__("cubicCameraDefaultBasisOverride");
extern unsigned char roadsideCameraLastEye[] __asm__("roadsideCameraLastEye");
extern unsigned char cubicCameraAccelerationThreshold[] __asm__("cubicCameraAccelerationThreshold");
extern unsigned char cubicCameraDefaultTurnWord[] __asm__("cubicCameraDefaultTurnWord");
}  // namespace raw

namespace at {
inline constexpr unsigned cubicCameraDefaultBasisOverride = 0x009B0890u;
inline constexpr unsigned roadsideCameraLastEye = 0x009110B0u;
inline constexpr unsigned cubicCameraAccelerationThreshold = 0x009111E0u;
inline constexpr unsigned cubicCameraDefaultTurnWord = 0x009111E4u;
}  // namespace at
}  // namespace nfs::copy
