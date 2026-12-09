#include "game/sim/interface_registry.h"
#include "game/memory/legacy/memory.h"
#include "game/input/player/input_player.h"
#include "game/input/player/player_interface_registry.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/input/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {
namespace {

using FreeFailedAllocation = void(void*, unsigned);

template <class T>
T Read(void* object, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(
        reinterpret_cast<unsigned>(object) + offset);
}

void RestoreTables(InputPlayer* player) {
    auto* const fields = static_cast<volatile InputPlayer*>(player);
    fields->vtable = NFS_AT(rdata_008AC658, 0x64);
    fields->secondaryTable = NFS_AT(rdata_008AC658, 0x5c);
    fields->controlTable = NFS_AT(rdata_008AC658, 0x18);
    fields->playerTable = NFS_AT(rdata_008AC658);
}

struct Lifecycle {
    InputPlayer* player;
    void* parameters;
    volatile int stage = -1;
    bool nullableInterface;
};

void ReleaseNext(void* payload) {
    auto& state = *static_cast<Lifecycle*>(payload);
    const int stage = state.stage;
    state.stage = stage - 1;
    if (stage == 2) {
        state.player->actions.Destroy();
    } else if (stage == 1) {
        const unsigned self = Opaque(reinterpret_cast<unsigned>(state.player));
        void* const member = state.nullableInterface && self == 0u
            ? nullptr : reinterpret_cast<void*>(self + 0x74u);
        static_cast<::nfs::input::PlayerInterface*>(member)->Destroy();
    } else {
        state.player->input.Destroy();
    }
}

void ReleaseRemaining(void* payload) {
    if (static_cast<Lifecycle*>(payload)->stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseNext, ReleaseRemaining, payload);
    }
}

void ConstructPlayer(void* payload) {
    auto& state = *static_cast<Lifecycle*>(payload);
    InputPlayer* const player = state.player;
    auto* const fields = static_cast<volatile InputPlayer*>(player);
    player->input.Initialize(state.parameters);
    void* const owner = Read<void*>(state.parameters, 4u);
    state.stage = 0;
    player->registeredPlayer.Initialize(
        owner != nullptr
            ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(owner) + 0x10u)
            : nullptr);
    state.stage = 1;
    RestoreTables(player);
    message::ActionQueue::Construct(&player->actions, static_cast<unsigned char>(0));
    void* const firstOwner = fields->owner;
    fields->unk_310 = 0u;
    fields->steeringPositive = 0.0f;
    fields->steeringNegative = 0.0f;
    fields->gas = 0.0f;
    fields->brake = 0.0f;
    fields->unk_324 = 0.0f;
    fields->unk_328 = 0.0f;
    fields->blocked = 0u;
    void* const firstList = Read<void*>(firstOwner, 4u);
    state.stage = 2;
    fields->vehicleInterface = static_cast<sim::InterfaceRegistry*>(firstList)->Find(CodeAddress(0x004040e0u));
    void* const secondOwner = fields->owner;
    fields->secondaryInterface = static_cast<sim::InterfaceRegistry*>(
        Read<void*>(secondOwner, 4u))->Find(CodeAddress(0x00403770u));
    state.stage = -1;
}

void DestroyPlayer(void* payload) {
    auto& state = *static_cast<Lifecycle*>(payload);
    InputPlayer* const player = state.player;
    auto* const fields = static_cast<volatile InputPlayer*>(player);
    RestoreTables(player);
    state.stage = 1;
    player->actions.Destroy();
    state.stage = 0;
    fields->playerTable = NFS_AT(rdata_008AC12C);
    PlayerInterfaceRegistry::UnregisterMember(&player->vehicleInterface);
    fields->playerTable = NFS_AT(sharedUnitAndBaseInterface, 4u);
    void* const list = fields->registrationList;
    static_cast<sim::InterfaceRegistry*>(list)->Remove(player->PlayerInterface());
    state.stage = -1;
    player->input.Destroy();
}

struct Allocation {
    unsigned parameters;
    InputPlayer* volatile block = nullptr;
    volatile bool armed = false;
};

void ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        CodeAt<FreeFailedAllocation>(0x006681b0u)(state.block, 0x330u);
    }
}

void AllocatePlayer(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<InputPlayer*>(::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, 0x330u, nullptr));
    state.armed = true;
    InputPlayer* const player = state.block;
    if (player != nullptr) {
        player->Initialize(reinterpret_cast<void*>(state.parameters));
    }
    state.armed = false;
}

}  // namespace

void InputPlayer::Initialize(void* parameters) {
    Lifecycle state{this, parameters, -1, false};
    platform::RunWithRuntimeCleanup(ConstructPlayer, ReleaseRemaining, &state);
}

void InputPlayer::Destroy() {
    Lifecycle state{this, nullptr, -1, true};
    platform::RunWithRuntimeCleanup(DestroyPlayer, ReleaseRemaining, &state);
}

InputPlayer* InputPlayer::Create(unsigned parameters) {
    Allocation state{parameters};
    platform::RunWithRuntimeCleanup(AllocatePlayer, ReleaseAllocation, &state);
    return state.block;
}

InputPlayer* InputPlayer::Delete(const unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0u &&
        Opaque(reinterpret_cast<unsigned>(this)) != 0u) {
        memory::FastMem::Global().Free(this, sizeof(InputPlayer), nullptr);
    }
    return this;
}

}  // namespace nfs::input
