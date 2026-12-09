#include "game/sim/player/scheduled_local_player.h"

namespace nfs::sim {
unsigned long long ScheduledLocalPlayer::PreparePhaseAttachment(
    ScheduledLocalPlayer* player, unsigned target) {
    // Publish even a null target before deciding whether to notify it.
    player->phaseTarget = reinterpret_cast<void*>(target);
    if (target == 0u) return 0u;
    // The identity query uses the established entity interface at +2C.
    const unsigned table = reinterpret_cast<unsigned>(player->player.entityTable);
    return (static_cast<unsigned long long>(table) << 32u) | target;
}

unsigned long long ScheduledLocalPlayer::ResolvePhaseAttachment(
    ScheduledLocalPlayer* player, unsigned identity) {
    // The identity callback may replace the phase target. The notification
    // must use this fresh recipient while retaining the full identity reply.
    const unsigned recipient = reinterpret_cast<unsigned>(player->phaseTarget);
    return (static_cast<unsigned long long>(recipient) << 32u) | identity;
}
} // namespace nfs::sim
