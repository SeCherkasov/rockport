#include "game/ai/racing/native_race_driver.h"
#include "game/ai/racing/native_race_navigation.h"
#include "game/ai/racing/native_race_steering.h"

#include "game/ai/controllers/pid_error.h"
#include "game/ai/racing/race_speed_policy.h"
#include "game/ai/racing/race_drive_policy.h"
#include "game/ai/vehicles/driver_control.h"
#include "game/ai/vehicles/pedal_control.h"
#include "game/ai/vehicles/control_requests.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/attrib/images/native_driving_attributes.h"
#include "game/math/sampling/sample_table.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/scalar/turn_units.h"
#include "game/world/roads/wroadnav.h"
#include "game/runtime/frame.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>

namespace nfs::ai {
namespace {
unsigned Bits(float value) {return std::bit_cast<unsigned>(value);}
float Float(unsigned value) {return std::bit_cast<float>(value);}

// GetSpeedLimit 407940: the same quadratic curvature/grip bound. This leaf
// retains both incoming-word F32 stores before returning the native wide reply.
math::Calculation RoadSpeedLimit(float curvature,float grip,float fraction,float maximum) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const Real acceleration=Real(fraction)*Real(9.8f);
        const float absolute=std::fabs(curvature);
        const Real discriminant=acceleration*acceleration+Real(absolute)*Real(grip)*Real(39.2f);
        const Real numerator=Real(std::sqrt(discriminant))+acceleration;
        const Real top=Real(.1f)>Real(maximum)?Real(.1f):Real(maximum);
        const float doubled=static_cast<float>(Real(absolute)+Real(absolute));
        const Real denominator=numerator/top>Real(doubled)?numerator/top:Real(doubled);
        return numerator/denominator;
    });
}
constexpr float roadResponseSamples[]{0.36f,0.9f}; // 8EB420 -> 8EB23C.
const math::SampleTable roadResponse{2,0,1,1,roadResponseSamples};
constexpr float lookAheadSamples[]{30,100};      // 8EB434, normal racing.
const math::SampleTable lookAheadTable{2,0,100,.01f,lookAheadSamples};
} // namespace

struct NativeRaceDriver::State {
    NativeRaceDriverBody body;
    NativeRaceDriverTarget target;
    NativeRaceDriverTuning tuning{};
    NativeRaceDriverInput controls;
    PidError pedalError{};
    NativeRaceSteering steering;
    unsigned char channels=7,reverseSelection=0,turning=0,engaged=0,fleeing=0;
    unsigned targetSpeed=0,reverseTimer=0,demand=0,previousTarget=0;
    float evidence=0;
    car::NativeDrivingVehicle* vehicle=nullptr;
    std::array<float,3> recoveryPlace{};
    float recoveryElapsed=0;
    bool recoveryNavigationReset=false;
    bool staging=false;
    volatile float speedLimit=0,potentialSpeed=0,lastAcceleration=0,lastSpeed=0,unstageTime=0,nosTime=0;
    volatile unsigned char turningAround=0;
    volatile unsigned driveSpeedWord=0;
    NativeRacePursuitTarget pursuit{};
    float pursuitCap=0,pursuitStrength=0;
    std::array<float,3> drivePosition{};

