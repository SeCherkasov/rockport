#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

using Array42c990TableStorage = NfsCodePtr[6];
using RoadCellArrayTableStorage = NfsCodePtr[6];

namespace raw {
extern unsigned char array42c990Table[] __asm__("array42c990Table");
extern unsigned char roadCellArrayTable[] __asm__("roadCellArrayTable");
}  // namespace raw

namespace at {
inline constexpr unsigned array42c990Table = 0x0089157Cu;
inline constexpr unsigned roadCellArrayTable = 0x00891594u;
}  // namespace at

}  // namespace nfs::copy
