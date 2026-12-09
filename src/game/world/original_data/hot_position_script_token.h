#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY char hotPositionScriptToken[16] __asm__("hotPositionScriptToken");

namespace raw {
extern unsigned char hotPositionScriptToken[] __asm__("hotPositionScriptToken");
}  // namespace raw

namespace at {
inline constexpr unsigned hotPositionScriptToken = 0x008b4750u;
}  // namespace at

}  // namespace nfs::copy
