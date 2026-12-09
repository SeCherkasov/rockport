#if defined(__x86_64__)
#include "game/ai/pursuit/aiactionpursuitoffroad.h"
#include "game/ai/pursuit/offroad_native_services.h"
#include "game/ai/pursuit/offroad_pursuit_interfaces.h"
#include "game/ai/pursuit/pursuit_speed_history.h"
#include "game/ai/control/performance_limiter.h"
#include "game/ai/steering/flock_steering.h"
#include "game/ai/steering/steering_decisions.h"
#include "game/math/legacy/rawmath.h"
#include <algorithm>
#include <bit>
namespace nfs::ai {
namespace {using namespace offroad;unsigned Bits(float v){return std::bit_cast<unsigned>(v);}}
struct AIActionPursuitOffRoad::SteeringUpdate {
    const volatile unsigned* elapsed;unsigned stepWord;unsigned char lastNos;
    float steer[3]{},separation[3]{},affinity[3]{},seek[3]{},avoid[3]{};float speed,maximum;
};
void AIActionPursuitOffRoad::Update(float dt){const volatile unsigned elapsed=Bits(dt);UpdateArgument(elapsed);}
void AIActionPursuitOffRoad::UpdateArgument(const volatile unsigned& elapsed){
    SteeringUpdate update{};update.elapsed=&elapsed;SampleTarget(update);LimitSeek(update);BlendSteering(update);ApplyDriveCommands(update);UpdateNos(update);
}
void AIActionPursuitOffRoad::SampleTarget(SteeringUpdate& u){
    auto* t=static_cast<Target*>(TableOf<VehicleAITab>(vehicleAI).target(vehicleAI));
    const float speed=t->motionOwner?Round(TableOf<BodyTab>(TableOf<MotionOwnerTab>(t->motionOwner).motion(t->motionOwner)).speed(TableOf<MotionOwnerTab>(t->motionOwner).motion(t->motionOwner))):0;
    u.stepWord=*u.elapsed;PursuitHistoryRecordEntry(reinterpret_cast<PursuitSpeedHistory*>(&field_60),Bits(speed),u.stepWord);
    u.lastNos=targetNos;
    if(t->motionOwner){void* owner=findInterface(Registry(t->motionOwner),0x403f90u);if(owner)targetNos=static_cast<Controls*>(TableOf<InputTab>(owner).controls(owner))->nos;}
}
void AIActionPursuitOffRoad::LimitSeek(SteeringUpdate& u){
    float* const volatile avoid=u.avoid;AvoidWallsArgument(avoid);UpdateSeek(u.seek);u.speed=MeasurePursuitVector(u.seek,false);
    auto* attributes=static_cast<AttributeValues*>(TableOf<VehicleAITab>(vehicleAI).attributes(vehicleAI));
    math::WithPrecision([&]<class Real>{u.maximum=float(Real(attributes->values[2])*.2777778f);});
    void* p=TableOf<VehicleAITab>(vehicleAI).pursuit(vehicleAI);auto* target=static_cast<Target*>(TableOf<PursuitTab>(p).target(p));
    void* ai=target->motionOwner?findInterface(Registry(target->motionOwner),0x403700u):nullptr;
    if(ai){math::WithPrecision([&]<class Real>{
        u.speed=Round(TableOf<VehicleTab>(vehicle).speed(vehicle));
        const auto attr=[&](unsigned key){return *static_cast<const float*>(nativeServices->attribute(nativeServices->context,attributes,key));};
        float gain=attr(0xec57e16bu),rate=attr(0xcc320329u);
        void* current=TableOf<VehicleAITab>(vehicleAI).pursuit(vehicleAI);
        if(current&&TableOf<PursuitTab>(current).jerk(current)){gain=float(Real(gain)*1.2f);rate=float(Real(rate)*1.5f);u.maximum=float(Real(u.maximum)*1.1f);}
        const Real maximum=Real(TableOf<VehicleAITab>(ai).maximumSpeed(ai))*gain;
        if(!(Real(u.maximum)<maximum))u.maximum=float(maximum);
        float acceleration=float(Real(TableOf<VehicleAITab>(ai).acceleration(ai,Bits(u.speed)))*rate);
        float forward[3];TableOf<BodyTab>(rigidBody).forward(rigidBody,forward);
        acceleration=float(Real(acceleration)-Real(forward[1])*9.81f);
        void* engine=findInterface(Registry(ai),0x404020u);
        if(engine&&TableOf<EngineTab>(engine).nos(engine))acceleration=float(Real(acceleration)*.2f);
        PerformanceLimiter::Update(reinterpret_cast<PerformanceLimiter*>(&speedLimit),Bits(u.speed),Bits(u.maximum),Bits(acceleration),u.stepWord);u.maximum=speedLimit;
    });}
    CapPursuitSeek(u.seek,u.speed,u.maximum);
}
void AIActionPursuitOffRoad::BlendSteering(SteeringUpdate& u){
    void* ring=TableOf<VehicleAITab>(vehicleAI).neighbours(vehicleAI);
    void* capsule=findInterface(Registry(vehicle),0x4039d0u);
    FlockSteering::AccumulateSeparation(u.separation,capsule,ring,0x402ccccdu,0x40a9999au);
    UpdateRoadAffinity(u.affinity);
    ProjectPursuitSteering(u.seek,u.separation,u.avoid,u.affinity,u.steer,{.0001f,9.722222f,.144f});
    const float* velocity=TableOf<BodyTab>(rigidBody).velocity(rigidBody);
    float work[4]{MeasurePursuitVector(velocity,true),MeasurePursuitVector(u.steer,false),0,0};
    SlowPursuitForCurve(u.steer,velocity,work,{.1f,263.88892f,125.00001f,11.111112f});
}
void AIActionPursuitOffRoad::ApplyDriveCommands(SteeringUpdate& u){
    const PursuitDriveRuntime runtime{this,
        +[](void* p,float value){auto& a=*static_cast<AIActionPursuitOffRoad*>(p);TableOf<VehicleAITab>(a.vehicleAI).desiredSpeed(a.vehicleAI,Bits(value));},
        +[](void* p){auto& a=*static_cast<AIActionPursuitOffRoad*>(p);return TableOf<BodyTab>(a.rigidBody).position(a.rigidBody);},
        +[](void* p,const float* value){auto& a=*static_cast<AIActionPursuitOffRoad*>(p);TableOf<VehicleAITab>(a.vehicleAI).destination(a.vehicleAI,value);},
        +[](void* p,unsigned value){auto& a=*static_cast<AIActionPursuitOffRoad*>(p);TableOf<VehicleAITab>(a.vehicleAI).mode(a.vehicleAI,value);}};
    PublishPursuitDrive(u.steer,runtime);
}
void AIActionPursuitOffRoad::UpdateNos(SteeringUpdate& u){
    if(nosCountdown>0){math::WithPrecision([&]<class Real>{nosCountdown=float(Real(nosCountdown)-std::bit_cast<float>(unsigned(*u.elapsed)));});TableOf<InputTab>(input).nos(input,0);return;}
    const auto* controls=static_cast<Controls*>(TableOf<InputTab>(input).controls(input));
    if(!controls->nos&&targetNos==1&&u.lastNos==0){countdownWord=0x3fc00000u;return;}
    TableOf<VehicleAITab>(vehicleAI).useNos(vehicleAI);
}
// Original412310: physical velocity ray, actual contact normal and time-to-wall.
unsigned AIActionPursuitOffRoad::AvoidWallsArgument(float* const volatile& output){
    return math::WithPrecision([&]<class Real>()->unsigned{
        const float* velocity=TableOf<BodyTab>(rigidBody).velocity(rigidBody);
        float v[3]{velocity[0],velocity[1],velocity[2]};
        const float speed=MeasurePursuitVector(v,false);const float* position=TableOf<BodyTab>(rigidBody).position(rigidBody);
        float p[3]{position[0],position[1],position[2]};if(speed<2)return 0;
        const Real reach=std::min(Real(speed)+10.f,Real(80.f));const Real inverse=Real(1)/speed;
        const float narrowInverse=float(inverse);const Real scale=reach*inverse;
        float segment[8]{p[0],p[1],p[2],1,float(Real(v[0])*scale+p[0]),float(Real(v[1])*scale+p[1]),float(Real(v[2])*scale+p[2]),1};
        float hit[3],normal[3];if(!nativeServices->segment(nativeServices->context,segment,hit,normal))return 0;
        const Real x=Real(hit[0])-p[0],y=Real(hit[1])-p[1],z=Real(hit[2])-p[2];
        const Real time=Real(math::SquareRootRaw(float((z*z+y*y)+x*x)))*narrowInverse;
        const Real dot=((Real(normal[2])*v[2]+Real(normal[1])*v[1])+Real(normal[0])*v[0])*narrowInverse;
        if(dot<0){const Real amount=(dot*dot*2.777778f)/(time*time);for(unsigned i=0;i<3;++i)output[i]=float(Real(normal[i])*amount);}
        return 1;
    });
}
}
#endif
