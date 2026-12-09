#pragma once

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

struct ResourceLink;
extern ResourceLink geometryRecordRing __asm__("geometryRecordRing");

inline unsigned GeometryRecordRingAddress() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return NFS_AT(bss_00987AF0);
#else
    return NFS_ADDR(geometryRecordRing);
#endif
}

inline unsigned GeometryRecordTailAddress() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return NFS_AT(bss_00987AF0, 4);
#else
    return NFS_ADDR(geometryRecordRing) + 4;
#endif
}

}  // namespace nfs::render