    State() {
        const unsigned derivativeCapacity=4,scale=Bits(30);
        pedalError.Initialize(4,derivativeCapacity,scale); // 429320, pedal histories.
    }
    ~State() {pedalError.Destroy();}
    static State& Self(void* p) {return *static_cast<State*>(p);}
    static void NFS_THISCALL SetBrake(void* p,unsigned value) {Self(p).controls.brake=Float(value);}
    static void NFS_THISCALL SetGear(void* p,unsigned mode) {Self(p).vehicle->SetDriveGear(mode);}
    void UpdateRecovery(float elapsed) {
        // 431FE9 ages the existing override on the CopCar task clock.
        // A new GetUnstuck request starts with its full duration.
        volatile unsigned step=Bits(elapsed);
        PublishVehicleReverseExpiry(step,DriverState(),DriverSource());

        // AIActionGetUnstuck::CanBeAttempted, 411590..4116C1. The gas
        // reading is input+14; this ground vehicle has no vertical channel.
        if(target.stopped||Float(reverseTimer)>0||!(controls.throttle>=.5f)) {
            recoveryElapsed=0;return;
        }
        const float* point=body.matrix.data()+12;
        if(!(recoveryElapsed>0)) {
            std::copy_n(point,3,recoveryPlace.begin());recoveryElapsed=elapsed;return;
        }
        recoveryElapsed+=elapsed;
        if(recoveryElapsed<3.f)return;
        recoveryElapsed=0;
        const float distance=std::sqrt((point[0]-recoveryPlace[0])*(point[0]-recoveryPlace[0])+
            (point[1]-recoveryPlace[1])*(point[1]-recoveryPlace[1])+
            (point[2]-recoveryPlace[2])*(point[2]-recoveryPlace[2]));
        if(!(distance<3.f))return;
        // Recovery requests the same two-second reverse override as 4116C1.
        // PrepareVehicleReverseOverride chooses mode0 unless already reversing.
        const ReverseOverrideSource source{this,
            [](void* p)->void* {return Self(p).vehicle?p:nullptr;},
            [](void* p) {return Self(p).vehicle->IsReversing();},
            [](void*)->const void* {return nullptr;},
            [](void* p,const void*,unsigned mode) {SetGear(p,mode);}};
        volatile unsigned duration=Bits(2.f);
        PublishVehicleReverseOverride(duration,reverseTimer,source);
        recoveryNavigationReset=true;
    }
    VehicleDriverState DriverState() {
        return {channels,targetSpeed,target.position.data(),reverseTimer,reverseSelection,turning};
    }
    VehicleDriverSource DriverSource() {
        VehicleDriverSource source{};
        source.context=this;
        source.controls=[](void* p)->void* {return p;};
        source.gas=[](void* p,unsigned v) {Self(p).controls.throttle=Float(v);};
        source.brake=[](void* p,unsigned v) {Self(p).controls.brake=Float(v);};
        source.handbrake=[](void* p,unsigned v) {Self(p).controls.handbrake=Float(v);};
        source.auxiliary=[](void*,unsigned) {};
        source.steering=[](void* p,unsigned v) {Self(p).controls.steer=Float(v);};
        source.pulse=[](void* p)->void* {return p;};
        source.evidence=[](void* p) {return Self(p).evidence;};
        source.gear=[](void* p)->void* {return Self(p).vehicle?p:nullptr;};
        source.reversing=[](void* p) {return Self(p).vehicle->IsReversing();};
        source.gearKind=[](void* p) {return int(Self(p).vehicle->DriveGear());};
        source.setGear=[](void* p,unsigned mode) {SetGear(p,mode);};
        source.gearSlot=[](void* p)->VehicleControlTail {
            static VehicleControlWord* const callback=&State::SetGear;
            return {p,&callback};
        };
        source.vehicle=[](void* p)->void* {return p;};
        source.state=[](void* p)->void* {return p;};
        source.stateKind=[](void*) {return 2;}; // Rigid body, not on-rails state1.
        source.stateEngaged=[](void*)->unsigned char {return 0;};
        source.stateSpeed=[](void* p)->math::Calculation {return Self(p).body.signedSpeed;};
        // CopCar's IVehicleAI slot 0x14 is GetReverseOverride431D00.
        source.player=[](void* p) {return Float(Self(p).reverseTimer)>0;};
        source.target=[](void* p)->void* {return p;};
        source.position=[](void* p)->const float* {return Self(p).body.matrix.data()+12;};
        source.matrix=[](void* p)->const float* {return Self(p).body.matrix.data();};
        source.body=[](void* p)->void* {return p;};
        source.bodySpeed=[](void* p)->math::Calculation {return Self(p).body.speed;};
        source.rate=[](void* p)->void* {return p;};
        source.period=[](void* p)->math::Calculation {return Self(p).tuning.steeringPeriod;};
        return source;
    }
    PidPedalSource PedalSource() {
        PidPedalSource source{};
        source.context=this;
        source.channels=[](void* p)->unsigned {return Self(p).channels;};
        source.controls=[](void* p)->void* {return p;};
        source.gas=[](void* p,unsigned v) {Self(p).controls.throttle=Float(v);};
        source.brake=[](void* p,unsigned v) {Self(p).controls.brake=Float(v);};
        source.handbrake=[](void* p,unsigned v) {Self(p).controls.handbrake=Float(v);};
        source.auxiliary=[](void*,unsigned) {};
        // The legacy callback name denotes PVehicle688110, movement slot20.
        // It reads the staging byte, independently of physical wheel contact.
        source.airborne=[](void* p) {return Self(p).staging;};
        source.reversing=[](void* p) {return Self(p).vehicle->IsReversing();};
        source.speed=[](void* p)->math::Calculation {return Self(p).body.signedSpeed;};
        source.error=[](void* p) {return &Self(p).pedalError;};
        source.captureBrake=[](void* p)->VehicleControlTail {
            static VehicleControlWord* const callback=&State::SetBrake;
            return {p,&callback};
        };
        return source;
    }
    float Speed() {
        RaceSpeedArguments arguments{{Bits(target.curvature)},{Bits(tuning.skill)},{0}};
        RaceSpeedSource source{this,tuning.maximumSpeed,tuning.minimumGrip,tuning.maximumGrip,engaged,fleeing,
            [](void* p)->void* {return p;},
            [](void* p,void*) {return Self(p).target.navigationStopped;},
            [](void*,float skill)->math::Calculation {return roadResponse.Sample(skill);},
            [](void*,float road,float low,float fraction,float high)->math::Calculation {
                return RoadSpeedLimit(road,low,fraction,high);
            },
            [](void* p,float* out) {std::copy_n(Self(p).body.matrix.data()+8,3,out);},
            [](void* p,void*)->const float* {return Self(p).pursuit.navigation->segmentDirection;},
            [](void* p)->void* {return &Self(p).pursuit;},
            [](void*,void* target)->const float* {return static_cast<NativeRacePursuitTarget*>(target)->position.data();},
            [](void* p)->const float* {return Self(p).pursuit.goal.data();},
            [](void* p,void*)->const float* {return Self(p).pursuit.navigation->position;},
            [](void* p)->const float* {return Self(p).body.matrix.data()+12;},
            [](void*,void* target)->const float* {return static_cast<NativeRacePursuitTarget*>(target)->leader.data();},
            [](void*,void* target)->math::Calculation {return static_cast<NativeRacePursuitTarget*>(target)->speed;},
            [](void* p) {return Self(p).pursuitCap;},
            [](void*) {return false;},
            [](void* p) {auto& s=Self(p);return Bits(s.engaged?s.pursuitStrength:s.tuning.strength);},
            [](void*) {return false;}};
        const RaceSpeedTuning speedTuning{0.2777778f,0.5555556f,0.1388889f,0.006666667f};
        return static_cast<float>(PotentialRaceSpeed(arguments,source,speedTuning));
    }
    void PublishRoadAction(float elapsed,bool staging=false) {
        // RaceAction428720 uses the same engaged potential and final turn test.
        const float* const navPosition=engaged?pursuit.navigation->position:target.position.data();
        RaceDriveFrame frame{static_cast<unsigned char>(target.stopped),0,
            static_cast<unsigned char>(staging),body.matrix.data()+12,
            navPosition,target.position.data(),0,0,0,0};
        RaceDriveState action{speedLimit,potentialSpeed,lastAcceleration,lastSpeed,
                             unstageTime,nosTime,turningAround,driveSpeedWord};
        const RaceDriveSource source{this,
            [](void* p)->math::Calculation {return Self(p).tuning.skill;},
            [](void* p,float,float,unsigned char)->math::Calculation {return Self(p).Speed();},
            [](void* p)->math::Calculation {return Self(p).body.signedSpeed;},
            [](void*)->math::Calculation {return 0;},
            [](void*)->unsigned char {return 0;},
            [](void* p,float,float,unsigned char,unsigned char)->math::Calculation {return Self(p).tuning.potentialAcceleration;},
            [](void* p)->math::Calculation {return Self(p).body.speed;},
            [](void* p) {return Self(p).engaged!=0;},
            [](void* p)->const float* {return Self(p).body.matrix.data()+8;},
            [](void* p)->const float* {return Self(p).pursuit.turn.data();},
            [](void* p,const float* point) {std::copy_n(point,3,Self(p).drivePosition.begin());},
            [](void* p,unsigned speed) {Self(p).driveSpeedWord=speed;},
            [](void*,float,unsigned char,float)->math::Calculation {return 0;},
            [](void*) {return true;},
            [](void*,float)->math::Calculation {return 0;},
            [](void*,float,float,float,unsigned char)->unsigned char {return 0;},
            [](void* p) {auto& s=Self(p);return s.engaged &&
                (s.pursuit.navigation->occlusionSide[0]||s.pursuit.navigation->occlusionSide[1]);},
            [](void* p)->void* {return p;},
            [](void*,unsigned) {},[](void*,unsigned) {}};
        EvaluateRaceDrive(frame,target.curvature,action,source);
        // The conversion is consumed only by PublishRaceDrive's staged arm.
        const RaceDriveTuning tuning{24.f,.44703f,1.117575f,11.111112f,-16.f,.15f};
        PublishRaceDrive(frame,elapsed,action,source,tuning);
    }
    NativeRaceDriverInput DriveControls(float elapsed) {
        auto& s=*this;const auto& body=s.body;const auto& target=s.target;const auto& tuning=s.tuning;auto& vehicle=*s.vehicle;
    const auto driverState=s.DriverState();
    const auto driverSource=s.DriverSource();
    const VehicleDriverTuning steeringTuning{-0.707f,-0.2f,math::turnUnits.radiansPerTurn};
    UpdateVehicleReverseSelection(driverState,driverSource,steeringTuning);
    // UpdateSteering42A390 dispatches to the base controller for the
    // duration of GetUnstuck. Its reverse steering is proportional.
    if(driverSource.player(driverSource.context)) {
        UpdateVehicleSteering(driverState,driverSource,steeringTuning);
    } else {
        s.controls.steer=s.steering.Update(elapsed,body,target,Float(s.targetSpeed),
                                         tuning.steeringPeriod,vehicle);
        s.turning=0;
    }
    const auto pedalSource=s.PedalSource();
    const PidPedalState pedals{s.targetSpeed,s.reverseSelection,s.turning,s.demand,s.previousTarget};
    const PidPedalTuning pedalTuning{-0.01f,-0.1f,-0.4f}; // 42A0B0.
    volatile unsigned step=Bits(elapsed);
    UpdatePidPedals(step,pedals,pedalSource,pedalTuning);
    return s.controls;
    }
};

