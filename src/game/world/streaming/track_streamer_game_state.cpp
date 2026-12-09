#include "game/world/streaming/track_streamer_zone_transition.h"
#include "game/world/streaming/track_streamer_game_state.h"
#include "game/world/streaming/track_streaming_zones.h"
#include "game/world/roads/trackstreamerqueuesafety.h"
#include "core/hook.h"

#include <cstddef>

namespace nfs::world {
long double FrameBudget_65c770();

namespace {
// Only fields observed by ServiceGameState7310B0. Existing TrackStreamer
// and section layouts remain the storage owners; this view supplies names.
struct __attribute__((may_alias)) GameStateFields {
    unsigned char reserved00[0x1a4];
    unsigned unvisitedBytes;
    unsigned char reserved1a8[0x109];
    unsigned char zoneSwitchInhibited;
    unsigned char reserved2b2[0xe];
    int liveCount;
    TrackStreamerSectionPrefix* liveSections[256];
    unsigned char reserved6c4[0x174];
    int regionActive;
};
static_assert(offsetof(GameStateFields, unvisitedBytes) == 0x1a4);
static_assert(offsetof(GameStateFields, zoneSwitchInhibited) == 0x2b1);
static_assert(offsetof(GameStateFields, liveCount) == 0x2c0);
static_assert(offsetof(GameStateFields, liveSections) == 0x2c4);
static_assert(offsetof(GameStateFields, regionActive) == 0x838);
volatile GameStateFields& Fields(TrackStreamer& owner) {
    return *reinterpret_cast<volatile GameStateFields*>(&owner);
}
} // namespace

void TrackStreamerGameState::RefreshZones(TrackStreamer& owner) {
    const auto& state = Fields(owner);
    if (state.zoneSwitchInhibited != 0 || state.regionActive == 0) return;
    short zones[2];
    if (DetermineTrackStreamingZones(&owner, zones) != 0)
        SwitchTrackStreamingZones(&owner, zones);
}

void TrackStreamerGameState::RecountUnvisitedBytes(TrackStreamer& owner) {
    auto& state = Fields(owner);
    int count = state.liveCount;
    // Retain the accepted physical-queue guard; it defines no new policy.
    if (!TrackLiveCountValid(count)) return;
    state.unvisitedBytes = 0;
    for (int index = 0; index < count; ++index) {
        auto* const section = state.liveSections[index];
        auto& fields = *reinterpret_cast<volatile TrackStreamerSectionPrefix*>(section);
        if (fields.visited == 0) {
            const int hundreds = fields.identifier / 100;
            const signed char letter = static_cast<signed char>(
                static_cast<unsigned char>(hundreds) + 0x40u);
            if (letter >= 'A' && letter <= 'T')
                state.unvisitedBytes += fields.byte_size;
        }
        fields.visited = 0;
        // The preceding BYTE can alias queue state; native reloads count here.
        count = state.liveCount;
        if (!TrackLiveCountValid(count)) return;
    }
}

void TrackStreamerGameState::Service() {
    auto* owner = &owner_;
    __asm__ volatile("" : "+r"(owner) : : "memory");
    // Native drops each ST0 clock reply, without a float transport boundary.
    (void)FrameBudget_65c770();
    RefreshZones(*owner);
    (void)FrameBudget_65c770();
    RecountUnvisitedBytes(*owner);
}

void NFS_THISCALL ServiceTrackStreamingGameState(TrackStreamer* owner) {
    TrackStreamerGameState(*owner).Service();
}
} // namespace nfs::world

NFS_BIND_CODE(0x007310b0, nfs::world::ServiceTrackStreamingGameState);
NFS_DIAGNOSTIC_CODE(0x007310b0, nfs::world::ServiceTrackStreamingGameState);
