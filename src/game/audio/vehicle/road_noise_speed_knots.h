#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::audio {

struct RoadNoiseSpeedKnots {
    static constexpr int KnotCount = 5;
    float points[2 * KnotCount];
    // Wide Q15 reads share this ordered region; keep the words after the knots.
    std::uint32_t neighbouringWords[4];
};

static_assert(offsetof(RoadNoiseSpeedKnots, neighbouringWords) == 0x28);
static_assert(sizeof(RoadNoiseSpeedKnots) == 0x38);

}  // namespace nfs::audio
