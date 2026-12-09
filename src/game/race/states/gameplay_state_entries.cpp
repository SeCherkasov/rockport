#include "game/race/states/gameplay_state.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::race {
void* NFS_THISCALL Construct_5e9ca0(void* self, const unsigned* description) {
    return static_cast<GameplayState*>(self)->Initialize(description);
}
void NFS_THISCALL DestroyState_5e3cf0(void* self) {
    static_cast<GameplayState*>(self)->Destroy();
}
void* NFS_THISCALL DeleteState_5e9cc0(void* self, unsigned flags) {
    return GameplayState::Delete(static_cast<GameplayState*>(self), flags);
}
}

NFS_BIND_CODE(0x005e9ca0, nfs::race::Construct_5e9ca0);
NFS_DIAGNOSTIC_CODE(0x005e9ca0, nfs::race::Construct_5e9ca0);
NFS_BIND_CODE(0x005e3cf0, nfs::race::DestroyState_5e3cf0);
NFS_DIAGNOSTIC_CODE(0x005e3cf0, nfs::race::DestroyState_5e3cf0);
NFS_BIND_CODE(0x005e9cc0, nfs::race::DeleteState_5e9cc0);
NFS_DIAGNOSTIC_CODE(0x005e9cc0, nfs::race::DeleteState_5e9cc0);

namespace nfs::race {
GameplayObjectKind NFS_THISCALL GameplayState::KindEntry(GameplayObject*) {
    return kKind;
}
}  // namespace nfs::race

NFS_BIND_CODE(0x005e3d00, nfs::race::GameplayState::KindEntry);
NFS_DIAGNOSTIC_CODE(0x005e3d00, nfs::race::GameplayState::KindEntry);
