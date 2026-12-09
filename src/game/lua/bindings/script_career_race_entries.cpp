#include "game/lua/bindings/script_career_race.h"
#include "core/hook.h"

NFS_BIND_CODE(0x00605170, nfs::lua::ScriptCareerRace::IsUnlocked);
NFS_DIAGNOSTIC_CODE(0x00605170, nfs::lua::ScriptCareerRace::IsUnlocked);
NFS_BIND_CODE(0x006051b0, nfs::lua::ScriptCareerRace::IsCompleted);
NFS_DIAGNOSTIC_CODE(0x006051b0, nfs::lua::ScriptCareerRace::IsCompleted);
NFS_BIND_CODE(0x00605780, nfs::lua::ScriptCareerRace::ApplyTimeOfDay);
NFS_DIAGNOSTIC_CODE(0x00605780, nfs::lua::ScriptCareerRace::ApplyTimeOfDay);
NFS_BIND_CODE(0x00605830, nfs::lua::ScriptCareerRace::PrepareSpecialRace);
NFS_DIAGNOSTIC_CODE(0x00605830, nfs::lua::ScriptCareerRace::PrepareSpecialRace);
NFS_BIND_CODE(0x00612490, nfs::lua::ScriptCareerRace::SkipCareerIntro);
NFS_DIAGNOSTIC_CODE(0x00612490, nfs::lua::ScriptCareerRace::SkipCareerIntro);

NFS_BIND_CODE(0x00604a10, nfs::lua::ScriptCareerRace::CountChallengesPassed);
NFS_DIAGNOSTIC_CODE(0x00604a10, nfs::lua::ScriptCareerRace::CountChallengesPassed);
NFS_BIND_CODE(0x00604a30, nfs::lua::ScriptCareerRace::CountRacesWon);
NFS_DIAGNOSTIC_CODE(0x00604a30, nfs::lua::ScriptCareerRace::CountRacesWon);

NFS_BIND_CODE(0x00605460, nfs::lua::ScriptCareerRace::IsOnlineGame);
NFS_DIAGNOSTIC_CODE(0x00605460, nfs::lua::ScriptCareerRace::IsOnlineGame);
NFS_BIND_CODE(0x00605480, nfs::lua::ScriptCareerRace::IsLANGame);
NFS_DIAGNOSTIC_CODE(0x00605480, nfs::lua::ScriptCareerRace::IsLANGame);
NFS_BIND_CODE(0x00605610, nfs::lua::ScriptCareerRace::IsCareerMode);
NFS_DIAGNOSTIC_CODE(0x00605610, nfs::lua::ScriptCareerRace::IsCareerMode);
NFS_BIND_CODE(0x00605630, nfs::lua::ScriptCareerRace::IsSplitScreen);
NFS_DIAGNOSTIC_CODE(0x00605630, nfs::lua::ScriptCareerRace::IsSplitScreen);
NFS_BIND_CODE(0x004d1e50, nfs::lua::ScriptCareerRace::IsSplitScreen);
NFS_DIAGNOSTIC_CODE(0x004d1e50, nfs::lua::ScriptCareerRace::IsSplitScreen);

NFS_BIND_CODE(0x00604b50, nfs::lua::ScriptCareerRace::EngagedRaceRecord);
NFS_DIAGNOSTIC_CODE(0x00604b50, nfs::lua::ScriptCareerRace::EngagedRaceRecord);
NFS_BIND_CODE(0x00605890, nfs::lua::ScriptCareerRace::FindActivityParameters);
NFS_DIAGNOSTIC_CODE(0x00605890, nfs::lua::ScriptCareerRace::FindActivityParameters);
NFS_BIND_CODE(0x00605930, nfs::lua::ScriptCareerRace::SetRoamingActivity);
NFS_DIAGNOSTIC_CODE(0x00605930, nfs::lua::ScriptCareerRace::SetRoamingActivity);

NFS_BIND_CODE(0x00605140, nfs::lua::ScriptCareerRace::NotifyChallengeCompleted);
NFS_DIAGNOSTIC_CODE(0x00605140, nfs::lua::ScriptCareerRace::NotifyChallengeCompleted);

NFS_BIND_CODE(0x00605670, nfs::lua::ScriptCareerRace::MarkRapSheet);
NFS_DIAGNOSTIC_CODE(0x00605670, nfs::lua::ScriptCareerRace::MarkRapSheet);

NFS_BIND_CODE(0x006054a0, nfs::lua::ScriptCareerRace::SetChanceOfRain);
NFS_DIAGNOSTIC_CODE(0x006054a0, nfs::lua::ScriptCareerRace::SetChanceOfRain);
