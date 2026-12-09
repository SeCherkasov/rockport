#pragma once

#include "core/original.h"

namespace nfs::world {

struct TrackRecord {
    unsigned char unk_00[0x40];
    char nameStart;
    unsigned char unk_41[0x49];
    short code;
    unsigned char unk_8C[0x94];

    char* Name() { return reinterpret_cast<char*>(this) + offsetof(TrackRecord, nameStart); }
};
static_assert(sizeof(TrackRecord) == 0x120);
static_assert(offsetof(TrackRecord, nameStart) == 0x40);
static_assert(offsetof(TrackRecord, code) == 0x8a);

}  // namespace nfs::world

namespace nfs::copy {
extern world::TrackRecord* currentTrackRecord __asm__("currentTrackRecord");
namespace raw {
extern unsigned char currentTrackRecord[] __asm__("currentTrackRecord");
}
namespace at {
inline constexpr unsigned currentTrackRecord = 0x009a3a20u;
}
}  // namespace nfs::copy

namespace nfs::world {
inline TrackRecord*& CurrentTrackRecord() {
    return *reinterpret_cast<TrackRecord**>(NFS_AT(currentTrackRecord));
}
}  // namespace nfs::world
