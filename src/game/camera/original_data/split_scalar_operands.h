#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY float cameraFloat0p4Lower __asm__("cameraFloat0p4Lower");

namespace raw {
extern unsigned char cameraFloat0p4Lower[] __asm__("cameraFloat0p4Lower");
}  // namespace raw

namespace at {
inline constexpr unsigned cameraFloat0p4Lower = 0x008a89e4u;
}  // namespace at

}  // namespace nfs::copy
