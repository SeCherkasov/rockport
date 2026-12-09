#pragma once

#include "game/world/roads/trackstreamer.h"

namespace nfs::world {

// Physical queue intervals: 1B0..2AF (also zeroed by 727C40),
// 2C4..6C3, and four 5C-byte pending records at 6C8..837.
constexpr unsigned kTrackFinishedCapacity = 64;
constexpr unsigned kTrackLiveCapacity = 256;
constexpr unsigned kTrackPendingCapacity = 4;
static_assert(sizeof(TrackStreamer::field_1b0) / sizeof(void*) == kTrackFinishedCapacity);
static_assert(sizeof(TrackStreamer::field_2c4) / sizeof(void*) == kTrackLiveCapacity);
static_assert(sizeof(TrackStreamer::field_6c8) / sizeof(TrackStreamerSectionPrefix) ==
              kTrackPendingCapacity);

inline bool TrackLiveCountValid(int count) {
    return static_cast<unsigned>(count) <= kTrackLiveCapacity;
}

inline int TrackFindLive(const TrackStreamer* self, const void* request) {
    if (request == nullptr || !TrackLiveCountValid(self->field_2c0)) {
        return -1;
    }
    for (int i = 0; i < self->field_2c0; ++i) {
        void* entry;
        __builtin_memcpy(&entry,
            self->field_2c4 + i,
            sizeof entry);
        if (entry == request) {
            return i;
        }
    }
    return -1;
}

inline bool TrackCanJettison(const TrackStreamer* self, const void* request) {
    return self->field_1ac < kTrackFinishedCapacity &&
           TrackFindLive(self, request) >= 0;
}

}  // namespace nfs::world
