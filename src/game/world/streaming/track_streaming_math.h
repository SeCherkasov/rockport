#pragma once
#include <cstddef>

namespace nfs::world {
// F32-only packet shared by the streaming publication and its numerical query.
struct __attribute__((may_alias)) TrackStreamingMotion {
    float position[3];
    float velocity[2];
    float alternateAxis[2];
    unsigned char active;
    unsigned char alternateActive;
    unsigned char unk_1e[0x46];
};
static_assert(offsetof(TrackStreamingMotion, velocity) == 0x0c);
static_assert(offsetof(TrackStreamingMotion, alternateAxis) == 0x14);
static_assert(offsetof(TrackStreamingMotion, active) == 0x1c);
static_assert(sizeof(TrackStreamingMotion) == 0x64);

// Complete numerical query of 728430. The caller supplies the two native
// pointers formerly read at section +28/+58; no packed pointer is widened.
int ScoreStreamingMotion(const float* sectionPosition, const void* boundary,
                         const TrackStreamingMotion* motion, unsigned char alternate);
} // namespace nfs::world
