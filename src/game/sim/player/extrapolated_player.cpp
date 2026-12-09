#include "game/sim/interface_index_storage.h"
#include "game/sim/player/extrapolated_player.h"
#include "game/frontend/online/onlineracer.h"
#include "core/hook.h"

#include "core/opaque.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/interface_index.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::sim {
namespace {
struct __attribute__((may_alias)) EntityIdentityTable {
    void* unknown00[3];
    using Query = void* NFS_THISCALL(EntityInterface*);
    Query* volatile query;
};
static_assert(offsetof(EntityIdentityTable, query) == 0xc);

} // namespace

// The first two lists reread data, then count, after possible growth. Their
// count increment also observes a slot store that aliases the header.
void ExtrapolatedPlayer::AppendEnrollment(InterfaceIndex& index, unsigned word) {
    const unsigned count = index.count;
    if (count >= index.capacity) {
        const unsigned requested = GrowEnrollment(&index, count);
        index.Reserve(requested);
    }
    const unsigned data = reinterpret_cast<unsigned>(index.words);
    const unsigned current = index.count;
    const unsigned slot = data + current * 4u;
    if (slot != 0u)
        *reinterpret_cast<volatile InterfaceIndexWord*>(slot) = word;
    index.count = index.count + 1u;
}

// 6FAE12..6FAE6B holds the pre-growth count, or reloads it immediately
// after growth, BEFORE reading data. A null slot uses that held count.
void ExtrapolatedPlayer::AppendControlsEnrollment(InterfaceIndex& index, unsigned word) {
    unsigned current = index.count;
    if (current >= index.capacity) {
        const unsigned requested = GrowEnrollment(&index, current);
        index.Reserve(requested);
        current = index.count;
    }
    const unsigned data = reinterpret_cast<unsigned>(index.words);
    const unsigned slot = data + current * 4u;
    if (slot != 0u) {
        *reinterpret_cast<volatile InterfaceIndexWord*>(slot) = word;
        index.count = index.count + 1u;
    } else {
        index.count = current + 1u;
    }
}

struct ExtrapolatedPlayer::Lifetime {
    ExtrapolatedPlayer* player;
    volatile int stage;
};
struct ExtrapolatedPlayer::Allocation {
    const volatile unsigned* arguments;
    void* volatile storage;
    ExtrapolatedPlayer* result;
    volatile int stage;
};

