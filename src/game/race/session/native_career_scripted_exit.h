#pragma once
#include "game/race/session/native_race_launch.h"
#include "game/race/routes/native_race_route.h"
#include <memory>
#include <string_view>

namespace nfs::car {class NativeDrivingVehicle;}
namespace nfs::race::native {
struct NativeCareerScriptedTrigger {
    unsigned key=0;
    std::array<float,3> position{};
    float rotation=0,width=0;
    NativeRacePose pose;
};
struct NativeCareerScriptedExitEvents {
    bool phoneCall=false,bailPursuit=false,suppressNewPursuits=false;
    bool fade=false,enterPostRace=false,playOutroMovie=false,carLot=false;
    unsigned phoneCallId=0;
    std::string movie;
};
// The final authored DDay handler, not a race-finish replacement. Trigger
// notifications must come from the real trigger owner; engine failure comes
// from the player's physical engine and movie completion from the player.
class NativeCareerScriptedExit final {
public:
    NativeCareerScriptedExit();
    ~NativeCareerScriptedExit();
    bool Load(const std::filesystem::path&,const NativeQuickRaceEvent&,std::string& error,
              const NativeRaceRoute* route=nullptr);
    std::span<const NativeCareerScriptedTrigger> Triggers() const;
    void TriggerEnter(unsigned collectionKey,bool player);
    bool Step(float worldSeconds,car::NativeDrivingVehicle&,std::string& error);
    bool MarkPostRaceProfile(std::span<const std::uint8_t> profile,
                            std::vector<std::uint8_t>& output,std::string& error) const;
    void FlowReadyForOutro();
    void MovieFinished(std::string_view movie);
    NativeCareerScriptedExitEvents TakeEvents();
    bool PostRace() const;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
// The authored drive-to-safe-house activity. Its target contact stops driving
// and hands the actual RespawnMarker to the frontend intro owner (605560).
class NativeCareerSafehouseDrive final {
public:
    bool Load(const std::filesystem::path&,std::string& error);
    void Step(float seconds,const car::NativeDrivingVehicle&);
    bool TakeArrival(std::uint32_t& respawnKey);
    bool AtTarget() const {return arrived_;}
    unsigned ActivityKey() const {return activity_;}
    const NativeRacePose& Target() const {return target_;}
    const NativeRacePose& MapItem() const {return mapItem_;}
private:
    NativeRacePose target_,mapItem_;
    unsigned activity_=0,respawn_=0;
    bool arrived_=false,pending_=false;
};
}