void NativeAiActionClock::SetPhase(float phase) {
    // SimTask6ECCD0 stores the negated registration phase, not elapsed time.
    progress = -phase;
}

float NativeAiActionClock::Advance(float physicsStep, unsigned refreshRate) {
    // PursuitVehicleConstruction passes period1/8 and flags0. SimTask6ECD90
    // advances its unscaled tick fraction and divides this tick's scaled dt
    // by that fraction; it does not sum the preceding eight scaled steps.
    const float fraction = game::SimulationTaskFraction(0.125f, refreshRate);
    progress = float(math::Calculation(progress) + fraction);
    if (!(progress >= 1.0f)) return 0;
    const float elapsed = float(math::Calculation(physicsStep) / fraction);
    progress = float(math::Calculation(progress) - 1.0f);
    return elapsed;
}

float NativeAiFormationClock::Advance(float scaledFrameElapsed, float unscaledFrameElapsed) {
    // AIPursuit registers period1/4, flags1. Match the other branch of
    // SimTask6ECD90, including the separate frame-progress and payload clocks.
    if (!(scaledFrameElapsed > 0)) return 0;
    progress = float(math::Calculation(progress) +
        game::SimulationTaskFrameProgress(0.25f, unscaledFrameElapsed));
    accumulated = float(math::Calculation(scaledFrameElapsed) + accumulated);
    if (!(progress >= 1.0f)) return 0;
    const float elapsed = accumulated;
    accumulated = 0;
    progress = float(math::Calculation(progress) - 1.0f);
    if (progress >= 1.0f) progress = 0x1.fffffep-1f;
    return elapsed;
}

