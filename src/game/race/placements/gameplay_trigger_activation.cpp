#include "game/race/placements/gameplay_trigger.h"

#include "core/original.h"
#include "game/race/icons/world_icon.h"
#include "game/world/collision/wcollisionassets.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

volatile unsigned char& IconFlags(WorldIcon* icon) {
    return *reinterpret_cast<volatile unsigned char*>(&icon->flags);
}
}

void GameplayTrigger::AddActivationReference() {
    auto& storage = *static_cast<volatile GameplayTrigger*>(this);
    const unsigned count = storage.activationReferences + 1u;
    const unsigned char wasActive = storage.active;
    storage.activationReferences = count;
    if (wasActive != 0) {
        return;
    }
    if (storage.placement.unk_4c == 0) {
        world::WCollisionAssets::AddTrigger(
            reinterpret_cast<world::WTrigger*>(&placement));
        storage.placement.unk_4c = 1;
    }
    storage.placement.flags |= 0x100u;
    PlaceEmitters();
    storage.active = 1;
}

void GameplayTrigger::RemoveActivationReference() {
    auto& storage = *static_cast<volatile GameplayTrigger*>(this);
    const unsigned count = storage.activationReferences;
    if (static_cast<int>(count) > 0) {
        storage.activationReferences = count - 1u;
    }
    if (static_cast<int>(storage.activationReferences) < 1) {
        Deactivate();
    }
}

void GameplayTrigger::Deactivate() {
    auto& storage = *static_cast<volatile GameplayTrigger*>(this);
    if (storage.placement.unk_4c != 0) {
        world::WCollisionAssets::RemoveTrigger(
            reinterpret_cast<world::WTrigger*>(&placement));
        storage.placement.unk_4c = 0;
    }
    storage.placement.flags &= ~0x100u;
    ReleaseEmitters();
    storage.active = 0;
}

void GameplayTrigger::SetEnabled(unsigned char enable) {
    auto& storage = *static_cast<volatile GameplayTrigger*>(this);
    if (enable == 0) {
        Deactivate();
        return;
    }
    if (storage.placement.unk_4c == 0) {
        world::WCollisionAssets::AddTrigger(
            reinterpret_cast<world::WTrigger*>(&placement));
        storage.placement.unk_4c = 1;
    }
    storage.placement.flags |= 0x100u;
    PlaceEmitters();
    // Preserve the original byte rather than normalizing it to bool.
    storage.active = enable;
}

void GameplayTrigger::ShowIcon() {
    auto& storage = *static_cast<volatile GameplayTrigger*>(this);
    WorldIcon* const first = storage.icon;
    if (first != nullptr) {
        IconFlags(first) |= 1u;
        IconFlags(storage.icon) |= 2u;
    }
}

void GameplayTrigger::HideIcon() {
    auto& storage = *static_cast<volatile GameplayTrigger*>(this);
    WorldIcon* const first = storage.icon;
    if (first != nullptr) {
        IconFlags(first) &= 0xfeu;
        IconFlags(storage.icon) &= 0xfdu;
    }
}
}  // namespace nfs::race
