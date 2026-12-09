#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/postraceresultsscreen.h"

namespace nfs::frontend {
void NFS_THISCALL SetupColumn_5972e0(void* self, int column, unsigned char* racer) {
    static_cast<PostRaceResultsScreen*>(self)->BuildDetailedColumn(
        reinterpret_cast<volatile unsigned&>(column),
        reinterpret_cast<volatile unsigned&>(racer));
}
}
NFS_BIND_CODE(0x005972e0, nfs::frontend::SetupColumn_5972e0);
NFS_DIAGNOSTIC_CODE(0x005972e0, nfs::frontend::SetupColumn_5972e0);