void UpdateNativeHumanDrivingNavigation(world::WRoadNav& nav,const NativeRaceDriverBody& body) {
    // Human42F140 uses 8EB484, rather than the AIActionRace look-ahead table.
    constexpr float samples[]{50.f,60.f};
    const math::SampleTable humanLookAhead{2,0,100,.01f,samples};
    math::WithPrecision([&]<class Real>() {
        const float reach=float(humanLookAhead.Sample(body.speed));
        const float* const point=body.matrix.data()+12;
        const float* const heading=body.matrix.data()+8;
        bool reseat=nav.navigationMode==0;
        if(!reseat) {
            float offset[3];
            for(unsigned i=0;i<3;++i)offset[i]=float(Real(nav.position[i])-point[i]);
            const float squared=float((Real(offset[2])*offset[2]+Real(offset[1])*offset[1])+Real(offset[0])*offset[0]);
            const auto distance=math::SquareRootRaw(squared);
            if(distance<reach) {
                if(!nav.field_2c0)nav.Advance(Bits(float(Real(reach)-Real(distance))),heading,Bits(reach));
            } else if(distance>70.f)reseat=true;
            UpdateNativeRaceRoadVisibility(nav,point);
            if(!reseat)RecoverNativeRaceRoadPath(nav,point,heading,reach);
        }
        if(reseat) {
            // Human AdvanceNavigation calls SetDriveMode(2), whose reset seats
            // with retainLane=false and snaps to an actual selectable lane.
            nav.navigationMode=2;
            if(!world::WRoadNav::InitializeAtPoint(&nav,point,heading,0,1.f))return;
            nav.navigationMode=2;
            nav.SnapToSelectableLane();
            nav.Advance(Bits(reach),heading,0);
            UpdateNativeRaceRoadVisibility(nav,point);
        }
        nav.laneType=0;
    });
}

