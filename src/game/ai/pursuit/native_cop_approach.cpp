#include "game/ai/pursuit/native_cop_approach.h"
#include "game/ai/goals/aiactionram.h"
#include "game/ai/goals/ram_action_interfaces.h"
#include "game/ai/goals/ram_action_services.h"
#include "game/ai/pursuit/aiactionpursuitoffroad.h"
#include "game/ai/pursuit/offroad_pursuit_interfaces.h"
#include "game/ai/pursuit/offroad_native_services.h"
#include "game/ai/pursuit/pursuit_speed_history.h"
#include "game/ai/navigation/native_player_road_navigation.h"
#include "game/ai/racing/native_race_navigation.h"
#include "game/ai/pursuit/circle_placement.h"
#include "game/ai/pursuit/formation_computation.h"
#include "game/ai/pursuit/formation_timing.h"
#include "game/ai/steering/flock_steering.h"
#include "game/attrib/images/native_driving_attributes.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/world/collision/world_queries.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/geometry/geometry_kernels.h"
#include "core/hash.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
namespace nfs::math {Calculation UMath_Normalize(float*);}
namespace nfs::ai {
float DiamondAngle_40aaa0(float,float);
namespace {
unsigned Word(std::span<const unsigned char> value,unsigned offset=0) {
    unsigned result=0;if(value.size()>=offset+4)std::memcpy(&result,value.data()+offset,4);return result;
}
struct CapsulePort {
    CapsuleVehicleTable* table;
    const car::NativeDrivingVehicle* vehicle;
};
CapsuleVehicleTable& CapsuleTable() {
    static CapsuleVehicleTable table{nullptr,
        +[](void* p,float* out){std::copy_n(static_cast<CapsulePort*>(p)->vehicle->State().body.data(),16,out);},
        +[](void* p,float* out){std::copy_n(static_cast<CapsulePort*>(p)->vehicle->State().velocity.data(),3,out);},nullptr,
        +[](void* p,float* out){std::copy_n(static_cast<CapsulePort*>(p)->vehicle->HalfExtents().data(),3,out);}};
    return table;
}
}
struct NativeCopApproach::Impl {
    template<class Table> struct Port {Table* table;Impl* self;};
    struct BodyPort {ram::BodyTable* table;const car::NativeDrivingVehicle* vehicle;};
    struct MoverPort {ram::MoverTable* table;void* registry;Impl* self;};
    struct SpeedPort {ram::SpeedTable* table;void* registry;Impl* self;};
    struct TargetSpeedTable {void* unknown[29];ram::WideScalar* maximum;math::Calculation NFS_THISCALL (*rate)(void*,unsigned);};
    AIActionRam action{};
    AIActionPursuitOffRoad offroadAction{};
    offroad::VehicleAITab offroadTable{};
    offroad::PerpetratorTab perpTable{};offroad::PursuitTab pursuitTable{};offroad::InputTab inputTable{};
    Port<offroad::VehicleAITab> offroadAI{&offroadTable,this},targetAI{&offroadTable,this};
    Port<offroad::PerpetratorTab> perp{&perpTable,this};Port<offroad::PursuitTab> pursuit{&pursuitTable,this};
    Port<offroad::InputTab> input{&inputTable,this};offroad::Controls inputState{};
    OffroadNativeServices offroadServices{};
    world::WRoadNav* navigation=nullptr;NativePlayerRoadNavigation* playerRoad=nullptr;
    const car::DrivingWorld* world=nullptr;
    bool offroadStarted=false,targetClear=false,roadClear=false;
    float heat=1,reactionDelay=0;
    ram::VehicleTable vehicleTable{};ram::BodyTable bodyTable{};ram::MoverTable moverTable{};
    ram::DriverTable driverTable{};ram::OffsetTable offsetTable{};ram::ControlsTable controlsTable{};
    ram::SpeedTable speedTable{};ram::PullAttributeTable pullTable{};TargetSpeedTable targetSpeedTable{};
    Port<ram::VehicleTable> vehicle{&vehicleTable,this};Port<ram::DriverTable> driver{&driverTable,this};
    Port<ram::OffsetTable> offsets{&offsetTable,this};Port<ram::ControlsTable> controls{&controlsTable,this};
    Port<ram::PullAttributeTable> pull{&pullTable,this};Port<TargetSpeedTable> targetSpeed{&targetSpeedTable,this};
    BodyPort body{&bodyTable,nullptr},targetBody{&bodyTable,nullptr};
    MoverPort mover{&moverTable,this,this};SpeedPort speed{&speedTable,this,this};
    ram::TargetRecord target{};ram::AttributeView attributes{};
    CapsulePort capsule{&CapsuleTable(),nullptr};FlockNeighbour end{};FlockRing ring{&end};
    std::vector<CapsulePort> capsules;std::vector<FlockNeighbour> neighbours;
    car::NativeDrivingVehicle* speedVehicle=nullptr;
    const NativeRacePerformance* targetPerformance=nullptr;
    RamActionServices services{};
    float offset[3]{},chaseOffset[3]{},destination[3]{},desiredSpeed=0,commandedSpeed=0,pullWeight=0,gain=0,rate=0,collection[3]{};
    unsigned goal=0;bool assigned=false,brake=false,started=false,inFormation=false;
    bool circleGoal=false;
    float spawnElapsed=0;
    Impl() {
        bodyTable.position=+[](void* p){return static_cast<BodyPort*>(p)->vehicle->State().body.data()+12;};
        bodyTable.velocity=+[](void* p){return static_cast<BodyPort*>(p)->vehicle->State().velocity.data();};
        bodyTable.speed=+[](void* p)->math::Calculation{return static_cast<BodyPort*>(p)->vehicle->State().speed;};
        bodyTable.directionSpeed=+[](void* p)->math::Calculation{return math::WithPrecision([&]<class Real>()->math::Calculation{
            const auto& velocity=static_cast<BodyPort*>(p)->vehicle->State().velocity;
            const float square=float(Real(velocity[0])*velocity[0]+Real(velocity[2])*velocity[2]);return Real(math::SquareRootRaw(square));});};
        bodyTable.facing=+[](void* p,float* out){std::copy_n(static_cast<BodyPort*>(p)->vehicle->State().body.data()+8,3,out);};
        moverTable.body=+[](void* p)->void*{return &static_cast<MoverPort*>(p)->self->targetBody;};
        vehicleTable.command=+[](void*,unsigned){return 0u;};
        vehicleTable.speed=+[](void* p,unsigned value){static_cast<Port<ram::VehicleTable>*>(p)->self->commandedSpeed=std::bit_cast<float>(value);return 0u;};
        vehicleTable.destination=+[](void* p,const float* value){std::copy_n(value,3,static_cast<Port<ram::VehicleTable>*>(p)->self->destination);return 0u;};
        vehicleTable.target=+[](void* p)->void*{return &static_cast<Port<ram::VehicleTable>*>(p)->self->target;};
        vehicleTable.ring=+[](void* p)->void*{return &static_cast<Port<ram::VehicleTable>*>(p)->self->ring;};
        vehicleTable.attributes=+[](void* p)->void*{return &static_cast<Port<ram::VehicleTable>*>(p)->self->attributes;};
        vehicleTable.driver=+[](void* p)->void*{return &static_cast<Port<ram::VehicleTable>*>(p)->self->driver;};
        vehicleTable.goal=+[](void* p)->void*{return &static_cast<Port<ram::VehicleTable>*>(p)->self->goal;};
        driverTable.vehicle=+[](void* p)->void*{return &static_cast<Port<ram::DriverTable>*>(p)->self->target;};
        driverTable.boosted=+[](void*){return 0u;};
        offsetTable.offset=+[](void* p)->const float*{return static_cast<Port<ram::OffsetTable>*>(p)->self->offset;};
        speedTable.current=+[](void* p)->math::Calculation{return static_cast<SpeedPort*>(p)->self->desiredSpeed;};
        vehicleTable.stopGate=+[](void* p)->math::Calculation {
            // IAIVehicle+84 is GetLastSpawnTime431D40 (whole owner+B0).
            return static_cast<Port<ram::VehicleTable>*>(p)->self->spawnElapsed;
        };
        speedTable.limit=+[](void* p,unsigned word) {
            auto& s=*static_cast<SpeedPort*>(p)->self;
            const float speed=std::bit_cast<float>(word);
            s.speedVehicle->SetSpeed(speed);
            const float magnitude=s.speedVehicle->State().speed;
            s.desiredSpeed=speed<0?-magnitude:magnitude;
            return 0u;
        };

        pullTable.instance=+[](void* p)->void*{return static_cast<Port<ram::PullAttributeTable>*>(p)->self;};
        targetSpeedTable.maximum=+[](void* p)->math::Calculation{return static_cast<Port<TargetSpeedTable>*>(p)->self->targetPerformance->MaximumSpeed();};
        targetSpeedTable.rate=+[](void* p,unsigned value)->math::Calculation{return static_cast<Port<TargetSpeedTable>*>(p)->self->targetPerformance->Acceleration(std::bit_cast<float>(value));};
        const auto ignore=+[](void*,unsigned){return 0u;};
        controlsTable.release=ignore;controlsTable.throttle=ignore;controlsTable.brake=ignore;controlsTable.steer=ignore;controlsTable.gear=ignore;
        controlsTable.handbrake=+[](void* p,unsigned value){if(value)static_cast<Port<ram::ControlsTable>*>(p)->self->brake=true;return 0u;};
        services={this,+[](void* p,void*,RamInterface kind)->void*{auto& s=*static_cast<Impl*>(p);switch(kind){case RamInterface::PullAttributes:return &s.pull;case RamInterface::SpeedControl:return &s.targetSpeed;case RamInterface::Capsule:return &s.capsule;}return nullptr;},
            +[](void* p,void*,unsigned key)->const void*{auto& s=*static_cast<Impl*>(p);if(key==0x594e1492u)return &s.pullWeight;if(key==0xec57e16bu)return &s.gain;return &s.rate;}};
        attributes.collection=collection;
        action.vehicle=&vehicle;action.rigidBody=&body;action.speedController=&speed;action.seekOffsets=&offsets;action.controls=&controls;action.services=&services;
        goal=HashString("AIGoalPursuit");
        offroadTable.mode=+[](void*,unsigned){};offroadTable.useNos=+[](void*){};
        offroadTable.desiredSpeed=+[](void* p,unsigned value){static_cast<Port<offroad::VehicleAITab>*>(p)->self->commandedSpeed=std::bit_cast<float>(value);};
        offroadTable.destination=+[](void* p,const float* value){std::copy_n(value,3,static_cast<Port<offroad::VehicleAITab>*>(p)->self->destination);};
        offroadTable.road=+[](void* p)->void*{return static_cast<Port<offroad::VehicleAITab>*>(p)->self->navigation;};
        offroadTable.roadMode=+[](void* p,unsigned mode){auto& s=*static_cast<Port<offroad::VehicleAITab>*>(p)->self;
            const auto& body=s.body.vehicle->State().body;
            world::WRoadNav::InitializeAtPoint(s.navigation,body.data()+12,body.data()+8,mode==0?1:0,1.f);
            s.navigation->navigationMode=2;if(mode==2)s.navigation->SnapToSelectableLane();};
        offroadTable.target=+[](void* p)->void*{return &static_cast<Port<offroad::VehicleAITab>*>(p)->self->target;};
        offroadTable.neighbours=+[](void* p)->void*{return &static_cast<Port<offroad::VehicleAITab>*>(p)->self->ring;};
        offroadTable.maximumSpeed=+[](void* p)->math::Calculation{return static_cast<Port<offroad::VehicleAITab>*>(p)->self->targetPerformance->MaximumSpeed();};
        offroadTable.acceleration=+[](void* p,unsigned value)->math::Calculation{return static_cast<Port<offroad::VehicleAITab>*>(p)->self->targetPerformance->Acceleration(std::bit_cast<float>(value));};
        offroadTable.attributes=+[](void* p)->void*{return &static_cast<Port<offroad::VehicleAITab>*>(p)->self->attributes;};
        offroadTable.pursuit=+[](void* p)->void*{return &static_cast<Port<offroad::VehicleAITab>*>(p)->self->pursuit;};
        offroadTable.currentRoad=+[](void* p)->void*{return &static_cast<Port<offroad::VehicleAITab>*>(p)->self->playerRoad->Road();};
        offroadTable.futureRoad=+[](void* p)->void*{return &static_cast<Port<offroad::VehicleAITab>*>(p)->self->playerRoad->FutureRoad();};
        // ChaseReach411FE0 borrows these two AIVehicle world-probe flags.
        offroadTable.unknown68=reinterpret_cast<void*>(+[](void* p)->unsigned{ return static_cast<Port<offroad::VehicleAITab>*>(p)->self->targetClear;});
        offroadTable.unknown4c=reinterpret_cast<void*>(+[](void* p)->unsigned{return static_cast<Port<offroad::VehicleAITab>*>(p)->self->roadClear;});
        perpTable.heat=+[](void* p)->math::Calculation{return static_cast<Port<offroad::PerpetratorTab>*>(p)->self->heat;};
        perpTable.attributes=+[](void* p)->void*{return static_cast<Port<offroad::PerpetratorTab>*>(p)->self;};
        perpTable.racing=+[](void*)->unsigned char{return 0;};
        pursuitTable.target=+[](void* p)->void*{return &static_cast<Port<offroad::PursuitTab>*>(p)->self->target;};
        pursuitTable.formationOffset=+[](void* p)->const float*{return static_cast<Port<offroad::PursuitTab>*>(p)->self->chaseOffset;};
        pursuitTable.jerk=+[](void*)->unsigned char{return 0;};
        inputTable.controls=+[](void* p)->void*{return &static_cast<Port<offroad::InputTab>*>(p)->self->inputState;};
        inputTable.nos=+[](void* p,unsigned value){static_cast<Port<offroad::InputTab>*>(p)->self->inputState.nos=value;};
        offroadServices={this,+[](void* p,void*,unsigned key)->const void*{auto& s=*static_cast<Impl*>(p);if(key==0x0f575b64u)return &s.reactionDelay;if(key==0xec57e16bu)return &s.gain;return &s.rate;},
            +[](void* p,const float* ray,float* point,float* normal){auto& s=*static_cast<Impl*>(p);world::CollisionContact hit{};if(!world::CheckWorldSegment(*s.world->scene,0,ray,hit,2))return false;std::memcpy(point,hit.point.data(),12);std::memcpy(normal,hit.normal.data(),12);return true;},false};
        offroadAction.vehicleAI=&offroadAI;offroadAction.rigidBody=&body;offroadAction.vehicle=&speed;offroadAction.pursuitAI=&pursuit;offroadAction.input=&input;
        offroadAction.nativeServices=&offroadServices;
        offroadAction.findInterface=+[](void* p,unsigned key)->void*{auto& s=*static_cast<Impl*>(p);if(key==0x403700u)return &s.targetAI;if(key==0x4037e0u)return &s.perp;if(key==0x4039d0u)return &s.capsule;if(key==0x403f90u)return &s.input;return nullptr;};
    }
};
NativeCopApproach::NativeCopApproach():impl_(std::make_unique<Impl>()){}
NativeCopApproach::~NativeCopApproach()=default;
bool NativeCopApproach::Initialize(const car::NativeDrivingVehicle& vehicle,std::string& error) {
    auto& s=*impl_;const auto& a=vehicle.Attributes();const auto& v=a.Record(attrib::ReferenceKey::Vehicle);
    const auto reference=a.Value(v.owner,v.key,0x22515733u);const auto owner=Word(reference),key=Word(reference,4);
    const auto* collection=a.Image().Find(owner,key);
    if(!collection||!a.Image().Range(collection->base,12)){error="cop ram action has no authored driver collection";return false;}
    for(unsigned i=0;i<3;++i)s.collection[i]=std::bit_cast<float>(a.Image().Word(collection->base+i*4));
    s.gain=std::bit_cast<float>(Word(a.Value(owner,key,0xec57e16bu)));
    s.rate=std::bit_cast<float>(Word(a.Value(owner,key,0xcc320329u)));
    if(!(s.collection[2]>0)||!(s.gain>0)||!(s.rate>0)){error="invalid cop ram speed/acceleration tuning";return false;}
    error.clear();return true;
}
void NativeCopApproach::SetSpawnElapsed(float elapsed){impl_->spawnElapsed=elapsed;}
void NativeCopApproach::PrepareGoalContext(car::NativeDrivingVehicle& own,
        const car::NativeDrivingVehicle& target, const NativeRacePerformance& performance) {
    auto& s = *impl_;
    s.speedVehicle = &own;
    s.body.vehicle = &own;
    s.targetBody.vehicle = &target;
    s.targetPerformance = &performance;
    s.capsule.vehicle = &own;
    const auto& state = own.State();
    const float along = state.velocity[0] * state.body[8] +
        state.velocity[1] * state.body[9] + state.velocity[2] * state.body[10];
    s.desiredSpeed = along < 0 ? -state.speed : state.speed;
    std::copy_n(target.State().body.data() + 12, 3, s.target.position);
    std::copy_n(target.State().body.data() + 8, 3, s.target.direction);
    s.target.mover = &s.mover;
}
void NativeCopApproach::Place(const float* offset){auto& s=*impl_;std::copy_n(offset,3,s.offset);s.assigned=true;}
void NativeCopApproach::ActivateCircleGoal() {
    auto& s = *impl_;
    // AttachGroundVehicle42AB80 selects AIGoalPursuit/ConditionalTraffic43B800.
    // Circle40AD5F stores AIGoalPullOver; commit4234D0 installs43B9B0.
    // A roster skip alone leaves that goal installed. ResetChase443927 differs.
    if (s.circleGoal) return;
    s.circleGoal = true;
    s.goal = HashString("AIGoalPullOver");
    if (DirectAvailable()) {
        s.action.InitializeSpeedLimit();
        s.started = true;
    }
}
void NativeCopApproach::ResetChaseGoal() {
    auto& s = *impl_;
    if (!s.circleGoal) return;
    // 443927/44399C clear inPositionGoal, then42AB80 selects AIGoalPursuit.
    // Replacing the goal destroys its action; retained action owners must Begin
    // again if a later circle assignment reinstalls AIGoalPullOver.
    s.circleGoal = false;
    s.goal = HashString("AIGoalPursuit");
    s.started = false;
    s.offroadStarted = false;
    s.assigned = false;
}
void NativeCopApproach::SetInPositionOffset(const float* offset) {
    // IPursuitAI slot 0x50 / SetPursuitInPositionOffset432350.
    // Formation assignment can clear this while the PullOver goal survives.
    std::copy_n(offset,3,impl_->offset);
}
void NativeCopApproach::SetChaseOffset(const float* offset){std::copy_n(offset,3,impl_->chaseOffset);}
void NativeCopApproach::SetInFormation(bool value){impl_->inFormation=value;}
bool NativeCopApproach::InFormation()const{return impl_->inFormation;}
bool NativeCopApproach::DirectAvailable()const{return impl_->targetClear&&impl_->roadClear;}
void NativeCopApproach::Clear(){impl_->assigned=false;}
bool NativeCopApproach::Assigned() const{return impl_->assigned;}
bool NativeCopApproach::Update(float dt,car::NativeDrivingVehicle& own,const car::NativeDrivingVehicle& target,
        const NativeRacePerformance& performance,float pullWeight,
        std::span<car::NativeDrivingVehicle* const> nearby,NativeRaceDriverTarget& output,float& speed,bool& brake,bool available) {
    auto& s=*impl_;
    // Ram406F10/406F80 tests the live target/road gates, not circle membership.
    if(!s.circleGoal || !available){s.started=false;return false;}
    s.speedVehicle=&own;
    s.body.vehicle=&own;s.targetBody.vehicle=&target;s.targetPerformance=&performance;s.capsule.vehicle=&own;
    // IVehicle slot0x90 is PVehicle::GetSpeed6881B0, the physical signed speed.
    const auto& body=own.State();
    const float along=body.velocity[0]*body.body[8]+body.velocity[1]*body.body[9]+body.velocity[2]*body.body[10];
    s.desiredSpeed=along<0?-body.speed:body.speed;s.pullWeight=pullWeight;s.brake=false;
    std::copy_n(target.State().body.data()+12,3,s.target.position);std::copy_n(target.State().body.data()+8,3,s.target.direction);s.target.mover=&s.mover;
    s.capsules.clear();s.neighbours.clear();s.capsules.reserve(nearby.size());s.neighbours.resize(nearby.size());
    for(auto* vehicle:nearby)s.capsules.push_back({&CapsuleTable(),vehicle});
    for(unsigned i=0;i<nearby.size();++i)s.neighbours[i]={i+1<nearby.size()?&s.neighbours[i+1]:&s.end,reinterpret_cast<CapsuleVehicle*>(&s.capsules[i]),nullptr,nearby[i]!=&own};
    s.end.next=s.neighbours.empty()?&s.end:s.neighbours.data();
    if(!s.started){s.action.InitializeSpeedLimit();s.started=true;}
    const unsigned elapsed=std::bit_cast<unsigned>(dt);s.action.Update(elapsed);
    std::copy_n(s.destination,3,output.position.begin());output.curvature=0;output.navigationStopped=false;output.stopped=s.brake;
    speed=s.commandedSpeed;brake=s.brake;return true;
}
void NativeCopApproach::ObservePaths(const car::NativeDrivingVehicle& own,const car::NativeDrivingVehicle& target,
        const world::WRoadNav& navigation,const car::DrivingWorld& world) {
    // UpdateCollisionProbe and UpdateRoadNavigation (0x431FE9, 0x415080)
    // publish the probes on each vehicle tick. A disabled navigator retains its last result.
    auto& s=*impl_;const auto& ownState=own.State();
    const auto blocked=[&](const float* from,const float* to){return math::WithPrecision([&]<class Real>{
        const Real x=Real(from[0])-to[0],y=Real(from[1])-to[1],z=Real(from[2])-to[2];if((x*x+y*y)+z*z>40000.f)return true;
        const float ray[8]{from[0],float(Real(from[1])+.5f),from[2],1,to[0],float(Real(to[1])+.5f),to[2],1};
        world::CollisionContact hit{};if(!world::CheckWorldSegment(*world.scene,0,ray,hit,2))return false;
        const Real hx=Real(ray[4])-std::bit_cast<float>(hit.point[0]),hy=Real(ray[5])-std::bit_cast<float>(hit.point[1]),hz=Real(ray[6])-std::bit_cast<float>(hit.point[2]);
        return (hx*hx+hy*hy)+hz*hz>.5f;
    });};
    float projected[3];math::WithPrecision([&]<class Real>{for(unsigned i=0;i<3;++i)projected[i]=float(Real(ownState.velocity[i])*.65f+ownState.body[12+i]);});
    s.targetClear=!blocked(ownState.body.data()+12,target.State().body.data()+12);
    if(navigation.field_50)s.roadClear=!blocked(projected,navigation.position);
}
bool NativeCopApproach::UpdateOffroad(float dt,const car::NativeDrivingVehicle& own,const car::NativeDrivingVehicle& target,
        const NativeRacePerformance& performance,world::WRoadNav& navigation,NativePlayerRoadNavigation& playerRoad,
        float heat,float delay,const car::DrivingWorld& world,std::span<car::NativeDrivingVehicle* const> nearby,
        NativeRaceDriverTarget& output,float& speed,bool enabled) {
    auto& s=*impl_;
    if(!enabled){s.offroadStarted=false;return false;}
    s.body.vehicle=&own;s.targetBody.vehicle=&target;s.targetPerformance=&performance;s.capsule.vehicle=&own;
    const auto& ownState=own.State();const auto& targetState=target.State();
    const float along=ownState.velocity[0]*ownState.body[8]+ownState.velocity[1]*ownState.body[9]+ownState.velocity[2]*ownState.body[10];
    s.desiredSpeed=along<0?-ownState.speed:ownState.speed;
    s.navigation=&navigation;s.playerRoad=&playerRoad;s.heat=heat;s.reactionDelay=delay;s.world=&world;
    std::copy_n(targetState.body.data()+12,3,s.target.position);std::copy_n(targetState.body.data()+8,3,s.target.direction);s.target.mover=&s.mover;
    // A valid direct target admits Ram even outside the 60m circle roster.
    if(s.circleGoal && DirectAvailable()){s.offroadStarted=false;return false;}
    if(!s.offroadAction.ChaseReach()){s.offroadStarted=false;return false;}
    s.capsules.clear();s.neighbours.clear();s.capsules.reserve(nearby.size());s.neighbours.resize(nearby.size());
    for(auto* car:nearby)s.capsules.push_back({&CapsuleTable(),car});
    for(unsigned i=0;i<nearby.size();++i)s.neighbours[i]={i+1<nearby.size()?&s.neighbours[i+1]:&s.end,reinterpret_cast<CapsuleVehicle*>(&s.capsules[i]),nullptr,nearby[i]!=&own};
    s.end.next=s.neighbours.empty()?&s.end:s.neighbours.data();
    if(!s.offroadStarted){
        navigation.navigationMode=2;navigation.laneType=3;navigation.trailEnabled=1;
        if(navigation.cookieTrail){navigation.cookieTrail->count=0;navigation.cookieTrail->lastIndex=-1;}
        navigation.field_4=0;UpdateNativeRaceTrail(navigation,0x40400000u);
        s.offroadTable.roadMode(&s.offroadAI,1);
        auto& history=*reinterpret_cast<PursuitSpeedHistory*>(&s.offroadAction.field_60);
        const unsigned sample=std::bit_cast<unsigned>(targetState.speed);for(auto& cell:history.samples)cell=sample;
        history.currentValue=sample;history.carriedTime=0;history.cursor=0;
        s.offroadAction.speedLimit=s.desiredSpeed;s.offroadAction.nosCountdown=-1;s.offroadAction.targetNos=0;s.offroadStarted=true;
    }
    s.offroadAction.Update(dt);
    std::copy_n(s.destination,3,output.position.begin());output.curvature=0;output.stopped=false;output.navigationStopped=false;speed=s.commandedSpeed;
    return true;
}
bool NativePursuitCircles::Initialize(const std::filesystem::path& root,std::string& error) {
    return attributes_.image.Load(root/"GLOBAL/attributes.bin","db",error);
}
bool NativePursuitCircles::ReadLevel(unsigned levelKey, std::string& error) {
    const auto* level = attributes_.image.Find(0x551e22b3u, levelKey);
    if (!level) { error = "missing pursuit circle level"; return false; }
    pullWeight_ = std::bit_cast<float>(attributes_.Number(*level, 0x594e1492u));
    reactionDelay_ = std::bit_cast<float>(attributes_.Number(*level, 0x0f575b64u));
    return true;
}
bool NativePursuitCircles::Update(unsigned levelKey,const car::NativeDrivingVehicle& target,bool supported,
        std::span<NativeCircleParticipant> cops,std::string& error,const world::WRoadNav* targetRoad) {
    return math::WithPrecision([&]<class Real>()->bool {
    const auto* level=attributes_.image.Find(0x551e22b3u,levelKey);
    if(!level){error="missing pursuit circle level";return false;}
    const auto number=[&](unsigned key){return std::bit_cast<float>(attributes_.Number(*level,key));};
    pullWeight_=number(0x594e1492u);reactionDelay_=number(0x0f575b64u);
    // Initial StaggerFollowFormation43FB00. Use the existing spot selection
    // and greedy assignment; world-relative participants are transformed by
    // the target body's rotation before matching the six local candidates.
    std::array<FormationCandidate,6> candidates{};
    constexpr float offsets[6][3]{{0,0,-13},{0,0,13},{3.5f,0,-13},{-3.5f,0,13},{-3.5f,0,-13},{3.5f,0,13}};
    constexpr int priorities[6]{1,1,2,2,3,3};
    std::array<const FormationCandidate*,6> choices{};
    for(unsigned i=0;i<6;++i){for(unsigned axis=0;axis<3;++axis)candidates[i].position[axis]=std::bit_cast<unsigned>(offsets[i][axis]);candidates[i].priority=priorities[i];candidates[i].goal=HashString(nullptr);choices[i]=&candidates[i];}
    std::vector<formation::Point> places;std::vector<void*> members;
    const auto& targetBody=target.State().body;
    const float range=targetRoad?float(Real(math::geometry::Distance3DRaw(targetBody.data()+12,targetRoad->position,false))+60):60;
    const auto localPosition=[&](const float* relative){
        formation::Point local{};float* components=&local.x;
        for(unsigned axis=0;axis<3;++axis)components[axis]=float((Real(relative[2])*targetBody[axis*4+2]+Real(relative[1])*targetBody[axis*4+1])+Real(relative[0])*targetBody[axis*4]);
        return local;
    };
    for(auto& cop:cops){
        cop.approach->SetInFormation(false);
        float relative[3];for(unsigned axis=0;axis<3;++axis)relative[axis]=float(Real(cop.vehicle->State().body[12+axis])-targetBody[12+axis]);
        if(math::LengthOf_410180(relative)>range)continue;
        places.push_back(localPosition(relative));members.push_back(cop.approach);
    }
    formation::FormationPlan plan;
    const formation::AssignmentPublication publication{nullptr,
        +[](void*,void* cop,const float* offset){static_cast<NativeCopApproach*>(cop)->SetInPositionOffset(offset);},
        +[](void*,void* cop,const float* position){static_cast<NativeCopApproach*>(cop)->SetChaseOffset(position);},
        +[](void*,void* cop,int mode){static_cast<NativeCopApproach*>(cop)->SetInFormation(mode!=0);},+[](void*,void*,const unsigned*){}};
    plan.SelectAndAssign(choices,places,members,6,1,publication);
    const auto holding = std::count_if(cops.begin(), cops.end(),
        [](const NativeCircleParticipant& cop) { return cop.approach->InFormation(); });
    places.clear();members.clear();
    for(auto& cop:cops)if(!cop.approach->InFormation()) {
        float relative[3];for(unsigned axis=0;axis<3;++axis)relative[axis]=float(Real(cop.vehicle->State().body[12+axis])-targetBody[12+axis]);
        places.push_back(localPosition(relative));members.push_back(cop.approach);
    }
    formation::AssignmentInput input{places,members,{},0};formation::PursuitFormationConsumer unformed;
    unformed.AssignUnformed(input,HashString(nullptr),publication);
    // 443829 / 4410A0: slow, supported targets admit active ground cars within60m.
    // Tactical formations retain their own timing; the native free-roam owner
    // currently has no active authored formation, so its elapsed gate is -1.
    const float threshold=float(Real(number(0xdb66950cu))*.2777778f);
    const auto& velocity=target.State().velocity;
    const Real targetSpeed=Real(math::SquareRootRaw(float(Real(velocity[0])*velocity[0]+Real(velocity[2])*velocity[2])));

    // AdvanceFormationTiming4437DC requires progress.holding>0 before circle
    // assignment. This owner has elapsed=-1, so only a previous circle admits
    // resetChase4438EE when the admission condition stops holding.
    if (!supported || !(targetSpeed < threshold) || holding == 0) {
        if (circleAssigned_) {
            circleAssigned_ = false;
            for (auto& cop : cops) cop.approach->ResetChaseGoal();
        }
        error.clear();
        return true;
    }
    volatile float inner=float(std::bit_cast<int>(attributes_.Number(*level,0x1e0af662u))),outer=number(0x947542f2u);
    const int count=std::bit_cast<int>(attributes_.Number(*level,0x0c77d463u));
    if(count<0){error="invalid pursuit circle count";return false;}
    formation::ClampCircleRadii(inner,outer);
    float heading[3];const auto& state=target.State();
    std::copy_n(targetSpeed<1.388889f?state.body.data()+8:state.velocity.data(),3,heading);math::UMath_Normalize(heading);
    float side[3]{heading[2],0,-heading[0]};math::UMath_Normalize(side);
    std::vector<formation::CircleRecord> records;records.reserve(cops.size());
    for(auto& cop:cops){const auto& b=cop.vehicle->State().body;float delta[3];for(unsigned i=0;i<3;++i)delta[i]=float(Real(b[12+i])-state.body[12+i]);
        const float distance=float(math::LengthOf_410180(delta));
        if(distance>60)continue;
        const float along=float(Real(heading[1])*delta[1]+Real(delta[2])*heading[2]+Real(delta[0])*heading[0]);
        const float across=float(Real(side[2])*delta[2]+Real(side[1])*delta[1]+Real(delta[0])*side[0]);
        const float angle=DiamondAngle_40aaa0(along,across);
        records.push_back({cop.approach,angle,distance});
    }
    const float zero[3]{};
    formation::PlaceConcentricCircles(records,count,inner,outer,{nullptr,
        +[](void*,void* cop,const float* offset){static_cast<NativeCopApproach*>(cop)->Place(offset);},
        +[](void*,void*,const float*){},
        +[](void*,void* cop){static_cast<NativeCopApproach*>(cop)->ActivateCircleGoal();},zero});
    // AssignCircle441427 returns false for an empty gathered list, overwriting
    // circleAssigned even if a previous call had assigned a circle.
    circleAssigned_ = !records.empty();
    error.clear();return true;

    });
}
}
