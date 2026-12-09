#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY float cubicApproximationCoefficient __asm__("cubicApproximationCoefficient");

namespace raw {
extern unsigned char cubicApproximationCoefficient[] __asm__("cubicApproximationCoefficient");
}  // namespace raw

namespace at {
inline constexpr unsigned cubicApproximationCoefficient = 0x008ae830u;
}  // namespace at

}  // namespace nfs::copy
