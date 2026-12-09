#pragma once

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {

inline unsigned CollectionKeyPinAddress() {
    return NFS_AT(data_008EFA38);
}

}  // namespace nfs::audio
