#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY float sharedFloat1eMinus6 __asm__("sharedFloat1eMinus6");

extern NFS_COPY_READONLY float millisecondHourPhaseScale __asm__("millisecondHourPhaseScale");

extern NFS_COPY_READONLY float sharedFloat30 __asm__("sharedFloat30");

extern NFS_COPY_READONLY float sharedFloat0p05 __asm__("sharedFloat0p05");

extern NFS_COPY_READONLY float sharedFloat1p2 __asm__("sharedFloat1p2");

extern NFS_COPY_READONLY float sharedFloat36 __asm__("sharedFloat36");
extern NFS_COPY_READONLY float sharedFloat8000 __asm__("sharedFloat8000");
extern NFS_COPY_READONLY float sharedFloat128 __asm__("sharedFloat128");
extern NFS_COPY_READONLY float sharedFloat45 __asm__("sharedFloat45");
extern NFS_COPY_READONLY float sharedFloat1p15 __asm__("sharedFloat1p15");
extern NFS_COPY_READONLY float sharedFloat0p12 __asm__("sharedFloat0p12");
extern NFS_COPY_READONLY float sharedFloat0p05882353 __asm__("sharedFloat0p05882353");
extern NFS_COPY_READONLY float sharedFloatOneSixteenth __asm__("sharedFloatOneSixteenth");

namespace raw {
extern unsigned char sharedFloat1eMinus6[] __asm__("sharedFloat1eMinus6");
extern unsigned char millisecondHourPhaseScale[] __asm__("millisecondHourPhaseScale");
extern unsigned char sharedFloat30[] __asm__("sharedFloat30");
extern unsigned char sharedFloat0p05[] __asm__("sharedFloat0p05");
extern unsigned char sharedFloat1p2[] __asm__("sharedFloat1p2");
extern unsigned char sharedFloat36[] __asm__("sharedFloat36");
extern unsigned char sharedFloat8000[] __asm__("sharedFloat8000");
extern unsigned char sharedFloat128[] __asm__("sharedFloat128");
extern unsigned char sharedFloat45[] __asm__("sharedFloat45");
extern unsigned char sharedFloat1p15[] __asm__("sharedFloat1p15");
extern unsigned char sharedFloat0p12[] __asm__("sharedFloat0p12");
extern unsigned char sharedFloat0p05882353[] __asm__("sharedFloat0p05882353");
extern unsigned char sharedFloatOneSixteenth[] __asm__("sharedFloatOneSixteenth");
}  // namespace raw

namespace at {
inline constexpr unsigned sharedFloat1eMinus6 = 0x008b5a0cu;
inline constexpr unsigned millisecondHourPhaseScale = 0x008b474cu;
inline constexpr unsigned sharedFloat30 = 0x008b2f58u;
inline constexpr unsigned sharedFloat0p05 = 0x008b2e60u;
inline constexpr unsigned sharedFloat1p2 = 0x008b2c0cu;
inline constexpr unsigned sharedFloat36 = 0x00895018u;
inline constexpr unsigned sharedFloat8000 = 0x008a05c4u;
inline constexpr unsigned sharedFloat128 = 0x008a0d64u;
inline constexpr unsigned sharedFloat45 = 0x008a0dbcu;
inline constexpr unsigned sharedFloat1p15 = 0x008af994u;
inline constexpr unsigned sharedFloat0p12 = 0x008af9f4u;
inline constexpr unsigned sharedFloat0p05882353 = 0x008b2aecu;
inline constexpr unsigned sharedFloatOneSixteenth = 0x008b493cu;
}  // namespace at

}  // namespace nfs::copy
