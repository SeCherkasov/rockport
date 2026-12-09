#include "game/sim/world_streaming.h"
#include "game/sim/quick_game_computation.h"

#if defined(__i386__)
#include "game/world/streaming/track_streamer_game_state.h"
#include "game/world/streaming/track_streamer_loading.h"
#include "game/sim/world.h"
#include "game/sim/system.h"
#include "game/sim/system_publication.h"
#include "game/world/roads/trackstreamer.h"
#include "core/original_data/shared/objects.h"

#endif

namespace nfs::sim {
void StreamWorldPosition(const float* const volatile& position, const volatile unsigned& block,
                         const WorldStreamingServices& services) {
    if (!services.hasSystem(services.context)) return;
    alignas(16) unsigned point[4];
    CopyQuickGameStreamingPosition(position, point);
    void* streamer = services.streamer(services.context);
    services.clear(streamer);
    services.setPosition(streamer, point);
    if (static_cast<unsigned char>(block)) {
        services.pause(services.context);
        services.advance(streamer);
        services.blockUntilLoaded(streamer);
        services.setPosition(streamer, point);
        services.service(streamer);
    } else {
        services.service(streamer);
        services.advance(streamer);
    }
}
#if defined(__i386__)
void SimulationWorld::Suspend() {
    SimSystem* const system = ReadPublishedSimSystem();
    if (system != nullptr) system->PauseInput(1u);
}
void SimulationWorld::StreamArguments(const WorldStreamingArguments& arguments) {
    using Streamer = world::TrackStreamer;
    const WorldStreamingServices services{
        nullptr,
        [](void*) { return ReadPublishedSimSystem() != nullptr; },
        [](void*) -> void* { return &Streamer::Current(); },
        [](void* streamer) { static_cast<Streamer*>(streamer)->ClearStreamingPositions(); },
        [](void* streamer, const unsigned* point) {
            static_cast<Streamer*>(streamer)->SetStreamingPosition(0u, point);
        },
        [](void*) { ReadPublishedSimSystem()->PauseInput(1u); },
        [](void* streamer) { world::AdvanceTrackLoadingTimed(static_cast<Streamer*>(streamer)); },
        [](void* streamer) { world::BlockUntilTrackLoaded(static_cast<Streamer*>(streamer)); },
        [](void* streamer) { world::ServiceTrackStreamingGameState(static_cast<Streamer*>(streamer)); }
    };
    StreamWorldPosition(arguments.position, arguments.block, services);
}
void SimulationWorld::SetStreamingPosition(const float* position, bool block) {
    const WorldStreamingArguments arguments{position, block ? 1u : 0u};
    StreamArguments(arguments);
}
#endif
}  // namespace nfs::sim
