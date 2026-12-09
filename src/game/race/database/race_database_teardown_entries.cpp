#include "game/race/database/race_database.h"
#include "core/original.h"
#include "core/hook.h"

namespace nfs::race {
void NFS_THISCALL RaceDatabase::UnloadEntry(void* self) {
    static_cast<RaceDatabase*>(self)->Unload();
}
} // namespace nfs::race
namespace nfs::dead {
void NFS_THISCALL Clear_5e3650(void* self) {
    static_cast<race::RaceDatabase*>(self)->ReleaseRaces();
}
void NFS_THISCALL Release_5e9860(void* self) {
    static_cast<race::RaceDatabase*>(self)->ReleaseBins();
}
} // namespace nfs::dead

NFS_BIND_CODE(0x005eb5d0, nfs::race::RaceDatabase::UnloadEntry);
NFS_DIAGNOSTIC_CODE(0x005eb5d0, nfs::race::RaceDatabase::UnloadEntry);
NFS_BIND_CODE(0x005e3650, nfs::dead::Clear_5e3650);
NFS_DIAGNOSTIC_CODE(0x005e3650, nfs::dead::Clear_5e3650);
NFS_BIND_CODE(0x005e9860, nfs::dead::Release_5e9860);
NFS_DIAGNOSTIC_CODE(0x005e9860, nfs::dead::Release_5e9860);
