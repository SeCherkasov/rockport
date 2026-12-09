#pragma once

#include <cstddef>
#include <cstdint>

#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#endif

namespace nfs::anim {

struct BoneMarkerRow {
    int head;
    int tail;
    std::uint32_t unk_08[3];
};
using BoneMarkerRows = BoneMarkerRow[4];
static_assert(sizeof(BoneMarkerRow) == 0x14);
static_assert(offsetof(BoneMarkerRow, head) == 0x00);
static_assert(offsetof(BoneMarkerRow, tail) == 0x04);
static_assert(sizeof(BoneMarkerRows) == 0x50);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern BoneMarkerRows boneMarkerRows __asm__("boneMarkerRows");
#endif

inline unsigned BoneMarkerRowAddress(int row) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    const unsigned base = reinterpret_cast<unsigned>(boneMarkerRows);
#else
    const unsigned base = NFS_AT(data_008EC2C0);
#endif
    // The native lookup does not validate the reloaded attachment kind.
    return base + static_cast<unsigned>(row) * sizeof(BoneMarkerRow);
}

}  // namespace nfs::anim