NativeRaceDriver::NativeRaceDriver():state_(std::make_unique<State>()) {}
NativeRaceDriver::~NativeRaceDriver()=default;
bool NativeRaceDriver::InitializePursuit(const car::NativeDrivingVehicle& vehicle,std::string& error) {
    auto& s=*state_;
    const auto& attributes=vehicle.Attributes();
    const auto& record=attributes.Record(attrib::ReferenceKey::Vehicle);
    const auto reference=attributes.Value(record.owner,record.key,0x22515733u);
    const auto word=[](const auto bytes,unsigned offset=0) {unsigned value=0;if(bytes.size()>=offset+4)std::memcpy(&value,bytes.data()+offset,4);return value;};
    const unsigned owner=word(reference),key=word(reference,4);
    const auto* collection=attributes.Image().Find(owner,key);
    if(!collection||!attributes.Image().Range(collection->base,12)) {error="cop race action has no authored driver collection";return false;}
    s.pursuitCap=Float(attributes.Image().Word(collection->base+8));
    s.pursuitStrength=Float(word(attributes.Value(owner,key,0xec57e16bu)));
    error.clear();return true;
}
void NativeRaceDriver::SetPursuitTarget(const NativeRacePursuitTarget* pursuit) {
    auto& s=*state_;
    s.engaged=pursuit!=nullptr;
    if(pursuit)s.pursuit=*pursuit;
}
void NativeRaceDriver::BeginRoadAction(const NativeRaceDriverBody& body) {
    auto& s=*state_;
    // BeginAction42EF90 -> CaptureOpeningMeasure42F0AC: retain the raw
    // signed observation in lastSpeed, clamp only the action speed limit.
    s.lastSpeed=body.signedSpeed;
    s.speedLimit=body.signedSpeed>0?body.signedSpeed:0;
    s.lastAcceleration=0;
    s.unstageTime=0;
    s.nosTime=0;
}
NativeRaceDriverInput NativeRaceDriver::Update(float elapsed,const NativeRaceDriverBody& body,
    const NativeRaceDriverTarget& target,const NativeRaceDriverTuning& tuning,
    car::NativeDrivingVehicle& vehicle,float actionElapsed) {
    auto& s=*state_;s.body=body;s.target=target;s.tuning=tuning;s.vehicle=&vehicle;s.staging=false;
    if(!(elapsed>0) || !std::isfinite(elapsed) || !(tuning.steeringPeriod>0)) return s.controls;
    const float actionStep=actionElapsed<0?elapsed:actionElapsed;
    if(actionStep>0) {
        s.UpdateRecovery(actionStep);
        if(s.engaged) {
            s.PublishRoadAction(actionStep);
        } else {
        s.potentialSpeed=s.Speed();
        const RaceDriveState action{s.speedLimit,s.potentialSpeed,s.lastAcceleration,s.lastSpeed,
                                    s.unstageTime,s.nosTime,s.turningAround,s.driveSpeedWord};
        volatile float dt=actionStep;
        auto mutableAction=action;
        // VehicleState slot90 is PVehicle_GetSpeed6881B0, including its sign.
        const float acceleration=MeasureRaceAcceleration(mutableAction,body.signedSpeed,tuning.potentialAcceleration,dt);
        RampRaceSpeed(mutableAction,tuning.skill,acceleration,tuning.potentialAcceleration,dt);
        LimitRaceSpeed(mutableAction,body.signedSpeed,dt,0,24.f);
        }
    }
    s.controls={};
    if(s.engaged)std::copy_n(s.drivePosition.data(),3,s.target.position.begin());
    const float requested=s.engaged?Float(s.driveSpeedWord):float(s.speedLimit);
    s.targetSpeed=target.stopped?0:Bits(Float(s.reverseTimer)>0?15.f:requested);
    return s.DriveControls(elapsed);
}

