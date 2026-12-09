#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

namespace raw {
extern unsigned char spawnSmackableEventBaseTable[] __asm__("spawnSmackableEventBaseTable");
extern unsigned char playRaceNisEventBaseTable[] __asm__("playRaceNisEventBaseTable");
}  // namespace raw

namespace at {
inline constexpr unsigned spawnSmackableEventBaseTable = 0x008A7CA8u;
inline constexpr unsigned playRaceNisEventBaseTable = 0x008A7D98u;
}  // namespace at

}  // namespace nfs::copy
