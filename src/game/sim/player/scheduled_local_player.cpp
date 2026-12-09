#include "game/sim/player/scheduled_local_player.h"
#include "core/hook.h"

#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sim {

struct ScheduledLocalPlayer::Construction {
    ScheduledLocalPlayer* player;
    volatile unsigned* arguments;
    volatile int stage;
};

struct ScheduledLocalPlayer::Allocation {
    const volatile unsigned* arguments;
    void* volatile storage;
    ScheduledLocalPlayer* result;
    volatile int stage;
};

void ScheduledLocalPlayer::ReleaseCredit(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    if (operation.stage == 1) {
        operation.stage = 0;
        operation.player->worldInterface.Release();
    } else if (operation.stage == 0) {
        operation.stage = -1;
        operation.player->player.Destroy();
    }
}

void ScheduledLocalPlayer::ReleaseRemaining(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    if (operation.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
    }
}

void ScheduledLocalPlayer::Construct(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    ScheduledLocalPlayer* const player = operation.player;
    InitializeBase(player, operation.arguments);
    operation.stage = 0;

    // The two registry words precede the link stores. A cleanup credit is
    // armed only after Insert returns and its intermediate table is installed.
    InitializeWorldInterface(player);

    // The name word precedes the final table stores; the hash then replaces
    // original constructor S+4 while the five task words are pending.
    const unsigned token = RegisterWorldTask(
        player, operation.arguments, &operation.stage);
    player->worldTask = token;
    if (token != 0u) {
        const unsigned count = player->player.object.taskCount;
        player->player.object.taskCount = count + 1u;
    }
    operation.stage = -1;
}

__attribute__((noipa)) ScheduledLocalPlayer* ScheduledLocalPlayer::Initialize(
    void* storage, volatile unsigned* arguments) {
    auto* const player = static_cast<ScheduledLocalPlayer*>(storage);
    Construction operation{player, arguments, -1};
    platform::RunWithRuntimeCleanup(Construct, ReleaseRemaining, &operation);
    return player;
}

void ScheduledLocalPlayer::ReleaseAllocation(void* payload) {
    auto& operation = *static_cast<Allocation*>(payload);
    if (operation.stage == 0) {
        operation.stage = -1;
        // 87F7B0: this factory's unwind releases the saved raw block with
        // its A0 size, even when construction has not returned an entity.
        using Release = void(void*, unsigned);
        CodeAt<Release>(0x006e9ba0u)(operation.storage, 0xa0u);
    }
}

void ScheduledLocalPlayer::Allocate(void* payload) {
    auto& operation = *static_cast<Allocation*>(payload);
    operation.storage = memory::PoolAlloc(0xa0u, nullptr);
    operation.stage = 0;
    void* const storage = operation.storage;
    ScheduledLocalPlayer* result = nullptr;
    if (storage != nullptr) {
        // Input values are read by the physical packet only after allocation.
        result = ConstructReserved(storage, operation.arguments);
    }
    operation.result = result;
    operation.stage = -1;
}

__attribute__((noipa)) void* ScheduledLocalPlayer::Create(
    const volatile unsigned* arguments) {
    Allocation operation{arguments, nullptr, nullptr, -1};
    platform::RunWithRuntimeCleanup(Allocate, ReleaseAllocation, &operation);
    ScheduledLocalPlayer* const player = operation.result;
    return player != nullptr
        ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(player) + 0x2cu)
        : nullptr;
}


// 0x006FAC40: native callers supply four-byte stack alignment.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL ScheduledLocalPlayer::Delete(void* storage, unsigned flags) {
    ScheduledLocalPlayer::ReleaseStorage(storage);
    if ((flags & 1) != 0 && storage != nullptr) {
        memory::FastMemFree(memory::kFastMem, storage, 0xa0, nullptr);
    }
    return storage;
}
} // namespace nfs::sim

NFS_BIND_CODE(0x006fac40, nfs::sim::ScheduledLocalPlayer::Delete);
NFS_DIAGNOSTIC_CODE(0x006fac40, nfs::sim::ScheduledLocalPlayer::Delete);
