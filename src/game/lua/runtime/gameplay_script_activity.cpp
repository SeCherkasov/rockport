#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/sim/activity_type_names.h"
#include "game/race/status/race_status.h"
#include "game/lua/runtime/gameplay_script_activity.h"
#include "game/lua/bindings/game_binding_catalog.h"
#include "game/lua/bindings/attribute_metatable_registration.h"
#include "game/lua/bindings/registry_lifecycle.h"
#include "game/lua/runtime/lua_runtime.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/system.h"
#include "platform/runtime_cleanup.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char* text); }
namespace nfs::lua {

struct GameplayScriptActivity::Construction {
    GameplayScriptActivity* self;
    volatile bool baseConstructed;
};
struct GameplayScriptActivity::Factory {
    GameplayScriptActivity* volatile allocation;
    void* result;
    volatile bool ownsAllocation;
};

void GameplayScriptActivity::InstallInterfaces() {
    activity.object.table = NFS_AT(onlineActivityObjectDispatch);
    activity.object.taskInterface.table = NFS_AT(onlineActivityTaskDispatch);
    activity.activityInterface.link.table = NFS_AT(onlineActivityLinkDispatch);
    activity.listener.table = NFS_AT(onlineActivityListenerDispatch);
}

void GameplayScriptActivity::SubscribeGameplayTask() {
    unsigned key = HashString(reinterpret_cast<const char*>(NFS_AT(gameplayActivityName)));
    auto* const system = *reinterpret_cast<sim::SimSystem* volatile*>(NFS_AT(bss_009885E0));
    const unsigned task = system->AddTaskEncoded(&key, 0x3f800000u,
        reinterpret_cast<unsigned>(&activity.object.taskInterface), 0u, 0u);
    if (task != 0) {
        activity.object.taskCount = activity.object.taskCount + 1u;
    }
    gameplayTask = reinterpret_cast<void*>(task);
}

void GameplayScriptActivity::StartGameScripts() {
    attrib::GameplayManager::Current()->PreBeginGameplay();
    race::RaceStatus::Create();
    LuaRuntime::InitializeGlobal(0x10000u);
    SubscriptionRegistry::Create();
    BinderyStorage::Initialize();
    BindingRegistry::Create();

    // Each stage observes the runtime published by the preceding callbacks.
    ValueStack* const bindingState = static_cast<volatile LuaRuntime*>(LuaRuntime::Current())->state;
    void* const bindery = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091E0D4));
    GameBindingCatalog::Register(bindery, bindingState);
    ValueStack* const attributeState = static_cast<volatile LuaRuntime*>(LuaRuntime::Current())->state;
    AttributeMetatableRegistration::Register(attributeState);
    LuaRuntime::Current()->TakeResetSnapshot();
    attrib::GameplayManager::Current()->BeginGameplay();
}

void GameplayScriptActivity::Construct(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    auto* const self = construction.self;
    sim::SimActivity::Initialize(&self->activity, 0u);
    construction.baseConstructed = true;
    self->InstallInterfaces();
    self->SubscribeGameplayTask();
    StartGameScripts();
    construction.baseConstructed = false;
}

void GameplayScriptActivity::UnwindBase(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    if (construction.baseConstructed) {
        construction.baseConstructed = false;
        construction.self->activity.Destroy();
    }
}

GameplayScriptActivity* NFS_THISCALL GameplayScriptActivity::Initialize(
    GameplayScriptActivity* self, unsigned, unsigned, unsigned, unsigned) {
    Construction construction{self, false};
    platform::RunWithRuntimeCleanup(Construct, UnwindBase, &construction);
    return self;
}

void GameplayScriptActivity::AllocateAndConstruct(void* payload) {
    auto& factory = *static_cast<Factory*>(payload);
    auto* const storage = static_cast<GameplayScriptActivity*>(
        memory::PoolAlloc(sizeof(GameplayScriptActivity), nullptr));
    factory.allocation = storage;
    factory.ownsAllocation = true;
    // The four native constructor words are unread by this constructor.
    auto* const activity = storage == nullptr ? nullptr : Initialize(storage, 0u, 0u, 0u, 0u);
    factory.result = activity == nullptr ? nullptr : &activity->activity.activityInterface;
    factory.ownsAllocation = false;
}

void GameplayScriptActivity::UnwindAllocation(void* payload) {
    auto& factory = *static_cast<Factory*>(payload);
    if (factory.ownsAllocation) {
        factory.ownsAllocation = false;
        memory::FastMem::ReleaseBlock(factory.allocation, sizeof(GameplayScriptActivity));
    }
}

void* GameplayScriptActivity::Create(unsigned, unsigned, unsigned) {
    Factory factory{nullptr, nullptr, false};
    platform::RunWithRuntimeCleanup(AllocateAndConstruct, UnwindAllocation, &factory);
    return factory.result;
}
} // namespace nfs::lua
