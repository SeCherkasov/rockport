#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/sim/world_update_name.h"
#include "game/sim/interface_index_storage.h"
#include "game/audio/original_data/low_rdata.h"
#include "core/hash.h"
#include "game/message/events/pursuit_breaker.h"
#include "game/sim/interface_registry.h"
#include "game/sim/interface_index.h"
#include "game/sim/player/local_player.h"

#include "game/sim/dispatcher.h"
#include "game/sim/entity.h"
#include "game/sim/system.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::memory {
void* BumpAllocate(unsigned size);
}
namespace nfs::sim {
namespace {
struct __attribute__((may_alias)) FactoryNode {
    unsigned volatile key;
    void* volatile function;
    FactoryNode* volatile next;
};
using Release = void NFS_THISCALL(void*);

template<class T>
T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class Fn>
Fn* Slot(void* object, unsigned offset) {
    void* const table = *static_cast<void* volatile*>(object);
    return *reinterpret_cast<Fn* volatile*>(reinterpret_cast<unsigned>(table) + offset);
}
Entity& Base(LocalPlayer* player) { return *reinterpret_cast<Entity*>(player); }
void PublishTables(LocalPlayer* player) {
    auto& base = Base(player);
    base.object.table = NFS_AT(rdata_008B0B10, 0xa0u);
    base.object.taskInterface.table = NFS_AT(rdata_008B0B10, 0x98u);
    base.interface.link.table = NFS_AT(rdata_008B0B10, 0x70u);
    base.listener.table = NFS_AT(rdata_008B0B10, 0x54u);
    player->controlsInterface.table = NFS_AT(rdata_008B0B10);
    player->collisionTable = NFS_AT(localPlayerCollisionDispatch);
}
void ReleaseControls(LocalPlayer* player, bool constructing) {
    const unsigned address = reinterpret_cast<unsigned>(player);
    PlayerControls::ReleaseStorage(reinterpret_cast<void*>(
        constructing || address != 0u ? address + 0x4cu : 0u));
}
struct Lifetime {
    LocalPlayer* player;
    void* volatile event;
    volatile int stage;
    bool constructing;
};
void ReleaseRemaining(void* payload);
void ReleaseCredit(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    switch (state.stage) {
    case 2: {
        state.stage = 1;
        using AccountBlock = void(void*, unsigned);
        CodeAt<AccountBlock>(0x00627420u)(state.event, 0xcu);
        break;
    }
    case 1:
        state.stage = 0;
        ReleaseControls(state.player, state.constructing);
        break;
    case 0:
        state.stage = -1;
        Base(state.player).Destroy();
        break;
    }
}
void ReleaseRemaining(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
    }
}
void Append(InterfaceIndex& index, unsigned value) {
    const unsigned count = index.count;
    if (count >= index.capacity) {
        const unsigned requested = index.policy->grow(&index, count + 1u);
        index.Reserve(requested);
    }
    // This constructor's inline path loads data before reloading count.
    const unsigned storage = reinterpret_cast<unsigned>(index.words);
    const unsigned current = index.count;
    const unsigned address = storage + current * 4u;
    if (address != 0u) *reinterpret_cast<volatile InterfaceIndexWord*>(address) = value;
    const unsigned freshCount = index.count;
    index.count = freshCount + 1u;
}
void* CreateSound(void* function) {
    void* result;
    // The native four-word factory call initializes only its first three words.
    // The fourth outgoing word is deliberately left as stack scratch.
    asm volatile("sub $16,%%esp\n\tmovl $0,(%%esp)\n\t"
                 "movl $0,4(%%esp)\n\tmovl $0,8(%%esp)\n\t"
                 "call *%1\n\tadd $16,%%esp"
                 : "=a"(result) : "r"(function)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
void ConstructPlayer(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    LocalPlayer* const player = state.player;
    Entity::Initialize(player);
    state.stage = 0;
    const unsigned address = reinterpret_cast<unsigned>(player);
    void* const registry = reinterpret_cast<void*>(address != 0u ? address + 0x10u : 0u);
    auto& controls = player->controlsInterface;
    controls.table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    controls.registry = registry;
    static_cast<InterfaceRegistry*>(registry)->Insert(
        CodeAddress(0x006200d0u), &controls);
    controls.table = NFS_AT(rdata_008B0798);
    player->collisionTable = NFS_AT(sharedBaseCollisionListenerTable);
    player->renderPort = 0xffffffffu;
    player->controllerPort = -1;
    player->settingsIndex = -1;
    const unsigned entityInner = address + 0x34u;
    state.stage = 1;
    PublishTables(player);
    player->feedback = nullptr;
    player->steeringInput = nullptr;
    player->unknownWord6c = NFS_AT(sharedZeroSentinel);
    player->zoneNameHash = 0u;
    player->hud = nullptr;
    player->taskToken = 0u;
    player->attachmentListener = nullptr;
    player->gameBreakerEnabled = 0u;
    player->gameBreakerLevelWord = 0x3f800000u;
    player->lastActivityKey = 0;
    Append(InterfaceIndex::EntityInterfaces(1u),
           entityInner != 0u ? entityInner - 8u : 0u);
    const unsigned collision = address + 0x54u;
    Append(Global<InterfaceIndex>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerIndexOffset)),
           collision != 0u ? collision - 8u : 0u);
    Append(Global<InterfaceIndex>(::nfs::sim::RegisteredInterfaceIndices::Address()),
           collision != 0u ? collision - 8u : 0u);
    const unsigned soundKey = ::nfs::HashString_5cc240(
        reinterpret_cast<const char*>(NFS_AT(soundAIFactoryName)));
    void* sound = nullptr;
    for (auto* node = Global<FactoryNode* volatile>(NFS_AT(bss_0092C668));
         node != nullptr; node = node->next) {
        if (node->key == soundKey) {
            sound = CreateSound(node->function);
            break;
        }
    }
    player->attachmentListener = sound;
    if (sound != nullptr) Base(player).interface.Attach(sound);
    const unsigned taskKey = ::nfs::HashString_5cc240(
        reinterpret_cast<const char*>(NFS_AT(worldUpdateName)));
    auto* const system = Global<SimSystem* volatile>(NFS_AT(bss_009885E0));
    const unsigned key = taskKey;
    const unsigned token = system->AddTaskEncoded(&key, 0x3f800000u,
        address + 8u, 0u, 1u);
    player->taskToken = token;
    if (token != 0u) {
        const unsigned count = player->object.taskCount;
        player->object.taskCount = count + 1u;
    }
    state.stage = -1;
}
void DestroyPlayer(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    LocalPlayer* const player = state.player;
    PublishTables(player);
    void* const feedback = player->feedback;
    state.stage = 1;
    if (feedback != nullptr) {
        Slot<Release>(feedback, 0xcu)(feedback);
        player->feedback = nullptr;
    }
    if (player->gameBreakerEnabled != 0u) {
        void* const event = Named<decltype(memory::BumpAllocate)>(&memory::BumpAllocate)(0xcu);
        state.event = event;
        state.stage = 2;
        if (event != nullptr) {
            message::EPursuitBreaker::Construct(
                static_cast<message::EPursuitBreaker*>(event), 0u);
        }
        state.stage = 1;
        player->gameBreakerEnabled = 0u;
    }
    const unsigned token = player->taskToken;
    if (token != 0u) player->object.RemoveTask(reinterpret_cast<const void*>(token));
    void* const hud = player->hud;
    if (hud != nullptr) {
        Slot<Release>(hud, 8u)(hud);
        player->hud = nullptr;
    }
    void* const listener = player->attachmentListener;
    if (listener != nullptr) Slot<Release>(listener, 4u)(listener);
    SimulationDispatcher::Current()->RemoveListener(
        reinterpret_cast<unsigned>(player) + 0x54u, 0u);
    state.stage = 0;
    ReleaseControls(player, true);
    state.stage = -1;
    Base(player).Destroy();
}
}  // namespace
LocalPlayer* LocalPlayer::Initialize(void* storage) {
    auto* const player = static_cast<LocalPlayer*>(storage);
    Lifetime state{player, nullptr, -1, true};
    platform::RunWithRuntimeCleanup(ConstructPlayer, ReleaseRemaining, &state);
    return player;
}
void LocalPlayer::Destroy() {
    Lifetime state{this, nullptr, -1, false};
    platform::RunWithRuntimeCleanup(DestroyPlayer, ReleaseRemaining, &state);
}
LocalPlayer* LocalPlayer::Delete(unsigned flags) {
    volatile unsigned cell = flags;
    return DeleteArgument(cell);
}
LocalPlayer* LocalPlayer::DeleteArgument(const volatile unsigned& flags) {
    Destroy();
    const unsigned char value = *reinterpret_cast<const volatile unsigned char*>(&flags);
    if ((value & 1u) != 0u && reinterpret_cast<unsigned>(this) != 0u) {
        memory::PoolFree(this, 0x8cu, nullptr);
    }
    return this;
}
}  // namespace nfs::sim
