#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY float fogLowSampleScale __asm__("fogLowSampleScale");

extern NFS_COPY_READONLY float fogHighSampleScale __asm__("fogHighSampleScale");

namespace raw {
extern unsigned char fogLowSampleScale[] __asm__("fogLowSampleScale");
extern unsigned char fogHighSampleScale[] __asm__("fogHighSampleScale");
}  // namespace raw

namespace at {
inline constexpr unsigned fogLowSampleScale = 0x008afb5cu;
inline constexpr unsigned fogHighSampleScale = 0x008afb58u;
}  // namespace at

}  // namespace nfs::copy
