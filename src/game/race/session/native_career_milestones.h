#pragma once
#include "game/race/session/native_race_completion.h"
#include "game/race/routes/native_race_route.h"
namespace nfs::race::native {
struct NativeCareerSpeedCamera {
    unsigned key=0;
    int bounty=0;
    float thresholdKmh=0,radius=0;
    NativeRacePose placement;
    bool completesOnHit=false,touching=false;
};
bool LoadNativeCareerSpeedCameras(const std::filesystem::path&,std::span<const std::uint8_t> profile,
    std::vector<NativeCareerSpeedCamera>&,std::string& error);
bool ApplyNativeSpeedCameraResult(const std::filesystem::path&,std::span<const std::uint8_t> profile,
    unsigned recordKey,const NativeCareerSpeedCamera&,float speedKmh,std::vector<std::uint8_t>& output,std::string& error);
struct NativeCareerMilestone {
    unsigned key=0,nameHash=0,bin=0,phase=0,flags=0,bounty=0,localization=0,placement=0;
    float threshold=0,reached=0,value=0;
    // Speed traps share the selector and placement path. Their saved flags
    // retain the trap bit layout; phase exposes the UI's 1/2/4 state.
    bool speedTrap=false;
};
bool ReadNativeCareerMilestones(const std::filesystem::path& root,
    std::span<const std::uint8_t> profile,unsigned bin,std::vector<NativeCareerMilestone>&,std::string& error);
// TrackValue5ED9A0 -> Track5DE4B0 -> NotifyPursuitEnded602770 /
// Reach6015B0. The bin count is derived from actual reached records.
bool ApplyNativeCareerMilestoneOutcome(const std::filesystem::path& root,
    std::span<const std::uint8_t> profile,unsigned recordKey,const ai::NativePursuitSnapshot&,
    std::vector<std::uint8_t>& output,std::string& error);
}
namespace nfs::race::native {
bool PrepareNativeCareerMilestoneLaunch(const std::filesystem::path& root,
    std::span<const std::uint8_t> profile,const frontend::native::NativePlayerCarCatalog&,
    const NativeQuickRaceCatalog&,unsigned milestoneKey,NativeRaceLaunch&,std::string& error);
}
