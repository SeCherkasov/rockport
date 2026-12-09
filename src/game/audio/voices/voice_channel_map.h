#pragma once

#include <cstddef>
#include <cstdint>

namespace nfs::audio {

inline constexpr int kVoiceGroupChannelLimit = 6;

// The original lookup starts two bytes into this image, before the six
// regular rows. Both float sentinels also have independent readers.
struct VoiceChannelMapImage {
    float settleUnset;
    float laneUnset;
    std::uint8_t routes[kVoiceGroupChannelLimit][kVoiceGroupChannelLimit];
    float tail;
};
static_assert(offsetof(VoiceChannelMapImage, laneUnset) == 0x04);
static_assert(offsetof(VoiceChannelMapImage, routes) == 0x08);
static_assert(offsetof(VoiceChannelMapImage, tail) == 0x2c);
static_assert(sizeof(VoiceChannelMapImage) == 0x30);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const VoiceChannelMapImage voiceChannelMapImage;
#endif

class VoiceChannelMap {
public:
    static int Read(unsigned count, unsigned lane) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        if (!Contains(count, lane)) return kUnmappedLane;
#endif
        return static_cast<signed char>(*reinterpret_cast<const unsigned char*>(
            Address(count, lane)));
    }

    static int ReadVolatile(unsigned count, unsigned lane) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        if (!Contains(count, lane)) return kUnmappedLane;
#endif
        return static_cast<signed char>(*reinterpret_cast<const volatile unsigned char*>(
            Address(count, lane)));
    }

    static float SettleUnset() { return Image().settleUnset; }
    static float LaneUnset() { return Image().laneUnset; }

private:
    static constexpr int kUnmappedLane = -128;

    static constexpr bool Contains(unsigned count, unsigned lane) {
        return count <= kVoiceGroupChannelLimit && lane < kVoiceGroupChannelLimit;
    }

    static unsigned Address(unsigned count, unsigned lane) {
        return reinterpret_cast<unsigned>(&Image()) + 2u + count * kVoiceGroupChannelLimit + lane;
    }

    static const VoiceChannelMapImage& Image() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
        return *reinterpret_cast<const VoiceChannelMapImage*>(0x008c5be8u);
#else
        return voiceChannelMapImage;
#endif
    }
};

}  // namespace nfs::audio
