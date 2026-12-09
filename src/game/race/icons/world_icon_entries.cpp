#include "core/hook.h"
#include "core/original.h"
#include "game/race/icons/world_icon.h"

namespace nfs::race {

void* NFS_THISCALL Construct_5e5970(void* self, unsigned short kind,
                                    const unsigned* position, float angle) {
    return WorldIcon::Construct(self, kind, position, angle);
}

void NFS_THISCALL FindSection_5de590(void* self) {
    static_cast<WorldIcon*>(self)->FindSection();
}

void NFS_THISCALL Unspawn_5e5a00(void* self) {
    static_cast<WorldIcon*>(self)->Unspawn();
}

void NFS_THISCALL Reset_5ea0a0(void* self) {
    static_cast<WorldIcon*>(self)->Reset();
}

void* NFS_THISCALL Delete_5ebed0(void* self, unsigned flags) {
    return static_cast<WorldIcon*>(self)->Destroy(flags);
}

void NFS_THISCALL Activate_5ec270(void* self) {
    static_cast<WorldIcon*>(self)->Activate();
}
void NFS_THISCALL Activate_5e5bb0(void* self) {
    static_cast<WorldIcon*>(self)->ShowIfActive();
}
}  // namespace nfs::race

namespace nfs::sweep27 {
void NFS_THISCALL PushTransform_5e5a90(void* self) {
    static_cast<race::WorldIcon*>(self)->UpdateTransform();
}
void NFS_THISCALL DropToGround_5ea0f0(void* self) {
    race::WorldIcon::DropToGround(static_cast<race::WorldIcon*>(self));
}
void NFS_THISCALL ReleaseView_5ea190(void* self) {
    static_cast<race::WorldIcon*>(self)->ReleaseView();
}
}  // namespace nfs::sweep27

NFS_BIND_CODE(0x005e5970, nfs::race::Construct_5e5970);
NFS_DIAGNOSTIC_CODE(0x005e5970, nfs::race::Construct_5e5970);
NFS_BIND_CODE(0x005de590, nfs::race::FindSection_5de590);
NFS_DIAGNOSTIC_CODE(0x005de590, nfs::race::FindSection_5de590);
NFS_BIND_CODE(0x005e5a00, nfs::race::Unspawn_5e5a00);
NFS_DIAGNOSTIC_CODE(0x005e5a00, nfs::race::Unspawn_5e5a00);
NFS_BIND_CODE(0x005ea0a0, nfs::race::Reset_5ea0a0);
NFS_DIAGNOSTIC_CODE(0x005ea0a0, nfs::race::Reset_5ea0a0);
NFS_BIND_CODE(0x005ebed0, nfs::race::Delete_5ebed0);
NFS_DIAGNOSTIC_CODE(0x005ebed0, nfs::race::Delete_5ebed0);

NFS_BIND_CODE(0x005e5a90, nfs::sweep27::PushTransform_5e5a90);
NFS_DIAGNOSTIC_CODE(0x005e5a90, nfs::sweep27::PushTransform_5e5a90);
NFS_BIND_CODE(0x005ea0f0, nfs::sweep27::DropToGround_5ea0f0);
NFS_DIAGNOSTIC_CODE(0x005ea0f0, nfs::sweep27::DropToGround_5ea0f0);
NFS_BIND_CODE(0x005ea190, nfs::sweep27::ReleaseView_5ea190);
NFS_DIAGNOSTIC_CODE(0x005ea190, nfs::sweep27::ReleaseView_5ea190);
NFS_BIND_CODE(0x005ec270, nfs::race::Activate_5ec270);
NFS_DIAGNOSTIC_CODE(0x005ec270, nfs::race::Activate_5ec270);
NFS_BIND_CODE(0x005e5bb0, nfs::race::Activate_5e5bb0);
NFS_DIAGNOSTIC_CODE(0x005e5bb0, nfs::race::Activate_5e5bb0);
