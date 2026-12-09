#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::world {

// The global manager at 0x009AA540 indexes borrowed track data.
// 0x00722DB0 rebuilds fifteen groups at stride 0x4C, 0x00722A70 resets
// them, and 0x00727439/0x0072744A publish the separate barrier table.
struct TrackPathGroup {
    unsigned count;
    unsigned char* begin;
    unsigned char* end;
    unsigned char pad_c[0x40];
};

// Borrowed chunk data: the manager indexes it but never allocates or frees it.
struct __attribute__((packed, may_alias)) TrackPathChunk {
    unsigned tag;
    unsigned payloadBytes;

    unsigned PayloadAddress() const {
        return reinterpret_cast<unsigned>(this) + 8u;
    }
};

struct TrackPathManager {
    static TrackPathManager& Get();
    unsigned Reset();                                      // 722A70
    unsigned UnloadChunk(const TrackPathChunk* chunk);       // 722AB0
    int ClearBarrierFlags();                               // 722B30
    void RebuildGroups();                                  // 722DB0
    void ResetZoneVisits();                                // 722E10
    unsigned LoadChunk(const TrackPathChunk* chunk);         // 7273C0
    static int LoadRegisteredChunk(void* chunk) __attribute__((force_align_arg_pointer));
    static int UnloadRegisteredChunk(void* chunk) __attribute__((force_align_arg_pointer));
    unsigned EnableBarriers(const char* name);               // 72BA80

    unsigned zoneCount;
    unsigned zoneDataBytes;
    unsigned char* zoneRecords;
    TrackPathGroup groups[15];
    int field_480;
    int barrierCount;
    unsigned char* barrierRecords;
    unsigned char unk_48c[4];

private:
    void AdoptZoneRecords(const TrackPathChunk* chunk);
};

static_assert(sizeof(TrackPathGroup) == 0x4c);
static_assert(offsetof(TrackPathGroup, begin) == 0x4);
static_assert(offsetof(TrackPathGroup, end) == 0x8);
static_assert(offsetof(TrackPathManager, zoneCount) == 0x0);
static_assert(offsetof(TrackPathManager, zoneDataBytes) == 0x4);
static_assert(offsetof(TrackPathManager, zoneRecords) == 0x8);
static_assert(offsetof(TrackPathManager, groups) == 0xc);
static_assert(offsetof(TrackPathManager, field_480) == 0x480);
static_assert(offsetof(TrackPathManager, barrierCount) == 0x484);
static_assert(offsetof(TrackPathManager, barrierRecords) == 0x488);
static_assert(sizeof(TrackPathManager) == 0x490);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
// The three register-sensitive clients use this same link name directly.
namespace detail {
extern TrackPathManager trackPathManager __asm__("nfs_track_path_manager");
}
#endif

__attribute__((always_inline)) inline TrackPathManager& TrackPathManager::Get() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::trackPathManager;
#else
    return *reinterpret_cast<TrackPathManager*>(0x009aa540u);
#endif
}

}  // namespace nfs::world
