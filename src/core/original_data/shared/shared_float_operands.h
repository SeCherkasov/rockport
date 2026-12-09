#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

// Shared numeric operands with independent consumers in multiple modules.
// Keep their distinct addresses and binary32 widths.
extern NFS_COPY_READONLY float sharedFloat5eMinus4 __asm__("sharedFloat5eMinus4");
extern NFS_COPY_READONLY float sharedFloat80 __asm__("sharedFloat80");
extern NFS_COPY_READONLY float sharedFloat12 __asm__("sharedFloat12");
extern NFS_COPY_READONLY float sharedFloat6 __asm__("sharedFloat6");
extern NFS_COPY_READONLY float sharedFloat55 __asm__("sharedFloat55");
extern NFS_COPY_READONLY float sharedFloatThreeQuarters __asm__("sharedFloatThreeQuarters");
extern NFS_COPY_READONLY float sharedFloat0p4 __asm__("sharedFloat0p4");
extern NFS_COPY_READONLY float sharedFloat0p707 __asm__("sharedFloat0p707");
extern NFS_COPY_READONLY float sharedFloat35 __asm__("sharedFloat35");
extern NFS_COPY_READONLY float sharedFloat144 __asm__("sharedFloat144");
extern NFS_COPY_READONLY float sharedFloat1600 __asm__("sharedFloat1600");
extern NFS_COPY_READONLY float sharedFloatNegativeHalf __asm__("sharedFloatNegativeHalf");
extern NFS_COPY_READONLY float sharedFloatNegative6 __asm__("sharedFloatNegative6");
extern NFS_COPY_READONLY float sharedFloat0p7 __asm__("sharedFloat0p7");
extern NFS_COPY_READONLY float sharedFloat150 __asm__("sharedFloat150");
extern NFS_COPY_READONLY float sharedFloat1p1 __asm__("sharedFloat1p1");
extern NFS_COPY_READONLY float sharedFloat1eMinus5 __asm__("sharedFloat1eMinus5");
extern NFS_COPY_READONLY float sharedFloat16p666668 __asm__("sharedFloat16p666668");
extern NFS_COPY_READONLY float sharedFloat33p333336 __asm__("sharedFloat33p333336");
extern NFS_COPY_READONLY float sharedFloatNegative0p707 __asm__("sharedFloatNegative0p707");
extern NFS_COPY_READONLY float sharedFloat0p15 __asm__("sharedFloat0p15");
extern NFS_COPY_READONLY float sharedFloatQuarter __asm__("sharedFloatQuarter");
extern NFS_COPY_READONLY float sharedFloat16 __asm__("sharedFloat16");
extern NFS_COPY_READONLY float sharedFloatNegative1eMinus5 __asm__("sharedFloatNegative1eMinus5");

// Separate writable operand shared by geometry and road search.
extern float sharedWritableQuarter __asm__("sharedWritableQuarter");

extern NFS_COPY_READONLY float sharedGeometryEpsilon __asm__("sharedGeometryEpsilon");
extern NFS_COPY_READONLY float sharedSixtyMphInMetersPerSecond __asm__("sharedSixtyMphInMetersPerSecond");
extern NFS_COPY_READONLY float sharedFloatNegative15 __asm__("sharedFloatNegative15");
extern NFS_COPY_READONLY float sharedFloatNegative0p3 __asm__("sharedFloatNegative0p3");
extern NFS_COPY_READONLY float sharedFloat450 __asm__("sharedFloat450");
extern NFS_COPY_READONLY float sharedFloat999 __asm__("sharedFloat999");
extern NFS_COPY_READONLY float sharedFloatNegative0p1 __asm__("sharedFloatNegative0p1");
extern NFS_COPY_READONLY float sharedFloat0p025 __asm__("sharedFloat0p025");
extern NFS_COPY_READONLY float sharedFloat500 __asm__("sharedFloat500");
extern NFS_COPY_READONLY float sharedFloat14 __asm__("sharedFloat14");
extern NFS_COPY_READONLY float sharedFloat600 __asm__("sharedFloat600");
extern NFS_COPY_READONLY float sharedFloatFive __asm__("sharedFloatFive");
extern NFS_COPY_READONLY float sharedFloatHalf __asm__("sharedFloatHalf");
extern NFS_COPY_READONLY float sharedFloatTen __asm__("sharedFloatTen");
extern NFS_COPY_READONLY float sharedFloatNegative0p7 __asm__("sharedFloatNegative0p7");
namespace raw {
extern unsigned char sharedWritableQuarter[] __asm__("sharedWritableQuarter");
extern unsigned char sharedFloat5eMinus4[] __asm__("sharedFloat5eMinus4");
extern unsigned char sharedFloat80[] __asm__("sharedFloat80");
extern unsigned char sharedFloat12[] __asm__("sharedFloat12");
extern unsigned char sharedFloat6[] __asm__("sharedFloat6");
extern unsigned char sharedFloat55[] __asm__("sharedFloat55");
extern unsigned char sharedFloatThreeQuarters[] __asm__("sharedFloatThreeQuarters");
extern unsigned char sharedFloat0p4[] __asm__("sharedFloat0p4");
extern unsigned char sharedFloat0p707[] __asm__("sharedFloat0p707");
extern unsigned char sharedFloat35[] __asm__("sharedFloat35");
extern unsigned char sharedFloat144[] __asm__("sharedFloat144");
extern unsigned char sharedFloat1600[] __asm__("sharedFloat1600");
extern unsigned char sharedFloatNegativeHalf[] __asm__("sharedFloatNegativeHalf");
extern unsigned char sharedFloatNegative6[] __asm__("sharedFloatNegative6");
extern unsigned char sharedFloat0p7[] __asm__("sharedFloat0p7");
extern unsigned char sharedFloat150[] __asm__("sharedFloat150");
extern unsigned char sharedFloat1p1[] __asm__("sharedFloat1p1");
extern unsigned char sharedFloat1eMinus5[] __asm__("sharedFloat1eMinus5");
extern unsigned char sharedFloat16p666668[] __asm__("sharedFloat16p666668");
extern unsigned char sharedFloat33p333336[] __asm__("sharedFloat33p333336");
extern unsigned char sharedFloatNegative0p707[] __asm__("sharedFloatNegative0p707");
extern unsigned char sharedFloat0p15[] __asm__("sharedFloat0p15");
extern unsigned char sharedFloatQuarter[] __asm__("sharedFloatQuarter");
extern unsigned char sharedFloat16[] __asm__("sharedFloat16");
extern unsigned char sharedFloatNegative1eMinus5[] __asm__("sharedFloatNegative1eMinus5");
extern unsigned char sharedGeometryEpsilon[] __asm__("sharedGeometryEpsilon");
extern unsigned char sharedSixtyMphInMetersPerSecond[] __asm__("sharedSixtyMphInMetersPerSecond");
extern unsigned char sharedFloatNegative15[] __asm__("sharedFloatNegative15");
extern unsigned char sharedFloatNegative0p3[] __asm__("sharedFloatNegative0p3");
extern unsigned char sharedFloat450[] __asm__("sharedFloat450");
extern unsigned char sharedFloat999[] __asm__("sharedFloat999");
extern unsigned char sharedFloatNegative0p1[] __asm__("sharedFloatNegative0p1");
extern unsigned char sharedFloat0p025[] __asm__("sharedFloat0p025");
extern unsigned char sharedFloat500[] __asm__("sharedFloat500");
extern unsigned char sharedFloat14[] __asm__("sharedFloat14");
extern unsigned char sharedFloat600[] __asm__("sharedFloat600");
extern unsigned char sharedFloatFive[] __asm__("sharedFloatFive");
extern unsigned char sharedFloatHalf[] __asm__("sharedFloatHalf");
extern unsigned char sharedFloatTen[] __asm__("sharedFloatTen");
extern unsigned char sharedFloatNegative0p7[] __asm__("sharedFloatNegative0p7");
}  // namespace raw

