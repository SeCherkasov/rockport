#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/pc_controller_screen.h"
namespace nfs::frontend {
unsigned NFS_THISCALL RebuildControlRowsNative_52ac70(void* self) {
    return static_cast<PCControllerScreen*>(self)->SnapshotAndBuildRows();
}
void NFS_THISCALL RebuildControlRows_52ac70(void* self) {
    static_cast<PCControllerScreen*>(self)->SnapshotAndBuildRows();
}
}
NFS_BIND_CODE(0x0052ac70, nfs::frontend::RebuildControlRowsNative_52ac70);
NFS_DIAGNOSTIC_CODE(0x0052ac70, nfs::frontend::RebuildControlRowsNative_52ac70);
