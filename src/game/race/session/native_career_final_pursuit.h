#pragma once
#include "game/race/routes/native_race_route.h"
#include "game/ai/pursuit/native_police_population.h"
#include "game/race/session/native_race_completion.h"

namespace nfs::race::native {
bool NativeFinalPursuitPending(std::span<const std::uint8_t>,bool&,std::string&);
bool PrepareNativeFinalPursuitLaunch(const std::filesystem::path&,std::span<const std::uint8_t>,
    NativeRaceLaunch&,std::vector<std::uint8_t>&,std::string&);
bool ApplyNativeFinalPursuitEnd(const std::filesystem::path&,std::span<const std::uint8_t>,
    const NativeQuickRaceCatalog&,std::vector<std::uint8_t>&,std::string&);
struct NativeFinalPursuitEvents {
    std::vector<unsigned> calls;
    bool openDoor=false,showDestination=false,hideDestination=false;
    bool playEnding=false,totalled=false;
};
// Epic basicrace overrides: elapsed time only opens the escape route. A win
// needs the physical jump trigger, its speed/alignment tests and NISComplete.
class NativeCareerFinalPursuit {
public:
    bool Load(const NativeRaceRoute&,const NativeQuickRaceEvent&,std::string&);
    bool Step(float,const car::NativeDrivingVehicle&,std::string&);
    void Observe(float seconds,const float* position,const float* forward,float speedKmh,
                 std::span<const bool,3> triggerContacts);
    void EndingComplete();
    NativeFinalPursuitEvents TakeEvents();
    bool Won()const{return complete_;}
    bool Ending()const{return winning_&&!complete_;}
    bool Failed()const{return failed_;}
    const NativeRacePose& Destination()const{return triggers_[2];}
    const NativeRacePose& EndingMarker()const{return endingMarker_;}
    std::string_view EndingScene()const{return ending_;}
    std::string_view DoorGroup()const{return door_;}
    std::string_view StartCameraGroup()const{return startCameraGroup_;}
    std::string_view StartCameraName()const{return startCameraName_;}
    std::span<const ai::NativePoliceSpawn> Cops()const{return cops_;}
    float Heat()const{return heat_;}
    float MaximumHeat()const{return maximumHeat_;}
private:
    std::vector<ai::NativePoliceSpawn> cops_;
    std::array<NativeRacePose,3> triggers_{};
    std::array<bool,3> touching_{};
    NativeRacePose endingMarker_{};
    std::string ending_,door_,startCameraGroup_,startCameraName_;
    float clock_=0,crossDelay_=0,miaDelay_=0,distance_=0,speed_=0,alignment_=0;
    float heat_=0,maximumHeat_=0;
    unsigned crossCall_=0,miaCall_=0;
    bool crossDone_=false,miaDone_=false,winning_=false,complete_=false,failed_=false;
    NativeFinalPursuitEvents events_;
};
}
