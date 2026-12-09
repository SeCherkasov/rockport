#pragma once

#include "core/opaque.h"
#include "game/world/original_data/objects.h"
#include "game/containers/linked_list.h"

namespace nfs::world {

// Ring of track records borrowed from loaded 0x34146 chunks.
struct StreamedRecordRing final {
    static containers::RingLinks* Head() {
        return OpaqueAt<containers::RingLinks>(NFS_AT(streamedTrackRecordRing));
    }
};

}  // namespace nfs::world
