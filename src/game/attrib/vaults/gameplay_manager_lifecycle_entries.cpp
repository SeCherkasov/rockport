#include "game/attrib/vaults/gameplay_manager.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {
void* NFS_THISCALL ConstructSession_5f7d80(void* self, void* source) {
    return GameplayManager::Construct(self, static_cast<const char*>(source));
}
void NFS_THISCALL DestroySession_5f7030(void* self) {
    static_cast<GameplayManager*>(self)->Destroy();
}
void NFS_THISCALL Reset_5f7730(void* self) {
    static_cast<GameplayManager*>(self)->Reset();
}
}
namespace nfs::dead {
void CreateManager_5fa430(void* source) {
    attrib::GameplayManager::Create(static_cast<const char*>(source));
}
}

NFS_BIND_CODE(0x005f7d80, nfs::attrib::ConstructSession_5f7d80);
NFS_DIAGNOSTIC_CODE(0x005f7d80, nfs::attrib::ConstructSession_5f7d80);
NFS_BIND_CODE(0x005f7030, nfs::attrib::DestroySession_5f7030);
NFS_DIAGNOSTIC_CODE(0x005f7030, nfs::attrib::DestroySession_5f7030);
NFS_BIND_CODE(0x005f7730, nfs::attrib::Reset_5f7730);
NFS_DIAGNOSTIC_CODE(0x005f7730, nfs::attrib::Reset_5f7730);
NFS_BIND_CODE(0x005fa430, nfs::dead::CreateManager_5fa430);
NFS_DIAGNOSTIC_CODE(0x005fa430, nfs::dead::CreateManager_5fa430);

NFS_BIND_CODE(0x005f8060,
    nfs::memory::DeleteOwnedStorage<0x005f8060, &nfs::attrib::DestroySession_5f7030>);
NFS_DIAGNOSTIC_CODE(0x005f8060,
    nfs::memory::DeleteOwnedStorage<0x005f8060, &nfs::attrib::DestroySession_5f7030>);
