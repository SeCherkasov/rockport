#pragma once

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {

inline unsigned NisDoorSelectionAddress() {
    return NFS_AT(data_00902144);
}

inline unsigned PixelationFirstSizeAddress() {
    return NFS_AT(data_00904B3C);
}

inline unsigned PixelationSecondSizeAddress() {
    return NFS_AT(data_00904B40);
}

}  // namespace nfs::message
