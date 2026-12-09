#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

namespace raw {
extern unsigned char iconPanelAndPackageTables[] __asm__("iconPanelAndPackageTables");
}  // namespace raw

namespace at {
inline constexpr unsigned iconPanelAndPackageTables = 0x008A1590u;
}  // namespace at

}  // namespace nfs::copy
