#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

struct EarlySharedHalfStorage {
    float half;
    uint32_t unk_04[4];
};
static_assert(sizeof(EarlySharedHalfStorage) == 0x14);

struct EarlySharedFourStorage {
    float four;
    uint8_t unk_04[4];
};
static_assert(sizeof(EarlySharedFourStorage) == 0x08);

using SharedBaseDispatchTables = NfsCodePtr[29];
inline constexpr unsigned kBehaviorSecondaryTableOffset = 0x08;
inline constexpr unsigned kBehaviorPrimaryTableOffset = 0x10;
inline constexpr unsigned kPolicePopulationListenerTableOffset = 0x38;
static_assert(sizeof(SharedBaseDispatchTables) == 0x74);

extern NFS_COPY_READONLY EarlySharedHalfStorage earlySharedFloatHalf __asm__("earlySharedFloatHalf");
extern NFS_COPY_READONLY float earlySharedFloat2p5 __asm__("earlySharedFloat2p5");
extern NFS_COPY_READONLY EarlySharedFourStorage earlySharedFloatFour __asm__("earlySharedFloatFour");
extern NFS_COPY_READONLY SharedBaseDispatchTables sharedBaseDispatchTables __asm__("sharedBaseDispatchTables");
extern NFS_COPY_READONLY NfsCodePtr sharedBaseCollisionListenerTable __asm__("sharedBaseCollisionListenerTable");

namespace raw {
extern unsigned char earlySharedFloatHalf[] __asm__("earlySharedFloatHalf");
extern unsigned char earlySharedFloat2p5[] __asm__("earlySharedFloat2p5");
extern unsigned char earlySharedFloatFour[] __asm__("earlySharedFloatFour");
extern unsigned char sharedBaseDispatchTables[] __asm__("sharedBaseDispatchTables");
extern unsigned char sharedBaseCollisionListenerTable[] __asm__("sharedBaseCollisionListenerTable");
}  // namespace raw

namespace at {
inline constexpr unsigned earlySharedFloatHalf = 0x00890634u;
inline constexpr unsigned earlySharedFloat2p5 = 0x00890D34u;
inline constexpr unsigned earlySharedFloatFour = 0x00890E98u;
inline constexpr unsigned sharedBaseDispatchTables = 0x00890F18u;
inline constexpr unsigned sharedBaseCollisionListenerTable = 0x00890D38u;
}  // namespace at
}  // namespace nfs::copy
