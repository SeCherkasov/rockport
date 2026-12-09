#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY float sharedInputAndMathReadingMidpoint __asm__("sharedInputAndMathReadingMidpoint");

extern NFS_COPY_READONLY float sharedVehicleAndMathNegativeOne __asm__("sharedVehicleAndMathNegativeOne");

extern NFS_COPY_READONLY float sharedVehicleAndMathEpsilon __asm__("sharedVehicleAndMathEpsilon");

extern NFS_COPY_READONLY float sharedFullTurnRadians __asm__("sharedFullTurnRadians");

extern NFS_COPY_READONLY float sharedAttributeAndVehicleEpsilon __asm__("sharedAttributeAndVehicleEpsilon");

namespace raw {
extern unsigned char sharedInputAndMathReadingMidpoint[] __asm__("sharedInputAndMathReadingMidpoint");
extern unsigned char sharedVehicleAndMathNegativeOne[] __asm__("sharedVehicleAndMathNegativeOne");
extern unsigned char sharedVehicleAndMathEpsilon[] __asm__("sharedVehicleAndMathEpsilon");
extern unsigned char sharedFullTurnRadians[] __asm__("sharedFullTurnRadians");
extern unsigned char sharedAttributeAndVehicleEpsilon[] __asm__("sharedAttributeAndVehicleEpsilon");
}  // namespace raw

namespace at {
inline constexpr unsigned sharedInputAndMathReadingMidpoint = 0x008af2c8u;
inline constexpr unsigned sharedVehicleAndMathNegativeOne = 0x008aac20u;
inline constexpr unsigned sharedVehicleAndMathEpsilon = 0x008aabe0u;
inline constexpr unsigned sharedFullTurnRadians = 0x008aabd8u;
inline constexpr unsigned sharedAttributeAndVehicleEpsilon = 0x008a92d4u;
}  // namespace at

}  // namespace nfs::copy
