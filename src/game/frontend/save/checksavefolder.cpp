#include "game/save/directory.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
// 0x006CBF00. The receiver and first stack argument are unused.
void NFS_THISCALL CheckSaveFolder_6cbf00(void*, unsigned, unsigned char* result) {
    save::SaveDirectory::PrepareAndFindProfiles(result[4]);
}
}
NFS_BIND_CODE(0x006cbf00, nfs::frontend::CheckSaveFolder_6cbf00);
NFS_DIAGNOSTIC_CODE(0x006cbf00, nfs::frontend::CheckSaveFolder_6cbf00);
