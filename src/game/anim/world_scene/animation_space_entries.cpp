#include "game/anim/world_scene/animation_space.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
void NFS_THISCALL SetTransform_449970(void* self, const void* transform) {
    static_cast<AnimationSpace*>(self)->SetTransform(*static_cast<const math::Matrix4*>(transform));
}
void NFS_THISCALL SetPosition_4499a0(void* self, const void* position) {
    static_cast<AnimationSpace*>(self)->SetPosition(static_cast<const float*>(position));
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x00449970, nfs::anim::SetTransform_449970);
NFS_DIAGNOSTIC_CODE(0x00449970, nfs::anim::SetTransform_449970);
NFS_BIND_CODE(0x004499a0, nfs::anim::SetPosition_4499a0);
NFS_DIAGNOSTIC_CODE(0x004499a0, nfs::anim::SetPosition_4499a0);
