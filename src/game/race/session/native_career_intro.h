#pragma once

#include "game/race/session/native_race_launch.h"

namespace nfs::race::native {
struct NativeRaceCompletion;
// RaceParameters' authored startup values. StartPercent changes the displayed
// race progress; the start-grid placement remains the event's real grid.
struct NativeCareerIntroSettings {
    float initialPlayerSpeed=0;
    float startTime=0;
    float startPercent=0;
    bool rollingStart=false;
    bool noPostRaceScreen=false;
    std::uint32_t postRaceActivity=0;
    std::string introNis;
};

// CareerSettings::ResumeCareer57F570 selects DDay while its blacklist byte is16.
bool NativeCareerIntroPending(std::span<const std::uint8_t> profile);
bool ReadNativeFirstSafehouseMovie(std::string& name,std::string& error);

// ResumeCareer 57F570 checks the final DDay score before selecting another race.
bool NativeCareerIntroRaceClaimed(std::span<const std::uint8_t> profile,bool& claimed,std::string& error);

// StartCareer5A3950, after the new profile's real ResetMessages image exists.
// Re-entry preserves an already started career and its generated case file.
bool PrepareNativeCareerIntroProfile(const std::filesystem::path& resourceRoot,
    std::span<const std::uint8_t> profile,
    const frontend::native::NativePlayerCarCatalog& cars,std::string_view alias,
    std::vector<std::uint8_t>& output,std::string& error);

// NextDDayRace600C30: choose the first authored queue entry without score bit2.
// This bypasses Quick Race's deliberately excluded bin16, but still reads the
// event, car override, opponents and geometry from the real gameplay vaults.
// Safehouse531EA0 checks the final DDay score independently of the career
// bin; resumeFreeRoam selects that proved entry without changing the profile.
bool PrepareNativeCareerIntroLaunch(const std::filesystem::path& resourceRoot,
    std::span<const std::uint8_t> profile,
    const frontend::native::NativePlayerCarCatalog& cars,
    NativeRaceLaunch& output,std::string& error,bool resumeFreeRoam=false);

bool ReadNativeCareerIntroSettings(const std::filesystem::path& resourceRoot,
    const NativeQuickRaceEvent&,NativeCareerIntroSettings& output,std::string& error);

// Resolve an authored PostRaceActivity without treating it as a selectable QR
// event. The owner must distinguish NIS-only activities before starting a race.
bool FindNativeCareerIntroActivity(const std::filesystem::path& resourceRoot,
    std::uint32_t collectionKey,NativeQuickRaceEvent& output,std::string& error);

enum class NativeCareerIntroAction { RetryRace, Race, Nis, ScriptedExit };
struct NativeCareerIntroTransition {
    NativeCareerIntroAction action=NativeCareerIntroAction::RetryRace;
    NativeQuickRaceEvent activity;
    std::string nis;
    bool profileChanged=false;
};
// Winning intermediate races claim the actual score and winner rewards.
// Losses request a retry. The final DDay activity remains ScriptedExit until
// its real engine-failure/bail stategraph has supplied the outcome.
bool ApplyNativeCareerIntroResult(const std::filesystem::path& resourceRoot,
    std::span<const std::uint8_t> profile,const NativeRaceCompletion&,
    std::vector<std::uint8_t>& output,NativeCareerIntroTransition&,std::string& error);

// Call only for the real NIS-complete notification; no timer substitutes for it.
bool AdvanceNativeCareerIntroNis(const std::filesystem::path& resourceRoot,
    std::uint32_t completedActivity,NativeCareerIntroTransition&,std::string& error);
}
