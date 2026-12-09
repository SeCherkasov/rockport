#include "game/frontend/manager/manager.h"
#include "core/hook.h"
#include "core/original.h"
namespace nfs::sweep18 {
void NFS_THISCALL MarkMissing_54ece0(void* self, int index) { frontend::FEManager::MarkMissingController(static_cast<frontend::FEManager*>(self), index); }
}
namespace nfs::frontend {
void SetEaTraxSecondButton_517070() { FEManager::RefreshMusicButton(); }
void* NFS_THISCALL Push18_516e30(void* self, void* value) {
    return reinterpret_cast<void*>(static_cast<FEManager*>(self)->SetGarageType(reinterpret_cast<unsigned>(value)));
}
const char* NFS_THISCALL PlatformFile_516e40(void* self) { return static_cast<FEManager*>(self)->PlatformFile(); }
const char* NFS_THISCALL PlatformTag_516e90(void*, unsigned type) { return FEManager::PlatformTag(type); }
bool NFS_THISCALL AnyByteSet_516f10(void* self) { return static_cast<FEManager*>(self)->HasUnpluggedController(); }
void NFS_THISCALL ClearSlot_50ea10(void* self, unsigned index) { FEManager::ClearUnpluggedController(static_cast<FEManager*>(self), index); }
}
NFS_BIND_CODE(0x00516e10, nfs::frontend::FEManager::Current);
NFS_DIAGNOSTIC_CODE(0x00516e10, nfs::frontend::FEManager::Current);
NFS_BIND_CODE(0x00516e20, nfs::frontend::FEManager::ReadGarageType);
NFS_DIAGNOSTIC_CODE(0x00516e20, nfs::frontend::FEManager::ReadGarageType);
NFS_BIND_CODE(0x00516e30, nfs::frontend::Push18_516e30);
NFS_DIAGNOSTIC_CODE(0x00516e30, nfs::frontend::Push18_516e30);
NFS_BIND_CODE(0x00516e40, nfs::frontend::PlatformFile_516e40);
NFS_DIAGNOSTIC_CODE(0x00516e40, nfs::frontend::PlatformFile_516e40);
NFS_BIND_CODE(0x00516e90, nfs::frontend::PlatformTag_516e90);
NFS_DIAGNOSTIC_CODE(0x00516e90, nfs::frontend::PlatformTag_516e90);
NFS_BIND_CODE(0x00516f10, nfs::frontend::AnyByteSet_516f10);
NFS_DIAGNOSTIC_CODE(0x00516f10, nfs::frontend::AnyByteSet_516f10);
NFS_BIND_CODE(0x0050ea10, nfs::frontend::ClearSlot_50ea10);
NFS_DIAGNOSTIC_CODE(0x0050ea10, nfs::frontend::ClearSlot_50ea10);
NFS_BIND_CODE(0x0054ece0, nfs::sweep18::MarkMissing_54ece0);
NFS_DIAGNOSTIC_CODE(0x0054ece0, nfs::sweep18::MarkMissing_54ece0);
NFS_BIND_CODE(0x00517070, nfs::frontend::SetEaTraxSecondButton_517070);
NFS_DIAGNOSTIC_CODE(0x00517070, nfs::frontend::SetEaTraxSecondButton_517070);
