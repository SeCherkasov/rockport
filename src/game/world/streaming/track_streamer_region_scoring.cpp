#include "game/world/roads/trackstreamer.h"
#include "game/world/streaming/track_streaming_prediction.h"

#include "core/hook.h"

namespace nfs::world {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
}  // namespace

// 0x00728620. Give every live region a fresh sort key. The key is the smaller
// of the answers the two groups at +0xC0 and +0x124 give for the region, times
// a hundred thousand, plus the region's own number at +0x24; a group is asked
// only when the matching bit of the byte at +0x0B is set, and when neither is
// the minimum stays at the 0x63 it starts from. Both counts are re-read from
// memory on every turn, which is what the original does.
void NFS_THISCALL TrackStreamer::UpdateRegionSortKeys(TrackStreamer* self) {
    auto* const obj = static_cast<TrackStreamer*>(self);
    if (obj->field_2c0 <= 0) {
        return;
    }
    void** slot = obj->field_2c4;
    int index = 0;
    do {
        void* const region = *slot;
        int best = 0x63;
        unsigned char* group = static_cast<unsigned char*>(static_cast<void*>(self)) + 0xc0;
        for (int which = 0; which < 2; ++which) {
            if ((At<signed char>(region, 0xb) & (1 << which)) != 0) {
                const int answer = ScoreTrackStreamingMotion(
                    static_cast<TrackStreamerSectionPrefix*>(region),
                    reinterpret_cast<TrackStreamingMotion*>(group), 0u);
                if (answer < best) {
                    best = answer;
                }
            }
            group += 0x64;
        }
        At<int>(region, 0x48) = best * 0x186a0 + At<int>(region, 0x24);
        ++index;
        ++slot;
    } while (index < obj->field_2c0);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00728620, nfs::world::TrackStreamer::UpdateRegionSortKeys);
NFS_DIAGNOSTIC_CODE(0x00728620, nfs::world::TrackStreamer::UpdateRegionSortKeys);
