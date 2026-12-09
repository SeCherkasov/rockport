#include "game/anim/character_entity/character_entity.h"

namespace nfs::anim {
unsigned CBasicCharacterAnimEntity::GetKey() const { return key; }
unsigned CBasicCharacterAnimEntity::GetFlags() const { return flags; }
CharacterEntitySpace* CBasicCharacterAnimEntity::GetSpace() const { return spaceNode; }
void* CBasicCharacterAnimEntity::GetModel() const { return model; }
}  // namespace nfs::anim
