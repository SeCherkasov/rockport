#include "game/anim/resources/dynamic_loader.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
void NFS_THISCALL ResolveImports_4a2200(void* self) {
    static_cast<nfs::anim::DynamicAnimationLoader*>(self)->ResolveImports();
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004a2200, nfs::audio::ResolveImports_4a2200);
NFS_DIAGNOSTIC_CODE(0x004a2200, nfs::audio::ResolveImports_4a2200);
