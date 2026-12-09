#pragma once
#if defined(__x86_64__)
#include "game/lua/bindings/native_career_race.h"
#else

namespace nfs::race { struct RaceParameters; }

namespace nfs::lua {
// Career progress and policy exposed to the Bin and Game script libraries.
class ScriptCareerRace {
public:
    static void NotifyChallengeCompleted();
    static void MarkRapSheet();
    static unsigned SetChanceOfRain(float value);
    static void* EngagedRaceRecord(void* activity);
    static race::RaceParameters* FindActivityParameters(void* activity);
    static unsigned SetRoamingActivity(void* activity);
    static unsigned CountChallengesPassed(unsigned binNumber);
    static unsigned CountRacesWon(unsigned binNumber);
    static bool IsOnlineGame();
    static bool IsLANGame();
    static bool IsCareerMode();
    static unsigned IsSplitScreen();
    static bool IsUnlocked(void* activity);
    static bool IsCompleted(void* activity);
    static bool ApplyTimeOfDay(void* activity);
    static bool PrepareSpecialRace(void* activity);
    static unsigned char SkipCareerIntro();
};
} // namespace nfs::lua

#endif