NativeRaceDriverInput NativeRaceDriver::PrepareRaceStart(float elapsed,const NativeRaceDriverBody& body,
    const NativeRaceDriverTarget& target,const NativeRaceDriverTuning& tuning,
    car::NativeDrivingVehicle& vehicle,float actionElapsed) {
    auto& s=*state_;s.body=body;s.target=target;s.tuning=tuning;s.vehicle=&vehicle;s.staging=true;
    if(!(elapsed>0)||!std::isfinite(elapsed)||!(tuning.steeringPeriod>0))return s.controls;
    s.PublishRoadAction(actionElapsed,true);
    s.targetSpeed=s.driveSpeedWord;s.controls={};
    return s.DriveControls(elapsed);
}

NativeRaceDriverInput NativeRaceDriver::DriveHeldAction(float elapsed,
    const NativeRaceDriverBody& body,car::NativeDrivingVehicle& vehicle,bool staging) {
    auto& s=*state_;s.body=body;s.vehicle=&vehicle;s.staging=staging;
    if(!(elapsed>0)||!std::isfinite(elapsed)||!(s.tuning.steeringPeriod>0))return s.controls;
    s.controls={};
    return s.DriveControls(elapsed);
}

// Direct actions413AB0/427040 have already published desired speed. Only the
// common AIVehicle steering/reverse/PID owner runs after that publication.
NativeRaceDriverInput NativeRaceDriver::DriveTarget(float elapsed,const NativeRaceDriverBody& body,
    const NativeRaceDriverTarget& target,float desiredSpeed,const NativeRaceDriverTuning& tuning,
    car::NativeDrivingVehicle& vehicle,float actionElapsed) {
    auto& s=*state_;s.body=body;s.target=target;s.tuning=tuning;s.vehicle=&vehicle;s.staging=false;
    if(!(elapsed>0)||!std::isfinite(elapsed)||!(tuning.steeringPeriod>0))return s.controls;
    const float actionStep=actionElapsed<0?elapsed:actionElapsed;
    if(actionStep>0)s.UpdateRecovery(actionStep);
    s.controls={};
    s.targetSpeed=target.stopped?0:Bits(Float(s.reverseTimer)>0?15.f:desiredSpeed);
    return s.DriveControls(elapsed);
}

