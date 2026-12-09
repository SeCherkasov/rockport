#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/postraceresultsscreen.h"

namespace nfs::frontend {
void NFS_THISCALL PostRaceResultsScreen_SetupResults(void* self) {
    static_cast<PostRaceResultsScreen*>(self)->BuildSummary();
}
}
NFS_BIND_CODE(0x005964a0, nfs::frontend::PostRaceResultsScreen_SetupResults);
NFS_DIAGNOSTIC_CODE(0x005964a0, nfs::frontend::PostRaceResultsScreen_SetupResults);
