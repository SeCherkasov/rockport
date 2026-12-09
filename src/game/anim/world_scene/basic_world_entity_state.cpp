#include "game/anim/world_scene/basic_world_entity.h"

namespace nfs::anim {
unsigned CBasicWorldAnimEntity::GetKey() const { return key; }
unsigned CBasicWorldAnimEntity::GetFlags() const { return flags; }
AnimationSpace* CBasicWorldAnimEntity::GetSpace() const {
    return static_cast<AnimationSpace*>(spaceNode);
}
void* CBasicWorldAnimEntity::GetModel() const { return model; }
void CBasicWorldAnimEntity::Restart(unsigned) {}
void CBasicWorldAnimEntity::Update(unsigned) {}
}  // namespace nfs::anim
