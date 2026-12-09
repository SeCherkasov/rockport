#include "game/attrib/vaults/gameplay_manager.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::race {
void NFS_THISCALL GetPursuitInterfaces_5eb9e0(void*, void** pursuit, void** statistics) {
    attrib::GameplayManager::ReadPursuitInterfaces(pursuit, statistics);
}
void NFS_THISCALL UpdateTriggers_5eba50(void* self) {
    static_cast<attrib::GameplayManager*>(self)->UpdateTriggers();
}
void NFS_THISCALL TrackValue_5eda20(void* self, const char* name, float value) {
    static_cast<attrib::GameplayManager*>(self)->TrackValueEncoded(
        name, __builtin_bit_cast(unsigned, value));
}
}  // namespace nfs::race

NFS_BIND_CODE(0x005eb9e0, nfs::race::GetPursuitInterfaces_5eb9e0);
NFS_DIAGNOSTIC_CODE(0x005eb9e0, nfs::race::GetPursuitInterfaces_5eb9e0);
NFS_BIND_CODE(0x005eba50, nfs::race::UpdateTriggers_5eba50);
NFS_DIAGNOSTIC_CODE(0x005eba50, nfs::race::UpdateTriggers_5eba50);
NFS_BIND_CODE(0x005eda20, nfs::race::TrackValue_5eda20);
NFS_DIAGNOSTIC_CODE(0x005eda20, nfs::race::TrackValue_5eda20);
