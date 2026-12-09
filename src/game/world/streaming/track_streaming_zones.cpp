#include "game/world/streaming/track_streaming_zones.h"
#include "game/world/streaming/track_streaming_prediction.h"
#include "game/world/roads/trackstreamer.h"
#include "core/hook.h"

namespace nfs::world {
unsigned short TrackStreamingZones::Refresh(TrackZoneHistory& history) {
    auto& live = static_cast<volatile TrackZoneHistory&>(history);
    unsigned short answer = 0xffffu;
    if (live.active != 0u)
        answer = static_cast<unsigned short>(PredictTrackStreamingZone(
            &owner_, reinterpret_cast<TrackStreamingMotion*>(&history)));

    // Prediction can change the live history. Compare before capturing count.
    const bool unchanged = answer == live.predicted;
    const unsigned count = live.stablePolls;
    if (unchanged) {
        live.stablePolls = count + 1u;
    } else {
        live.predicted = answer;
        live.stablePolls = count == 0xffffffffu ? 1000u : 1u;
    }
    return answer;
}

unsigned char TrackStreamingZones::Determine(short* output) {
    unsigned char differs = 0;
    // Native holds this pointer before the first prediction callback.
    __asm__ volatile("" : "+r"(output) : : "memory");
    using OutputWord = short __attribute__((may_alias));
    auto* const words = reinterpret_cast<volatile OutputWord*>(output);
    auto* const bytes = reinterpret_cast<unsigned char*>(&owner_);
    for (unsigned index = 0; index < 2u; ++index) {
        auto& history = *reinterpret_cast<TrackZoneHistory*>(bytes + 0xc0u + index * 0x64u);
        auto& live = static_cast<volatile TrackZoneHistory&>(history);
        unsigned short answer = Refresh(history);
        const unsigned short wanted = live.wanted;
        if (answer != wanted) {
            if (__builtin_bit_cast(int, live.stablePolls) < 0) answer = wanted;
            if (answer != wanted) differs = 1;
        }
        // The first output may alias the second history: publish each WORD now.
        words[index] = __builtin_bit_cast(short, answer);
    }
    return static_cast<unsigned char>(
        static_cast<volatile TrackStreamer&>(owner_).field_2b0 | differs);
}

unsigned char NFS_THISCALL DetermineTrackStreamingZones(TrackStreamer* owner,
                                                       short* output) {
    return TrackStreamingZones(*owner).Determine(output);
}
} // namespace nfs::world

NFS_BIND_CODE(0x0072df20, nfs::world::DetermineTrackStreamingZones);
NFS_DIAGNOSTIC_CODE(0x0072df20, nfs::world::DetermineTrackStreamingZones);
