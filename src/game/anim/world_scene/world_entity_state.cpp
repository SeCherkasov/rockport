#include "game/anim/world_scene/world_entity.h"

namespace nfs::anim {
unsigned CWorldAnimEntity::GetKey() const { return key; }
unsigned CWorldAnimEntity::GetFlags() const { return flags; }
WorldEntitySpace* CWorldAnimEntity::GetSpace() const { return spaceNode; }
WorldEntityModel* CWorldAnimEntity::GetModel() const { return model; }
}  // namespace nfs::anim
