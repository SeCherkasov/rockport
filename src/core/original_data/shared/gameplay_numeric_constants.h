#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

// Shared simulation units and numeric sentinels. Preserve original memory
// operands, rounding widths and the address identity of the null key.
extern NFS_COPY_READONLY float sharedMetresPerSecondPerMilePerHour __asm__("sharedMetresPerSecondPerMilePerHour");
extern NFS_COPY_READONLY float sharedTurnsPerDegree __asm__("sharedTurnsPerDegree");
extern NFS_COPY_READONLY float sharedDegreesPerTurn __asm__("sharedDegreesPerTurn");
extern NFS_COPY_READONLY float sharedTurnsPerRadian __asm__("sharedTurnsPerRadian");
extern NFS_COPY_READONLY float sharedFixed16Unit __asm__("sharedFixed16Unit");
extern NFS_COPY_READONLY float sharedNegativePi __asm__("sharedNegativePi");
extern NFS_COPY_READONLY float sharedUnsigned32WrapFloat __asm__("sharedUnsigned32WrapFloat");
extern NFS_COPY_READONLY float sharedStandardGravity __asm__("sharedStandardGravity");
extern NFS_COPY_READONLY float sharedHalfPi __asm__("sharedHalfPi");
extern NFS_COPY_READONLY NfsDouble sharedDoubleZero __asm__("sharedDoubleZero");
extern NFS_COPY_READONLY NfsDouble sharedDoubleOne __asm__("sharedDoubleOne");
extern std::uint32_t sharedNullGameKey __asm__("sharedNullGameKey");

namespace raw {
extern unsigned char sharedMetresPerSecondPerMilePerHour[] __asm__("sharedMetresPerSecondPerMilePerHour");
extern unsigned char sharedTurnsPerDegree[] __asm__("sharedTurnsPerDegree");
extern unsigned char sharedDegreesPerTurn[] __asm__("sharedDegreesPerTurn");
extern unsigned char sharedTurnsPerRadian[] __asm__("sharedTurnsPerRadian");
extern unsigned char sharedFixed16Unit[] __asm__("sharedFixed16Unit");
extern unsigned char sharedNegativePi[] __asm__("sharedNegativePi");
extern unsigned char sharedUnsigned32WrapFloat[] __asm__("sharedUnsigned32WrapFloat");
extern unsigned char sharedStandardGravity[] __asm__("sharedStandardGravity");
extern unsigned char sharedHalfPi[] __asm__("sharedHalfPi");
extern unsigned char sharedDoubleZero[] __asm__("sharedDoubleZero");
extern unsigned char sharedDoubleOne[] __asm__("sharedDoubleOne");
extern unsigned char sharedNullGameKey[] __asm__("sharedNullGameKey");
}  // namespace raw

namespace at {
inline constexpr unsigned sharedMetresPerSecondPerMilePerHour = 0x00890958u;
inline constexpr unsigned sharedTurnsPerDegree = 0x0089095cu;
inline constexpr unsigned sharedDegreesPerTurn = 0x00890960u;
inline constexpr unsigned sharedTurnsPerRadian = 0x00890964u;
inline constexpr unsigned sharedFixed16Unit = 0x00890980u;
inline constexpr unsigned sharedNegativePi = 0x0089120cu;
inline constexpr unsigned sharedUnsigned32WrapFloat = 0x00891214u;
inline constexpr unsigned sharedStandardGravity = 0x00891608u;
inline constexpr unsigned sharedHalfPi = 0x00891654u;
inline constexpr unsigned sharedDoubleZero = 0x008942e0u;
inline constexpr unsigned sharedDoubleOne = 0x008942e8u;
inline constexpr unsigned sharedNullGameKey = 0x0091ddbcu;
}  // namespace at

}  // namespace nfs::copy
