#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY float sharedNumeric200 __asm__("sharedNumeric200");
extern NFS_COPY_READONLY float sharedNumeric0p002 __asm__("sharedNumeric0p002");
extern NFS_COPY_READONLY float sharedNumeric7000 __asm__("sharedNumeric7000");
extern NFS_COPY_READONLY float sharedNumeric60 __asm__("sharedNumeric60");

namespace raw {
extern unsigned char sharedNumeric200[] __asm__("sharedNumeric200");
extern unsigned char sharedNumeric0p002[] __asm__("sharedNumeric0p002");
extern unsigned char sharedNumeric7000[] __asm__("sharedNumeric7000");
extern unsigned char sharedNumeric60[] __asm__("sharedNumeric60");
}  // namespace raw

namespace at {
inline constexpr unsigned sharedNumeric200 = 0x008970ccu;
inline constexpr unsigned sharedNumeric0p002 = 0x00897188u;
inline constexpr unsigned sharedNumeric7000 = 0x00899100u;
inline constexpr unsigned sharedNumeric60 = 0x00899c94u;
}  // namespace at

}  // namespace nfs::copy
