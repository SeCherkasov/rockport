#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

using BodyOpenPacketName = char[16];

extern NFS_COPY_READONLY BodyOpenPacketName bodyOpenPacketName __asm__("bodyOpenPacketName");

namespace raw {
extern unsigned char bodyOpenPacketName[] __asm__("bodyOpenPacketName");
}  // namespace raw

namespace at {
inline constexpr unsigned bodyOpenPacketName = 0x008A94A0u;
}  // namespace at

}  // namespace nfs::copy
