#include "game/race/session/session_race_settings.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::race {
void NFS_THISCALL ResetSessionSettings_733b00(void* self) {
    static_cast<SessionRaceSettings*>(self)->ResetDefaults();
}
void* NFS_THISCALL ConstructSessionSettings_7402a0(void* self) {
    return static_cast<SessionRaceSettings*>(self)->Initialize();
}
}
NFS_BIND_CODE(0x00733b00, nfs::race::ResetSessionSettings_733b00);
NFS_DIAGNOSTIC_CODE(0x00733b00, nfs::race::ResetSessionSettings_733b00);
NFS_BIND_CODE(0x007402a0, nfs::race::ConstructSessionSettings_7402a0);
NFS_DIAGNOSTIC_CODE(0x007402a0, nfs::race::ConstructSessionSettings_7402a0);

NFS_BIND_CODE(0x0057ecd0, nfs::race::SessionRaceSettings::RestoreFromStartupSettings);
NFS_DIAGNOSTIC_CODE(0x0057ecd0, nfs::race::SessionRaceSettings::RestoreFromStartupSettings);
