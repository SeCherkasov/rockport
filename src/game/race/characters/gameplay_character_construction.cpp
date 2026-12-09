#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "core/original_data/shared/camera_support_tables.h"
#include "game/race/original_data/objects.h"
#include "game/race/characters/gameplay_character.h"
#include "game/math/vectors/vector_constants.h"
#include "game/containers/linked_list.h"

#include "core/original.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {

namespace {
void InitializeWords(volatile GameplayCharacter::Words& words) {
    // Preserve the three independent word loads, without floating conversion.
    words.word0 = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    words.word1 = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    words.word2 = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
}
}

void GameplayCharacter::ConstructMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    GameplayCharacter* const character = lifetime.character;
    volatile GameplayCharacter* const storage = character;
    sim::InterfaceRegistry::Initialize(&character->interfaces, 1);
    // Native state1 covers the list while interface registration can throw.
    lifetime.stage = 1;
    storage->interface.vtable = NFS_AT(sharedUnitAndBaseInterface,
        offsetof(copy::SharedUnitAndBaseInterface, deleteCallback));
    storage->interface.owner = character != nullptr ? &character->interfaces : nullptr;
    character->interface.owner->Insert(CodeAddress(0x00402820u),
                                        &character->interface);
    storage->interface.vtable = NFS_AT(registeredInterfaceBaseDispatch);
    storage->object.vtable = NFS_AT(gameplayObjectInterfaceTables,
        __builtin_offsetof(::nfs::copy::GameplayObjectInterfaceTables, character));
    storage->interface.vtable = NFS_AT(gameplayObjectInterfaceTables,
        __builtin_offsetof(::nfs::copy::GameplayObjectInterfaceTables, characterInterface));
    InitializeWords(storage->unk_40);
    storage->state = 1;
    storage->flags = 0;
    storage->unk_4e = 0;
    InitializeWords(storage->unk_50);
    storage->unk_5c = 0;
    InitializeWords(storage->unk_60);
    storage->attachedObject = nullptr;
    InitializeWords(storage->unk_70);
    lifetime.stage = 2;
    auto* const notification = static_cast<Notification*>(
        memory::FastMem::Global().Allocate(sizeof(Notification), nullptr));
    lifetime.allocation = notification;
    // Native state3 releases only this allocation if the ring-head provider fails.
    lifetime.stage = 3;
    if (notification != nullptr) {
        volatile Notification* const storage = notification;
        storage->vtable = NFS_AT(attachmentObserverBaseDispatch);
        storage->head = containers::NodeList::CreateSentinel(sizeof(containers::RingValueNode));
        storage->count = 0;
        storage->interface = &character->interface;
    }
    storage->notification = notification;
    lifetime.stage = -1;
}

GameplayCharacter* GameplayCharacter::Initialize(const unsigned* description) {
    object.Initialize(description, static_cast<unsigned>(kKind));
    Lifetime lifetime{this, 0, nullptr};
    platform::RunWithRuntimeCleanup(ConstructMembers, UnwindMembers, &lifetime);
    return this;
}

}  // namespace nfs::race
