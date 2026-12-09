#pragma once
#include "game/ai/pursuit/aiactionhelipursuit.h"
#include "game/ai/pursuit/native_helicopter_sight.h"
#include "game/ai/pursuit/heli_pursuit_interfaces.h"
#include "game/ai/pursuit/heli_pursuit_services.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/car/vehicles/native_helicopter_motion.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/car/physics/world_collision_numerics.h"
#include "game/world/roads/wroadnav.h"
#include "game/math/transforms/transform.h"
#include "game/math/vectors/vector_normalization.h"
#include <algorithm>
#include <array>
#include <cstring>

namespace nfs::math {Calculation UMath_Normalize(float*);}
namespace nfs::ai {
// Native deployment, AI commands and physical SimpleChopper motion.
// The renderer borrows the published body pose and authored model pivot.
struct NativePoliceHelicopterState {
    bool active=false,exiting=false;
    car::DrivingMatrix pose{};
    std::array<float,3> velocity{},destination{},lookAt{},referenceVelocity{},remembered{},searchCentre{};
    std::array<float,3> modelPivot{};
    float desiredSpeed=0,fuelRemaining=0;
    unsigned command=0,mode=0;
};
class NativePoliceHelicopter final {
public:
    NativePoliceHelicopter() {
        aircraft_.owner=player_.owner=this;
        session_.owner=bodyOwner_.owner=driver_.owner=camera_.owner=pursuit_.owner=this;
        registry_.registry=this;holder_.owner=&registry_;
        attribute_.collection=level_.data();
        resolved_.owner=playerCollision_.owner=this;
        services_={this,
            [](void* p)->void* {return &Self(p).session_;},
            [](void* p,unsigned key)->void* {return key==1?&Self(p).playerCollision_:nullptr;},
            [](void* p,void*)->void* {return &Self(p).resolved_;},
            &speech_,&skidDisabled_,&skidActive_};
    }
    NativePoliceHelicopter(const NativePoliceHelicopter&)=delete;
    NativePoliceHelicopter& operator=(const NativePoliceHelicopter&)=delete;
    bool Initialize(const std::filesystem::path& root,const attrib::NativeAttributeAccess& attributes,
                    std::span<const unsigned char> track,std::string& error) {
        return motion_.Initialize(root,attributes,track,error);
    }
    void BeginFrame(float dt,const car::DrivingWorld* world=nullptr) {
        if(!state_.active)return;
        if(world)motion_.BindCollisionWorld(*world);
        motion_.BeginFrame(dt);ObserveMotion(motion_.State());
    }
    bool EndFrame(float dt,bool updateControls,const float* eye,const float* cameraDirection,std::string& error) {
        if(!state_.active)return true;
        if(updateControls&&!motion_.OnDriving(state_.destination.data(),state_.desiredSpeed,
            state_.referenceVelocity.data(),state_.lookAt.data(),eye,cameraDirection,error))return false;
        motion_.Simulate(dt);ObserveMotion(motion_.State());return true;
    }
    void ObserveTarget(float dt,const car::DrivingState& target,bool hidden,bool tunnel,float range,
                       const world::WorldQueryScene& scene) {
        if(state_.active&&!state_.exiting)sight_.Advance(dt,motion_.State(),target,hidden,tunnel,range,scene);
    }
    float LastSightingAge()const{return sight_.age;}
    void ResolveContacts(std::span<car::NativeDrivingVehicle* const> cars,const car::NativeDrivingVehicle* player) {
        if(!state_.active)return;
        motion_.ClearCollisionEvents();
        for(auto* car:cars)if(car)motion_.ResolveContact(*car);
        const auto identity=player?player->CollisionIdentity():0;
        for(const auto& hit:motion_.CollisionEvents()) {
            heli::Collision packet{};packet.kind=hit.flags;
            packet.first=identity&&hit.firstIdentity==identity?1:0;
            packet.second=identity&&hit.secondIdentity==identity?1:0;
            void* event=&packet;action_.OnCollision(event);
        }
        ObserveMotion(motion_.State());
    }
    void RefillFuel(float duration) {state_.fuelRemaining=duration;}
    void RequestExit() {
        if(!state_.active||state_.exiting)return;
        state_.exiting=true;state_.fuelRemaining=0;exitStage_=0;
        std::copy_n(state_.pose.data()+12,3,exitDestination_.begin());
        exitDestination_[1]=float(math::Calculation(exitDestination_[1])+25.f);
    }
    // SpawnPursuitHelicopter4269A0: the opposite target heading, 250 m of
    // real road navigation, +20 m height and a direction-frame orientation.
    bool Deploy(const car::DrivingState& target,world::WRoadNav& navigation) {
        if(state_.active||!motion_.Ready())return false;
        state_={};sight_={};
        std::array<float,3> direction,point;
        for(unsigned i=0;i<3;++i) {
            point[i]=target.body[12+i];direction[i]=-target.body[8+i];
        }
        world::WRoadNav::SetPathPolicy(&navigation,0);
        navigation.navigationMode=2;
        world::WRoadNav::InitializeAtPoint(&navigation,point.data(),direction.data(),0,0);
        if(navigation.field_50) {
            navigation.Advance(0x437a0000u,direction.data(),0);
            std::memcpy(point.data(),navigation.position,12);
            std::memcpy(direction.data(),&navigation.field_bc,12);
            math::UMath_Normalize(direction.data());
        } else std::copy_n(target.body.data()+8,3,direction.begin());
        point[1]=float(math::Calculation(point[1])+20.f);
        math::Matrix4::BuildDirectionFrame(state_.pose.data(),direction.data(),nullptr);
        std::copy(point.begin(),point.end(),state_.pose.begin()+12);
        motion_.Place(state_.pose);ObserveMotion(motion_.State());
        state_.active=true;
        action_={};action_.driver=&driver_;action_.target=&aircraft_;action_.camera=&camera_;
        action_.services=&services_;
        playerState_=&target;
        action_.RememberPerpPosition();
        return true;
    }
    void Release() {state_.active=false;playerState_=nullptr;}
    const NativePoliceHelicopterState& State() const {return state_;}
    void ObserveMotion(const car::DrivingState& motion) {
        state_.pose=motion.body;state_.velocity=motion.velocity;state_.modelPivot=motion.modelPivot;
    }
    // 4277E0, using the existing straight/skid/search implementation. The
    // actual player and aircraft are distinct TargetTable providers.
    void UpdateCommands(float dt,const car::DrivingState& player,bool inSight,
                        bool attackAvailable,const float* lastKnown,float searchRadius) {
        if(!state_.active)return;
        playerState_=&player;inSight_=inSight;attackAvailable_=attackAvailable;
        if(!state_.exiting) {
            state_.fuelRemaining=float(math::Calculation(state_.fuelRemaining)-dt);
            if(state_.fuelRemaining<0)RequestExit(); // BurnFuel42AED0.
        }
        if(state_.exiting){UpdateExit(player);return;}
        std::copy_n(lastKnown,3,lastKnown_.begin());
        std::memcpy(level_.data()+0xc0,&searchRadius,4);
        action_.Update(dt);state_.mode=action_.mode;
    }
private:
    template<class Table>struct Face {const Table* table;NativePoliceHelicopter* owner;};
    struct PursuitTable {
        void* unknown00[10]{};
        heli::Predicate* inSight;
        void* unknown2c[3]{};
        heli::Vector* lastKnown;
        void* unknown3c[56]{};
        heli::Predicate* attackAvailable;
    };
    static_assert(offsetof(PursuitTable,inSight)==10*sizeof(void*));
    static_assert(offsetof(PursuitTable,lastKnown)==14*sizeof(void*));
    static_assert(offsetof(PursuitTable,attackAvailable)==71*sizeof(void*));
    static NativePoliceHelicopter& Self(void* p) {return *static_cast<NativePoliceHelicopter*>(p);}
    template<class Table>static NativePoliceHelicopter& From(void* p) {return *static_cast<Face<Table>*>(p)->owner;}
    static const heli::TargetTable aircraftTable_;
    static const heli::TargetTable playerTable_;
    static const heli::SessionTable sessionTable_;
    static const heli::OwnerTable bodyOwnerTable_;
    static const heli::DriverTable driverTable_;
    static const heli::CameraTable cameraTable_;
    static const PursuitTable pursuitTable_;
    static const heli::ResolvedTable resolvedTable_;
    static const heli::CollisionPartyTable playerCollisionTable_;
    void UpdateExit(const car::DrivingState& player) {
        // AIActionHeliExit406E20/4279F0 and IsIdle427900. The native
        // slots34/38 supply forward/side axes, rather than linear velocity.
        math::WithPrecision([&]<class Real>{
            const auto* here=state_.pose.data()+12;const auto* there=player.body.data()+12;
            const auto* forward=player.body.data()+8;const auto* side=player.body.data();
            if(exitStage_==0&&Real(here[1])-there[1]>15) {
                for(unsigned i=0;i<3;++i)exitDestination_[i]=Real(forward[i])*85+there[i];
                exitDestination_[1]=Real(exitDestination_[1])+25;exitStage_=1;
            } else if(exitStage_==1) {
                Real squared=0;for(unsigned i=0;i<3;++i){const Real d=Real(exitDestination_[i])-here[i];squared+=d*d;}
                if(squared<25) {
                    const Real dot=Real(side[2])*state_.velocity[2]+Real(side[1])*state_.velocity[1]+Real(side[0])*state_.velocity[0];
                    const Real scale=dot<0?3.f:-9.f;
                    for(unsigned i=0;i<3;++i)exitDestination_[i]=(Real(side[i])*scale+forward[i])*-200+there[i];
                    exitDestination_[1]=Real(there[1])+25+5;exitStage_=2;
                }
            }
            if(exitStage_==2&&Real(here[1])-there[1]>25) {
                Real squared=0,along=0;for(unsigned i=0;i<3;++i){const Real d=Real(here[i])-there[i];squared+=d*d;along+=d*forward[i];}
                if(along<0&&squared>22500){Release();return;}
            }
            state_.destination=state_.lookAt=exitDestination_;state_.desiredSpeed=100;state_.command=7;state_.mode=4;
            state_.referenceVelocity=state_.velocity;
        });
    }
    NativeHelicopterSight sight_;
    car::NativeHelicopterMotion motion_;
    unsigned exitStage_=0;
    std::array<float,3> exitDestination_{};
    NativePoliceHelicopterState state_;
    const car::DrivingState* playerState_=nullptr;
    bool inSight_=true,attackAvailable_=false;
    std::array<float,3> lastKnown_{};
    std::array<unsigned char,0xc4> level_{};
    Face<heli::TargetTable> aircraft_{&aircraftTable_,nullptr},player_{&playerTable_,nullptr};
    Face<heli::SessionTable> session_{&sessionTable_,nullptr};
    Face<heli::OwnerTable> bodyOwner_{&bodyOwnerTable_,nullptr};
    Face<heli::DriverTable> driver_{&driverTable_,nullptr};
    Face<heli::CameraTable> camera_{&cameraTable_,nullptr};
    Face<PursuitTable> pursuit_{&pursuitTable_,nullptr};
    Face<heli::ResolvedTable> resolved_{&resolvedTable_,nullptr};
    Face<heli::CollisionPartyTable> playerCollision_{&playerCollisionTable_,nullptr};
    heli::DriverHolder holder_{};
    heli::RegistryOwner registry_{};
    heli::AttributeInstance attribute_{};
    heli::Speech* speech_=nullptr;
    unsigned char skidDisabled_=0,skidActive_=0;
    HeliPursuitServices services_{};
    AIActionHeliPursuit action_{};
};
inline const heli::TargetTable NativePoliceHelicopter::aircraftTable_=[]{heli::TargetTable t{};
        t.position=[](void* p)->const float* {return From<heli::TargetTable>(p).state_.pose.data()+12;};
        t.velocity=[](void* p)->const float* {return From<heli::TargetTable>(p).state_.velocity.data();};
        t.facing=[](void* p,float* out){std::copy_n(From<heli::TargetTable>(p).state_.pose.data()+8,3,out);};
        t.side=[](void* p,float* out){std::copy_n(From<heli::TargetTable>(p).state_.pose.data(),3,out);};
        return t;}();
inline const heli::TargetTable NativePoliceHelicopter::playerTable_=[]{heli::TargetTable t{};
        t.position=[](void* p)->const float* {return From<heli::TargetTable>(p).playerState_->body.data()+12;};
        t.velocity=[](void* p)->const float* {return From<heli::TargetTable>(p).playerState_->velocity.data();};
        t.speed=[](void* p)->math::Calculation {return From<heli::TargetTable>(p).playerState_->speed;};
        t.facing=[](void* p,float* out){std::copy_n(From<heli::TargetTable>(p).playerState_->body.data()+8,3,out);};
        t.side=[](void* p,float* out){std::copy_n(From<heli::TargetTable>(p).playerState_->body.data(),3,out);};
        return t;}();
inline const heli::SessionTable NativePoliceHelicopter::sessionTable_=[]{heli::SessionTable t{};
        t.owner=[](void* p)->void* {return &From<heli::SessionTable>(p).bodyOwner_;};return t;}();
inline const heli::OwnerTable NativePoliceHelicopter::bodyOwnerTable_=[]{heli::OwnerTable t{};
        t.body=[](void* p)->void* {return &From<heli::OwnerTable>(p).player_;};return t;}();
inline const heli::DriverTable NativePoliceHelicopter::driverTable_=[]{heli::DriverTable t{};
        t.pursued=[](void* p)->void* {return &From<heli::DriverTable>(p).pursuit_;};
        t.holder=[](void* p)->void* {return &From<heli::DriverTable>(p).holder_;};
        t.speed=[](void* p,float speed){From<heli::DriverTable>(p).state_.desiredSpeed=speed;};
        t.destination=[](void* p,const float* point){std::copy_n(point,3,From<heli::DriverTable>(p).state_.destination.begin());};
        t.command=[](void* p,int command){From<heli::DriverTable>(p).state_.command=unsigned(command);};return t;}();
inline const heli::CameraTable NativePoliceHelicopter::cameraTable_=[]{heli::CameraTable t{};
        t.point=[](void* p,heli::Point point){From<heli::CameraTable>(p).state_.lookAt={point.x,point.y,point.z};};
        t.velocity=[](void* p,const float* v){auto& out=From<heli::CameraTable>(p).state_.referenceVelocity;
        // IAIHelicopter4098E0 copies, scales by9 and blends by0.1 in order.
        std::copy_n(v,3,out.begin());math::WithPrecision([&]<class Real>{
            for(auto& value:out)value=Real(value)*9;
            for(unsigned i=0;i<3;++i)out[i]=(Real(out[i])+v[i])*.1f;});};
        t.remember=[](void* p,const float* v){std::copy_n(v,3,From<heli::CameraTable>(p).state_.remembered.begin());};
        t.destination=[](void* p,const float* v){std::copy_n(v,3,From<heli::CameraTable>(p).state_.searchCentre.begin());};return t;}();
inline const NativePoliceHelicopter::PursuitTable NativePoliceHelicopter::pursuitTable_=[]{PursuitTable t{};
        // IPursuit 433910 is in sight; +11C is AirSupportAvailability4195F0,
        // whose authored support options permit a skid attack (kind 2).
        t.inSight=[](void* p)->unsigned char {return From<PursuitTable>(p).inSight_;};
        t.lastKnown=[](void* p)->const float* {return From<PursuitTable>(p).lastKnown_.data();};
        t.attackAvailable=[](void* p)->unsigned char {return From<PursuitTable>(p).attackAvailable_;};return t;}();
inline const heli::ResolvedTable NativePoliceHelicopter::resolvedTable_=[]{heli::ResolvedTable t{};
        t.resolve=[](void* p)->void* {return &From<heli::ResolvedTable>(p).attribute_;};return t;}();
inline const heli::CollisionPartyTable NativePoliceHelicopter::playerCollisionTable_=[]{heli::CollisionPartyTable table{};
    // Pair lookup41AD40 resolves the body's PVehicle+2C. Slot24 is
    // HasPlayer686A10, not an arbitrary vehicle-alive predicate.
    table.active=[](void*)->unsigned char{return 1;};return table;}();

}
