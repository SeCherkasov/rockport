#include "game/ai/pursuit/aicopmanager.h"
#include "game/sim/activity.h"
#include "game/sim/object.h"
#include "game/message/queues/actionqueue.h"
#include "game/message/events/hermes_handler.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
struct CopManagerFace54;

__attribute__((naked, noipa)) float NFS_THISCALL CopManagerRefreshCountdownEntry(
        const CopManagerFace54*) {
    constexpr auto offset = offsetof(AICopManager, refreshCountdown) - offsetof(AICopManager, field_54);
    static_assert(offset == 0x58);
    asm volatile("flds %c[displacement](%%ecx)\n\tret"
        :: [displacement] "i"(offset) : "memory");
}

bool AICopManager::OnTask(void* task, float elapsed) {
    return OnTaskArgument(task, elapsed);
}
bool AICopManager::OnTaskArgument(void* task, const volatile float& elapsed) {
    const bool matches = task == updateTask;
    // 0x43ef10 saves the match before the potentially aliased store at 16.
    asm volatile("" : : "r"(matches) : "memory");
    refreshCountdown = static_cast<long double>(refreshCountdown) - elapsed;
    if (matches) {
        DrainRecorder();
        spawnedThisUpdate = 0u;
        ApplyBreakerZones();
        UpdatePatrols();
        UpdatePursuits();
        UpdateRoadblocks();
        UpdateSpawnRequests();
        // 0x43ef5c reloads the same incoming cell after every phase callback.
        spawnCooldown = static_cast<long double>(spawnCooldown) - elapsed;
    }
    return true;
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00430d20, nfs::ai::CopManagerRefreshCountdownEntry);
NFS_DIAGNOSTIC_CODE(0x00430d20, nfs::ai::CopManagerRefreshCountdownEntry);
