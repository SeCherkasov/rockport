#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::world {
struct TrackStreamer;

// Prefix of a variable-length disc bundle. Entries start at +14, stride8.
struct __attribute__((may_alias)) TrackDiscBundle {
    unsigned fileOffset;
    unsigned byteCount;
    unsigned char unk_08[0x0b];
    signed char sectionCount;
};
static_assert(sizeof(TrackDiscBundle) == 0x14);
static_assert(offsetof(TrackDiscBundle, sectionCount) == 0x13);

unsigned NFS_THISCALL LoadTrackDiscBundle(TrackStreamer*, TrackDiscBundle*);
void NFS_THISCALL StartTrackSectionLoads(TrackStreamer*);
} // namespace nfs::world