void NativeRaceDriver::ResetRecoveredNavigation(world::WRoadNav& nav) {
    auto& s=*state_;
    if(!s.recoveryNavigationReset)return;
    s.recoveryNavigationReset=false;
    // GetUnstuck::Recover (4116C1) follows the reverse request with the
    // driver's slot50(0), ResetDriveToNav422610. Mode0 reseats navigation
    // at the physical car and cancels its path; it does not snap a lane or
    // place the car. The current driving target survives until the next tick.
    world::WRoadNav::InitializeAtPoint(&nav,s.body.matrix.data()+12,
                                     s.body.matrix.data()+8,1,1.f);
    nav.navigationMode=2;
}

bool NativeRaceDriver::Navigate(world::WRoadNav& nav,const NativeRaceDriverBody& body,
    NativeRaceDriverTarget& target,std::string& error,const race_avoidance::Input* avoidables) {
    error.clear();
    if(!nav.movementBindings || (nav.navigationMode!=3 && nav.navigationMode!=2)) {
        error="opponent requires published road bindings and an authored race path";return false;
    }
    const float* position=body.matrix.data()+12;
    const float* heading=body.matrix.data()+8;
    if(!nav.field_50 && (!world::WRoadNav::InitializeAtPoint(&nav,position,heading,1,1) || !nav.field_50)) {
        error="opponent cannot locate its current race road segment";return false;
    }
    const float ahead=LookAhead();
    // AIActionRace::Update428720 starts desired heading at zero. Ordinary
    // SelectRacePath leaves it there; pursuit/online branches supply a vector.
    float desiredHeading[3]{};
    if(state_->engaged)math::WithPrecision([&]<class Real>() {
        for(unsigned i=0;i<3;++i)desiredHeading[i]=float(Real(state_->pursuit.goal[i])-position[i]);
    });
    AdvanceNativeRaceLookAhead(nav,position,desiredHeading,ahead);
    UpdateNativeRaceRoadVisibility(nav,position,avoidables);
    std::copy_n((nav.trailEnabled&&(nav.occlusionSide[0]||nav.occlusionSide[1]))?nav.occludedPosition:nav.position,
                3,target.position.begin());
    target.curvature=NativeRaceTrailCurvature(nav,position,heading);
    // GetPotentialSpeed reads the ended navigator independently of the
    // action stop flag published by SelectRacePath (428720).
    target.navigationStopped=nav.field_2c0!=0;
    target.stopped=false;
    return true;
}
float NativeRaceDriver::LookAhead() const {
    // ReadLookAhead428720 samples AIActionRace+58, independently of the
    // AIVehicle target speed published by the most recent direct action.
    return LookAhead(state_->speedLimit);
}
float NativeRaceDriver::LookAhead(float speed) const {return static_cast<float>(lookAheadTable.Sample(speed));}
float NativeRaceDriver::SpeedLimit() const {return state_->speedLimit;}
unsigned NativeRaceDriver::TargetSpeedWord() const {return state_->targetSpeed;}
} // namespace nfs::ai
