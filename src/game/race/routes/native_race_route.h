#pragma once
#include "game/attrib/images/native_attribute_access.h"
#include "game/race/database/native_quick_race_catalog.h"
#include "game/world/roads/native_road_network.h"
#include "game/world/roads/wroadnav.h"
#include <array>

namespace nfs::car { class NativeDrivingVehicle; }
namespace nfs::race::native {
struct NativeRacePose {
    std::array<float,3> position{},forward{};
    std::array<float,3> triggerHalfExtents{};
};
bool ReadNativeRacePlacement(const attrib::NativeAttributeAccess&,unsigned key,NativeRacePose&,std::string& error);
bool NativeVehicleTouchesRaceTrigger(const car::NativeDrivingVehicle&,const NativeRacePose&,float seconds);
struct NativeRaceSpawn {
    unsigned characterKey=0;
    NativeRacePose pose;
};
struct NativeRaceShortcut {
    std::vector<unsigned short> segments;
    std::vector<unsigned char> ends;
    unsigned short targetSegment=0;
    float targetProgress=0;
};
struct NativeRaceRouteLeg {
    std::vector<NativeRaceShortcut> shortcuts;
    std::vector<unsigned short> segments;
    std::vector<unsigned char> ends;
    float sourceProgress=0,targetProgress=0;
    float length=0;
};
struct NativeRaceBarrier {
    std::string name;
    // The authored leading '*' is an activation flag, not a name wildcard.
    bool hasPrefix=false;
};
// A selected gameplay collection, its authored endpoint/route markers, and
// paths found by the original synchronous road search (788FA0).
class NativeRaceRoute {
public:
    bool Load(const std::filesystem::path& root,const NativeQuickRaceEvent&,
              world::NativeRoadNetwork&,std::string& error);
    bool LoadGeometry(const std::filesystem::path& root,const NativeQuickRaceEvent&,std::string& error);
    bool Bounds(float* low,float* high) const;
    bool SetLaps(unsigned laps,std::string& error);
    bool BuildGrid(std::span<const unsigned> characterKeys,
                   std::vector<NativeRaceSpawn>&,std::string& error);
    void InitializeNavigator(world::WRoadNav&,bool route=true) const;
    void BindLeg(world::WRoadNav&,unsigned leg) const;
    std::span<const NativeRacePose> Points() const { return points_; }
    std::span<const NativeRaceRouteLeg> Legs() const { return legs_; }
    std::span<const unsigned> Opponents() const { return opponents_; }
    // CustomRace5FD370 and OpponentCharacter5FD2D0 repeat the authored list
    // and select character_smart for a non-career boss event.
    unsigned OpponentCharacter(unsigned index,bool overrideCharacters) const {
        return overrideCharacters || opponents_.empty()?0x9f3b88c5u:opponents_[index%opponents_.size()];
    }
    const attrib::NativeAttributeAccess& Attributes() const { return attributes_; }
    std::span<const unsigned short> Segments() const { return segments_; }
    std::span<const NativeRaceBarrier> Barriers() const { return barriers_; }
    unsigned Laps() const { return laps_; }
    bool Closed() const { return closed_; }
    float Length() const { return length_; }
    bool ReadPlacement(unsigned key,NativeRacePose& pose,std::string& error) const {return Pose(key,pose,error);}
private:
    attrib::NativeAttributeAccess attributes_;
    world::NativeRoadNetwork* roads_=nullptr;
    world::RoadNavigationBindings movement_{};
    world::RoadSearchBindings search_{};
    std::vector<NativeRacePose> points_;
    std::vector<NativeRaceRouteLeg> legs_;
    std::vector<unsigned short> segments_;
    std::vector<NativeRaceBarrier> barriers_;
    std::vector<unsigned> opponents_;
    unsigned laps_=1;
    bool closed_=false;
    float length_=0;
    bool Pose(unsigned key,NativeRacePose&,std::string& error) const;
};
struct NativeRaceProgress {
    unsigned lap=0,nextPoint=1;
    float distance=0,fraction=0;
    bool finished=false,placed=false;
    std::array<float,3> previous{};
    void Reset() { *this={}; }
    // Ordered marker crossings and real packed segment distances; no elapsed
    // time or UI percentage can award a finish.
    bool Update(const NativeRaceRoute&,const float* position,std::string& error);
    bool Update(const NativeRaceRoute&,const car::NativeDrivingVehicle&,float elapsed,std::string& error);
    unsigned CurrentLeg(const NativeRaceRoute& route) const {
        return lap && nextPoint==1 ? unsigned(route.Legs().size()-1) : nextPoint-1;
    }
private:
    bool UpdateObserved(const NativeRaceRoute&,const float* position,std::string& error,
                        const car::NativeDrivingVehicle*,float elapsed);
};
}
