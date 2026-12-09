#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

namespace raw {
extern unsigned char sharedKilometresPerHourToMetresPerSecond[] __asm__("sharedKilometresPerHourToMetresPerSecond");
extern unsigned char sharedMilesToKilometres[] __asm__("sharedMilesToKilometres");
extern unsigned char sharedNegativeDegreesToTurns[] __asm__("sharedNegativeDegreesToTurns");
extern unsigned char sharedInchesToMetres[] __asm__("sharedInchesToMetres");
extern unsigned char sharedFootPoundsToNewtonMetres[] __asm__("sharedFootPoundsToNewtonMetres");
extern unsigned char sharedRpmToRadiansPerSecond[] __asm__("sharedRpmToRadiansPerSecond");
extern unsigned char sharedOneTwelfth[] __asm__("sharedOneTwelfth");
extern unsigned char sharedNewtonMetresToFootPounds[] __asm__("sharedNewtonMetresToFootPounds");
}  // namespace raw

namespace at {
inline constexpr unsigned sharedKilometresPerHourToMetresPerSecond = 0x008A0294u;
inline constexpr unsigned sharedMilesToKilometres = 0x008A0298u;
inline constexpr unsigned sharedNegativeDegreesToTurns = 0x008A3874u;
inline constexpr unsigned sharedInchesToMetres = 0x008A9388u;
inline constexpr unsigned sharedFootPoundsToNewtonMetres = 0x008A938Cu;
inline constexpr unsigned sharedRpmToRadiansPerSecond = 0x008A9398u;
inline constexpr unsigned sharedOneTwelfth = 0x008A939Cu;
inline constexpr unsigned sharedNewtonMetresToFootPounds = 0x008AAE88u;
}  // namespace at

}  // namespace nfs::copy
