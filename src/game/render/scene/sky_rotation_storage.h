#pragma once

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

struct SkyRotationStorage {
    unsigned short angle;
    unsigned short unk_02;
};
static_assert(sizeof(SkyRotationStorage) == 4);
extern SkyRotationStorage skyRotationStorage __asm__("skyRotationStorage");

inline unsigned SkyRotationAngleAddress() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return NFS_AT(bss_00988574);
#else
    return NFS_ADDR(skyRotationStorage.angle);
#endif
}

}  // namespace nfs::render
