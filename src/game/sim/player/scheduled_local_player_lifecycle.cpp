#include "game/sim/player/scheduled_local_player.h"

#include "game/sim/interface_registry.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::sim {
namespace {
struct Destruction {
    ScheduledLocalPlayer* player;
    volatile unsigned* savedSelf;
    volatile int* stage;
};
void ReleaseBase(void* payload) {
    auto& operation = *static_cast<Destruction*>(payload);
    if (*operation.stage == 0) {
        *operation.stage = -1;
        // 87F1D0 reloads the destructor's saved self, not the live ESI.
        auto* const player = reinterpret_cast<ScheduledLocalPlayer*>(
            *operation.savedSelf);
        player->player.Destroy();
    }
}
void DestroyPlayer(void* payload) {
    auto& operation = *static_cast<Destruction*>(payload);
    auto* const player = operation.player;
    auto* const words = reinterpret_cast<volatile unsigned*>(player);
    words[0] = NFS_AT(rdata_008B0B10, 0x160u);
    words[2] = NFS_AT(rdata_008B0B10, 0x158u);
    words[0x2c / 4] = NFS_AT(rdata_008B0B10, 0x130u);
    words[0x38 / 4] = NFS_AT(rdata_008B0B10, 0x114u);
    words[0x4c / 4] = NFS_AT(rdata_008B0B10, 0xc0u);
    words[0x54 / 4] = NFS_AT(rdata_008B0B10, 0xbcu);
    player->worldInterface.table = NFS_AT(rdata_008B0B10, 0xacu);
    const unsigned token = player->worldTask;
    *operation.stage = 0;
    if (token != 0u) {
        player->player.object.RemoveTask(reinterpret_cast<const void*>(token));
    }
    // 6F90F2 holds the registry before replacing the interface table.
    auto* const registry = static_cast<InterfaceRegistry*>(
        player->worldInterface.registry);
    player->worldInterface.table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    registry->Remove(&player->worldInterface);
    *operation.stage = -1;
    player->player.Destroy();
}
} // namespace

__attribute__((noipa, force_align_arg_pointer))
void ScheduledLocalPlayer::DestroyBorrowed(ScheduledLocalPlayer* player,
                                          volatile unsigned* savedSelf,
                                          volatile int* stage) {
    Destruction operation{player, savedSelf, stage};
    platform::RunWithRuntimeCleanup(DestroyPlayer, ReleaseBase, &operation);
}
void ScheduledLocalPlayer::Destroy() {
    volatile unsigned savedSelf = reinterpret_cast<unsigned>(this);
    volatile int stage = -1;
    DestroyBorrowed(this, &savedSelf, &stage);
}

__attribute__((noipa, force_align_arg_pointer))
unsigned long long ScheduledLocalPlayer::AdvanceHeldPhase(
    ScheduledLocalPlayer* player, unsigned incomingEcx) {
    void* const target = player->phaseTarget;
    unsigned replyEcx = incomingEcx;
    if (target != nullptr) {
        auto* const phase = reinterpret_cast<volatile unsigned char*>(
            reinterpret_cast<unsigned>(target) + 0xf9du);
        const unsigned char previous = *phase;
        const unsigned char next = static_cast<unsigned char>((previous + 1u) & 3u);
        *phase = next;
        replyEcx = (incomingEcx & 0xffffff00u) | next;
    }
    return (static_cast<unsigned long long>(replyEcx) << 32u) |
           reinterpret_cast<unsigned>(target);
}
} // namespace nfs::sim
