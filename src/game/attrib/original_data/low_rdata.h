#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY char copsDamagedStatName[16] __asm__("copsDamagedStatName");

namespace raw {
extern unsigned char copsDamagedStatName[] __asm__("copsDamagedStatName");
}  // namespace raw

namespace at {
inline constexpr unsigned copsDamagedStatName = 0x00890EB0u;
}  // namespace at

}  // namespace nfs::copy
