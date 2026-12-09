#include "game/attrib/vaults/gameplay_manager.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::race {
void NFS_THISCALL EraseValue_5ed9c0(void* self, unsigned value) {
    static_cast<attrib::GameplayManager*>(self)->RemovePendingCharacter(
        reinterpret_cast<void*>(value));
}
void* NFS_THISCALL Find_5ed960(void* self, unsigned key) {
    return static_cast<attrib::GameplayManager*>(self)->FindStateBlock(key);
}

void* NFS_THISCALL AllocStateBlock_5f5f10(void* self, unsigned key,
                                       unsigned size, bool zeroed) {
    return static_cast<attrib::GameplayManager*>(self)->AllocateStateBlock(key, size, zeroed);
}

void NFS_THISCALL Forget_5f30f0(void* self, unsigned key) {
    static_cast<attrib::GameplayManager*>(self)->ForgetStateBlock(key);
}

void NFS_THISCALL Clear_5f6010(void* self) {
    static_cast<attrib::GameplayManager*>(self)->ClearUnzeroedStateBlocks();
}

void NFS_THISCALL Reset_5eb960(void* self) {
    static_cast<attrib::GameplayManager*>(self)->ReleaseStateArena();
}
}  // namespace nfs::race

NFS_BIND_CODE(0x005f5f10, nfs::race::AllocStateBlock_5f5f10);
NFS_DIAGNOSTIC_CODE(0x005f5f10, nfs::race::AllocStateBlock_5f5f10);
NFS_BIND_CODE(0x005f30f0, nfs::race::Forget_5f30f0);
NFS_DIAGNOSTIC_CODE(0x005f30f0, nfs::race::Forget_5f30f0);
NFS_BIND_CODE(0x005f6010, nfs::race::Clear_5f6010);
NFS_DIAGNOSTIC_CODE(0x005f6010, nfs::race::Clear_5f6010);
NFS_BIND_CODE(0x005eb960, nfs::race::Reset_5eb960);
NFS_DIAGNOSTIC_CODE(0x005eb960, nfs::race::Reset_5eb960);
NFS_BIND_CODE(0x005ed960, nfs::race::Find_5ed960);
NFS_DIAGNOSTIC_CODE(0x005ed960, nfs::race::Find_5ed960);
NFS_BIND_CODE(0x005ed9c0, nfs::race::EraseValue_5ed9c0);
NFS_DIAGNOSTIC_CODE(0x005ed9c0, nfs::race::EraseValue_5ed9c0);
