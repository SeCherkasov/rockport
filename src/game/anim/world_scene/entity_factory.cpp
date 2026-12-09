#include "game/memory/runtime_memory.h"
#include "game/anim/world_scene/entity_factory.h"
#include "game/anim/character_entity/character_entity.h"
#include "game/anim/world_scene/basic_world_entity.h"

namespace nfs::anim {
void* AnimationEntities::Create(int kind) {
    if (kind == 1) {
        auto* const entity = static_cast<CBasicCharacterAnimEntity*>(::nfs::memory::runtime::Allocate(0x30u));
        return entity != nullptr ? entity->Initialize() : nullptr;
    }
    if (kind == 2) {
        auto* const entity = static_cast<CBasicWorldAnimEntity*>(::nfs::memory::runtime::Allocate(0x18u));
        return entity != nullptr ? entity->Initialize() : nullptr;
    }
    return nullptr;
}
}  // namespace nfs::anim
