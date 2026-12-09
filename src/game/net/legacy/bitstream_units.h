#pragma once

#include "core/original_data/copy.h"
#include <cstdint>

namespace nfs::copy {
extern NFS_COPY_READONLY std::int32_t bitsPerStreamByte __asm__("bitsPerStreamByte");
namespace raw {
extern unsigned char bitsPerStreamByte[] __asm__("bitsPerStreamByte");
}
namespace at {
inline constexpr unsigned bitsPerStreamByte = 0x008b5e88u;
}
}
