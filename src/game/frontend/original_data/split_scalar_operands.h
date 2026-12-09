#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY float hudFloat26p5 __asm__("hudFloat26p5");
extern NFS_COPY_READONLY float tachometerSweepDegrees __asm__("tachometerSweepDegrees");

namespace raw {
extern unsigned char hudFloat26p5[] __asm__("hudFloat26p5");
extern unsigned char tachometerSweepDegrees[] __asm__("tachometerSweepDegrees");
}  // namespace raw

namespace at {
inline constexpr unsigned hudFloat26p5 = 0x008a0534u;
inline constexpr unsigned tachometerSweepDegrees = 0x008a0d78u;
}  // namespace at

}  // namespace nfs::copy
