#pragma once

#include "core/original_data/copy.h"
#include "core/original_data/shared/objects.h"

namespace nfs::copy {

extern NFS_COPY_READONLY Rdata_00890E58 ramGoalOffsetRows __asm__("ramGoalOffsetRows");
extern NFS_COPY_READONLY NfsCodePtr adaptivePidBaseTable[2] __asm__("adaptivePidBaseTable");
extern NFS_COPY_READONLY NfsCodePtr spawnManagerBaseTable[1] __asm__("spawnManagerBaseTable");

namespace raw {
extern unsigned char ramGoalOffsetRows[] __asm__("ramGoalOffsetRows");
extern unsigned char adaptivePidBaseTable[] __asm__("adaptivePidBaseTable");
extern unsigned char spawnManagerBaseTable[] __asm__("spawnManagerBaseTable");
}  // namespace raw

namespace at {
inline constexpr unsigned ramGoalOffsetRows = 0x00890E58u;
inline constexpr unsigned adaptivePidBaseTable = 0x00890DDCu;
inline constexpr unsigned spawnManagerBaseTable = 0x00890EC0u;
}  // namespace at

}  // namespace nfs::copy
