#include "game/race/database/race_catalog.h"
#include "game/race/database/race_database.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::dead {
unsigned NFS_THISCALL CollectRaces_603340(void* self, unsigned char* output) {
    return race::RaceCatalog::Collect(*static_cast<race::RaceDatabase*>(self),
        reinterpret_cast<race::RaceParameters*>(output));
}
}

namespace nfs::attrib {
bool NFS_STDCALL BelongsUnderRace_5e36d0(CollectionHandle* candidate) {
    return race::RaceCatalog::IsRace(*candidate);
}
}

NFS_BIND_CODE(0x00603340, nfs::dead::CollectRaces_603340);
NFS_DIAGNOSTIC_CODE(0x00603340, nfs::dead::CollectRaces_603340);
NFS_BIND_CODE(0x005e36d0, nfs::attrib::BelongsUnderRace_5e36d0);
NFS_DIAGNOSTIC_CODE(0x005e36d0, nfs::attrib::BelongsUnderRace_5e36d0);
