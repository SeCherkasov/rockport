#pragma once

#include "game/ai/racing/native_race_driver.h"
#include "game/ai/racing/native_race_navigation.h"
#include "game/ai/racing/native_race_steering.h"
#include "game/math/geometry/geometry_kernels.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/sampling/sample_table.h"
#include "game/race/routes/native_race_route.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include <algorithm>
#include <bit>
#include <vector>

namespace nfs::ai {
// Human408060 changes a lane target. The physical steering then follows that
// navigator; the player's raw steering never becomes free sprint steering.
class NativeDragDriver {
public:
    bool Initialize(const race::native::NativeRaceRoute& route,const car::NativeDrivingVehicle& car,
                    std::string& error) {
        route_=&route;route.InitializeNavigator(nav_);steering_.SetHumanDrag(true);
        nav_.laneType=2;nav_.field_51=1;nav_.field_88=car.HalfExtents()[0];
        const auto& body=car.State();
        if(!world::WRoadNav::InitializeAtPoint(&nav_,body.body.data()+12,body.body.data()+8,0,1.f)) {
            error="drag grid is outside its authored road lanes";return false;
        }
        nav_.ChangeDragLanes(0);
        AdvanceNavigation(body);
        pendingTurns_.clear();
        return true;
    }
    void QueueTurns(const std::array<bool,2>& turns) {
        if(turns[0])pendingTurns_.push_back(-1);
        if(turns[1])pendingTurns_.push_back(1);
    }
    bool Update(float seconds,unsigned leg,const car::DrivingControls& input,car::NativeDrivingVehicle& car,
                car::DrivingControls& output,std::string& error) {
        if(!route_||!nav_.field_50){error="drag driver has no road placement";return false;}
        route_->BindLeg(nav_,leg);
        const auto& state=car.State();
        const float forward=state.velocity[0]*state.body[8]+state.velocity[1]*state.body[9]+state.velocity[2]*state.body[10];
        const NativeRaceDriverBody body{state.body,state.speed,state.airborne,forward<0?-state.speed:state.speed};
        const float facing=state.body[8]*nav_.segmentDirection[0]+state.body[9]*nav_.segmentDirection[1]+state.body[10]*nav_.segmentDirection[2];
        output=input;
        // IsDragSteering407FF0 requires forward motion >=1 m/s and excludes
        // wrong-way navigation. While stopped, snap from the actual car lane.
        if(state.speed<1.f||facing<0) {
            world::WRoadNav probe;route_->InitializeNavigator(probe,false);
            probe.laneType=2;probe.field_51=1;
            if(world::WRoadNav::InitializeAtPoint(&probe,state.body.data()+12,state.body.data()+8,0,1.f))
                nav_.ChangeLanes(std::bit_cast<unsigned>(probe.laneOffset),0);
            nav_.ChangeDragLanes(0);
        } else {
            for(int direction:pendingTurns_)nav_.ChangeDragLanes(direction);
            AdvanceNavigation(state);
            NativeRaceDriverTarget target;std::copy_n(nav_.position,3,target.position.begin());
            const auto& values=car.Parameters();
            // Use the shared steering controller alone: the ordinary race
            // driver's recovery/PID owner may select reverse or brake.
            output.steering=steering_.Update(seconds,body,target,values.maxSpeed,values.steeringPeriod,car);
        }
        pendingTurns_.clear();
        return true;
    }
    float LaneOffset() const {return nav_.laneOffset;}
    const world::WRoadNav& Navigator() const {return nav_;}
private:
    static float LookAhead(float speed) {
        // Human42F140 selects data8EB434+64: two samples8/40 over0..100.
        constexpr float samples[]{8,40};
        const math::SampleTable table{2,0,100,.01f,samples};
        return static_cast<float>(table.Sample(speed));
    }
    void AdvanceNavigation(const car::DrivingState& state) {
        // Human42F140 uses value-distance, not Race414960's circle root.
        const float reach=LookAhead(state.speed);
        const auto distance=math::geometry::Distance3DRaw(nav_.position,state.body.data()+12,true);
        if(distance<math::Calculation(reach) && !nav_.field_2c0)
            nav_.Advance(std::bit_cast<unsigned>(math::StoreCalculation32(math::Calculation(reach)-distance)),
                state.body.data()+8,std::bit_cast<unsigned>(reach));
    }
    const race::native::NativeRaceRoute* route_=nullptr;
    world::WRoadNav nav_{};
    NativeRaceSteering steering_;
    std::vector<int> pendingTurns_;
};
}
