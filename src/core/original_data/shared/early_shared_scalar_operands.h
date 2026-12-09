#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

struct EarlySharedFloatOperand {
    float value;
};
static_assert(sizeof(EarlySharedFloatOperand) == sizeof(float));
static_assert(offsetof(EarlySharedFloatOperand, value) == 0);

extern NFS_COPY_READONLY float earlySharedFloatOneOver127 __asm__("earlySharedFloatOneOver127");
extern NFS_COPY_READONLY EarlySharedFloatOperand earlySharedFloatTen __asm__("earlySharedFloatTen");
extern NFS_COPY_READONLY float earlySharedFloat0p1 __asm__("earlySharedFloat0p1");
extern NFS_COPY_READONLY float earlySharedFloatTwo __asm__("earlySharedFloatTwo");
extern NFS_COPY_READONLY float earlySharedFloat1p5 __asm__("earlySharedFloat1p5");
extern NFS_COPY_READONLY float earlySharedFloat0p001 __asm__("earlySharedFloat0p001");
extern NFS_COPY_READONLY float earlySharedFloatFive __asm__("earlySharedFloatFive");
extern NFS_COPY_READONLY float earlySharedFloatNegativeOne __asm__("earlySharedFloatNegativeOne");
extern NFS_COPY_READONLY float earlySharedFloatFifteen __asm__("earlySharedFloatFifteen");
extern NFS_COPY_READONLY float earlySharedFloatNegativeFive __asm__("earlySharedFloatNegativeFive");
extern NFS_COPY_READONLY float earlySharedFloatEight __asm__("earlySharedFloatEight");
extern NFS_COPY_READONLY float earlySharedFloatTwentyFive __asm__("earlySharedFloatTwentyFive");
extern NFS_COPY_READONLY float earlySharedFloat0p01 __asm__("earlySharedFloat0p01");
extern NFS_COPY_READONLY float earlySharedFloatNegative0p2 __asm__("earlySharedFloatNegative0p2");
extern NFS_COPY_READONLY float earlySharedFloatFifty __asm__("earlySharedFloatFifty");
extern NFS_COPY_READONLY float earlySharedFloatNine __asm__("earlySharedFloatNine");
extern NFS_COPY_READONLY float earlySharedFloatNegativeThousand __asm__("earlySharedFloatNegativeThousand");
extern NFS_COPY_READONLY float earlySharedFloat1eMinus20 __asm__("earlySharedFloat1eMinus20");
extern NFS_COPY_READONLY float earlySharedFloat1p2 __asm__("earlySharedFloat1p2");
extern NFS_COPY_READONLY float earlySharedFloatNegativeTwo __asm__("earlySharedFloatNegativeTwo");
extern NFS_COPY_READONLY float earlySharedFloat0p05 __asm__("earlySharedFloat0p05");
extern NFS_COPY_READONLY float earlySharedFloat0p03 __asm__("earlySharedFloat0p03");
extern NFS_COPY_READONLY float earlySharedFloatOneEighth __asm__("earlySharedFloatOneEighth");
extern NFS_COPY_READONLY EarlySharedFloatOperand earlySharedFloatHundred __asm__("earlySharedFloatHundred");

