#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY char quickRevEventName[8] __asm__("quickRevEventName");
extern NFS_COPY_READONLY char shiftDisengageEventName[20] __asm__("shiftDisengageEventName");

namespace raw {
extern unsigned char quickRevEventName[] __asm__("quickRevEventName");
extern unsigned char shiftDisengageEventName[] __asm__("shiftDisengageEventName");
}  // namespace raw

namespace at {
inline constexpr unsigned quickRevEventName = 0x008970d0u;
inline constexpr unsigned shiftDisengageEventName = 0x00899104u;
}  // namespace at

}  // namespace nfs::copy