namespace at {
inline constexpr unsigned sharedWritableQuarter = 0x00905ce4u;
inline constexpr unsigned sharedFloat5eMinus4 = 0x00891034u;
inline constexpr unsigned sharedFloat80 = 0x00891040u;
inline constexpr unsigned sharedFloat12 = 0x00891044u;
inline constexpr unsigned sharedFloat6 = 0x00891048u;
inline constexpr unsigned sharedFloat55 = 0x0089104cu;
inline constexpr unsigned sharedFloatThreeQuarters = 0x00891050u;
inline constexpr unsigned sharedFloat0p4 = 0x00891054u;
inline constexpr unsigned sharedFloat0p707 = 0x00891058u;
inline constexpr unsigned sharedFloat35 = 0x0089105cu;
inline constexpr unsigned sharedFloat144 = 0x00891060u;
inline constexpr unsigned sharedFloat1600 = 0x00891064u;
inline constexpr unsigned sharedFloatNegativeHalf = 0x00891068u;
inline constexpr unsigned sharedFloatNegative6 = 0x00891078u;
inline constexpr unsigned sharedFloat0p7 = 0x0089107cu;
inline constexpr unsigned sharedFloat150 = 0x008910bcu;
inline constexpr unsigned sharedFloat1p1 = 0x008910c4u;
inline constexpr unsigned sharedFloat1eMinus5 = 0x008910ccu;
inline constexpr unsigned sharedFloat16p666668 = 0x008910d0u;
inline constexpr unsigned sharedFloat33p333336 = 0x008910dcu;
inline constexpr unsigned sharedFloatNegative0p707 = 0x008910e8u;
inline constexpr unsigned sharedFloat0p15 = 0x008910ecu;
inline constexpr unsigned sharedFloatQuarter = 0x008910f0u;
inline constexpr unsigned sharedFloat16 = 0x008910f8u;
inline constexpr unsigned sharedFloatNegative1eMinus5 = 0x00891108u;
inline constexpr unsigned sharedGeometryEpsilon = 0x00891218u;
inline constexpr unsigned sharedSixtyMphInMetersPerSecond = 0x008913e0u;
inline constexpr unsigned sharedFloatNegative15 = 0x008915f0u;
inline constexpr unsigned sharedFloatNegative0p3 = 0x00891644u;
inline constexpr unsigned sharedFloat450 = 0x0089164cu;
inline constexpr unsigned sharedFloat999 = 0x0089165cu;
inline constexpr unsigned sharedFloatNegative0p1 = 0x00891698u;
inline constexpr unsigned sharedFloat0p025 = 0x008916ccu;
inline constexpr unsigned sharedFloat500 = 0x008916d0u;
inline constexpr unsigned sharedFloat14 = 0x008918d0u;
inline constexpr unsigned sharedFloat600 = 0x00891988u;
inline constexpr unsigned sharedFloatFive = 0x008b0e5cu;
inline constexpr unsigned sharedFloatHalf = 0x008b0e70u;
inline constexpr unsigned sharedFloatTen = 0x008b0e78u;
inline constexpr unsigned sharedFloatNegative0p7 = 0x008b21e8u;
}  // namespace at

}  // namespace nfs::copy