void ExtrapolatedPlayer::ReleaseCredit(void* payload) {
    auto& operation = *static_cast<Lifetime*>(payload);
    if (operation.stage == 2) {
        operation.stage = 1;
        operation.player->controls.Release();
    } else if (operation.stage == 1) {
        operation.stage = 0;
        operation.player->worldInterface.Release();
    } else if (operation.stage == 0) {
        operation.stage = -1;
        operation.player->entity.Destroy();
    }
}
void ExtrapolatedPlayer::ReleaseRemaining(void* payload) {
    auto& operation = *static_cast<Lifetime*>(payload);
    if (operation.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
}

void ExtrapolatedPlayer::InstallTables() {
    entity.object.table = NFS_AT(rdata_008B0C80, 0xb0u);
    entity.object.taskInterface.table = NFS_AT(rdata_008B0C80, 0xa8u);
    entity.interface.link.table = NFS_AT(rdata_008B0C80, 0x80u);
    entity.listener.table = NFS_AT(rdata_008B0C80, 0x64u);
    worldInterface.table = NFS_AT(rdata_008B0C80, 0x54u);
    controls.table = NFS_AT(rdata_008B0C80);
}

void ExtrapolatedPlayer::EnrollInterfaces() {
    const unsigned address = Opaque(reinterpret_cast<unsigned>(this));
    const unsigned innerEntity = address + 0x34u;
    const unsigned entityWord = innerEntity != 0u ? innerEntity - 8u : 0u;
    auto& entities = InterfaceIndex::EntityInterfaces(1u);
    AppendEnrollment(entities, entityWord);

    const unsigned innerControls = address + 0x5cu;
    const unsigned controlsWord = innerControls != 0u ? innerControls - 8u : 0u;
    auto& input = InterfaceIndex::Registered(2u);
    AppendEnrollment(input, controlsWord);
    auto& feedback = InterfaceIndex::Registered(0u);
    AppendControlsEnrollment(feedback, controlsWord);
}

void ExtrapolatedPlayer::Construct(void* payload) {
    auto& operation = *static_cast<Lifetime*>(payload);
    ExtrapolatedPlayer* const player = operation.player;
    Entity::Initialize(player);
    operation.stage = 0;
    InitializeWorldInterface(player);
    operation.stage = 1;
    InitializeControls(player);

    // The name precedes credit2 and the remaining final tables. Unlike the
    // scheduled owner, this task has a private hash cell and counts first.
    const unsigned task = RegisterWorldTask(player, &operation.stage);
    if (task != 0u)
        player->entity.object.taskCount = player->entity.object.taskCount + 1u;
    player->worldTask = task;
    player->EnrollInterfaces();
    operation.stage = -1;
}

__attribute__((noipa)) ExtrapolatedPlayer* ExtrapolatedPlayer::Initialize(
    void* storage) {
    auto* const player = static_cast<ExtrapolatedPlayer*>(storage);
    Lifetime operation{player, -1};
    platform::RunWithRuntimeCleanup(Construct, ReleaseRemaining, &operation);
    return player;
}

void ExtrapolatedPlayer::Destruct(void* payload) {
    auto& operation = *static_cast<Lifetime*>(payload);
    ExtrapolatedPlayer* const player = operation.player;
    player->InstallTables();
    const unsigned task = player->worldTask;
    operation.stage = 1;
    player->entity.object.RemoveTask(reinterpret_cast<void*>(task));
    // Destruction has only world/base credits while controls releases itself.
    player->controls.Release();
    ReleaseWorldInterface(player, &operation.stage);
    operation.stage = -1;
    player->entity.Destroy();
}

void ExtrapolatedPlayer::Destroy() {
    Lifetime operation{this, -1};
    platform::RunWithRuntimeCleanup(Destruct, ReleaseRemaining, &operation);
}

void ExtrapolatedPlayer::ReleaseAllocation(void* payload) {
    auto& operation = *static_cast<Allocation*>(payload);
    if (operation.stage == 0) {
        operation.stage = -1;
        using Release = void(void*, unsigned);
        CodeAt<Release>(0x006e9be0u)(operation.storage, 0x68u);
    }
}
void ExtrapolatedPlayer::Allocate(void* payload) {
    auto& operation = *static_cast<Allocation*>(payload);
    operation.storage = memory::PoolAlloc(0x68u, nullptr);
    operation.stage = 0;
    void* const storage = operation.storage;
    ExtrapolatedPlayer* result = nullptr;
    if (storage != nullptr)
        result = ConstructReserved(storage, operation.arguments);
    operation.result = result;
    operation.stage = -1;
}
__attribute__((noipa)) void* ExtrapolatedPlayer::Create(
    const volatile unsigned* arguments) {
    Allocation operation{arguments, nullptr, nullptr, -1};
    platform::RunWithRuntimeCleanup(Allocate, ReleaseAllocation, &operation);
    ExtrapolatedPlayer* const player = operation.result;
    return player != nullptr
        ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(player) + 0x2cu)
        : nullptr;
}

void ExtrapolatedPlayer::AttachCar(const volatile unsigned& carWord) {
    const unsigned incoming = carWord;
    const bool attached = incoming != 0u;
    asm volatile("" ::: "memory");
    car = reinterpret_cast<void*>(incoming);
    if (!attached) return;
    const auto* const callbacks = reinterpret_cast<const EntityIdentityTable*>(
        entity.interface.link.table);
    void* const source = callbacks->query(&entity.interface);
    ::nfs::frontend::OnlineRacer::CaptureVehicle(car, source);
}

unsigned ExtrapolatedPlayer::OnTask(const volatile unsigned* arguments) {
    const unsigned task = arguments[0];
    asm volatile("" ::: "memory");
    if (task != worldTask) return task & 0xffffff00u;
    if (car == nullptr) return 1u;
    return ImportCar(this, arguments);
}


// 0x006FAE90: native callers supply four-byte stack alignment.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL ExtrapolatedPlayer::Delete(void* storage, unsigned flags) {
    static_cast<ExtrapolatedPlayer*>(storage)->Destroy();
    if ((flags & 1) != 0 && storage != nullptr) {
        memory::FastMemFree(memory::kFastMem, storage, 0x68, nullptr);
    }
    return storage;
}
} // namespace nfs::sim

NFS_BIND_CODE(0x006fae90, nfs::sim::ExtrapolatedPlayer::Delete);
NFS_DIAGNOSTIC_CODE(0x006fae90, nfs::sim::ExtrapolatedPlayer::Delete);
