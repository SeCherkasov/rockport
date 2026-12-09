#pragma once
#include "game/race/session/native_race_completion.h"

namespace nfs::race::native {
struct NativeRivalChallenge {
    unsigned rival=0,wins=0,milestones=0,bounty=0;
    unsigned requiredWins=0,requiredMilestones=0,requiredBounty=0;
    bool available=false,completed=false,requirementsMet=false;
    std::vector<NativeQuickRaceEvent> races;
};
// The original check_rival condition and the bin's EventHash601020 list.
bool ReadNativeRivalChallenge(const std::filesystem::path& root,
    std::span<const std::uint8_t> profile,const NativeQuickRaceCatalog&,
    unsigned rival,NativeRivalChallenge&,std::string& error);
// ClearBinScoreFlag2 603220 starts the complete rival challenge again.
// The earned availability bit is published from the same check_rival guard.
bool PrepareNativeRivalChallenge(const std::filesystem::path& root,
    std::span<const std::uint8_t> profile,const NativeQuickRaceCatalog&,
    unsigned rival,std::vector<std::uint8_t>& output,NativeQuickRaceEvent& first,
    std::string& error);
}

namespace nfs::race::native {
struct NativeRivalReward {unsigned kind=0,amount=0;bool selected=false;};
struct NativeRivalOutcome {
    std::optional<NativeQuickRaceEvent> nextRace;
    bool defeated=false,completed=false;
    bool finalPursuit=false;
    std::vector<NativeRivalReward> rewards;
};
bool PrepareNativeRivalRaceLaunch(const std::filesystem::path& root,
    std::span<const std::uint8_t> profile,const frontend::native::NativePlayerCarCatalog&,
    const NativeQuickRaceCatalog&,unsigned eventHash,NativeRaceLaunch&,std::string& error);
bool ApplyNativeRivalRaceResult(const std::filesystem::path& root,
    std::span<const std::uint8_t> profile,const NativeQuickRaceCatalog&,const NativeRaceCompletion&,
    std::vector<std::uint8_t>& output,NativeRivalOutcome&,std::string& error);
// Secondary rewards are transient (CopyOut577600 serializes only the63
// primary markers). The final result is committed after the two real picks.
bool ApplyNativeRivalReward(const std::filesystem::path& root,
    std::span<const std::uint8_t> profile,const NativeRivalReward&,
    std::vector<std::uint8_t>& output,std::string& error);
bool ApplyNativeCareerPresetAward(std::span<const std::uint8_t>,
    const frontend::native::NativePlayerCarRide&,unsigned& created,
    std::vector<std::uint8_t>& output,std::string& error);
}
namespace nfs::race::native {
// stategraph_race_bin check_rival -> rival_unlocked_stateenter calls
// Game.UnlockRace612140 for each BossRaces entry. This does not clear wins.
bool UnlockNativeCareerRival(const std::filesystem::path& root,
    std::span<const std::uint8_t> profile,const NativeQuickRaceCatalog&,
    std::vector<std::uint8_t>& output,std::string& error);
}
