#include "game/race/parameters/race_parameters.h"
#include "core/hook.h"

namespace nfs::attrib {
void NFS_THISCALL PackRecord_600cd0(const void* self, void* out) {
    // The native null destination guard precedes any reader access.
    if (out != nullptr) {
        static_cast<const race::RaceParameters*>(self)->PackRecord(
            static_cast<race::PackedRaceRecord*>(out));
    }
}
}
namespace nfs::frontend {
int NFS_THISCALL RaceTypeId_5faa20(void* self) {
    return static_cast<const race::RaceParameters*>(self)->RaceType();
}
}
NFS_BIND_CODE(0x00600cd0, nfs::attrib::PackRecord_600cd0);
NFS_DIAGNOSTIC_CODE(0x00600cd0, nfs::attrib::PackRecord_600cd0);
NFS_BIND_CODE(0x005faa20, nfs::frontend::RaceTypeId_5faa20);
NFS_DIAGNOSTIC_CODE(0x005faa20, nfs::frontend::RaceTypeId_5faa20);
