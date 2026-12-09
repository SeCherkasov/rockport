#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/postraceresultsscreen.h"

namespace nfs::frontend {
void NFS_THISCALL PostRaceResultsScreen_Setup(void* self) {
    static_cast<PostRaceResultsScreen*>(self)->Refresh();
}
}
NFS_BIND_CODE(0x005a19c0, nfs::frontend::PostRaceResultsScreen_Setup);
NFS_DIAGNOSTIC_CODE(0x005a19c0, nfs::frontend::PostRaceResultsScreen_Setup);
