#include "game/race/original_data/objects.h"
#include "game/race/characters/gameplay_character.h"
#include "game/sim/registered_interface.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {

void GameplayCharacter::ReleaseNextMember(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    const int stage = lifetime.stage;
    lifetime.stage = stage - 1;
    GameplayCharacter* const character = lifetime.character;
    if (stage == 3) {
        Notification* const allocation = lifetime.allocation;
        if (allocation != nullptr) {
            memory::FastMem::Global().Free(allocation, sizeof(Notification), nullptr);
        }
    } else if (stage == 2) {
        sim::RegisteredInterface::ReleaseStorage(&character->interface);
    } else if (stage == 1) {
        character->interfaces.Release();
    } else {
        character->object.Destroy();
    }
}

void GameplayCharacter::UnwindMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.stage >= 0) {
        // Keep earlier members protected if a later member's cleanup throws.
        platform::RunWithRuntimeCleanup(ReleaseNextMember, UnwindMembers, payload);
    }
}

void GameplayCharacter::DestroyMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    GameplayCharacter* const character = lifetime.character;
    Notification* const notification = character->notification;
    if (notification != nullptr) {
        using Delete = void NFS_THISCALL(void*, unsigned);
        auto* const destroy = *reinterpret_cast<Delete**>(notification->vtable);
        destroy(notification, 1);
    }
    // The normal path changes the state before each explicit member teardown.
    character->interface.vtable = NFS_AT(sharedUnitAndBaseInterface,
        offsetof(copy::SharedUnitAndBaseInterface, deleteCallback));
    lifetime.stage = 1;
    character->interface.owner->Remove(&character->interface);
    lifetime.stage = 0;
    character->interfaces.Release();
    lifetime.stage = -1;
    character->object.Destroy();
}

void GameplayCharacter::Destroy() {
    object.vtable = NFS_AT(gameplayObjectInterfaceTables,
        __builtin_offsetof(::nfs::copy::GameplayObjectInterfaceTables, character));
    interface.vtable = NFS_AT(gameplayObjectInterfaceTables,
        __builtin_offsetof(::nfs::copy::GameplayObjectInterfaceTables, characterInterface));
    Lifetime lifetime{this, 2, nullptr};
    platform::RunWithRuntimeCleanup(DestroyMembers, UnwindMembers, &lifetime);
}

GameplayCharacter* GameplayCharacter::FromInterface(Interface* interface) {
    return reinterpret_cast<GameplayCharacter*>(
        reinterpret_cast<unsigned char*>(interface) - offsetof(GameplayCharacter, interface));
}

unsigned NFS_THISCALL GameplayCharacterNotificationListEntry(GameplayCharacter::Interface* interface) {
    using Notification = GameplayCharacter::Notification;
    static_assert(offsetof(GameplayCharacter, notification) - offsetof(GameplayCharacter, interface) == 0x54);
    static_assert(offsetof(Notification, unk_04) == 4);
    const auto* character = GameplayCharacter::FromInterface(interface);
    return reinterpret_cast<unsigned>(character->notification) + offsetof(Notification, unk_04);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005e3c60, nfs::race::GameplayCharacterNotificationListEntry);
NFS_DIAGNOSTIC_CODE(0x005e3c60, nfs::race::GameplayCharacterNotificationListEntry);
