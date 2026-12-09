#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY NfsCodePtr averageBaseDispatch[2] __asm__("averageBaseDispatch");

extern NFS_COPY_READONLY NfsCodePtr easterEggsBaseDispatch[3] __asm__("easterEggsBaseDispatch");

namespace raw {
extern unsigned char averageBaseDispatch[] __asm__("averageBaseDispatch");
extern unsigned char easterEggsBaseDispatch[] __asm__("easterEggsBaseDispatch");
}  // namespace raw

namespace at {
inline constexpr unsigned averageBaseDispatch = 0x008a8aacu;
inline constexpr unsigned easterEggsBaseDispatch = 0x008a8aa8u;
}  // namespace at

}  // namespace nfs::copy
