#pragma once
#include "game/world/roads/wroadnav.h"
#include <array>

namespace nfs::ai {
// The player's two persistent road seats (442420) and separately cached
// look-ahead point (442AF0). Bindings borrow the session's road image.
class NativePlayerRoadNavigation final {
public:
    void Bind(const world::RoadNavigationBindings&);
    void AdvanceTime(float elapsed);
    void Update(const float* position,const float* heading,const float* velocity);
    void UpdateLookAhead(const float* position,const float* heading,const float* velocity);
    bool IsOnLegalRoad() const;
    world::WRoadNav& Road() {return near_;}
    world::WRoadNav& FutureRoad() {return next_;}
    const std::array<float,3>& LookAhead() const {return lookAhead_;}
private:
    const world::RoadNavigationBindings* bindings_=nullptr;
    world::WRoadNav near_{},next_{};
    std::array<float,3> far_{},farHeading_{},lookAhead_{};
    float time_=0,searchTime_=-1,refreshTime_=-1,lookAheadTime_=-1;
    unsigned short knownSegment_=0xffff;
    int knownSide_=0;
    void FindRoad(const float*,const float*,float speed);
    void FollowExisting(const float* offset,const float* velocity,float speed);
};
}