namespace raw {
extern unsigned char earlySharedFloatOneOver127[] __asm__("earlySharedFloatOneOver127");
extern unsigned char earlySharedFloatTen[] __asm__("earlySharedFloatTen");
extern unsigned char earlySharedFloat0p1[] __asm__("earlySharedFloat0p1");
extern unsigned char earlySharedFloatTwo[] __asm__("earlySharedFloatTwo");
extern unsigned char earlySharedFloat1p5[] __asm__("earlySharedFloat1p5");
extern unsigned char earlySharedFloat0p001[] __asm__("earlySharedFloat0p001");
extern unsigned char earlySharedFloatFive[] __asm__("earlySharedFloatFive");
extern unsigned char earlySharedFloatNegativeOne[] __asm__("earlySharedFloatNegativeOne");
extern unsigned char earlySharedFloatFifteen[] __asm__("earlySharedFloatFifteen");
extern unsigned char earlySharedFloatNegativeFive[] __asm__("earlySharedFloatNegativeFive");
extern unsigned char earlySharedFloatEight[] __asm__("earlySharedFloatEight");
extern unsigned char earlySharedFloatTwentyFive[] __asm__("earlySharedFloatTwentyFive");
extern unsigned char earlySharedFloat0p01[] __asm__("earlySharedFloat0p01");
extern unsigned char earlySharedFloatNegative0p2[] __asm__("earlySharedFloatNegative0p2");
extern unsigned char earlySharedFloatFifty[] __asm__("earlySharedFloatFifty");
extern unsigned char earlySharedFloatNine[] __asm__("earlySharedFloatNine");
extern unsigned char earlySharedFloatNegativeThousand[] __asm__("earlySharedFloatNegativeThousand");
extern unsigned char earlySharedFloat1eMinus20[] __asm__("earlySharedFloat1eMinus20");
extern unsigned char earlySharedFloat1p2[] __asm__("earlySharedFloat1p2");
extern unsigned char earlySharedFloatNegativeTwo[] __asm__("earlySharedFloatNegativeTwo");
extern unsigned char earlySharedFloat0p05[] __asm__("earlySharedFloat0p05");
extern unsigned char earlySharedFloat0p03[] __asm__("earlySharedFloat0p03");
extern unsigned char earlySharedFloatOneEighth[] __asm__("earlySharedFloatOneEighth");
extern unsigned char earlySharedFloatHundred[] __asm__("earlySharedFloatHundred");
}  // namespace raw

namespace at {
inline constexpr unsigned earlySharedFloatOneOver127 = 0x00890BF0u;
inline constexpr unsigned earlySharedFloatTen = 0x00890BF8u;
inline constexpr unsigned earlySharedFloat0p1 = 0x00890CD4u;
inline constexpr unsigned earlySharedFloatTwo = 0x00890D3Cu;
inline constexpr unsigned earlySharedFloat1p5 = 0x00890D44u;
inline constexpr unsigned earlySharedFloat0p001 = 0x00890D60u;
inline constexpr unsigned earlySharedFloatFive = 0x00890DA4u;
inline constexpr unsigned earlySharedFloatNegativeOne = 0x00890DA8u;
inline constexpr unsigned earlySharedFloatFifteen = 0x00890DACu;
inline constexpr unsigned earlySharedFloatNegativeFive = 0x00890DB8u;
inline constexpr unsigned earlySharedFloatEight = 0x00890DBCu;
inline constexpr unsigned earlySharedFloatTwentyFive = 0x00890DC0u;
inline constexpr unsigned earlySharedFloat0p01 = 0x00890DC4u;
inline constexpr unsigned earlySharedFloatNegative0p2 = 0x00890DCCu;
inline constexpr unsigned earlySharedFloatFifty = 0x00890DD0u;
inline constexpr unsigned earlySharedFloatNine = 0x00890DD8u;
inline constexpr unsigned earlySharedFloatNegativeThousand = 0x00890DE4u;
inline constexpr unsigned earlySharedFloat1eMinus20 = 0x00890DFCu;
inline constexpr unsigned earlySharedFloat1p2 = 0x00890E04u;
inline constexpr unsigned earlySharedFloatNegativeTwo = 0x00890E94u;
inline constexpr unsigned earlySharedFloat0p05 = 0x00890EA8u;
inline constexpr unsigned earlySharedFloat0p03 = 0x00890EACu;
inline constexpr unsigned earlySharedFloatOneEighth = 0x00890F14u;
inline constexpr unsigned earlySharedFloatHundred = 0x00890FC8u;
}  // namespace at
}  // namespace nfs::copy
