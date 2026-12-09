#include "game/race/status/race_publication.h"
#include "game/net/legacy/richpresence.h"
#include "game/world/streaming/track_streamer_game_state.h"
#include "game/world/streaming/track_streamer_loading.h"
#include "game/race/session/online_game.h"

#include "core/hash.h"
#include "game/race/database/race_database.h"
#include "game/race/parameters/race_parameters.h"
#include "game/world/roads/trackstreamer.h"
#include "core/original_data/shared/objects.h"
#include "game/race/original_data/objects.h"

namespace nfs::net {
void* OnceObject_793910();
}
namespace nfs::world {
void World_DEBUGStartLocation(float*, float*);
}

namespace nfs::race {
namespace {
struct __attribute__((may_alias)) WorldRaceSelection {
    unsigned char unknown00[0x18c];
    unsigned volatile eventHash;
};
static_assert(offsetof(WorldRaceSelection, eventHash) == 0x18c);
}
unsigned OnlineGame::SelectRaceStart() {
    unsigned eventHash;
    if (*reinterpret_cast<volatile unsigned*>(NFS_AT(bss_00926064)) != 0u) {
        eventHash = HashString(reinterpret_cast<const char*>(NFS_AT(rdata_008B0D3C)));
    } else {
        auto* const world = *reinterpret_cast<WorldRaceSelection* volatile*>(NFS_AT(bss_0091CF90));
        eventHash = world->eventHash;
    }
    auto* const database = *reinterpret_cast<RaceDatabase* volatile*>(::nfs::race::PublishedRaceDatabase::Address());
    // Native requires a matching race; it does not test the result for null.
    auto* const race = static_cast<RaceParameters*>(database->FindByEventHash(eventHash));
    race->ReadStartPosition(const_cast<unsigned*>(startPositionWords));
    race->ReadStartHeading(const_cast<unsigned*>(startHeadingWords));
    world::World_DEBUGStartLocation(startPosition, startHeading);
    return eventHash;
}
void OnlineGame::StreamStartPosition() {
    if (*reinterpret_cast<void* volatile*>(NFS_AT(bss_009885E0)) == nullptr)
        return;
    unsigned where[3];
    // Preserve MOV Y / FLD X / MOV Z / FCHS and the Z,-X,Y publications.
    // Only X undergoes x87 F32 conversion, including signalling-NaN behaviour.
    asm volatile("movl 4(%1),%%edx\n\tflds (%1)\n\tmovl 8(%1),%%eax\n\tfchs\n\t"
                 "movl %%edx,8(%0)\n\tfstps 4(%0)\n\tmovl %%eax,(%0)"
                 :: "r"(where), "r"(startPosition)
                 : "eax", "edx", "memory", "st");
    auto* const streamer = &::nfs::world::TrackStreamer::Current();
    streamer->ClearStreamingPositions();
    streamer->SetStreamingPosition(0u, where);
    world::ServiceTrackStreamingGameState(static_cast<::nfs::world::TrackStreamer*>(streamer));
    ::nfs::world::AdvanceTrackLoadingTimed(static_cast<::nfs::world::TrackStreamer*>(streamer));
}
void OnlineGame::PublishSession(unsigned eventHash) {
    auto* const eventPresence = static_cast<net::RichPresence*>(net::OnceObject_793910());
    eventPresence->SetEventHash(eventHash);
    auto* const racingPresence = static_cast<net::RichPresence*>(net::OnceObject_793910());
    racingPresence->SetRacing(1u);
}
}  // namespace nfs::race
