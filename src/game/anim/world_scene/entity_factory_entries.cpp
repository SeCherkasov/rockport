#include "game/anim/world_scene/entity_factory.h"
#include "core/hook.h"

namespace nfs::anim {
void* Create_4498b0(int kind) { return AnimationEntities::Create(kind); }
}

NFS_BIND_CODE(0x004498b0, nfs::anim::Create_4498b0);
NFS_DIAGNOSTIC_CODE(0x004498b0, nfs::anim::Create_4498b0);
