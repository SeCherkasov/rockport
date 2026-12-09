#pragma once

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {

inline unsigned SpeechCachePoolAddress() {
    return NFS_AT(data_00901BC8);
}

}  // namespace nfs::audio
